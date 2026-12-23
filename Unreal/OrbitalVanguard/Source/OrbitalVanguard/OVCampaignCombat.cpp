#include "OVCampaignCombat.h"
#include "OVCampaign.h"
#include "OVBlackHoleHazardActor.h"
#include "OVCarrierSubsystem.h"
#include "OVCombatSubsystem.h"
#include "OVController.h"
#include "OVHeroSubsystem.h"
#include "OVInteriorSubsystem.h"
#include "OVLogisticsSubsystem.h"
#include "OVPlayScenarioSubsystem.h"
#include "OVPointDefenseSubsystem.h"
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "OVTransportSubsystem.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Serialization/ArchiveProxy.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace OVCampaignTactics
{
    constexpr double Horizon = 180000, Warning = 220000, Safe = 250000;
    constexpr float Decision[] = {1.2f,4.f,4.5f,3.5f,3.f,2.5f,2.2f,1.8f,1.2f,1.2f};
    constexpr float EnemyDamage[] = {1,.65f,.55f,.75f,.8f,.85f,.9f,.92f,1,1};
    constexpr float EnemyHull[] = {1,.75f,.65f,.8f,.85f,.9f,1,.95f,1,1};
    constexpr float Incoming[] = {1,.65f,.65f,.75f,.8f,.85f,.85f,.9f,1,1};

    bool Alive(AOVShip* Ship)
    {
        return IsValid(Ship) && Ship->Systems && Ship->Systems->CanAct();
    }

    bool LineShip(const AOVShip* Ship)
    {
        return Ship->HullDefinitionId != TEXT("repair") && Ship->HullDefinitionId != TEXT("assault") &&
            Ship->HullDefinitionId != TEXT("mining") && Ship->HullDefinitionId != TEXT("transport");
    }

    FVector CameraEye(AOVController& PC)
    {
        return PC.RangeCamera ? PC.RangeCamera->GetActorLocation() : PC.CameraFocus;
    }

    FName Room(AOVShip* Ship, EOVFacilityType Type)
    {
        if (!IsValid(Ship) || !Ship->Systems->Layout) return NAME_None;
        for (const auto& Slot : Ship->Systems->Layout->Slots)
            if (Slot.Facility == Type) return Slot.SlotId;
        return NAME_None;
    }

    AOVShip* Friendly(AOVController& PC, FName Hull)
    {
        for (AOVShip* Ship : PC.Ships)
            if (Alive(Ship) && Ship->bFriendly && !Ship->IsHidden() && Ship->HullDefinitionId == Hull) return Ship;
        return nullptr;
    }

    const FName EmergencyRepairGrant(TEXT("Grant_C05_EmergencyRepairShip"));

    AOVShip* FindTender(AOVController& PC, AOVShip* Target, bool bExistingOrder)
    {
        if (!IsValid(Target)) return nullptr;
        const auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
        for (AOVShip* Ship : PC.Ships)
        {
            if (!Alive(Ship) || !Ship->bFriendly || Ship->HullDefinitionId != TEXT("repair") ||
                Ship->bUnderBaseControl || PC.Combat->IsDeparted(Ship)) continue;
            if (bExistingOrder ? Logistics->HasFieldRepairOrder(Ship,Target) : Logistics->CanReachAndRepair(Ship,Target))
                return Ship;
        }
        return nullptr;
    }

    void Retire(AOVController& PC, AOVShip* Ship)
    {
        if (!IsValid(Ship)) return;
        PC.Combat->NotifyFTLDeparture(Ship);
        if (!PC.Transport->CanRemoveShip(Ship) || !PC.Interior->RemoveShip(Ship))
        {
            // A boarding operation can still refer to this craft. Keep it parked until session teardown.
            Ship->SetActorHiddenInGame(true);
            Ship->SetActorEnableCollision(false);
            return;
        }
        PC.Transport->RemoveShip(Ship);
        PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>()->RemoveDevShip(Ship);
        PC.PointDefense->Ships.RemoveAll([Ship](const auto& S){return S.Ship == Ship;});
        PC.Combat->Ships.RemoveAll([Ship](const auto& S){return S.Ship == Ship;});
        PC.Carrier->Hangars.RemoveAll([Ship](const auto& H){return H.Carrier == Ship;});
        PC.Carrier->Carriers.RemoveAll([Ship](const auto& C){return C.Carrier == Ship;});
        PC.Carrier->Aircraft.RemoveAll([Ship](const auto& A){return A.Carrier == Ship;});
        PC.Ships.Remove(Ship);
        Ship->Destroy();
    }
}

namespace OVCampaignTactics
{
    void DressFortress(AOVShip* Ship)
    {
        Ship->MoveSpeed = 0;
        if (auto* Core = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Presentation/Base/SM_OV_Base_CoreHub_5x5x5.SM_OV_Base_CoreHub_5x5x5")))
        {
            const FBoxSphereBounds Bounds = Core->GetBounds();
            const FVector Scale = Ship->Systems->Layout->LocalHalfExtent / Bounds.BoxExtent.ComponentMax(FVector::OneVector);
            Ship->Hull->SetStaticMesh(Core);
            Ship->Hull->EmptyOverrideMaterials();
            Ship->Hull->SetRelativeTransform(FTransform(FQuat::Identity,-Bounds.Origin * Scale,Scale));
        }
    }
}

#include "OVCampaignFronts.inl"

void FOVCampaignCombat::PrepareRoster(AOVController& PC)
{
    auto* Play = PC.GetPlayScenario();
    if (Play->bArenaOwnsRoster || !PC.Heroes) return;
    Play->ArenaRoster = PC.Heroes;
    Play->ArenaSavedRoster = MoveTemp(PC.Heroes->Heroes);
    Play->ArenaSavedTiers = MoveTemp(PC.Heroes->CommandTiers);
    Play->bArenaOwnsRoster = true;
    PC.Heroes->CommandTiers.Add(0, bOmega ? 4 : 3);
}

AOVShip* FOVCampaignCombat::Spawn(AOVController& PC, FName Hull, bool bFriendly, FVector Location, int32 Bays)
{
    auto* Play = PC.GetPlayScenario();
    if (!Play || !PC.Combat || !PC.Combat->bEnabled) return nullptr;
    PrepareRoster(PC);
    if (Play->InitialCosts.Num() < 2) Play->InitialCosts.Init(0,2);
    if (Bays == 0) Bays = Hull == TEXT("battlecarrier") ? 6 : Hull == TEXT("carrier") ? 4 : 2;
    AOVShip* Ship = Play->Spawn(PC,{Hull,1,20,Bays},bFriendly ? 0 : 1,PC.Ships.Num(),Location);
    if (!Ship)
    {
        UE_LOG(LogTemp, Warning, TEXT("Campaign failed to spawn %s at %s"), *Hull.ToString(), *Location.ToString());
        bFailed = true;
        return nullptr;
    }
    Ship->BaseVesselId = FGuid::NewGuid();
    Ship->StopMovement();
    Ship->SetAutomation(false,false);
    if (Hull == TEXT("assault")) PC.Transport->RegisterShuttle(Ship);
    if (!bFriendly && !bStandalone)
    {
        const int32 Profile = Stage ? Stage : 2;
        Ship->Systems->MaxHullHP *= OVCampaignTactics::EnemyHull[Profile];
        Ship->Systems->HullHP = Ship->Systems->MaxHullHP;
        for (auto& State : PC.Combat->Ships)
            if (State.Ship == Ship)
                for (auto& Mount : State.Mounts)
                    Mount.Profile.Damage *= OVCampaignTactics::EnemyDamage[Profile] * OVCampaignTactics::Incoming[Profile];
    }
    return Ship;
}

bool FOVCampaignCombat::AddHeroes(AOVController& PC, AOVShip* Ship, int32 Count, bool bBoard)
{
    static const FName Order[] = {TEXT("M01"),TEXT("R01"),TEXT("S01"),TEXT("C01"),TEXT("M02"),TEXT("R02"),
        TEXT("S02"),TEXT("C02"),TEXT("M03"),TEXT("R03"),TEXT("S03"),TEXT("C03"),TEXT("M04"),TEXT("R04"),TEXT("S04")};
    if (!Ship || !PC.Heroes) return false;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        int32 Next = PC.Heroes->Heroes.Num();
        if (Next >= UE_ARRAY_COUNT(Order)) return false;
        const auto* Def = PC.Heroes->Definition(Order[Next]);
        if (!Def) return false;
        FGuid Id = PC.Heroes->CreateRosterEntry(0,Def->Role,Def->Name,true);
        auto* Record = PC.Heroes->FindHero(Id);
        if (!Record) return false;
        Record->DefinitionId = Def->Id;
        const int32 Unit = PC.Interior->SpawnRosterHero(Ship,Id);
        if (!Unit) return false;
        if (bBoard) PC.Interior->SetHeroBoardingAssignment(Unit,true);
        else
        {
            const auto Post = Def->Role == EOVInteriorRole::Ranged ? EOVFacilityType::WeaponControl : EOVFacilityType::Bridge;
            if (!PC.Interior->SetHeroDuty(Unit,true,OVCampaignTactics::Room(Ship,Post))) return false;
        }
    }
    return !bBoard || PC.Interior->RegisterBoardingTeam(Ship,0,0,8).Num() == 8;
}

bool FOVCampaignCombat::GrantScenarioFleet(AOVController& PC)
{
    if (bGranted) return true;
    const FName Mode = PC.Campaign->Mode;
    bOmega = Mode == TEXT("ScenarioOmegaFinale");
    const bool bAegis = Mode == TEXT("ScenarioAegisBreach");
    const bool bCygnus = Mode == TEXT("ScenarioCygnusBoarding");
    bStandalone = bAegis || bOmega || bCygnus;
    if (Mode == TEXT("CampaignSandbox"))
    {
        PrepareRoster(PC);
        bGranted = AddHeroes(PC,OVCampaignTactics::Friendly(PC,TEXT("bastion")),2,false) &&
            AddHeroes(PC,OVCampaignTactics::Friendly(PC,TEXT("vector")),2,false);
        return bGranted;
    }
    if (!bStandalone) return true;
    PrepareRoster(PC);
    PC.Heroes->CommandTiers.Add(0,bOmega ? 4 : 3);
    int32 Ordinal = 0;
    auto Group = [&](FName Hull, int32 Count, int32 Heroes = 0)
    {
        for (int32 I=0; I<Count; ++I, ++Ordinal)
        {
            FVector Slot(-45000 - (Ordinal / 5) * 30000, (Ordinal % 5 - 2) * 32000, 0);
            AOVShip* Ship = Spawn(PC,Hull,true,Slot,bAegis ? 2 : 0);
            if (!Ship || (Heroes && !AddHeroes(PC,Ship,Heroes,Hull == TEXT("assault")))) return false;
        }
        return true;
    };
    if (bOmega)
        bGranted = Group(TEXT("dreadnought"),1,3) && Group(TEXT("battleship"),2,1) && Group(TEXT("bastion"),2) &&
            Group(TEXT("repair"),2) && Group(TEXT("battlecarrier"),1,1) && Group(TEXT("carrier"),1,1) &&
            Group(TEXT("vector"),2) && Group(TEXT("assault"),2,4);
    else if (bAegis)
        bGranted = Group(TEXT("battleship"),1) && Group(TEXT("carrier"),1) && Group(TEXT("bastion"),2) &&
            Group(TEXT("vector"),2) && Group(TEXT("corvette"),3);
    else
        bGranted = Group(TEXT("carrier"),1) && Group(TEXT("battleship"),1) && Group(TEXT("vector"),2) &&
            Group(TEXT("assault"),1,4) && Group(TEXT("assault"),1,2);
    return bGranted;
}

void FOVCampaignCombat::SetupEnvironment(AOVController& PC)
{
    EOVSpaceHazardKind Kind = EOVSpaceHazardKind::None;
    if (Sector >= 0 && Sector < FOVCampaignMap::Sectors)
    {
        const TCHAR* Label = FOVCampaignMap::Locations[Sector].Environment;
        if (Label && FCString::Strcmp(Label,TEXT("블랙홀")) == 0) Kind = EOVSpaceHazardKind::BlackHole;
        if (Label && FCString::Strcmp(Label,TEXT("방사능")) == 0) Kind = EOVSpaceHazardKind::RadiationZone;
        if (Label && FCString::Strcmp(Label,TEXT("소행성")) == 0) Kind = EOVSpaceHazardKind::AsteroidField;
    }
    bHole = Stage == 7 || Kind == EOVSpaceHazardKind::BlackHole;
    PC.GetPlayScenario()->SyncEnvironmentHazard(PC,bHole ? EOVSpaceHazardKind::BlackHole : Kind,FVector::ZeroVector);
    if (bHole)
    {
        PC.ActiveBlackHoleRadius = OVCampaignTactics::Horizon;
        if (PC.BlackHoleMeshes) AOVBlackHoleHazardActor::ConfigureVisualMesh(*PC.BlackHoleMeshes,PC.ActiveBlackHoleRadius);
    }
}

namespace OVCampaignTactics
{
    // The same coordinates can contain an enemy fortress or a liberated outpost.
    // Only a siege uses the 2 km perimeter and the original garrison.
    static bool IsSiege(const FOVCampaignMap& Map, int32 Stage, int32 At)
    {
        if (Stage == 6) return true;
        if (Stage != 9 || At < 0 || At >= FOVCampaignMap::Sectors || !Map.Sites[At].bHostile) return false;
        return At == FOVCampaignMap::Blockade || At == FOVCampaignMap::Omega ||
            At == FOVCampaignMap::Shipyard || At == FOVCampaignMap::NorthFort || At == FOVCampaignMap::SouthFort;
    }
}

bool FOVCampaignCombat::Deploy(AOVController& PC)
{
    if (Stage == 1)
    {
        if (!Spawn(PC,TEXT("frigate"),true,{32000,0,0}) || !Spawn(PC,TEXT("corvette"),true,{27000,-9500,3500}) ||
            !Spawn(PC,TEXT("corvette"),true,{27000,9500,3500}) || !Spawn(PC,TEXT("repair"),true,{-14000,-13500,0})) return false;
    }
    if (Stage == 7 && !bStandalone)
    {
        auto* Carrier = Spawn(PC,TEXT("carrier"),true,{-310000,-40000,12000});
        auto* Shuttle = Spawn(PC,TEXT("assault"),true,{-295000,-25000,6000});
        if (!Carrier || !AddHeroes(PC,Shuttle,4,true)) return false;
        Carrier->ShipName = TEXT("노바 리치");
    }
    if (bDualFront && !PrepareWings(PC)) return false;
    int32 NorthIndex=0, SouthIndex=0;
    int32 Assault = 0;
    for (AOVShip* Ship : PC.Ships)
    {
        // SCN-05 keeps a single roster. The reserve wing remains docked until its own
        // jump, and both surviving formations join the assault once the gates fall.
        const auto& Front = PC.Campaign->Map;
        if (bOmega && !bDualFront && !Front.Pincer() && OVCampaignTactics::Alive(Ship) && Ship->bFriendly &&
            !Ship->IsHidden() && !Ship->bUnderBaseControl && !PC.Combat->IsDeparted(Ship))
        {
            const bool bSouth=OVCampaignTactics::IsSouthHull(Ship->HullDefinitionId);
            if (bSouth!=Front.bSouthWing)
            {
                for (auto& State : PC.Combat->Ships)
                    if (State.Ship==Ship) State.bDeparted=true;
                Parked.Add(Ship);
                Ship->SetActorHiddenInGame(true);
                Ship->SetActorEnableCollision(false);
                continue;
            }
        }
        if (OVCampaignTactics::Alive(Ship) && Ship->bFriendly && !PC.Combat->IsDeparted(Ship) &&
            (Ship->HullDefinitionId == TEXT("mining") || Ship->HullDefinitionId == TEXT("transport") || Ship->bUnderBaseControl ||
                (bHole && !Ship->Systems->CanMove())))
        {
            for (auto& State : PC.Combat->Ships)
                if (State.Ship == Ship) State.bDeparted = true;
            Parked.Add(Ship);
            continue;
        }
        if (!OVCampaignTactics::Alive(Ship) || !Ship->bFriendly || Ship->IsHidden() || Ship->bUnderBaseControl ||
            Ship->HangarHost.IsValid() || PC.Combat->IsDeparted(Ship)) continue;
        const FName Hull = Ship->HullDefinitionId;
        if (Hull == TEXT("mining") || Hull == TEXT("transport")) continue;
        const int32 Index = bDualFront ? (Ship->TacticalWing<0 ? NorthIndex++ : SouthIndex++) : Deployed.Num();
        Deployed.Add(Ship);
        Ship->StopMovement();
        Ship->Velocity = FVector::ZeroVector;
        Ship->EnvironmentPullVelocity = FVector::ZeroVector;
        Ship->bPlayerHold = false;
        Ship->bManualAttitude = false;
        Ship->SetAutomation(false,Stage != 1 && OVCampaignTactics::LineShip(Ship));
        if (Stage == 1) continue;
        const double Lane = (Index % 5 - 2) * 26000;
        FVector Point(-14500 - (Index / 5) * 31000, Lane, (Index % 3 - 1) * 10000);
        if (OVCampaignTactics::IsSiege(Front,Stage,Sector))
        {
            // Each hull starts at two kilometres, including the rear rank.
            const double Angle = (Index % 9 - 4) * .16;
            Point = FVector(-FMath::Cos(Angle),FMath::Sin(Angle),(Index / 9) * .18).GetSafeNormal() * 200000;
        }
        else if (bHole)
        {
            Point = FVector(-270000 - (Index / 5) * 28000, Lane, (Index % 3 - 1) * 16000);
            if (Hull == TEXT("carrier")) Point = FVector(-310000,-40000,12000);
            if (Hull == TEXT("assault")) Point = FVector(-295000,-25000 + 50000 * Assault++,6000);
        }
        if (bDualFront) Point+=OVCampaignTactics::GateOrigin(Ship->TacticalWing);
        Ship->SetActorLocationAndRotation(Point,FRotator::ZeroRotator);
    }
    return Deployed.Num() > 0;
}

void FOVCampaignCombat::SetFortress(AOVController& PC, AOVShip* Ship, bool bFinal)
{
    if (!Ship) return;
    if (bDualFront && Ship->TacticalWing>0) SouthFortress=Ship;
    else Fortress = Ship;
    Ship->ShipName = bFinal ? TEXT("오메가 중앙 성채") : TEXT("관문 전투 전초기지");
    Ship->SetAutomation(false,true);
    OVCampaignTactics::DressFortress(Ship);
    for (auto& State : PC.PointDefense->Ships) if (State.Ship == Ship)
    {
        State.RangeScale = 1;
        for (auto& Mount : State.Mounts) Mount.Profile.Range = 100000;
    }
    for (auto& State : PC.Combat->Ships) if (State.Ship == Ship)
    {
        State.RadarTier = 4;
        const int32 Guns = bFinal ? 8 : Ship->bFriendly ? 2 : Sector >= 38 ? 8 : 6;
        if (State.Mounts.Num() > Guns)
        {
            // Keep the last pair of T4 spinal launchers in Omega's loadout.
            State.Mounts.RemoveAt(0,State.Mounts.Num()-Guns);
        }
        for (auto& Mount : State.Mounts)
        {
            auto& Profile = Mount.Profile;
            Profile.Range = Profile.Family == EOVWeaponType::Beam ? 135000 : Profile.Family == EOVWeaponType::Missile ||
                Profile.Tier == 4 ? 175000 : 150000;
            if (Ship->bFriendly)
            {
                int32 Mark = 1;
                const auto& Site = PC.Campaign->Map.Sites[FOVCampaignMap::North];
                for (int32 I = 0; I < 8; ++I)
                    if (Site.Modules[I] == FOVCampaignMap::EModule::Rail) Mark = FMath::Max(Mark,int32(Site.Marks[I]));
                Profile.Range = 150000;
                Profile.Damage *= 6.f * Mark;
            }
        }
    }
}

bool FOVCampaignCombat::SpawnWave(AOVController& PC)
{
    ++Wave;
    if (bDualFront) return DeployGates(PC);
    auto Enemy = [&](FName Hull, double X, double Y, double Z = 0)
    {
        auto* Ship = Spawn(PC,Hull,false,FVector(X,Y,Z) * 100.);
        if (Ship && Stage != 1) Ship->SetAutomation(false,true);
        return Ship;
    };
    if (Stage == 1) return Enemy(TEXT("corvette"),1050,180,180) && Enemy(TEXT("corvette"),1100,-140,180);
    if (Stage == 4)
    {
        if (Wave == 1) return Enemy(TEXT("frigate"),1900,220,60) && Enemy(TEXT("frigate"),1900,-220,60) &&
            Enemy(TEXT("corvette"),1950,0,120);
        return Enemy(TEXT("vector"),2000,120) && Enemy(TEXT("frigate"),2040,-160);
    }
    if (Stage == 5)
    {
        if (Wave == 1) return Enemy(TEXT("frigate"),850,240,50) && Enemy(TEXT("frigate"),850,-240,50) &&
            Enemy(TEXT("corvette"),780,360,-40) && Enemy(TEXT("corvette"),780,-360,-40);
        return Enemy(TEXT("bastion"),1350,120,30) != nullptr;
    }
    if (Stage == 7)
    {
        Flagship = Enemy(bStandalone ? TEXT("dreadnought") : TEXT("battleship"),2900,250);
        // The escorts screen the northern exit. The southern arc offers a
        // flank against the experimental ship, while the north remains contested.
        AirDefense = Enemy(TEXT("air_defense"),2650,bStandalone ? 540 : 1000,80);
        if (!Flagship.IsValid() || !AirDefense.IsValid() || !Enemy(TEXT("bastion"),2600,bStandalone ? 950 : 1750,-40) ||
            !Enemy(bStandalone ? TEXT("vector") : TEXT("corvette"),2550,bStandalone ? 680 : 1450,160)) return false;
        if (bStandalone)
        {
            // SCN-04 starts mid-transit with the field partially drained. Only
            // current charge changes. Recovery, max HP and all eight PD mounts
            // are the regular hull's, and the hull can be lost to friendly fire.
            constexpr float TransitShieldFraction = .20f;
            Flagship->Systems->Shield = Flagship->Systems->MaxShield * TransitShieldFraction;
            Flagship->SetAutomation(false,false);
        }
        Flagship->ShipName = TEXT("크렐 기함");
        Flagship->Systems->CaptureHullFloor = bStandalone ? 0 : .15f;
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const EOVFacilityType Post = Index < 4 ? EOVFacilityType::Bridge :
                Index < 6 ? EOVFacilityType::LifeSupport : EOVFacilityType::Core;
            if (!PC.Interior->RegisterUnit(Flagship.Get(),1,EOVInteriorRole::Trooper,OVCampaignTactics::Room(Flagship.Get(),Post))) return false;
        }
        return true;
    }
    if (OVCampaignTactics::IsSiege(PC.Campaign->Map,Stage,Sector) && Sector != FOVCampaignMap::Shipyard)
    {
        const bool bFinal = Sector == FOVCampaignMap::Omega;
        SetFortress(PC,Enemy(bFinal ? TEXT("dreadnought") : TEXT("bastion"),0,0),bFinal);
        Shields = bFinal ? 3 : 1;
        if (!Fortress.IsValid()) return false;
        const auto& Front=PC.Campaign->Map;
        if (bFinal)
        {
            if (!Front.Pincer() && !Front.bFlagshipDown && !Enemy(TEXT("battleship"),-450,220)) return false;
            if (Front.Sites[FOVCampaignMap::Shipyard].bHostile && !Enemy(TEXT("bastion"),-540,-105,120)) return false;
            return Enemy(TEXT("air_defense"),-240,-320)!=nullptr;
        }
        if (Stage==9 && Sector==FOVCampaignMap::Blockade && Front.bFlanked) return true;
        if (Stage==9 && Sector>=FOVCampaignMap::NorthFort)
        {
            // An intact reserve can concentrate on a single approach. A pincer
            // or an already breached gate denies the defenders this advantage.
            if (!Front.bJointAdvance && !Front.GateOpen() &&
                (!Enemy(TEXT("vector"),-880,50) || !Enemy(TEXT("bastion"),-520,320,100) ||
                 !Enemy(TEXT("air_defense"),-350,-180,-75))) return false;
            return Enemy(TEXT("frigate"),-920,-290)!=nullptr;
        }
        if (Stage == 6 && PC.Campaign->Map.bAegisChallenge && PC.Campaign->Map.bFlanked)
        {
            PC.Campaign->Message = TEXT("우회 작전 성공 · 봉쇄 함대의 보급로가 끊겨 경비대가 이탈했습니다.");
            return true;
        }
        return Enemy(TEXT("corvette"),-1250,220) && Enemy(TEXT("corvette"),-1250,-220);
    }
    if (Stage==9 && Sector==FOVCampaignMap::Flagship && PC.Campaign->Map.Sites[Sector].bHostile && !PC.Campaign->Map.bFlagshipDown)
    {
        Flagship=Enemy(TEXT("dreadnought"),1150,0);
        if (!Flagship.IsValid()) return false;
        Flagship->ShipName=TEXT("크렐 기함 · 철혈의 창");
        return PC.Campaign->Map.IndustryDown() || Enemy(TEXT("air_defense"),890,-160)!=nullptr;
    }
    if (Stage==9 && Sector==FOVCampaignMap::Shipyard && PC.Campaign->Map.Sites[Sector].bHostile)
    {
        SetFortress(PC,Enemy(TEXT("bastion"),0,0),false);
        if (!Fortress.IsValid()) return false;
        Fortress->ShipName=TEXT("오메가 외곽 조선소");
        return Enemy(TEXT("vector"),-820,140)!=nullptr;
    }
    const double X = bHole ? 2800 : 780;
    if (Sector >= FOVCampaignMap::Vega && !Enemy(TEXT("bastion"),X + 250,25,50)) return false;
    return Enemy(TEXT("vector"),X,250,50) && Enemy(TEXT("frigate"),X,-160,-40);
}

bool FOVCampaignCombat::Start(AOVController& PC, int32 Chapter, int32 Objective, int32 BattleSector)
{
    if (bActive) return Stage == Chapter && Sector == BattleSector;
    if (!PC.Campaign || Chapter < 1 || Chapter > 9 || !GrantScenarioFleet(PC)) return false;
    Stage = Chapter;
    Sector = BattleSector;
    bDualFront = Stage==9 && Sector==FOVCampaignMap::NorthFort && PC.Campaign->Map.JointFronts();
    North={};
    South={};
    bActive = true;
    bFailed = bCleared = bEngaging = bWarned = false;
    bSurveyed = bCameraMoved = bQueued = bReached = false;
    bLaunched = bBoarding = bCaptured = bLanded = bWeakened = bSafeOrbit = bEscaped = bLifeDisabled = false;
    bAssisting = bRepaired = bRepairOrdered = false;
    Elapsed = UntilDecision = OrbitSeconds = 0;
    Targets = Hulls = Wave = Shields = 0;
    Report.Reset();
    PC.ClearSelection();
    PC.bFollow = false;
    SetupEnvironment(PC);
    if (Stage == 1)
    {
        bSurveyed = Objective > 0;
        bReached = Objective > 1;
    }
    if (!Deploy(PC)) bFailed = true;
    if (Stage == 4)
    {
        SetFortress(PC,Spawn(PC,TEXT("bastion"),true,FVector::ZeroVector),false);
        if (!Fortress.IsValid()) bFailed = true;
    }
    else if (Stage != 5 && !SpawnWave(PC)) bFailed = true;
    if (bFailed)
    {
        PC.LastAction = TEXT("전술 편대 생성 실패 · 함선과 영웅 편제를 확인하세요.");
        return false;
    }
    if (bDualFront)
    {
        UpdateFronts(PC);
        FocusFront(PC,-1);
        PC.bSimulationPaused=true;
    }
    else PC.FrameEngagement();
    if (Stage == 1 && PC.RangeCamera)
    {
        PC.CameraFocus = FVector(27000,-800,1800);
        PC.CameraDistance = 36000;
        PC.CameraYaw = -64;
        PC.CameraPitch = -32;
        PC.UpdateCamera();
    }
    InitialCamera = OVCampaignTactics::CameraEye(PC);
    if (Stage == 6) PC.bSimulationPaused = true;
    Retry.Reset();
    if (Stage <= 7 && !bStandalone)
    {
        FMemoryWriter Writer(Retry);
        SaveState(Writer,PC,false);
    }
    return true;
}

void FOVCampaignCombat::End(AOVController& PC)
{
    if (!bActive) return;
    PC.ClearSelection();
    if (Flagship.IsValid())
    {
        Flagship->Systems->CaptureHullFloor = 0;
        Flagship->Systems->bSuppressPointDefense = false;
    }
    if (bHole && PC.BlackHoleMeshes)
        AOVBlackHoleHazardActor::ConfigureVisualMesh(*PC.BlackHoleMeshes,FOVSpaceEnvironmentProfile::MakeBlackHoleE1Profile().CoreHazardRadiusCm);
    PC.GetPlayScenario()->SyncEnvironmentHazard(PC,EOVSpaceHazardKind::None,FVector::ZeroVector);
    PC.Combat->Attacks.Reset();
    PC.Carrier->Bolts.Reset();
    for (auto& State : PC.Combat->Ships)
        if (Parked.Contains(State.Ship.Get()))
        {
            State.bDeparted = false;
            if (bOmega && IsValid(State.Ship.Get()) && !State.Ship->bUnderBaseControl && !State.Ship->HangarHost.IsValid())
            {
                State.Ship->SetActorHiddenInGame(false);
                State.Ship->SetActorEnableCollision(true);
            }
        }
    Parked.Reset();
    for (int32 I = PC.Ships.Num()-1; I >= 0; --I)
    {
        AOVShip* Ship = PC.Ships[I];
        if (!IsValid(Ship)) continue;
        Ship->TacticalWing=0;
        if (!Ship->bFriendly || Ship == Fortress.Get() || Ship == SouthFortress.Get())
        {
            OVCampaignTactics::Retire(PC,Ship);
            continue;
        }
        if (!Deployed.Contains(Ship) && Ship != Flagship.Get()) continue;
        Ship->EnvironmentPullVelocity = FVector::ZeroVector;
        Ship->bFTLCharging = false;
        Ship->StopMovement();
        PC.Combat->CancelAttackOrder(Ship);
        if (Ship->Systems->Layout->bAllowAircraftOperations) PC.Carrier->Recall(Ship);
    }
    bActive = bHole = bFailed = false;
    Stage = 0;
    Sector = INDEX_NONE;
    Deployed.Reset();
    Flagship.Reset();
    AirDefense.Reset();
    Fortress.Reset();
    SouthFortress.Reset();
    bDualFront=false;
    RepairTarget.Reset();
    SuspendedApproach.Reset();
    Retry.Reset();
}

bool FOVCampaignCombat::Done(int32 Objective) const
{
    if (!bActive || bFailed) return false;
    // A player who defeated the scouts in real time can skip both training prompts.
    if (Stage == 1) return bCleared || (Objective == 0 && bSurveyed) || (Objective == 1 && bReached);
    if (Stage == 5) return bCleared && bRepaired;
    if (Stage == 7)
        return Objective == 0 ? bSafeOrbit || bCaptured : Objective == 1 ? bCaptured || (bLaunched && bWeakened) :
            bCaptured && (!bStandalone || bEscaped);
    return bCleared;
}

#include "OVCampaignCombatOrders.inl"
#include "OVCampaignCombatSave.inl"
