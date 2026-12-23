namespace OVCampaignTactics
{
    // A saved actor pointer is a slot in this checkpoint's ship table, never a process
    // address or soft path. Spawn the entire table before reading any inter-ship links.
    class FFleetArchive final : public FArchiveProxy
    {
    public:
        TArray<AOVShip*> Ships;
        explicit FFleetArchive(FArchive& Source) : FArchiveProxy(Source) {}
        using FArchiveProxy::operator<<;
        virtual FArchive& operator<<(UObject*& Object) override
        {
            int32 Index = IsSaving() ? Ships.IndexOfByKey(Cast<AOVShip>(Object)) : INDEX_NONE;
            InnerArchive << Index;
            if (Index != INDEX_NONE && !Ships.IsValidIndex(Index)) InnerArchive.SetError();
            if (IsLoading()) Object = Ships.IsValidIndex(Index) ? Ships[Index] : nullptr;
            return *this;
        }
        virtual FArchive& operator<<(FObjectPtr& Value) override
        {
            UObject* Object = IsSaving() ? Value.Get() : nullptr;
            *this << Object;
            if (IsLoading()) Value = FObjectPtr(Object);
            return *this;
        }
        virtual FArchive& operator<<(FWeakObjectPtr& Value) override
        {
            UObject* Object = IsSaving() ? Value.Get() : nullptr;
            *this << Object;
            if (IsLoading()) Value = Object;
            return *this;
        }

        template<typename T>
        void Rows(TArray<T>& Items, int32 Limit = 16384)
        {
            int32 N = Items.Num();
            InnerArchive << N;
            if (InnerArchive.IsError() || N < 0 || N > Limit) { InnerArchive.SetError(); return; }
            if (IsLoading()) { Items.Reset(); Items.SetNum(N); }
            for (auto& Row : Items)
            {
                T::StaticStruct()->SerializeBin(*this,&Row);
                if (InnerArchive.IsError()) return;
            }
        }
    };
}

void FOVCampaignCombat::Serialize(FArchive& Ar, AOVController& PC)
{
    SaveState(Ar,PC,false);
    if (!Ar.IsError()) Ar << Retry;
}

void FOVCampaignCombat::SaveState(FArchive& Ar, AOVController& PC, bool bInPlace)
{
    using namespace OVCampaignTactics;
    Ar << Stage << Sector << bActive << bFailed << bGranted << bStandalone << bOmega << bHole;
    Ar << bSurveyed << bCameraMoved << bQueued << bReached << bAssisting << bHarassed << bWarned;
    Ar << bSafeOrbit << bEscaped << bLaunched << bWeakened << bBoarding << bLanded << bCaptured;
    auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
    // Keep the original wire layout. Saving on the same frame as a player
    // cancellation must not resurrect an approach on load.
    bool bSavedOrder = Ar.IsSaving() && Stage == 5 && bRepairOrdered &&
        FindTender(PC,RepairTarget.Get(),true) != nullptr;
    float LegacyInspectionSeconds = 0;
    Ar << bEngaging << bSavedOrder << bLifeDisabled << bCleared << bRepaired;
    Ar << Wave << Targets << Hulls << Shields << Elapsed << UntilDecision << HarassSeconds << OrbitSeconds << LegacyInspectionSeconds;
    if (Ar.IsLoading()) bRepairOrdered = bSavedOrder && LegacyInspectionSeconds <= 0;
    Ar << InitialCamera << Report;
    if (Ar.IsError() || Stage < 0 || Stage > 9 || Sector < INDEX_NONE || Sector >= FOVCampaignMap::Sectors)
    {
        Ar.SetError();
        return;
    }
    PrepareRoster(PC);
    auto& Interior = *PC.Interior;
    auto& Transit = *PC.Transport;
    auto& Carrier = *PC.Carrier;
    auto& Combat = *PC.Combat;
    auto& PD = *PC.PointDefense;
    FFleetArchive Fleet(Ar);
    FArchive& Links = Fleet;
    const bool bLoad = Ar.IsLoading();
    if (!bLoad)
    {
        for (AOVShip* Ship : PC.Ships)
            if (IsValid(Ship) && Ship->Systems && Ship->Systems->Layout && !Ship->HullDefinitionId.IsNone())
                Fleet.Ships.Add(Ship);
    }
    int32 Count = Fleet.Ships.Num();
    Ar << Count;
    if (Count < 0 || Count > 1024 || Ar.IsError()) { Ar.SetError(); return; }
    if (bLoad)
    {
        // Loading over an active pincer must not leak wing restrictions into
        // earlier (single-front) checkpoints. The optional trailer rebinds them.
        bDualFront = false;
        North = {};
        South = {};
        SouthFortress.Reset();
        for (AOVShip* Ship : PC.Ships) if (IsValid(Ship)) Ship->TacticalWing = 0;
        PC.ClearSelection();
        PC.ResetDeathThroes();
        PC.ResetShipOperations();
        Logistics->ResetFieldOrders();
        if (bActive) SetupEnvironment(PC);
    }
    TSet<FGuid> Ids;
    for (int32 I=0; I<Count; ++I)
    {
        AOVShip* Ship = bLoad ? nullptr : Fleet.Ships[I];
        FGuid Id;
        FName Hull;
        int32 Bays = 0;
        bool bFriend = false;
        if (!bLoad)
        {
            if (!Ship->BaseVesselId.IsValid()) Ship->BaseVesselId = FGuid::NewGuid();
            Id = Ship->BaseVesselId;
            Hull = Ship->HullDefinitionId;
            bFriend = Ship->bFriendly;
            if (Ship->Systems->Layout->bAllowAircraftOperations)
                for (const auto& RoomDef : Ship->Systems->Layout->Slots)
                    if (RoomDef.Facility == EOVFacilityType::Hangar) ++Bays;
        }
        Ar << Id << Hull << bFriend << Bays;
        if (Ar.IsError() || !Id.IsValid() || Ids.Contains(Id) || Bays < 0 || Bays > 8) { Ar.SetError(); return; }
        Ids.Add(Id);
        if (bLoad)
        {
            if (bInPlace)
                for (AOVShip* Existing : PC.Ships)
                    if (IsValid(Existing) && Existing->BaseVesselId == Id) { Ship = Existing; break; }
            if (!Ship) Ship = Spawn(PC,Hull,bFriend,FVector::ZeroVector,Bays);
            if (!Ship || Ship->HullDefinitionId != Hull) { Ar.SetError(); return; }
            Ship->BaseVesselId = Id;
            Ship->bFriendly = bFriend;
            Fleet.Ships.Add(Ship);
        }
    }
    if (bLoad && bInPlace)
    {
        for (int32 I = PC.Ships.Num()-1; I >= 0; --I)
        {
            AOVShip* Ship = PC.Ships[I];
            if (!IsValid(Ship) || Ids.Contains(Ship->BaseVesselId)) continue;
            // A C05 relief ship was created after the retry checkpoint. Roll it
            // back too, leaving unrelated production orders untouched.
            if (!Ship->bFriendly || (Stage == 5 && Ship->HullDefinitionId == TEXT("repair") && Deployed.Contains(Ship)))
                Retire(PC,Ship);
        }
        // Rebuild room topology and purge failed assault operations before rebinding the actors.
        Interior.ResetScenario(Fleet.Ships);
        Transit.ResetScenario(Fleet.Ships);
    }
    for (auto* Ship : Fleet.Ships)
    {
        auto& S = *Ship->Systems;
        auto Position = Ship->GetActorLocation();
        auto Facing = Ship->GetActorRotation();
        bool bHidden = Ship->IsHidden(), bCollision = Ship->GetActorEnableCollision();
        bool bMove = Ship->IsMovementAutomatic(), bFire = Ship->IsAttackAutomatic();
        Ar << Ship->ShipName << Position << Facing << bHidden << bCollision << bMove << bFire;
        Ar << Ship->bUnderBaseControl << Ship->bHasDestination << Ship->Destination << Ship->Velocity << Ship->EnvironmentPullVelocity;
        Ar << Ship->bHold << Ship->bPlayerHold << Ship->bManualAttitude << Ship->ManualAttitude << Ship->bFTLCharging;
        Ar << Ship->EarliestHangarReturn << Ship->ScanReadyAt;
        Links << Ship->AttackTarget << Ship->HangarHost;
        Ar << S.FactionId << S.HullHP << S.MaxHullHP << S.Shield << S.TimeSinceExternalHit << S.bShieldActive << S.bShieldManualOff;
        Ar << S.bWrecked << S.bNeutral << S.bBridgeCaptured << S.bCapturedBridgeDestroyed << S.CaptureCount;
        Ar << S.CaptureHullFloor << S.bSuppressPointDefense;
        // Dockside refits can change room assignments and the weapon family
        // supplying each mount. The default hull is only a construction template.
        auto Design = S.Layout->Slots;
        auto Weapons = S.Layout->WeaponMounts;
        Fleet.Rows(Design,256);
        Fleet.Rows(Weapons,256);
        Fleet.Rows(S.Slots,256);
        Fleet.Rows(S.WeaponMountStates,256);
        Fleet.Rows(S.ArmorSections,1024);
        if (Ar.IsError() || Position.ContainsNaN() || Facing.ContainsNaN() ||
            S.Slots.Num() != S.Layout->Slots.Num() || S.WeaponMountStates.Num() != S.Layout->WeaponMounts.Num() ||
            S.ArmorSections.Num() != S.Layout->ArmorSections.Num() ||
            Design.Num() != S.Slots.Num() || Weapons.Num() != S.WeaponMountStates.Num())
        {
            Ar.SetError();
            return;
        }
        if (bLoad)
        {
            auto* Layout = DuplicateObject<UShipLayoutDataAsset>(S.Layout,Ship);
            Layout->Slots = MoveTemp(Design);
            Layout->WeaponMounts = MoveTemp(Weapons);
            Layout->CannonSlots = Layout->BeamSlots = Layout->MissileSlots = 0;
            for (const auto& Weapon : Layout->WeaponMounts)
            {
                Layout->CannonSlots += Weapon.Type == EOVWeaponType::Cannon;
                Layout->BeamSlots += Weapon.Type == EOVWeaponType::Beam;
                Layout->MissileSlots += Weapon.Type == EOVWeaponType::Missile;
            }
            TArray<FString> Issues;
            if (!Layout->ValidateLayout(Issues)) { Ar.SetError(); return; }
            S.Layout = Layout;
            Ship->SetActorLocationAndRotation(Position,Facing);
            Ship->SetActorHiddenInGame(bHidden);
            Ship->SetActorEnableCollision(bCollision);
            Ship->SetAutomation(bMove,bFire);
            S.RefreshDerivedState();
        }
    }
    Links << Deployed << Parked << Flagship << AirDefense << Fortress << RepairTarget << Harasser;
    // Both gates must retain their saved fire mode, including a resolved
    // gate waiting for its partner. Gun and PD profiles follow in the archive.
    if (bLoad && Fortress.IsValid()) DressFortress(Fortress.Get());
    const int32 PreviousCount = Combat.ShotCount;
    Ar << Combat.GameTime << Combat.ShotCount << Combat.HitCount << Combat.Settings->bHeroD114Aim;
    Fleet.Rows(Combat.Ships,1024);
    Fleet.Rows(Combat.Attacks);
    if (bInPlace) Combat.ShotCount = FMath::Max(Combat.ShotCount,PreviousCount);
    Ar << PD.GameTime << PD.ShotCount << PD.HitCount << PD.KillCount;
    Fleet.Rows(PD.Ships,1024);
    Ar << Carrier.GameTime << Carrier.NextAircraftId << Carrier.NextHangarId << Carrier.NextBoltId;
    Ar << Carrier.ShotCount << Carrier.HitCount << Carrier.LossCount;
    Fleet.Rows(Carrier.Hangars);
    Fleet.Rows(Carrier.Carriers,1024);
    Fleet.Rows(Carrier.Aircraft);
    Fleet.Rows(Carrier.Bolts);
    Ar << PC.Heroes->CommandTiers;
    Fleet.Rows(PC.Heroes->Heroes,60);
    Ar << Interior.GameTime << Interior.NextUnitId << Interior.TotalDeaths << Interior.TotalCaptures << Interior.TotalSabotages;
    Fleet.Rows(Interior.Units);
    Fleet.Rows(Interior.Operations);
    Ar << Transit.GameTime << Transit.NextBoardingTeamId << Transit.NextPodId << Transit.NextPersonId;
    Fleet.Rows(Transit.Persons);
    Fleet.Rows(Transit.Pods);
    Fleet.Rows(Transit.Shuttles,1024);
    Fleet.Rows(Logistics->Cargo,1024);
    Fleet.Rows(Logistics->RepairLinks,1024);
    if (!bLoad || Ar.IsError()) return;
    for (const auto& State : Combat.Ships)
        if (!IsValid(State.Ship)) { Ar.SetError(); return; }
    for (auto& Graph : Interior.Graphs)
    {
        if (!Graph.Ship.IsValid()) continue;
        for (const auto& Slot : Graph.Ship->Systems->Slots) Graph.PreviousHP.Add(Slot.SlotId,Slot.HP);
        for (const auto& Op : Interior.Operations)
            if (Op.Ship == Graph.Ship && Op.bCompleted) Graph.CompletedBy.Add(Op.FactionId);
    }
    Transit.RefreshPresence();
    Interior.RefreshPresence();
    if (Stage == 5 && bRepairOrdered && !bRepaired)
    {
        // Active links already contain their setup progress. Only recreate a
        // pending approach, even if another ship has an unrelated repair link.
        auto* Target = RepairTarget.Get();
        if (!FindTender(PC,Target,true))
        {
            auto* Support = FindTender(PC,Target,false);
            bRepairOrdered = Support && Logistics->OrderRepair(Support,Target);
        }
    }
}
