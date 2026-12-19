#include "OVCampaignCombat.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "OVCampaign.h"
#include "OVCampaignAtlas.h"
#include "OVBasePresentation.h"
#include "OVCalibration.h"
#include "OVCarrierSubsystem.h"
#include "OVCombatSubsystem.h"
#include "OVController.h"
#include "OVHeroSubsystem.h"
#include "OVInteriorSubsystem.h"
#include "OVLogisticsSubsystem.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignScoutRecoveryTest,"OrbitalVanguard.Campaign.Combat.ScoutRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignScoutRecoveryTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    auto& Combat = PC.Campaign->Combat;
    if (!TestTrue(TEXT("C01 starts"),Combat.Start(PC,1,0)) || !TestEqual(TEXT("Original roster"),PC.Ships.Num(),6))
        return false;
    PC.Ships[2]->Systems->ForceWreckInstant();
    PC.CameraFocus.X += 16000;
    PC.SelectShipFromUser(PC.Ships[0],true);
    Combat.Step(PC,0);
    TestFalse(TEXT("One of two is insufficient"),Combat.Done(0));
    PC.SelectShipFromUser(PC.Ships[1],true);
    Combat.Step(PC,0);
    TestTrue(TEXT("Select all surviving line ships"),Combat.Done(0));
    PC.bSimulationPaused = false;
    PC.Ships[4]->Systems->ForceWreckInstant();
    Combat.Step(PC,.1f);
    TestFalse(TEXT("One scout is not a fast pass"),Combat.Done(1));
    PC.Ships[5]->Systems->ForceWreckInstant();
    Combat.Step(PC,.1f);
    TestTrue(TEXT("Both down without a paused order"),!Combat.bQueued && Combat.Done(1) && Combat.Done(2));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignInterfaceTest,"OrbitalVanguard.Campaign.Interface.OrdersAndBriefing",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVCampaignInterfaceTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC=*Scene.PC;
    auto& Session=*PC.Campaign;
    Session.Chapter=9;
    Session.Map.StartSandbox();
    TestTrue(TEXT("Overlapping panel initially condenses the briefing"),Session.CompactBrief(true));
    PC.CampaignAction("Expand");
    TestFalse(TEXT("Expand overrides automatic folding"),Session.CompactBrief(true));
    PC.CampaignAction("Fold");
    TestTrue(TEXT("Manual fold remains in a large viewport"),Session.CompactBrief(false));
    Session.bMapOpen=true;
    const auto Atlas=SNew(SOVCampaignAtlas).Controller(&PC);
    for (const FName Pick : {FName("Focus"),FName("Locate"),FName("MapSector20"),FName("Overview")})
    {
        Atlas->Execute("Orders");
        TestTrue(TEXT("Orders panel opened"),Atlas->bOrders);
        Atlas->Execute(Pick);
        TestFalse(TEXT("Navigation leaves orders panel"),Atlas->bOrders);
        if (Pick=="Overview") TestEqual(TEXT("Galaxy overview"),Atlas->Viewing,INDEX_NONE);
        else
        {
            const int32 Goal=Pick=="Focus" ? Session.GoalSector() : Pick=="Locate" ? Session.Map.FleetSector : 20;
            TestEqual(TEXT("Inspector follows click"),Session.Map.SelectedSector,Goal);
            TestEqual(TEXT("Sector and map agree"),Atlas->Viewing,int32(FOVCampaignMap::Locations[Goal].System));
        }
    }
    Session.bMapOpen=false;
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisManualCaptureTest,"OrbitalVanguard.Campaign.Combat.ManualCapture",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisManualCaptureTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC=*Scene.PC;
    auto& Combat=PC.Campaign->Combat;
    PC.Campaign->Mode=TEXT("ScenarioCygnusBoarding");
    PC.Campaign->Chapter=7;
    if (!TestTrue(TEXT("Independent capture"),Combat.Start(PC,7,0))) return false;
    for (AOVShip* Prize : PC.Ships)
    {
        if (Prize->bFriendly || Prize->HullDefinitionId!="dreadnought") continue;
        // Inject the result of a manual interior operation, without CampLaunch.
        Prize->Systems->FactionId=0;
        Prize->Systems->bBridgeCaptured=true;
        Prize->bFriendly=true;
        Combat.Step(PC,0);
        TestTrue(TEXT("Capture supersedes setup objectives"),Combat.Done(0) && Combat.Done(1) && !Combat.bLaunched);
        TestFalse(TEXT("Extraction still required"),Combat.Done(2));
        Prize->SetActorLocation(FVector(370000,0,0));
        Combat.Step(PC,0);
        TestTrue(TEXT("Only the prize reaching safety completes the operation"),Combat.Done(2));
        return true;
    }
    AddError(TEXT("Missing flagship"));
    return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisLiberatedGateTest,"OrbitalVanguard.Campaign.Combat.LiberatedGates",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisLiberatedGateTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    for (int32 At : {FMap::Blockade,FMap::NorthFort,FMap::SouthFort,FMap::Shipyard})
    {
        OVCampaignCombatTest::FScene Scene;
        auto& PC=*Scene.PC;
        auto& Map=PC.Campaign->Map;
        auto& Combat=PC.Campaign->Combat;
        PC.Campaign->Chapter=9;
        Map.bDirector=true;
        Map.CoreTier=4;
        Map.FleetSector=Map.SelectedSector=Map.RaidTarget=At;
        if (At==FMap::Shipyard) Map.Sites[FMap::NorthFort].bHostile=false;
        // Losing the supply link can close the offensive window while we are already here.
        Map.bFinalUnlocked=false;
        auto& Site=Map.Sites[At];
        Site.bHostile=false;
        Site.Post=FMap::EPost::Fort;
        auto* Ship=Combat.Spawn(PC,TEXT("vector"),true,FVector::ZeroVector);
        const FString Where=FMap::Title(At);
        if (!TestNotNull(TEXT("Defender at ")+Where,Ship) ||
            !TestTrue(TEXT("Start defense at ")+Where,Map.Action("MapAttack",9)) ||
            !TestTrue(TEXT("Battle at ")+Where,Combat.Start(PC,9,0,Map.BattleSector))) return false;
        TestTrue(TEXT("Defenders use local deployment"),Ship->GetActorLocation().Size()<100000.);
        int32 Raiders=0;
        for (AOVShip* Enemy : PC.Ships)
        {
            if (Enemy->bFriendly) continue;
            ++Raiders;
            TestTrue(TEXT("Only mobile attackers at an allied outpost"),Enemy->MoveSpeed>0);
            Enemy->Systems->ForceWreckInstant();
        }
        Combat.Step(PC,.1f);
        if (!TestTrue(TEXT("Attackers can be defeated"),Raiders>0 && Combat.Done(0))) return false;
        Map.ResolveBattle(true);
        TestTrue(TEXT("Defense preserves outpost and clears raid"),!Site.bHostile && Site.Post==FMap::EPost::Fort &&
            Map.RaidTarget==INDEX_NONE && !Map.bFlagshipDown && !Map.bVictory);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCygnusRiskTest,"OrbitalVanguard.Campaign.Combat.CygnusRisk",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCygnusRiskTest::RunTest(const FString&)
{
    for (const bool bLoseFlagship : {true,false})
    {
        OVCampaignCombatTest::FScene Scene;
        auto& PC = *Scene.PC;
        auto& Combat = PC.Campaign->Combat;
        PC.Campaign->Mode = TEXT("ScenarioCygnusBoarding");
        PC.Campaign->Chapter = 7;
        if (!TestTrue(TEXT("SCN-04 starts"),Combat.Start(PC,7,0))) return false;

        AOVShip* Prize = nullptr;
        TArray<AOVShip*> Shuttles;
        for (AOVShip* Ship : PC.Ships)
        {
            if (!Ship->bFriendly && Ship->HullDefinitionId == TEXT("dreadnought")) Prize = Ship;
            if (Ship->bFriendly && Ship->HullDefinitionId == TEXT("assault")) Shuttles.Add(Ship);
        }
        if (!TestNotNull(TEXT("experimental dreadnought"),Prize) ||
            !TestEqual(TEXT("both assault teams"),Shuttles.Num(),2)) return false;
        TestEqual(TEXT("four full hangars"),PC.Carrier->Aircraft.Num(),80);
        TestEqual(TEXT("elite team"),PC.Interior->CountActiveHeroes(0),6);
        TestEqual(TEXT("eight live PD mounts"),PC.PointDefense->GetShipState(Prize).Mounts.Num(),8);
        TestTrue(TEXT("transit charge, full hull, no tutorial protection"),
            Prize->Systems->bShieldActive && Prize->Systems->Shield > 0 &&
            Prize->Systems->Shield < Prize->Systems->MaxShield &&
            Prize->Systems->HullHP == Prize->Systems->MaxHullHP && Prize->Systems->CaptureHullFloor == 0);
        TestFalse(TEXT("no boarding before suppression"),Combat.Action(PC,TEXT("CampBoard")));
        if (bLoseFlagship)
            Prize->SetActorLocation(FVector(175000,0,0));
        else
        {
            Shuttles[0]->Systems->ForceWreckInstant();
            Combat.Step(PC,.1f);
            TestFalse(TEXT("reserve team can still win"),Combat.bFailed);
            Shuttles[1]->Systems->ForceWreckInstant();
        }
        Combat.Step(PC,.1f);
        TestTrue(bLoseFlagship ? TEXT("prize crossed horizon") : TEXT("both teams lost"),Combat.bFailed);
        TestFalse(TEXT("loss cannot complete extraction"),Combat.Done(2));
    }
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignRepairRecoveryTest,"OrbitalVanguard.Campaign.Combat.RepairRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignRepairRecoveryTest::RunTest(const FString&)
{
    for (const bool bDamage : {false,true})
    {
        OVCampaignCombatTest::FScene Scene;
        auto& PC = *Scene.PC;
        PC.Campaign->Chapter = 5;
        auto& C = PC.Campaign->Combat;
        auto* Fleet = Scene.World->GetSubsystem<UOVLogisticsSubsystem>();
        auto* A = C.Spawn(PC,TEXT("frigate"),true,FVector::ZeroVector);
        auto* B = C.Spawn(PC,TEXT("corvette"),true,FVector::ZeroVector);
        auto* Tender = C.Spawn(PC,TEXT("repair"),true,FVector::ZeroVector);
        if (!A || !B || !Tender || !C.Start(PC,5,2)) return false;
        C.Step(PC,5);
        if (bDamage)
        {
            A->Systems->HullHP -= 100;
            B->Systems->HullHP -= 50;
        }
        for (int32 Wave = 0; Wave < 2; ++Wave)
        {
            for (AOVShip* Ship : PC.Ships)
                if (!Ship->bFriendly && !Ship->Systems->bWrecked) Ship->Systems->ForceWreckInstant();
            C.Step(PC,.1f);
        }
        if (!TestTrue(TEXT("Both waves down"),C.bCleared)) return false;
        TestEqual(TEXT("Only a flawless sortie can skip repairs"),C.Done(2),!bDamage);
        if (!bDamage) continue;

        if (!TestTrue(TEXT("Repair ordered"),C.Action(PC,TEXT("CampRepair")) && Fleet->HasFieldRepairOrder(Tender,A))) return false;
        Fleet->CancelFieldOrder(Tender);
        C.Step(PC,0);
        TestFalse(TEXT("Manual cancellation is not completion"),C.Done(2));
        TestTrue(TEXT("Can immediately reissue"),C.Action(PC,TEXT("CampRepair")) && Fleet->HasFieldRepairOrder(Tender,A));
        Tender->SetActorLocation(B->GetActorLocation()+FVector(0,5000,0));
        if (!TestTrue(TEXT("Redirect to another damaged ship"),Fleet->OrderRepair(Tender,B))) return false;
        Fleet->Simulate(8);
        C.Step(PC,.1f);
        TestTrue(TEXT("Finishing B cannot count as A"),!UOVLogisticsSubsystem::NeedsFieldRepair(B) && !C.Done(2));
        if (!TestTrue(TEXT("Resume A"),C.Action(PC,TEXT("CampRepair")))) return false;

        TArray<uint8> Data;
        FMemoryWriter Save(Data,true);
        C.Serialize(Save,PC);
        OVCampaignCombatTest::FScene Copy;
        auto& Loaded = *Copy.PC;
        auto& Restored = Loaded.Campaign->Combat;
        auto* Logistics = Copy.World->GetSubsystem<UOVLogisticsSubsystem>();
        FMemoryReader Read(Data,true);
        Restored.Serialize(Read,Loaded);
        if (!TestTrue(TEXT("Restore approach"),!Read.IsError() && Read.AtEnd() && Loaded.Ships.Num()>=3 &&
            Logistics->HasFieldRepairOrder(Loaded.Ships[2],Loaded.Ships[0]))) return false;
        Loaded.Ships[2]->SetActorLocation(Loaded.Ships[0]->GetActorLocation()+FVector(0,5000,0));
        Logistics->Simulate(1);
        if (!TestEqual(TEXT("Single active link"),Logistics->RepairLinks.Num(),1)) return false;
        TArray<uint8> SetupData;
        FMemoryWriter SetupSave(SetupData,true);
        Restored.Serialize(SetupSave,Loaded);
        OVCampaignCombatTest::FScene Finish;
        auto& FinalPC = *Finish.PC;
        auto& FinalCombat = FinalPC.Campaign->Combat;
        auto* FinalFleet = Finish.World->GetSubsystem<UOVLogisticsSubsystem>();
        FMemoryReader SetupRead(SetupData,true);
        FinalCombat.Serialize(SetupRead,FinalPC);
        if (!TestTrue(TEXT("Keep one link and its setup progress"),!SetupRead.IsError() && SetupRead.AtEnd() &&
            FinalFleet->RepairLinks.Num()==1 && FinalFleet->RepairLinks[0].SetupRemaining==2.f)) return false;
        FinalFleet->Simulate(8);
        FinalCombat.Step(FinalPC,.1f);
        TestTrue(TEXT("A repaired on loaded actors"),FinalCombat.Done(2) && !UOVLogisticsSubsystem::NeedsFieldRepair(FinalPC.Ships[0]));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignRepairReliefTest,"OrbitalVanguard.Campaign.Combat.RepairRelief",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignRepairReliefTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    PC.Campaign->Chapter = 5;
    PC.Campaign->Objective = 2;
    auto& C = PC.Campaign->Combat;
    auto* Logistics = Scene.World->GetSubsystem<UOVLogisticsSubsystem>();
    auto* Target = C.Spawn(PC,TEXT("frigate"),true,FVector::ZeroVector);
    auto* Empty = C.Spawn(PC,TEXT("repair"),true,FVector::ZeroVector);
    auto* Tender = C.Spawn(PC,TEXT("repair"),true,FVector::ZeroVector);
    if (!Target || !Empty || !Tender || !Logistics->SetDevMaterials(Empty,FVector::ZeroVector) ||
        !C.Start(PC,5,2)) return false;
    auto Clear = [&]()
    {
        C.Step(PC,5);
        Target->Systems->HullHP -= 100;
        for (int32 Wave = 0; Wave < 2; ++Wave)
        {
            for (AOVShip* Ship : PC.Ships)
                if (!Ship->bFriendly && !Ship->Systems->bWrecked) Ship->Systems->ForceWreckInstant();
            C.Step(PC,.1f);
        }
    };
    Clear();
    const int32 Original = PC.Ships.Num();
    if (!TestTrue(TEXT("Use stocked ship before relief"),C.Action(PC,TEXT("CampRepair")) &&
        Logistics->HasFieldRepairOrder(Tender,Target) && PC.Ships.Num()==Original)) return false;
    for (const auto& Room : Tender->Systems->Layout->Slots)
        if (Room.Facility == EOVFacilityType::Engine)
            Tender->Systems->DebugDestroySlot(Room.SlotId,EOVDamageCause::External);
    Tender->SetActorLocation(Target->GetActorLocation()+FVector(0,50000,0));
    C.Step(PC,.1f);
    if (!TestTrue(TEXT("Disable stranded order"),!Tender->Systems->CanMove() &&
        !Logistics->HasFieldRepairOrder(Tender,Target) && !C.Done(2))) return false;
    if (!TestTrue(TEXT("One standard relief tender"),C.Action(PC,TEXT("CampRepair")) &&
        PC.Ships.Num()==Original+1 && Logistics->HasFieldRepairOrder(PC.Ships.Last(),Target))) return false;
    TestTrue(TEXT("Repeated action is idempotent"),C.Action(PC,TEXT("CampRepair")) && PC.Ships.Num()==Original+1);
    PC.Ships.Last()->Systems->ForceWreckInstant();
    C.Step(PC,.1f);
    TestFalse(TEXT("No repeated grants on loss"),C.Action(PC,TEXT("CampRepair")));
    TestTrue(TEXT("Retry available"),C.bFailed && PC.Ships.Num()==Original+1);
    if (!TestTrue(TEXT("Rewind to pre-battle fleet"),C.Action(PC,TEXT("CampRetry")) &&
        !C.bFailed && PC.Ships.Num()==3 && Tender->Systems->CanMove())) return false;
    Clear();
    Tender->Systems->ForceWreckInstant();
    TestTrue(TEXT("New attempt gets a single fresh reinforcement"),C.Action(PC,TEXT("CampRepair")) &&
        PC.Ships.Num()==Original+1 && Logistics->HasFieldRepairOrder(PC.Ships.Last(),Target));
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
    bool bResumed=false;
    C.Action(PC,TEXT("CampOrbit"));
    PC.bSimulationPaused = false;
    for (int32 I=0; I<3600 && !C.Done(2) && !C.bFailed; ++I)
    {
        if (C.Done(0) && !C.bLaunched) C.Action(PC,TEXT("CampLaunch"));
        if (C.Done(1) && I%16==0 && C.Action(PC,TEXT("CampBoard")) && !bResumed)
        {
            for (const auto& Shuttle : PC.Transport->Shuttles)
                if (Shuttle.State==EOVShuttleState::Approaching && PC.Transport->SuspendShuttle(Shuttle.Ship.Get()))
                {
                    const auto Passengers=Shuttle.PassengerIds;
                    C.Step(PC,0);
                    TestTrue(TEXT("Recovery action visible"),C.Caption("CampBoard")==TEXT("접안 재개"));
                    bResumed=C.Action(PC,"CampBoard") && !Shuttle.bManualSuspended && Passengers==Shuttle.PassengerIds;
                    break;
                }
        }
        C.Step(PC,.25f);
        PC.Combat->Simulate(.25f);
    }
    TestTrue(TEXT("Safe orbit"),C.Done(0));
    TestTrue(TEXT("Wing and defenses · ") + C.Status(),C.Done(1));
    TestTrue(TEXT("Approach resumed with the original team"),bResumed);
    TestTrue(TEXT("Shuttle delivered"),C.bLanded);
    TestTrue(TEXT("Bridge secured · ") + C.Status(),C.Done(2));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignCapitalOrdersTest,"OrbitalVanguard.Campaign.Industry.CapitalOrders",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignCapitalOrdersTest::RunTest(const FString&)
{
    using OVBase::Kind;
    using OVBase::Technology;
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    Scene.World->AddController(&PC);
    PC.CalibrationScenario = 1;
    auto& Session = *PC.Campaign;
    Session.Mode = TEXT("CampaignSandbox");
    Session.Chapter = 9;
    auto& Industry = Session.Industry;
    if (!TestTrue(TEXT("Sandbox factory"),Industry.Initialize(PC,true))) return false;
    auto& Station = *Industry.Station;
    auto& Grid = Station.Build;
    const auto Order = [&]() { return Session.Action(PC,TEXT("Industry")); };
    const auto Initial = Industry.Stock();
    TestFalse(TEXT("Insufficient funds reject the proposed project"),Order());
    TestTrue(TEXT("No debit for a rejected project"),Industry.Stock()==Initial && Station.Science.IsEmpty());

    // Isolate industry from invasion AI. The home convoy and a secured Vega
    // mine supply the entire run on their normal clocks, with no free stock.
    auto& Map = Session.Map;
    Map.StartSandbox();
    Map.bDirector = false;
    auto& Mine = Map.Sites[FOVCampaignMap::Vega];
    Mine.bHostile = false;
    Mine.Post = FOVCampaignMap::EPost::Mine;
    Mine.bShuttle = true;
    const auto Advance = [&](float Seconds)
    {
        Station.AdvanceConstruction(Seconds);
        Map.CoreTier = Grid.CoreTier();
        Map.bTransportReady = Industry.HasTransport(PC);
        Map.Stock = Industry.Balance();
        Map.Advance(Seconds,9);
        Industry.ApplyDelta(Map.Stock-Industry.Balance());
    };
    Advance(Map.ShuttlePeriod(FOVCampaignMap::Vega));
    const auto Before = Industry.Stock();
    if (!TestTrue(TEXT("Begin engineering III"),Order())) return false;
    const int32 Tech = int32(Technology::EngineeringIII);
    TestFalse(TEXT("Reject duplicate pending research"),Order());
    TestTrue(TEXT("Exactly one research debit"),Station.Science.Num()==1 &&
        Industry.Stock()==Before-Station.ResearchPrice(Tech));
    Advance(Station.ResearchSeconds(Tech)-1);
    TestFalse(TEXT("Engineering not yet earned"),Grid.HasTechnology(Technology::EngineeringIII));
    Advance(1);
    TestTrue(TEXT("Engineering ready"),Grid.HasTechnology(Technology::EngineeringIII));

    for (int32 Minute=0; Minute<180 && (!Industry.HasCapitalYard() || !Industry.HasCapitalDock()); ++Minute)
    {
        Order();
        Advance(60);
    }
    if (!TestTrue(TEXT("Core IV with separate operational yard and 32-point dock · ") + Session.Message,
        Grid.CoreTier()==4 && Industry.HasCapitalYard() && Industry.HasCapitalDock())) return false;
    TestTrue(TEXT("Standard construction costs, lab research and ship budget"),
        Grid.Charges() && !Station.bUnlimitedConstruction && Grid.HasTechnology(Technology::HullSuperheavy) &&
        Grid.Capacity().Covers({28800,6000,800}));
    TestFalse(TEXT("Completed plan cannot charge again"),Order());

    int32 Yard = INDEX_NONE;
    for (int32 I=1; I<Station.ModuleCount(); ++I)
        if (Grid.Modules()[I].Type==Kind::YardSuperheavy) Yard=I;
    if (!TestTrue(TEXT("Order a dreadnought"),Station.OrderHull(Yard,TEXT("dreadnought")))) return false;
    auto& Hull = Station.Orders.Last();
    for (int32 Minute=0; Minute<90 && Hull.Phase!=EOVBayPhase::Ready; ++Minute) Advance(60);
    if (!TestTrue(TEXT("Dreadnought built · ")+Hull.Wait,Hull.Phase==EOVBayPhase::Ready)) return false;
    if (!TestTrue(TEXT("Release from shipyard"),Station.LaunchVessel(Hull.Id))) return false;
    for (int32 I=0; I<100 && Hull.Phase==EOVBayPhase::Departing; ++I) Advance(.25f);
    TestTrue(TEXT("Clear launch corridor · ")+Hull.Wait,Hull.Phase==EOVBayPhase::Field &&
        Hull.Ship.IsValid() && Hull.Ship->BaseVesselId==Hull.Id && !Hull.Ship->bUnderBaseControl);

    const OVBase::Module SupplyLink{Kind::Corridor,{-1,-4,0}};
    int32 Link = INDEX_NONE;
    for (int32 I=1; I<Station.ModuleCount(); ++I)
        if (Grid.Modules()[I].Origin==SupplyLink.Origin && Grid.Modules()[I].Type==SupplyLink.Type) Link=I;
    if (!TestTrue(TEXT("Sever the yard connection"),Link!=INDEX_NONE && Station.DemolishModule(Link))) return false;
    TestTrue(TEXT("Only the dock is online"),!Industry.HasCapitalYard() && Industry.HasCapitalDock());
    if (!TestTrue(TEXT("Rebuild supply link"),Station.ReservePlan({SupplyLink}))) return false;
    TestFalse(TEXT("Reservation is not yet a connection"),Industry.HasCapitalYard());
    Advance(15);
    TestTrue(TEXT("Restored terminals"),Industry.HasCapitalYard() && Industry.HasCapitalDock());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignOmegaIndustryTest,"OrbitalVanguard.Campaign.Industry.OmegaCore",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignOmegaIndustryTest::RunTest(const FString&)
{
    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    auto& Session = *PC.Campaign;
    Session.Mode = TEXT("ScenarioOmegaFinale");
    Session.Chapter = 9;
    Session.bStandalone = true;
    if (!TestTrue(TEXT("Standalone Omega base"),Session.Industry.Initialize(PC,true))) return false;
    Session.Industry.PromoteToTier3();
    TestEqual(TEXT("Omega starts and remains at Core IV"),Session.Industry.CoreTier(),4);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVGuidedIndustryResumeTest,"OrbitalVanguard.Campaign.Industry.GuidedHandover",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVGuidedIndustryResumeTest::RunTest(const FString&)
{
    using MapType = FOVCampaignMap;
    // Build the guided station rather than the sandbox layout. In particular
    // C08 inherits a level-I lab even though the core has reached tier III.
    TArray<uint8> Archive;
    {
        OVCampaignCombatTest::FScene Source;
        auto& PC = *Source.PC;
        Source.World->AddController(&PC);
        PC.CalibrationScenario = 1;
        auto& Session = *PC.Campaign;
        auto& Industry = Session.Industry;
        Session.Chapter = 2;
        if (!TestTrue(TEXT("Guided warehouse"),Industry.Initialize(PC,false) && Industry.Act(PC))) return false;
        Industry.Advance(PC,25);
        Session.Objective = 2;
        if (!TestTrue(TEXT("C02 chassis study"),Industry.Act(PC))) return false;
        Session.Chapter = 3;
        Session.Objective = 0;
        if (!TestTrue(TEXT("C03 upgrade"),Industry.Act(PC))) return false;
        Industry.Advance(PC,101);
        Session.Chapter = 5;
        if (!TestTrue(TEXT("C05 yard and escorts"),Industry.Act(PC))) return false;
        for (int32 I=0; I<800 && !Industry.Satisfied(5,0); ++I)
        {
            Industry.Advance(PC,.25f);
            PC.Combat->Simulate(.25f);
        }
        if (!TestTrue(TEXT("Commissioned escorts and transport"),Industry.Satisfied(5,0) && Industry.HasTransport(PC))) return false;
        Session.Chapter = 8;
        Session.Objective = 1;
        Session.bHandover = true;
        Industry.PromoteToTier3();
        Session.Map.StartSandbox();
        Session.Map.CoreTier = Industry.CoreTier();
        Session.Map.Stock = Industry.Balance();
        Session.Grants.Add(TEXT("CoreIII"));
        FMemoryWriter Writer(Archive,true);
        Session.Serialize(Writer,PC);
        if (!TestFalse(TEXT("C08 snapshot"),Writer.IsError())) return false;
    }

    OVCampaignCombatTest::FScene Scene;
    auto& PC = *Scene.PC;
    Scene.World->AddController(&PC);
    PC.CalibrationScenario = 1;
    auto& Session = *PC.Campaign;
    if (!TestTrue(TEXT("Resume C08 in a clean world"),Session.Begin(PC,TEXT("CampaignGuided"),&Archive))) return false;
    auto& Industry = Session.Industry;
    auto& Station = *Industry.Station;
    auto& Map = Session.Map;
    TestTrue(TEXT("Core and launched hulls retained"),Industry.CoreTier()==3 && Station.Orders.Num()==2);
    if (!TestTrue(TEXT("Choose the Vega route"),Map.Action(TEXT("MapLogistics"),Session.Chapter))) return false;

    // The tactical tests cover gate and sector liberation. Isolate this run
    // from raids, but keep the regular cost for the mine and its supply clock.
    Session.Chapter = 9;
    Session.Objective = 0;
    Map.bDirector = false;
    Map.BattleSector = MapType::Blockade;
    Map.ResolveBattle(true);
    Map.FleetSector = Map.BattleSector = MapType::Vega;
    Map.ResolveBattle(true);
    Industry.Advance(PC,.01f);
    const auto Trade = [&](float Seconds)
    {
        Map.Stock = Industry.Balance();
        Map.CoreTier = Industry.CoreTier();
        Map.bTransportReady = Industry.HasTransport(PC);
        Map.Advance(Seconds,9);
        Industry.ApplyDelta(Map.Stock-Industry.Balance());
        Station.AdvanceConstruction(Seconds);
    };
    Trade(90);
    const FVector Before = Map.Stock;
    const FName SelectVega(*FString::Printf(TEXT("MapSector%d"),MapType::Vega));
    if (!TestTrue(TEXT("Commission Vega resource post and convoy"),Map.Action(SelectVega,9) &&
        Map.Action(TEXT("MapMine"),9) && Map.Action(TEXT("MapShuttle"),9))) return false;
    Industry.ApplyDelta(Map.Stock-Before);
    for (int32 Minute=0; Minute<180 && (!Industry.HasCapitalYard() || !Industry.HasCapitalDock()); ++Minute)
    {
        Session.Action(PC,TEXT("Industry"));
        Trade(60);
    }
    if (!TestTrue(TEXT("Guided capital orders · ")+Session.Message,
        Industry.CoreTier()==4 && Industry.HasCapitalYard() && Industry.HasCapitalDock())) return false;
    if (!TestTrue(TEXT("Deploy the restored convoy escorts in Act IV"),
        Session.Combat.Start(PC,9,0,MapType::Helix) && Session.Combat.Action(PC,TEXT("CampEngage")))) return false;
    PC.bSimulationPaused = false;
    for (int32 I=0; I<20; ++I)
    {
        Session.Combat.Step(PC,.25f);
        PC.Combat->Simulate(.25f);
    }
    TestTrue(TEXT("Active tactical clock after industrial handover"),Session.Combat.bActive && !Session.Combat.bFailed);
    return true;
}
#endif
