void FOVCampaignCombat::ObserveTraining(AOVController& PC)
{
    const double Travel = FVector::Dist(InitialCamera,OVCampaignTactics::CameraEye(PC));
    bCameraMoved |= Travel >= 15000.;
    int32 Selected = 0, Available = 0;
    for (auto& Weak : Deployed)
    {
        auto* Ship = Weak.Get();
        if (!OVCampaignTactics::Alive(Ship) || !OVCampaignTactics::LineShip(Ship) || !Ship->bFriendly ||
            Ship->IsHidden() || PC.Combat->IsDeparted(Ship)) continue;
        ++Available;
        if (PC.Selection.Contains(Ship)) ++Selected;
        if (bSurveyed && PC.bSimulationPaused && Ship->bHasDestination &&
            Ship->Destination.Z >= Alpha.Z - 7500 && FVector::Dist(Ship->Destination,Alpha) <= 16000.)
            bQueued = true;
        if (bQueued && !PC.bSimulationPaused && FVector::Dist(Ship->GetActorLocation(),Alpha) < 13500.)
            bReached = true;
    }
    bSurveyed |= bCameraMoved && Available > 0 && Selected == Available;
    if (!bSurveyed) Report = FString::Printf(TEXT("시야 이동 %d / 150 m  ·  전투함 %d / %d"),
        bCameraMoved ? 150 : FMath::FloorToInt(Travel / 100.),Selected,Available);
    else if (!bReached) Report = bQueued ? TEXT("이동 예약 완료 · Space로 재개") : TEXT("정지 후 알파 지정 · 고도 +280 m");
    else
    {
        for (AOVShip* Ship : PC.Ships)
            if (OVCampaignTactics::Alive(Ship) && !Ship->bFriendly && !Ship->IsAttackAutomatic())
            {
                Ship->SetAutomation(false,true);
                Ship->SetDestination({78000,Ship->GetActorLocation().Y * .5,18000});
            }
        if (!bAssisting)
            for (auto& Weak : Deployed)
                if (auto* Ship = Weak.Get(); OVCampaignTactics::Alive(Ship) && OVCampaignTactics::LineShip(Ship) &&
                    Ship->Systems->HullHP < .30f * Ship->Systems->MaxHullHP)
                {
                    auto* Support = OVCampaignTactics::Friendly(PC,TEXT("repair"));
                    bAssisting = Support && PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>()->OrderRepair(Support,Ship);
                    break;
                }
    }
}

void FOVCampaignCombat::ObserveRepair(AOVController& PC)
{
    using namespace OVCampaignTactics;
    if (bRepaired) return;
    const auto IsSurvivor = [&](AOVShip* Ship)
    {
        return Alive(Ship) && Ship->bFriendly && LineShip(Ship) && !Ship->IsHidden() && !PC.Combat->IsDeparted(Ship);
    };
    if (bRepairOrdered)
    {
        AOVShip* Target = RepairTarget.Get();
        auto* Support = FindTender(PC,Target,true);
        auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
        if (IsSurvivor(Target) && !UOVLogisticsSubsystem::NeedsFieldRepair(Target))
        {
            bRepaired = true;
            return;
        }
        if (IsSurvivor(Target) && Support && Logistics->CanReachAndRepair(Support,Target))
        {
            Report = Logistics->RepairStatus(Support);
            return;
        }
        if (Support) Logistics->CancelFieldOrder(Support);
        bRepairOrdered = false;
        RepairTarget.Reset();
        PC.Campaign->Message = TEXT("현장 수리 중단 · 수리함과 적재 자원을 확인한 뒤 다시 지시하세요.");
    }
    // A clean victory needs no inspection flight. An unavailable tender must not
    // make real damage look like a clean victory.
    bRepaired = !Deployed.ContainsByPredicate([&](const auto& Ship)
    {
        return IsSurvivor(Ship.Get()) && UOVLogisticsSubsystem::NeedsFieldRepair(Ship.Get());
    });
}

bool FOVCampaignCombat::Repair(AOVController& PC)
{
    using namespace OVCampaignTactics;
    if (Stage != 5 || !bCleared) return false;
    ObserveRepair(PC);
    if (bRepaired || bRepairOrdered) return true;
    auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
    auto Dispatch = [&]()
    {
        for (auto& Weak : Deployed)
        {
            auto* Candidate = Weak.Get();
            if (!Alive(Candidate) || !Candidate->bFriendly || !LineShip(Candidate) || Candidate->IsHidden() ||
                PC.Combat->IsDeparted(Candidate)) continue;
            auto* Support = FindTender(PC,Candidate,false);
            if (!Support || !Logistics->OrderRepair(Support,Candidate)) continue;
            RepairTarget = Candidate;
            Candidate->StopMovement();
            bRepairOrdered = true;
            Report = Logistics->RepairStatus(Support);
            return true;
        }
        return false;
    };
    if (Dispatch()) return true;
    // One additional tender per battle. It carries the standard hull's own
    // stock, with no refills for deployed or depleted ships.
    if (!PC.Campaign->Grants.Contains(EmergencyRepairGrant))
    {
        if (auto* Support = Spawn(PC,TEXT("repair"),true,FVector(-55000,0,0)))
        {
            PC.Campaign->Grants.Add(EmergencyRepairGrant);
            Deployed.Add(Support);
            PC.Campaign->Message = TEXT("북부 관문에서 긴급 수리함 도착 · 손상함에 접근합니다.");
            if (Dispatch()) return true;
        }
    }
    bFailed = true;
    PC.bSimulationPaused = true;
    PC.Campaign->Message = TEXT("긴급 수리함도 지원할 수 없습니다. 교전 재도전으로 전투 직전부터 시작하세요.");
    return false;
}

void FOVCampaignCombat::Command(AOVController& PC)
{
    using namespace OVCampaignTactics;
    if (Stage == 1 && !bReached) return;
    if (Stage == 7 && bStandalone && bQueued && !bBoarding && !PC.bSimulationPaused) SendTeam(PC);
    for (AOVShip* Ship : PC.Ships)
    {
        if (!Alive(Ship) || Ship->IsHidden() || Ship == Fortress.Get() || Ship == SouthFortress.Get() || !LineShip(Ship)) continue;
        if (bDualFront && (!Ship->TacticalWing || (Ship->TacticalWing<0 ? North : South).Done())) continue;
        const bool bAlly = Ship->bFriendly;
        if (bAlly && (!Deployed.Contains(Ship) || !bEngaging || Ship->bPlayerHold || !Ship->IsMovementAutomatic())) continue;
        if (Stage == 7 && bStandalone && !bAlly && Ship == Flagship.Get())
        {
            // While stabilizing its orbit the experimental ship alternates
            // batteries. Request only guns already bearing on the contact. A
            // held request must not build up into a four-spinal salvo later.
            if (UntilDecision > 0) continue; // Extra player orders do not advance the enemy's fire cycle.
            AOVShip* Contact = nullptr;
            double BestRange = TNumericLimits<double>::Max();
            for (auto& Entry : Deployed)
            {
                AOVShip* Candidate = Entry.Get();
                if (!Alive(Candidate) || !Candidate->bFriendly || Candidate->IsHidden() ||
                    !PC.Combat->GetDetection(Ship,Candidate).bDetected) continue;
                double Range = FVector::DistSquared(Ship->GetActorLocation(),Candidate->GetActorLocation());
                if (!LineShip(Candidate)) Range *= 4.;
                if (Range < BestRange) { Contact = Candidate; BestRange = Range; }
            }
            if (Ship->AttackTarget != Contact) PC.Combat->SetTarget(Ship,Contact);
            if (!Contact) continue;
            for (const auto& Battery : PC.Combat->Ships)
            {
                if (Battery.Ship != Ship) continue;
                int32 Guns = 0;
                const bool bSpinalPulse = FMath::FloorToInt(Elapsed / Decision[7]) % 3 == 0;
                for (const auto& Gun : Battery.Mounts)
                {
                    const bool bSpinal = Gun.Profile.Tier == 4;
                    if (bSpinal != bSpinalPulse || !PC.Combat->GetReadiness(Ship,Gun.MountId).bReady) continue;
                    if (PC.Combat->RequestFire(Ship,Gun.MountId) && ++Guns >= (bSpinal ? 1 : 3)) break;
                }
                break;
            }
            continue;
        }
        if (!bAlly && (Stage == 1 || bHole)) continue;
        AOVShip* Target = nullptr;
        double Best = TNumericLimits<double>::Max();
        for (AOVShip* Other : PC.Ships)
        {
            if (!Alive(Other) || Other->bFriendly == bAlly || Other->IsHidden() || PC.Combat->IsDeparted(Other)) continue;
            if (Other->TacticalWing!=Ship->TacticalWing) continue;
            if (Other == Flagship.Get() && bWeakened && (bLanded || !Other->Systems->bShieldActive)) continue;
            if (!bAlly && Other != Fortress.Get() && !Deployed.Contains(Other)) continue;
            double Score = FVector::DistSquared(Ship->GetActorLocation(),Other->GetActorLocation());
            if (Other == AirDefense.Get() && bWeakened) Score *= .25;
            if (Stage == 7 && bLaunched && Other == Flagship.Get()) Score *= .05;
            if (Other == Fortress.Get() || Other == SouthFortress.Get()) Score *= Stage == 4 ? .35 : 2.;
            if (Other->HullDefinitionId == TEXT("assault") && Stage == 7) Score *= 4;
            if (Score < Best) {Target = Other; Best = Score;}
        }
        if (!Target) continue;
        if (Ship->AttackTarget != Target) PC.Combat->SetTarget(Ship,Target);
        // A renewed shield blocks an actual docking attempt. Permit a single
        // directed volley while it is up, otherwise cover the team from escorts.
        if (Stage == 7 && bAlly && bWeakened && Ship->AttackTarget == Target)
            PC.Combat->RequestFire(Ship,NAME_None);
        if (bHole) continue;
        // Give each automatic gunship its own siege lane. Chasing the closest
        // picket into one column puts escorts in the path of the main guns.
        AOVShip* Bastion = Ship->TacticalWing > 0 ? SouthFortress.Get() : Fortress.Get();
        if (Stage == 9 && bAlly && Alive(Bastion) && !Bastion->bFriendly &&
            !Ship->bManualAttitude && Ship->Systems->CanMove())
        {
            int32 Lane = 0;
            for (const auto& Entry : Deployed)
            {
                if (Entry.Get() == Ship) break;
                if (Entry.IsValid() && Entry->TacticalWing == Ship->TacticalWing) ++Lane;
            }
            const double Angle = (Lane % 9 - 4) * .20;
            const FVector Direction(-FMath::Cos(Angle),FMath::Sin(Angle),(Lane % 3 - 1)*.18 + Lane/9*.3);
            const bool bVisible = PC.Combat->GetDetection(Ship,Bastion).bDetected;
            const double Radius = bVisible ? 54000. : PC.Combat->Settings->GuaranteedRange * .95;
            const FVector Station = Bastion->GetActorLocation() + Direction.GetSafeNormal()*Radius;
            if (FVector::DistSquared(Ship->GetActorLocation(),Station)>FMath::Square(3500.))
                Ship->SetDestination(Station);
            else
            {
                Ship->StopMovement();
                Ship->bHold = false; // Allow fire control to turn onto the target at station.
            }
            continue;
        }
        const FVector Offset = Ship->GetActorLocation() - Target->GetActorLocation();
        // The starter corvettes and frigate have no scanner room. Close to the
        // calibrated guaranteed-detection distance when no ally shares a contact.
        const bool bContact = PC.Combat->GetDetection(Ship,Target).bDetected;
        const double Limit = bContact ? 53000. : PC.Combat->Settings->GuaranteedRange * .95;
        if (Offset.Size() > Limit && Ship->Systems->CanMove())
            Ship->SetDestination(Target->GetActorLocation() + Offset.GetSafeNormal() * (Limit * .78));
        else if (!bAlly || Ship->IsMovementAutomatic()) Ship->StopMovement();
    }
}

void FOVCampaignCombat::NavigateOrbit(AOVController& PC, float Delta)
{
    using namespace OVCampaignTactics;
    bool bOutside = true;
    const auto* Carrier = Stage == 7 ? Friendly(PC,TEXT("carrier")) : nullptr;
    // Keep the fast escorts in a screen ahead of the strike wing. Passing
    // the whole enemy squadron alone gets each ship destroyed in turn.
    const bool bRegroup = Carrier && Carrier->GetActorLocation().X < 140000.;
    for (AOVShip* Ship : PC.Ships)
    {
        if (!Alive(Ship) || Ship->IsHidden() || PC.Combat->IsDeparted(Ship)) continue;
        if (Ship->bFriendly && !Deployed.Contains(Ship) && Ship != Flagship.Get()) continue;
        const FVector Pos = Ship->GetActorLocation();
        const double Radius = Pos.Size();
        if (Radius <= Horizon)
        {
            UE_LOG(LogTemp, Display, TEXT("Solaris event horizon %s (%s)"),*Ship->ShipName,*Pos.ToCompactString());
            Ship->Systems->ForceWreckInstant();
            continue;
        }
        if (Ship->bFriendly)
        {
            if (Radius < Safe) bOutside = false;
            if (Radius <= Warning && !bWarned)
            {
                UE_LOG(LogTemp, Display, TEXT("Solaris orbit warning %s %s movable=%d FTL=%d t=%.2f"),
                    *Ship->ShipName,*Pos.ToCompactString(),Ship->Systems->CanMove(),Ship->bFTLCharging,Elapsed);
                bWarned = true;
                PC.bSimulationPaused = true;
                PC.Campaign->Message = TEXT("2.2 km 위험 경계 · 안전 궤도로 복귀하세요.");
            }
        }
        if (Delta <= 0) continue;
        // The flight computer counters sustained pull while an engine is available.
        // Charging still permits gravity displacement without resetting the charge.
        const bool bFollowingArc = Ship->bFriendly && bEngaging && !Ship->bPlayerHold &&
            Ship->IsMovementAutomatic() && !Ship->bFTLCharging;
        auto& Pull = Ship->EnvironmentPullVelocity;
        const double Acceleration = 32000. / FMath::Pow(Radius/100000.,1.8);
        const FVector Gravity = -Pos.GetSafeNormal() * Acceleration;
        Ship->AddActorWorldOffset((Pull + .5 * Gravity * Delta) * Delta,false);
        Pull += Gravity * Delta;
        if (Ship->Systems->CanMove() && !Ship->bFTLCharging)
        {
            Pull *= FMath::Exp(-5. * Delta);
            // Compensate the radial pull during automatic orbit as well as
            // station keeping. Slow tenders cannot make up the drift by yaw alone.
            if (bFollowingArc || ((!Ship->bHasDestination || Ship->bHold) && Radius > Warning))
                Ship->AddActorWorldOffset((Pos-Ship->GetActorLocation()) * .995,false);
        }
        if (!bFollowingArc) continue;
        const bool bAssault = Ship->HullDefinitionId == TEXT("assault");
        if (Ship == Flagship.Get() || (bAssault && bBoarding)) continue;
        const int32 Lane = Deployed.IndexOfByKey(Ship);
        const double PathRadius = 280000. + 12500. * (Lane%4);
        // Advance in short chords along the southern arc. A straight leg crosses the horizon.
        double Angle = FMath::Atan2(Pos.Y,Pos.X);
        if (Angle > 1.) Angle -= 2 * UE_DOUBLE_PI;
        // Reserve the shuttle until the designated target is suppressed. Once
        // dispatched, docking belongs exclusively to the transport subsystem.
        const double EndAngle = bAssault ? (Stage == 7 && !bWeakened ? -.87 : -.09) :
            Ship == Carrier ? -.23 : bRegroup ? -.93 : -.04 - .045 * (Lane%3);
        if (Angle < EndAngle - .025 || Radius < Safe)
        {
            const double Next = FMath::Min(EndAngle,Angle + .42);
            Ship->SetDestination({PathRadius * FMath::Cos(Next),PathRadius * FMath::Sin(Next),(Lane%5-2) * 10500.});
        }
        else if (Ship->bHasDestination) Ship->StopMovement();
    }
    OrbitSeconds = bOutside ? OrbitSeconds + Delta : 0;
    bSafeOrbit |= OrbitSeconds >= 3;
}

bool FOVCampaignCombat::SendTeam(AOVController& PC)
{
    if (!bWeakened || !Flagship.IsValid()) return false;
    if (SuspendedApproach.IsValid())
    {
        const bool bResumed=PC.Transport->ResumeApproach(SuspendedApproach.Get());
        PC.Campaign->Message=PC.Transport->LastMessage;
        if (bResumed) SuspendedApproach.Reset();
        return bResumed;
    }
    if (bStandalone && bBoarding) return true;
    bool bInbound = false;
    for (auto& Weak : Deployed)
    {
        auto* Ship = Weak.Get();
        if (!OVCampaignTactics::Alive(Ship) || Ship->HullDefinitionId != TEXT("assault")) continue;
        if (FVector::Dist(Ship->GetActorLocation(),Flagship->GetActorLocation()) > 115000.)
        {
            bInbound |= bStandalone && bEngaging && !Ship->bPlayerHold && Ship->IsMovementAutomatic() &&
                Ship->Systems->CanMove() && Ship->Systems->CanCommand();
            continue;
        }
        auto Units = PC.Interior->GetUnitsOnShip(Ship,0);
        if (Units.IsEmpty()) continue;
        for (int32 Id : Units)
            if (PC.Interior->GetUnit(Id).HeroId.IsValid()) PC.Interior->SetHeroBoardingAssignment(Id,true);
        if (!PC.Transport->DispatchShuttle(Ship,Flagship.Get(),PC.Interior->GetPassengerIds(Units))) continue;
        bBoarding = true;
        bQueued = false;
        PC.SelectShip(Ship);
        return true;
    }
    // Carry the player's single order through the approach. The transport
    // subsystem still validates and embarks the passengers at dispatch.
    if (bInbound) { bQueued = true; return true; }
    bQueued = false;
    PC.LastAction = TEXT("기함 1,150 m 안쪽에서 대기 중인 강습선이 필요합니다.");
    return false;
}

void FOVCampaignCombat::ObserveBoarding(AOVController& PC)
{
    using namespace OVCampaignTactics;
    AOVShip* Target = Flagship.Get();
    if (!Alive(Target))
    {
        UE_LOG(LogTemp, Display, TEXT("Solaris C07 flagship lost"));
        bFailed = true;
        return;
    }
    auto& Systems = *Target->Systems;
    // The guided rescue beacon preserves the same roster entry. A lost person /
    // shuttle token remains lost and is never reused for the replacement flight.
    if (!bStandalone)
    {
        for (auto& Unit : PC.Interior->Units)
        {
            if (!Unit.HeroId.IsValid() || Unit.FactionId != 0 ||
                (Unit.State != EOVInteriorState::Dead && Unit.State != EOVInteriorState::RescueWaiting)) continue;
            if (auto* Hero = PC.Heroes->FindHero(Unit.HeroId))
            {
                Hero->Status = EOVHeroStatus::Reserve;
                Hero->bDeploymentReserved = false;
                Hero->bWounded = true;
                Hero->CurrentHP = -1;
                Hero->RuntimeUnitId = Hero->RuntimePersonId = 0;
                Unit.HeroId.Invalidate();
            }
        }
    }
    bCaptured = Systems.bBridgeCaptured && Systems.FactionId == 0;
    if (bCaptured)
    {
        Systems.CaptureHullFloor = 0;
        Systems.bSuppressPointDefense = false;
        bEscaped = Target->GetActorLocation().Size() >= 360000.;
        Report = FString::Printf(TEXT("기함 나포 · 탈출 거리 %.2f / 3.60 km"),Target->GetActorLocation().Size()/100000.);
        return;
    }
    for (const auto& Carrier : PC.Carrier->Carriers)
        if (Carrier.Carrier.IsValid() && Carrier.Carrier->bFriendly && Carrier.LaunchBatches > 0) bLaunched = true;
    int32 Total = 0, Online = 0;
    for (const auto& Def : Systems.Layout->WeaponMounts)
        if (Def.Type == EOVWeaponType::Interception)
        {
            ++Total;
            if (Systems.IsWeaponAvailable(Def.WeaponId)) ++Online;
        }
    Systems.bSuppressPointDefense = bLaunched && !bBoarding;
    const float Shield = Systems.MaxShield > 0 ? Systems.Shield/Systems.MaxShield : 0.f;
    if (!bWeakened && bLaunched && !Systems.bShieldActive && Online * 10 <= Total * 3)
    {
        bWeakened = true;
        // Stop the strike at the boarding threshold. Finish the escorts on a separate order.
        for (auto& Weak : Deployed)
            if (auto* Ship = Weak.Get(); Alive(Ship) && LineShip(Ship))
            {
                Ship->SetAutomation(Ship->IsMovementAutomatic(),false);
                PC.Combat->CancelAttackOrder(Ship);
                if (Ship->Systems->Layout->bAllowAircraftOperations) PC.Carrier->Recall(Ship);
            }
    }
    const auto Onboard = PC.Interior->GetUnitsOnShip(Target,0);
    SuspendedApproach.Reset();
    if (Onboard.IsEmpty())
    {
        bool bInFlight=false;
        for (const auto& Shuttle : PC.Transport->Shuttles)
        {
            if (Shuttle.Target!=Target || Shuttle.FactionId!=0 || !Alive(Shuttle.Ship.Get()) ||
                (Shuttle.State!=EOVShuttleState::Approaching && Shuttle.State!=EOVShuttleState::Docking)) continue;
            bInFlight=true;
            if (Shuttle.bManualSuspended) SuspendedApproach=Shuttle.Ship;
        }
        if (bBoarding && !bInFlight)
        {
            bLanded = bBoarding = false;
            PC.Campaign->Message = TEXT("진입 중단 · 남은 강습선에 돌입 명령을 내리세요.");
        }
    }
    if (!Onboard.IsEmpty() && !bLanded)
    {
        bLanded = bBoarding = true;
        bQueued = false;
        PC.Campaign->Message = TEXT("강습대 진입 · 생명 유지실 공작 또는 함교 점령 지시");
        PC.Campaign->bCheckpoint = true;
    }
    bLifeDisabled = !Systems.HasLifeSupport();
    if (!bSafeOrbit)
        Report = FString::Printf(TEXT("안전 궤도 2.5 km 이상 · %.1f / 3초"),OrbitSeconds);
    else if (!bWeakened)
        Report = FString::Printf(TEXT("기함 쉴드 %.0f%% · 방공 %d / %d%s"),Shield*100,Online,Total,
            bStandalone ? TEXT(" · 2문 이하로 제압") : TEXT(""));
    else if (SuspendedApproach.IsValid())
        Report = TEXT("수동 조종으로 접근 중지 · 접안 재개를 누르세요.");
    else if (bQueued)
        Report = TEXT("강습 예약 · 1,150 m 이내 진입 시 자동 투입");
    else if (!bLanded)
        Report = bBoarding ? TEXT("강습선 접안 중 · 외부 사격 중지") : TEXT("기함 방공 약화 · 강습선 돌입 가능");
    else
    {
        Report = FString::Printf(TEXT("선내 아군 %d명 · %s"),Onboard.Num(),bLifeDisabled ? TEXT("함교 점령") : TEXT("생명 유지실 공작"));
        for (const auto& Operation : PC.Interior->Operations)
            if (Operation.Ship == Target && Operation.FactionId == 0 && !Operation.bCompleted)
                Report = FString::Printf(TEXT("%s · %.0f%%"),Operation.Kind == EOVInteriorOrder::Capture ? TEXT("함교 점령") : TEXT("시설 공작"),
                    100.f * Operation.Progress);
    }
    bool bCanBoard = false;
    for (const auto& Unit : PC.Interior->Units)
        if (Unit.FactionId == 0 && Unit.HeroId.IsValid() && Unit.HP > 0 && Unit.State != EOVInteriorState::RescueWaiting &&
            Unit.Ship.IsValid() && !Unit.Ship->Systems->bWrecked) bCanBoard = true;
    const FName RescueGrant(TEXT("Grant_C07_BackupBoardingPod"));
    if (!bCanBoard && !bStandalone && !PC.Campaign->Grants.Contains(RescueGrant))
    {
        auto* Carrier = Friendly(PC,TEXT("carrier"));
        if (!Carrier) { bFailed = true; return; }
        FVector Point = Carrier->GetActorLocation() + FVector(0,0,26000);
        AOVShip* Backup = Spawn(PC,TEXT("assault"),true,Point);
        if (!Backup) { bFailed = true; return; }
        PC.Campaign->Grants.Add(RescueGrant);
        for (auto& Hero : PC.Heroes->Heroes)
        {
            if (Hero.Status != EOVHeroStatus::Reserve || Hero.FactionId != 0) continue;
            Hero.Status = EOVHeroStatus::Deployed;
            Hero.bDeploymentReserved = true;
            const int32 Unit = PC.Interior->SpawnRosterHero(Backup,Hero.HeroId);
            if (Unit) bCanBoard |= PC.Interior->SetHeroBoardingAssignment(Unit,true);
        }
        PC.Interior->RegisterBoardingTeam(Backup,0,0,8);
        Deployed.Add(Backup);
        Backup->SetAutomation(true,false);
        bBoarding = bLanded = false;
        PC.Campaign->Message = TEXT("영웅 구조 완료 · 예비 강습선 출격. 방공망을 약화한 뒤 재진입하세요.");
        PC.Campaign->bCheckpoint = true;
    }
    if (!bCanBoard || (!bLaunched && !Friendly(PC,TEXT("carrier"))))
    {
        UE_LOG(LogTemp, Display, TEXT("Solaris C07 boarding capability lost teams=%d launched=%d"),bCanBoard,bLaunched);
        bFailed = true;
    }
}

void FOVCampaignCombat::Step(AOVController& PC, float GameDelta)
{
    using namespace OVCampaignTactics;
    if (!bActive)
    {
        if (PC.Campaign->Chapter == 2)
        {
            if (!bHarassed && PC.Campaign->Industry.ActiveMiners() >= 2)
            {
                HarassSeconds += GameDelta;
                if (HarassSeconds >= 20)
                {
                    bHarassed = true;
                    Harasser = Spawn(PC,TEXT("corvette"),false,{-118000,68000,4000});
                    if (Harasser.IsValid())
                    {
                        Harasser->SetAutomation(false,true);
                        Harasser->SetDestination({-105000,47000,4000});
                        PC.Campaign->Message = TEXT("채굴선 접근 경보 · 서쪽 정찰 초계함을 요격하세요.");
                    }
                }
            }
            if (Harasser.IsValid())
                for (AOVShip* Ship : PC.Ships)
                    if (Alive(Ship) && Ship->HullDefinitionId == TEXT("mining") && Ship->Systems->HullHP <= .40f * Ship->Systems->MaxHullHP)
                    {
                        Harasser->SetAutomation(false,false);
                        PC.Combat->CancelAttackOrder(Harasser.Get());
                        Harasser->SetDestination({-175000,120000,4000});
                        break;
                    }
        }
        else if (Harasser.IsValid())
        {
            Retire(PC,Harasser.Get());
            Harasser.Reset();
        }
        return;
    }
    if (bFailed) return;
    Elapsed += GameDelta;
    if (Stage == 1) ObserveTraining(PC);
    if (bHole) NavigateOrbit(PC,GameDelta);
    if (Stage == 7) ObserveBoarding(PC);
    if (Stage == 6 && !bStandalone)
    {
        for (auto& Weak : Deployed)
            if (auto* Ship = Weak.Get(); Alive(Ship)) Ship->bFTLCharging = PC.Campaign->Map.bRetreating;
    }
    if (Stage == 9 && Sector == FOVCampaignMap::Omega && Fortress.IsValid() &&
        Shields > 1 && !Fortress->Systems->bShieldActive && Fortress->Systems->MaxShield > 0)
    {
        --Shields;
        Fortress->Systems->Shield = Fortress->Systems->MaxShield;
        Fortress->Systems->RefreshDerivedState();
    }
    int32 Frigates = 0;
    int32 CapitalShips = 0;
    Targets = Hulls = 0;
    for (AOVShip* Ship : PC.Ships)
    {
        if (!Alive(Ship) || PC.Combat->IsDeparted(Ship) || Ship->IsHidden()) continue;
        // Carried ships inherit their host's wing at deployment. Count them
        // as active combatants only after launch, before checking for defeat.
        if (bDualFront && Ship->TacticalWing && Ship->bFriendly && Ship!=Fortress.Get() &&
            Ship!=SouthFortress.Get() && !Ship->HangarHost.IsValid() && !Ship->bUnderBaseControl)
            Deployed.AddUnique(Ship);
        if (!Ship->bFriendly)
        {
            ++Targets;
            if (Ship->HullDefinitionId == TEXT("frigate")) ++Frigates;
        }
        else if (Deployed.Contains(Ship) && LineShip(Ship))
        {
            ++Hulls;
            if (Ship->HullDefinitionId == TEXT("dreadnought") || Ship->HullDefinitionId == TEXT("battlecarrier")) ++CapitalShips;
        }
    }
    if ((Stage == 4 && ((Wave == 0 && Elapsed >= 10) || (Wave == 1 && Targets == 0))) ||
        (Stage == 5 && ((Wave == 0 && Elapsed >= 5) || (Wave == 1 && Frigates < 2))))
    {
        if (!SpawnWave(PC)) bFailed = true;
        UntilDecision = 0;
        return;
    }
    bCleared = Wave > 0 && Targets == 0;
    if (bDualFront) UpdateFronts(PC);
    else if (Fortress.IsValid() && Stage!=4)
        bCleared = Fortress->Systems->bWrecked || Fortress->Systems->bNeutral || Fortress->bFriendly;
    if (Stage == 4 && Fortress.IsValid() && Fortress->Systems->bWrecked) bFailed = true;
    // SCN-04 can still be won with the prize after losing the escort.
    const bool bBoardingRescue = Stage == 7 && bStandalone && (bWeakened || bCaptured);
    if (bOmega && !CapitalShips)
        for (const auto& Weak : Parked)
            if (AOVShip* Ship=Weak.Get(); Alive(Ship) && (Ship->HullDefinitionId=="dreadnought" || Ship->HullDefinitionId=="battlecarrier"))
                ++CapitalShips;
    if ((!Hulls && !(Stage == 6 && !bStandalone) && !bBoardingRescue) || (bOmega && !CapitalShips)) bFailed = true;
    if (bFailed) { PC.bSimulationPaused = true; return; }
    if (Stage == 5 && bCleared) ObserveRepair(PC);
    UntilDecision -= GameDelta;
    if (GameDelta > 0 && UntilDecision <= 0 && !bCleared)
    {
        Command(PC);
        UntilDecision = Decision[Stage];
    }
}

bool FOVCampaignCombat::Action(AOVController& PC, FName Name)
{
    using namespace OVCampaignTactics;
    if (!bActive) return false;
    if (bDualFront && (Name=="CampNorth" || Name=="CampSouth"))
    {
        FocusFront(PC,Name=="CampNorth" ? -1 : 1);
        return true;
    }
    if (Name == TEXT("CampRetry"))
    {
        if (Retry.IsEmpty()) return false;
        FMemoryReader Reader(Retry);
        SaveState(Reader,PC,true);
        bFailed = Reader.IsError();
        if (!bFailed)
        {
            if (Stage == 5) PC.Campaign->Grants.Remove(EmergencyRepairGrant);
            PC.Campaign->Objective = Stage == 1 || Stage == 7 ? 0 : PC.Campaign->Objective;
            PC.Campaign->bCheckpoint = true;
            PC.bSimulationPaused = true;
            PC.FrameEngagement();
        }
        return !bFailed;
    }
    if (bFailed) return false;
    if (Name == TEXT("CampAlpha") && Stage == 1)
    {
        if (bQueued && PC.bSimulationPaused) { PC.bSimulationPaused = false; return true; }
        if (!PC.bSimulationPaused) { PC.bSimulationPaused = true; return true; }
        int32 Count = 0;
        for (auto& Weak : Deployed)
            if (auto* Ship = Weak.Get(); Alive(Ship) && LineShip(Ship) && PC.Selection.Contains(Ship))
            {
                const FVector Offset = Count == 0 ? FVector::ZeroVector : FVector(-5000,Count == 1 ? -9500 : 9500,3500);
                Ship->SetDestination(Alpha + Offset);
                ++Count;
            }
        ObserveTraining(PC);
        if (!Count) PC.Campaign->Message = TEXT("호위함 또는 초계함을 먼저 선택하세요.");
        return Count != 0;
    }
    if (Name == TEXT("CampBoard") || Name == TEXT("CampSabotage") || Name == TEXT("CampBridge"))
    {
        if (!Flagship.IsValid()) return false;
        if (bCaptured)
        {
            auto* Captive = Flagship.Get();
            if (!Captive->Systems->CanMove())
            {
                auto* Support = Friendly(PC,TEXT("repair"));
                if (!Support) Support = Spawn(PC,TEXT("repair"),true,Captive->GetActorLocation()+FVector(-26000,0,0));
                return Support && PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>()->OrderRepair(Support,Captive);
            }
            Captive->SetDestination(Captive->GetActorLocation().GetSafeNormal() * 380000.);
            PC.SelectShip(Captive);
            return true;
        }
        if (!bLanded) return SendTeam(PC);
        auto Units = PC.Interior->GetUnitsOnShip(Flagship.Get(),0);
        const bool bBridge = Name == TEXT("CampBridge") || bLifeDisabled;
        const auto Goal = Room(Flagship.Get(),bBridge ? EOVFacilityType::Bridge : EOVFacilityType::LifeSupport);
        const auto Order = bBridge ? EOVInteriorOrder::Capture : EOVInteriorOrder::Sabotage;
        Units.RemoveAll([&](int32 Id)
        {
            auto Unit = PC.Interior->GetUnit(Id);
            return Unit.Order == Order && Unit.TargetSlot == Goal;
        });
        if (Units.IsEmpty()) return true;
        const bool bOK = PC.Interior->IssueOrder(Units,Order,Goal);
        PC.Campaign->Message = PC.Interior->LastMessage;
        return bOK;
    }
    if (Name == TEXT("CampRepair") || (Name == TEXT("CampEngage") && Stage == 5 && bCleared))
        return Repair(PC);
    if (Name != TEXT("CampEngage") && Name != TEXT("CampLaunch") && Name != TEXT("CampOrbit")) return false;
    if (Stage == 1 && !bReached) return false;
    bEngaging = true;
    for (auto& Weak : Deployed)
    {
        auto* Ship = Weak.Get();
        if (!Alive(Ship) || (Ship->HullDefinitionId == TEXT("repair") && !bHole)) continue;
        if (bDualFront && (Ship->TacticalWing<0 ? North : South).Done()) continue;
        Ship->bPlayerHold = false;
        Ship->SetAutomation(true,LineShip(Ship));
        if (Ship->Systems->Layout->bAllowAircraftOperations && Name != TEXT("CampOrbit"))
            bLaunched |= PC.Carrier->Launch(Ship) > 0;
    }
    Command(PC);
    if (PC.bSimulationPaused) PC.Campaign->Message = TEXT("명령 예약 완료 · Space로 작전을 재개하세요.");
    return true;
}

FString FOVCampaignCombat::Caption(FName Name) const
{
    if (Name == TEXT("CampAlpha")) return bQueued ? TEXT("이동 재개") : TEXT("알파 고지 지정");
    if (Name == TEXT("CampOrbit")) return Stage == 7 && bStandalone ? TEXT("남측 안전 궤도 진입") : TEXT("안전 궤도 진입");
    if (Name == TEXT("CampLaunch") && Stage == 7 && bStandalone && bLaunched) return TEXT("기함 방공 집중 제압");
    if (Name == TEXT("CampRetry")) return TEXT("교전 재도전");
    if (Name == TEXT("CampEngage") && Stage == 5 && bCleared)
        return bRepairOrdered ? TEXT("수리 진행 중") : TEXT("현장 수리 지시");
    if (Name == TEXT("CampBoard"))
    {
        if (bCaptured) return TEXT("나포함 탈출");
        if (SuspendedApproach.IsValid()) return TEXT("접안 재개");
        if (bQueued) return TEXT("강습선 접근 중");
        if (bLanded) return bLifeDisabled ? TEXT("함교 점령") : TEXT("생명 유지실 공작");
        return bBoarding ? TEXT("접안 진행 중") : TEXT("강습선 돌입");
    }
    if (Name == TEXT("CampEngage") && bDualFront) return North.Done() || South.Done() ? TEXT("남은 전대 집중 공격") : TEXT("양익 동시 공격");
    if (Name == TEXT("CampEngage")) return TEXT("전투함 집중 공격");
    return {};
}

FString FOVCampaignCombat::Status() const
{
    if (bFailed) return TEXT("임무 전력 상실 · 교전 재도전");
    if (bDualFront) return North.Done() ? TEXT("남익 교전 중 · 남익을 눌러 지휘하세요") :
        South.Done() ? TEXT("북익 교전 중 · 북익을 눌러 지휘하세요") : TEXT("북익과 남익이 같은 시간에 교전합니다");
    if (Stage == 1 && !bReached) return Report;
    if (Stage == 7) return Report;
    if (Stage == 5 && bCleared) return bRepairOrdered ? Report : TEXT("구역 확보 · 손상된 전투함 수리 필요");
    if (Stage == 6 && !bStandalone) return TEXT("안전 경계 2,000 m · 요새 사거리 밖");
    if (Stage == 9 && Sector == FOVCampaignMap::Omega)
        return FString::Printf(TEXT("성채 방호막 %d / 3 · 잔존 적함 %d"),Shields,Targets);
    if (Wave == 0) return FString::Printf(TEXT("적 진입까지 %.0f초"),FMath::Max(0.f,(Stage == 4 ? 10.f : 5.f) - Elapsed));
    return FString::Printf(TEXT("제%d파 · 아군 전투함 %d · 잔존 적 %d"),Wave,Hulls,Targets);
}
