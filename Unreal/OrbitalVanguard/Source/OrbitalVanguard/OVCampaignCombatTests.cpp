#include "OVCampaignCombat.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "OVCampaign.h"
#include "OVBasePresentation.h"
#include "OVCalibration.h"
#include "OVCarrierSubsystem.h"
#include "OVCombatSubsystem.h"
#include "OVController.h"
#include "OVHeroSubsystem.h"
#include "OVInteriorSubsystem.h"
#include "OVPointDefenseSubsystem.h"
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "OVTransportSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace OVCampaignCombatTest
{
    struct FScene
    {
        UGameInstance* GI = NewObject<UGameInstance>();
        UWorld* World = UWorld::CreateWorld(EWorldType::Game,false);
        AOVController* PC = nullptr;
        FScene()
        {
            // Production and combat both destroy actors during world cleanup.
            // Keep the context registered until all subsystems have shut down.
            GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
            GI->Init();
            World->SetGameInstance(GI);
            PC = World->SpawnActor<AOVController>();
            PC->Combat = World->GetSubsystem<UOVCombatSubsystem>();
            PC->Carrier = World->GetSubsystem<UOVCarrierSubsystem>();
            PC->Transport = World->GetSubsystem<UOVTransportSubsystem>();
            PC->PointDefense = World->GetSubsystem<UOVPointDefenseSubsystem>();
            PC->Interior = World->GetSubsystem<UOVInteriorSubsystem>();
            PC->Heroes = GI->GetSubsystem<UOVHeroSubsystem>();
            PC->Campaign = MakeShared<FOVCampaign>();
            PC->Campaign->Mode = TEXT("CampaignGuided");
            OVCalibration::BeginSession(*PC->Combat,260112);
            PC->PointDefense->Reset();
            PC->Transport->ResetScenario({});
            PC->Interior->ResetScenario({});
        }
        ~FScene()
        {
            World->DestroyWorld(false);
            GI->Shutdown();
            GEngine->DestroyWorldContext(World);
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignScoutTest,"OrbitalVanguard.Campaign.Combat.ScoutAndCheckpoint",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignScoutTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    auto& Combat = PC.Campaign->Combat;
    if (!TestTrue(TEXT("C01 spawns"),Combat.Start(PC,1,0))) return false;
    TestEqual(TEXT("frigate, corvettes, rescue and scouts"),PC.Ships.Num(),6);
    PC.CameraFocus.X += 16000;
    Combat.Step(PC,0);
    TestFalse(TEXT("camera alone insufficient"),Combat.Done(0));
    for (int32 I=0; I<3; ++I) PC.SelectShipFromUser(PC.Ships[I],true);
    Combat.Step(PC,0);
    TestTrue(TEXT("camera and three selected"),Combat.Done(0));
    PC.bSimulationPaused = true;
    TestTrue(TEXT("paused 3D move"),Combat.Action(PC,TEXT("CampAlpha")));
    TestTrue(TEXT("queued movement"),Combat.bQueued);
    TestFalse(TEXT("no early completion"),Combat.Done(1));
    TArray<uint8> Data;
    FMemoryWriter Save(Data,true);
    Combat.Serialize(Save,PC);
    if (!TestFalse(TEXT("checkpoint write"),Save.IsError())) return false;
    OVCampaignCombatTest::FScene Copy;
    auto& Loaded = *Copy.PC;
    auto& Restored = Loaded.Campaign->Combat;
    FMemoryReader Read(Data,true);
    Restored.Serialize(Read,Loaded);
    if (!TestTrue(TEXT("read exact checkpoint"),!Read.IsError() && Read.AtEnd())) return false;
    TestTrue(TEXT("new actors with same persistent IDs"),Loaded.Ships[0] != PC.Ships[0] &&
        Loaded.Ships[0]->BaseVesselId == PC.Ships[0]->BaseVesselId);
    TestTrue(TEXT("combat rebound to loaded actors"),Loaded.Combat->Ships[0].Ship == Loaded.Ships[0]);
    Loaded.bSimulationPaused = false;
    for (int32 I=0; I<120 && !Restored.Done(1); ++I)
    {
        Loaded.Combat->Simulate(.2f);
        Restored.Step(Loaded,.2f);
    }
    TestTrue(TEXT("real flight to alpha"),Restored.Done(1));
    TestTrue(TEXT("focus fire"),Restored.Action(Loaded,TEXT("CampEngage")));
    for (int32 I=0; I<1250 && !Restored.Done(2) && !Restored.bFailed; ++I)
    {
        Loaded.Combat->Simulate(.2f);
        Restored.Step(Loaded,.2f);
    }
    TestTrue(TEXT("scouts defeated through calibrated weapons"),Restored.Done(2) && Loaded.Combat->HitCount > 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignGravityTest,"OrbitalVanguard.Campaign.Combat.InterdictionAndGravity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignGravityTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    auto& C = PC.Campaign->Combat;
    auto* Scout = C.Spawn(PC,TEXT("corvette"),true,FVector::ZeroVector);
    if (!TestNotNull(TEXT("scout"),Scout) || !TestTrue(TEXT("S3-G1"),C.Start(PC,6,0,13))) return false;
    TestTrue(TEXT("paused outside fortress range"),PC.bSimulationPaused && FMath::IsNearlyEqual(Scout->GetActorLocation().Size(),200000.,.01));
    for (auto& State : PC.Combat->Ships)
        if (State.Ship->GetActorLocation().IsNearlyZero())
            for (auto& Gun : State.Mounts) TestTrue(TEXT("fortress range capped"),Gun.Profile.Range <= 175000.f);
    C.End(PC);
    if (!TestTrue(TEXT("S2-B"),C.Start(PC,7,0))) return false;
    AOVShip* Shuttle = nullptr;
    AOVShip* Target = nullptr;
    for (AOVShip* Ship : PC.Ships)
    {
        if (Ship->HullDefinitionId == TEXT("assault")) Shuttle = Ship;
        if (Ship->HullDefinitionId == TEXT("battleship")) Target = Ship;
    }
    if (!TestNotNull(TEXT("boarding craft"),Shuttle) || !TestNotNull(TEXT("flagship"),Target)) return false;
    TestEqual(TEXT("four heroes and eight marines"),PC.Interior->GetUnitsOnShip(Shuttle,0).Num(),12);
    TestEqual(TEXT("four full carrier hangars"),PC.Carrier->Aircraft.Num(),80);
    TestEqual(TEXT("five PD mounts"),PC.PointDefense->GetShipState(Target).Mounts.Num(),5);
    Target->Systems->ApplyWorldHit(Target->GetActorLocation(),FVector::UpVector,1.e8f,EOVDamageCause::External,true);
    TestTrue(TEXT("15 percent hull floor"),!Target->Systems->bWrecked && Target->Systems->HullHP >= Target->Systems->MaxHullHP*.15f-1.f);
    Scout->SetActorLocation({250000,0,0});
    Scout->bFTLCharging = true;
    C.Step(PC,.1f);
    TestTrue(TEXT("gravity does not interrupt FTL"),Scout->bFTLCharging && Scout->GetActorLocation().Size() < 250000.);
    Scout->SetActorLocation({175000,0,0});
    C.Step(PC,.1f);
    TestTrue(TEXT("event horizon wreck"),Scout->Systems->bWrecked);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignIndustryIntegrationTest,"OrbitalVanguard.Campaign.IndustryCheckpoint",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignIndustryIntegrationTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    // The isolated world never calls BeginPlay. Register its controller as
    // AController::PostInitializeComponents normally does for bay operations.
    Scene.World->AddController(&PC);
    if (!TestTrue(TEXT("Station has a player controller"),Scene.World->GetFirstPlayerController()==&PC)) return false;
    PC.CalibrationScenario = 1;
    auto& Session = *PC.Campaign;
    auto& Industry = Session.Industry;
    if (!TestTrue(TEXT("C01 station"),Industry.Initialize(PC,false))) return false;
    TestEqual(TEXT("Two idle miners"),PC.Ships.Num(),2);
    TestEqual(TEXT("C01 no active miners"),Industry.ActiveMiners(),0);
    Session.Chapter = 2;
    if (!TestTrue(TEXT("C02 corridor and storage"),Industry.Act(PC))) return false;
    Industry.Advance(PC,25);
    if (!TestTrue(TEXT("Online after 75 production seconds"),Industry.Satisfied(2,0))) return false;
    Session.Objective = 1;
    if (!TestTrue(TEXT("Miners and frigate order"),Industry.Act(PC))) return false;
    Industry.Advance(PC,7);
    TestEqual(TEXT("Two assigned miners"),Industry.ActiveMiners(),2);
    TestFalse(TEXT("No early frigate completion"),Industry.Satisfied(2,1));
    if (!TestEqual(TEXT("One yard order"),Industry.Station->Orders.Num(),1)) return false;
    if (!TestEqual(TEXT("Seven seconds of accelerated production"),Industry.Station->Orders[0].Time,24.f)) return false;
    const FGuid OrderId = Industry.Station->Orders[0].Id;
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    Session.Combat.Serialize(Writer,PC);
    Industry.Serialize(Writer,PC);
    if (!TestFalse(TEXT("Save building frigate"),Writer.IsError())) return false;

    OVCampaignCombatTest::FScene Copy;
    auto& Other = *Copy.PC;
    Copy.World->AddController(&Other);
    Other.CalibrationScenario = 1;
    auto& Restored = *Other.Campaign;
    Restored.Chapter = 2;
    Restored.Objective = 1;
    auto& Loaded = Restored.Industry;
    if (!TestTrue(TEXT("Create empty station"),Loaded.Initialize(Other,false,true))) return false;
    FMemoryReader Reader(Bytes,true);
    Restored.Combat.Serialize(Reader,Other);
    Loaded.Serialize(Reader,Other);
    if (!TestTrue(TEXT("Exact checkpoint read"),!Reader.IsError() && Reader.AtEnd())) return false;
    TestEqual(TEXT("Miners restored without duplicates"),Other.Ships.Num(),2);
    TestEqual(TEXT("Both assignments restored"),Loaded.ActiveMiners(),2);
    TestTrue(TEXT("Same balance"),Industry.Stock()==Loaded.Stock());
    if (!TestEqual(TEXT("One restored yard order"),Loaded.Station->Orders.Num(),1)) return false;
    if (!TestEqual(TEXT("Remaining work after load"),Loaded.Station->Orders[0].Time,24.f)) return false;
    const auto Advance = [&](int32 Steps)
    {
        for (int32 Step=0; Step<Steps; ++Step)
        {
            Loaded.Advance(Other,.25f);
            Other.Combat->Simulate(.25f);
        }
    };
    Advance(80);
    if (!TestTrue(TEXT("Physical frigate launch · ")+Loaded.Status(),
        Loaded.Satisfied(2,1) && Loaded.Station->VesselPhase(OrderId)==int32(EOVBayPhase::Field))) return false;
    Restored.Objective = 2;
    if (!TestTrue(TEXT("Early chassis project"),Loaded.Act(Other) && Loaded.Satisfied(2,2))) return false;
    Restored.Chapter = 3;
    Restored.Objective = 0;
    if (!TestTrue(TEXT("Core upgrade order"),Loaded.Act(Other))) return false;
    Advance(404);
    TestTrue(TEXT("Core II plus shuttle"),Loaded.Satisfied(3,0) && Loaded.HasTransport(Other));
    TestTrue(TEXT("Ore physically unloaded"),Loaded.Stock().Common > Industry.Stock().Common);
    TestTrue(TEXT("Research unlocked hulls"),Loaded.Station->Build.HasTechnology(OVBase::Technology::HullMedium));
    Restored.Chapter = 5;
    if (!TestTrue(TEXT("Expand yard and request destroyers"),Loaded.Act(Other))) return false;
    Advance(780);
    if (!TestTrue(TEXT("Two commissioned destroyers · ")+Loaded.Status(),Loaded.Satisfied(5,0))) return false;

    // Act IV uses the stock ledger and real queue at 1x. Deliver complete
    // Vega cargo lots up to each price, never enabling trial construction.
    Restored.Chapter = 9;
    Loaded.PromoteToTier3();
    Loaded.Advance(Other,.01f);
    auto& Station = *Loaded.Station;
    auto& Grid = Station.Build;
    TestTrue(TEXT("Live campaign costs and clock"),Grid.Charges() && Station.ProductionRate==1.f);
    const auto Supply = [&](OVBase::Resources Price)
    {
        if (!Grid.Capacity().Covers(Price)) return false;
        for (int32 I=0; I<100 && !Grid.Available().Covers(Price); ++I)
            Loaded.ApplyDelta(Restored.Map.Cargo(FOVCampaignMap::Vega));
        return Grid.Available().Covers(Price);
    };
    const auto Upgrade = [&](OVBase::Kind Type)
    {
        int32 Count=0;
        for (int32 I=0; I<Station.ModuleCount(); ++I)
        {
            if (Grid.Modules()[I].Type!=Type) continue;
            const auto Plan = Grid.Upgrade(I);
            if (!Supply(Plan.Price) || !Station.UpgradeModule(I)) return false;
            Station.AdvanceConstruction(Plan.Seconds);
            if (Grid.Modules()[I].Level!=Plan.Level) return false;
            ++Count;
        }
        return Count==(Type==OVBase::Kind::Storage ? 2 : 1);
    };
    const auto Study = [&](OVBase::Technology Tech)
    {
        const int32 Id = int32(Tech);
        if (!Supply(Station.ResearchPrice(Id)) || !Station.QueueResearch(Id)) return false;
        Station.AdvanceConstruction(Station.ResearchSeconds(Id));
        return Grid.HasTechnology(Tech);
    };
    using OVBase::Kind;
    using OVBase::Technology;
    if (!TestTrue(TEXT("Labs II and III"),Upgrade(Kind::Research) && Upgrade(Kind::Research))) return false;
    if (!TestTrue(TEXT("Two independent vault upgrades"),Study(Technology::StorageII) && Upgrade(Kind::Storage) &&
        Study(Technology::StorageIII) && Upgrade(Kind::Storage))) return false;
    if (!TestTrue(TEXT("From Core III to IV"),Study(Technology::EngineeringIV) && Upgrade(Kind::Core))) return false;
    if (!TestTrue(TEXT("Superheavy design research"),Study(Technology::HullLarge) && Upgrade(Kind::Research) &&
        Study(Technology::HullSuperheavy))) return false;
    TestFalse(TEXT("No implicit mega yard"),Loaded.HasCapitalYard());
    TestFalse(TEXT("No implicit mega dock"),Loaded.HasCapitalDock());
    if (!TestTrue(TEXT("Fund recommended yard"),Supply({18080,4000,600}))) return false;
    const auto Before=Loaded.Stock();
    if (!TestTrue(TEXT("Reserve dedicated yard"),Loaded.Act(Other))) return false;
    TestTrue(TEXT("Paid yard and two links"),Loaded.Stock()==Before-OVBase::Resources{18080,4000,600});
    if (!TestTrue(TEXT("Reserve raised dock"),Supply({8120,1800,200}) && Loaded.Act(Other))) return false;
    TestFalse(TEXT("No duplicate order"),Loaded.Act(Other));
    TestFalse(TEXT("Construction still in progress"),Loaded.HasCapitalYard() || Loaded.HasCapitalDock());
    Station.AdvanceConstruction(800);
    TestTrue(TEXT("Separate superheavy yard"),Loaded.HasCapitalYard());
    TestTrue(TEXT("Raised 32-point dock"),Loaded.HasCapitalDock());

    // The original checkpoint contained only a production order. This one
    // contains three launched hulls that must rebind to the fleet actors.
    TArray<uint8> FinalBytes;
    FMemoryWriter FinalWriter(FinalBytes,true);
    Restored.Combat.Serialize(FinalWriter,Other);
    Loaded.Serialize(FinalWriter,Other);
    if (!TestFalse(TEXT("Save capital facilities and fleet"),FinalWriter.IsError())) return false;
    OVCampaignCombatTest::FScene Finish;
    auto& Commander=*Finish.PC;
    Finish.World->AddController(&Commander);
    Commander.CalibrationScenario=1;
    Commander.Campaign->Chapter=9;
    auto& Resumed=Commander.Campaign->Industry;
    if (!TestTrue(TEXT("Prepare final restore"),Resumed.Initialize(Commander,false,true))) return false;
    FMemoryReader FinalReader(FinalBytes,true);
    Commander.Campaign->Combat.Serialize(FinalReader,Commander);
    Resumed.Serialize(FinalReader,Commander);
    if (!TestTrue(TEXT("Exact final restore"),!FinalReader.IsError() && FinalReader.AtEnd())) return false;
    TestTrue(TEXT("Operational terminals after reload"),Resumed.CoreTier()==4 &&
        Resumed.HasCapitalYard() && Resumed.HasCapitalDock() && Resumed.HasTransport(Commander));
    TestTrue(TEXT("Preserve ledger and hull research"),Resumed.Stock()==Loaded.Stock() &&
        Resumed.Station->Build.HasTechnology(Technology::HullSuperheavy));
    TestEqual(TEXT("No duplicate vessels"),Commander.Ships.Num(),Other.Ships.Num());
    TestEqual(TEXT("Frigate and two destroyers"),Resumed.Station->Orders.Num(),3);
    for (const auto& Order:Station.Orders)
    {
        const auto* Vessel=Resumed.Station->FindVessel(Order.Id);
        TestTrue(TEXT("Resolved commissioned hull ")+Order.Hull.ToString(),IsValid(Vessel) &&
            Vessel->HullDefinitionId==Order.Hull && Vessel->BaseVesselId==Order.Id &&
            !Vessel->bUnderBaseControl && !Vessel->IsHidden() &&
            Resumed.Station->VesselPhase(Order.Id)==int32(EOVBayPhase::Field));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignSandboxStartTest,"OrbitalVanguard.Campaign.SandboxStart",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignSandboxStartTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC=*Scene.PC;
    auto& Session=*PC.Campaign;
    Session.Mode=TEXT("CampaignSandbox");
    Session.Chapter=9;
    if (!TestTrue(TEXT("Sandbox station and fleet"),Session.Industry.Initialize(PC,true))) return false;
    TestEqual(TEXT("Sandbox Core II"),Session.Industry.CoreTier(),2);
    TestEqual(TEXT("Assigned miners"),Session.Industry.ActiveMiners(),2);
    TestTrue(TEXT("Medium transport"),Session.Industry.HasTransport(PC));
    TMap<FName,int32> Count;
    for (const AOVShip* Ship:PC.Ships)
        if (IsValid(Ship) && Ship->bFriendly) ++Count.FindOrAdd(Ship->HullDefinitionId);
    TestEqual(TEXT("Bastion"),Count.FindRef(TEXT("bastion")),1);
    TestEqual(TEXT("Vector"),Count.FindRef(TEXT("vector")),1);
    TestEqual(TEXT("Frigates"),Count.FindRef(TEXT("frigate")),2);
    TestEqual(TEXT("Corvettes"),Count.FindRef(TEXT("corvette")),2);
    TestEqual(TEXT("Sandbox heroes"),PC.Heroes->Heroes.Num(),4);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignRaidTest,"OrbitalVanguard.Campaign.Combat.RaidAndRepair",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignRaidTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    auto& C = PC.Campaign->Combat;
    auto Step = [&](int32 Stage, int32 Duration)
    {
        PC.Campaign->Chapter = Stage;
        if (!C.Start(PC,Stage,2)) return false;
        PC.bSimulationPaused = false;
        C.Action(PC,TEXT("CampEngage"));
        for (int32 I = 0; I < Duration * 4 && !C.Done(2) && !C.bFailed; ++I)
        {
            if (Stage == 5 && C.bCleared && I % 4 == 0) C.Action(PC,TEXT("CampRepair"));
            C.Step(PC,.25f);
            PC.Combat->Simulate(.25f);
        }
        return C.Done(2);
    };
    for (FName Hull : {FName(TEXT("frigate")),FName(TEXT("frigate")),FName(TEXT("corvette")),FName(TEXT("corvette")),FName(TEXT("repair"))})
        if (!C.Spawn(PC,Hull,true,FVector::ZeroVector)) return false;
    bool bSuccess = Step(4,360);
    if (!TestTrue(TEXT("C04 two waves · ") + C.Status(),bSuccess)) return false;
    C.End(PC);
    if (!C.Spawn(PC,TEXT("bastion"),true,FVector::ZeroVector) || !C.Spawn(PC,TEXT("vector"),true,FVector::ZeroVector)) return false;
    bSuccess = Step(5,420);
    TestTrue(TEXT("C05 bastion and recovery · ") + C.Status(),bSuccess && C.bRepaired);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignBoardTest,"OrbitalVanguard.Campaign.Combat.GuidedBoarding",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignBoardTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    auto& C = PC.Campaign->Combat;
    PC.Campaign->Chapter = 7;
    if (!C.Spawn(PC,TEXT("bastion"),true,FVector::ZeroVector) || !C.Spawn(PC,TEXT("vector"),true,FVector::ZeroVector)) return false;
    if (!TestTrue(TEXT("C07 encounter"),C.Start(PC,7,0))) return false;
    C.Action(PC,TEXT("CampOrbit"));
    PC.bSimulationPaused = false;
    for (int32 I=0; I<3600 && !C.Done(2) && !C.bFailed; ++I)
    {
        if (C.Done(0) && !C.bLaunched) C.Action(PC,TEXT("CampLaunch"));
        if (C.Done(1) && I%16==0) C.Action(PC,TEXT("CampBoard"));
        C.Step(PC,.25f);
        PC.Combat->Simulate(.25f);
    }
    TestTrue(TEXT("Safe orbit"),C.Done(0));
    TestTrue(TEXT("Wing and defenses · ") + C.Status(),C.Done(1));
    TestTrue(TEXT("Shuttle delivered"),C.bLanded);
    TestTrue(TEXT("Bridge secured · ") + C.Status(),C.Done(2));
    return true;
}
#endif
