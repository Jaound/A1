// Both gate assaults use the ordinary world clock. Tactical wings are distinct
// sensor and command spaces even when the player switches the camera.
namespace OVCampaignTactics
{
    constexpr double FrontOffset = 335000.; // 6.7 km between the two local origins
    FVector GateOrigin(int8 Wing) { return FVector(0,Wing * FrontOffset,0); }
    bool IsSouthHull(FName Hull)
    {
        return Hull=="carrier" || Hull=="battlecarrier" || Hull=="vector" || Hull=="assault";
    }

    bool CanDeployAtGate(AOVController& PC,AOVShip* Ship)
    {
        return Alive(Ship) && Ship->bFriendly && !Ship->IsHidden() && !Ship->bUnderBaseControl &&
            !Ship->HangarHost.IsValid() && !PC.Combat->IsDeparted(Ship) &&
            Ship->HullDefinitionId!="mining" && Ship->HullDefinitionId!="transport";
    }
}

bool FOVCampaignCombat::CanSplitWings(AOVController& PC) const
{
    int32 Count=0;
    for (AOVShip* Ship:PC.Ships)
        if (OVCampaignTactics::CanDeployAtGate(PC,Ship) && OVCampaignTactics::LineShip(Ship) && ++Count>=2) return true;
    return false;
}

bool FOVCampaignCombat::PrepareWings(AOVController& PC)
{
    using namespace OVCampaignTactics;
    TArray<AOVShip*> Ships;
    for (AOVShip* Ship:PC.Ships)
        if (CanDeployAtGate(PC,Ship)) Ships.Add(Ship);

    if (bOmega)
    {
        // Keep the authored Vega and Helix rosters intact.
        for (AOVShip* Ship:Ships) Ship->TacticalWing=IsSouthHull(Ship->HullDefinitionId) ? 1 : -1;
    }
    else
    {
        // Split the player's actual fleet, largest line ships first. Rank ties
        // follow roster order. Support vessels cannot form a wing on their own.
        auto Power=[](const AOVShip& Ship)
        {
            return OVCampaignTactics::LineShip(&Ship) ? Ship.Systems->MaxHullHP : 0.f;
        };
        Ships.StableSort([&](const AOVShip& A,const AOVShip& B){return Power(A)>Power(B);});
        double NorthStrength=0, SouthStrength=0;
        for (AOVShip* Ship:Ships)
        {
            Ship->TacticalWing=NorthStrength<=SouthStrength ? -1 : 1;
            (Ship->TacticalWing<0 ? NorthStrength : SouthStrength)+=Ship->Systems->HullHP;
        }
    }
    bool bNorth=false,bSouth=false;
    for (AOVShip* Ship:Ships)
    {
        if (LineShip(Ship)) (Ship->TacticalWing<0 ? bNorth : bSouth)=true;
        PC.Combat->CancelAttackOrder(Ship);
        PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>()->CancelFieldOrder(Ship);
    }
    for (AOVShip* Ship:PC.Ships)
        if (IsValid(Ship) && Ship->HangarHost.IsValid()) Ship->TacticalWing=Ship->HangarHost->TacticalWing;
    return bNorth && bSouth;
}

bool FOVCampaignCombat::DeployGates(AOVController& PC)
{
    using namespace OVCampaignTactics;
    for (const int8 Wing : {int8(-1),int8(1)})
    {
        const FVector Origin=GateOrigin(Wing);
        AOVShip* Fort=Spawn(PC,TEXT("bastion"),false,Origin);
        AOVShip* Guard=Spawn(PC,TEXT("frigate"),false,Origin+FVector(-92000,-29000,0));
        if (!Fort || !Guard) return false;
        Fort->TacticalWing=Guard->TacticalWing=Wing;
        Guard->SetAutomation(false,true);
        SetFortress(PC,Fort,false);
        Fort->ShipName=Wing<0 ? TEXT("북서 관문 요새") : TEXT("남서 관문 요새");
    }
    return true;
}

void FOVCampaignCombat::FocusFront(AOVController& PC,int8 Wing) const
{
    FBox Bounds(ForceInit);
    PC.bFleetDrag=false;
    PC.ClearSelection();
    for (AOVShip* Ship:PC.Ships)
    {
        if (!OVCampaignTactics::Alive(Ship) || Ship->TacticalWing!=Wing || Ship->IsHidden() || PC.Combat->IsDeparted(Ship)) continue;
        Bounds+=Ship->GetActorLocation();
    }
    Bounds+=OVCampaignTactics::GateOrigin(Wing);
    PC.CameraFocus=Bounds.GetCenter();
    PC.CameraYaw=-70;
    PC.CameraPitch=-58;
    PC.CameraDistance=FMath::Clamp(Bounds.GetExtent().Size()*2.45,85000.,460000.);
    PC.UpdateCamera();
}

FString FOVCampaignCombat::FrontLabel(bool bSouth) const
{
    const auto& Front=bSouth ? South : North;
    const TCHAR* Side=bSouth ? TEXT("남익") : TEXT("북익");
    if (Front.bWon) return FString::Printf(TEXT("%s   /   돌파 완료"),Side);
    if (Front.bLost) return FString::Printf(TEXT("%s   /   전력 상실"),Side);
    const AOVShip* Fort=bSouth ? SouthFortress.Get() : Fortress.Get();
    const float Health=IsValid(Fort) && Fort->Systems->MaxHullHP>0 ? Fort->Systems->HullHP/Fort->Systems->MaxHullHP : 0;
    return FString::Printf(TEXT("%s   %d척  ·  요새 %d%%"),Side,Front.LineShips,FMath::CeilToInt(100*Health));
}

void FOVCampaignCombat::UpdateFronts(AOVController& PC)
{
    using namespace OVCampaignTactics;
    North.LineShips=South.LineShips=0;
    for (const auto& Weak:Deployed)
    {
        AOVShip* Ship=Weak.Get();
        if (Alive(Ship) && Ship->bFriendly && Ship->TacticalWing && LineShip(Ship) &&
            !Ship->IsHidden() && !PC.Combat->IsDeparted(Ship))
            ++(Ship->TacticalWing<0 ? North : South).LineShips;
    }
    auto Resolve=[&](FFrontState& Front,int8 Wing,AOVShip* Fort)
    {
        if (Front.Done()) return;
        Front.bWon=IsValid(Fort) && (Fort->Systems->bWrecked || Fort->Systems->bNeutral || Fort->bFriendly);
        Front.bLost=!Front.bWon && (!Front.LineShips || !IsValid(Fort));
        if (!Front.Done()) return;
        // Do not let the surviving guard chase survivors across a resolved front.
        for (AOVShip* Ship:PC.Ships)
        {
            if (!Alive(Ship) || Ship->TacticalWing!=Wing) continue;
            PC.Combat->CancelAttackOrder(Ship);
            Ship->StopMovement();
            Ship->SetAutomation(false,false);
            if (Ship->Systems->Layout->bAllowAircraftOperations) PC.Carrier->Recall(Ship);
        }
        PC.Campaign->Message=FrontLabel(Wing>0);
        PC.Campaign->MessageUntil=FPlatformTime::Seconds()+5.;
    };
    Resolve(North,-1,Fortress.Get());
    Resolve(South,1,SouthFortress.Get());
    bCleared=North.Done() && South.Done() && (North.bWon || South.bWon);
    bFailed=North.bLost && South.bLost;
}

// Optional trailer: legacy campaigns including sequential wing handovers end at
// Map.SerializeFront. Actor references use the stable IDs from SaveState.
void FOVCampaignCombat::SerializeFronts(FArchive& Ar,AOVController& PC)
{
    if (Ar.IsSaving() && !bDualFront) return;
    if (Ar.IsLoading() && Ar.AtEnd()) return;
    const auto& Map=PC.Campaign->Map;
    if (!bActive || Stage!=9 || Sector!=FOVCampaignMap::NorthFort || !Map.bJointAdvance ||
        Map.BattleSector!=Sector || Map.ReserveSector!=FOVCampaignMap::SouthFort || !Fortress.IsValid())
    { Ar.SetError(); return; }
    uint32 Marker=0x44554C31; // DUL1
    FGuid SouthId=SouthFortress.IsValid() ? SouthFortress->BaseVesselId : FGuid();
    Ar << Marker << SouthId << North.bWon << North.bLost << South.bWon << South.bLost;
    TMap<FGuid,AOVShip*> Roster;
    for (AOVShip* Ship:PC.Ships)
        if (IsValid(Ship) && Ship->BaseVesselId.IsValid() && (Ar.IsLoading() || Ship->TacticalWing))
            Roster.Add(Ship->BaseVesselId,Ship);
    int32 Count=Roster.Num();
    Ar << Count;
    if (Ar.IsError() || Marker!=0x44554C31 || Count<2 || Count>Roster.Num() || !Roster.Contains(SouthId) ||
        (North.bWon && North.bLost) || (South.bWon && South.bLost))
    { Ar.SetError(); return; }
    if (Ar.IsSaving())
    {
        for (const auto& Entry:Roster)
        {
            FGuid Id=Entry.Key;
            Ar << Id << Entry.Value->TacticalWing;
        }
        return;
    }
    AOVShip* Southern=Roster.FindRef(SouthId);
    for (int32 I=0; I<Count; ++I)
    {
        FGuid Id;
        int8 Wing=0;
        Ar << Id << Wing;
        AOVShip* Ship=nullptr;
        if (Ar.IsError() || (Wing!=-1 && Wing!=1) || !Roster.RemoveAndCopyValue(Id,Ship))
        { Ar.SetError(); return; }
        Ship->TacticalWing=Wing;
    }
    if (Southern->TacticalWing!=1 || Fortress->TacticalWing!=-1 ||
        Deployed.ContainsByPredicate([](const auto& Ship){return Ship.IsValid() && !Ship->TacticalWing;}))
    { Ar.SetError(); return; }
    bDualFront=true;
    SouthFortress=Southern;
    // Damage, cooldowns and turret configurations already came from the archive.
    OVCampaignTactics::DressFortress(Southern);
    Fortress->ShipName=TEXT("북서 관문 요새");
    Southern->ShipName=TEXT("남서 관문 요새");
    UpdateFronts(PC);
}
