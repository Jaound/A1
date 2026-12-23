#include "OVCampaignMap.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignNetworkTest,"OrbitalVanguard.Campaign.Atlas.Topology",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVCampaignNetworkTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap Map;
    int32 Nodes[6]{},Hazards[6]{},Gates[6]{},Edges=0;
    for (int32 A=0; A<40; ++A)
    {
        const auto& Location=FMap::Locations[A];
        ++Nodes[Location.System];
        if (Location.Environment) ++Hazards[Location.System];
        if (FMap::GatePeer(A)>=0)
        {
            ++Gates[Location.System];
            TestEqual(TEXT("paired FTL gates"),FMap::GatePeer(FMap::GatePeer(A)),A);
        }
        Map.Sites[A].bHostile=false;
        for (int32 B=A+1; B<40; ++B)
        {
            TestEqual(TEXT("undirected edge"),FMap::Linked(A,B),FMap::Linked(B,A));
            if (Location.System!=FMap::Locations[B].System && FMap::Linked(A,B)) ++Edges;
        }
    }
    TestEqual(TEXT("FTL lanes"),Edges,10);
    TestTrue(TEXT("diagonal approaches"),FMap::Linked(12,31) && FMap::Linked(18,24));
    for (int32 S=0; S<6; ++S)
    {
        TestEqual(TEXT("sector count"),Nodes[S],(S==0 || S==5)?6:7);
        TestEqual(TEXT("gate count"),Gates[S],(S==0 || S==5)?2:4);
        TestEqual(TEXT("hazards"),Hazards[S],S==0?1:2);
    }
    TArray<int32> Hops;
    for (int32 Target=1; Target<40; ++Target)
        TestTrue(TEXT("all sectors connected"),Map.Route(Target,9,Hops)>0 && !Hops.IsEmpty() && Hops.Last()==Target);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignPassageTest,"OrbitalVanguard.Campaign.Atlas.Passage",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVCampaignPassageTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap M;
    M.Stock=FVector(2000,450,0);
    M.CoreTier=2;
    TestTrue(TEXT("dispatch"),M.Action("MapSector1",3) && M.Action("MapGo",3));
    TestFalse(TEXT("arrive first"),M.Action("MapMine",3));
    M.Advance(0,3);
    TestEqual(TEXT("paused"),M.Remaining,30.f);
    M.Advance(15,3);
    TArray<uint8> Save;
    FMemoryWriter Writer(Save,true);
    M.Serialize(Writer);
    FMemoryReader Reader(Save,true);
    FMap Restored;
    Restored.Serialize(Reader);
    TestTrue(TEXT("load underway"),!Reader.IsError() && Reader.AtEnd() && Restored.IsValid());
    M=Restored;
    TestEqual(TEXT("remaining"),M.Remaining,15.f);
    M.Advance(15,3);
    TestTrue(TEXT("mine"),M.Action("MapMine",3) && M.bBeltResource && M.Owned()==1);
    TestEqual(TEXT("supply corridor"),M.LegTime(0,1),22.5f);
    M.bTransportReady=false;
    TestFalse(TEXT("requires a transport"),M.Action("MapShuttle",3));
    M.bTransportReady=true;
    TestTrue(TEXT("assign shuttle"),M.Action("MapShuttle",3));
    TestFalse(TEXT("duplicate shuttle"),M.Action("MapShuttle",3));
    const FVector Before=M.Stock;
    M.bTransportReady=false;
    M.Advance(80,3);
    M.bTransportReady=true;
    M.Advance(44,3);
    TestEqual(TEXT("no early resources"),M.Stock,Before);
    M.Advance(1,3);
    TestEqual(TEXT("first load"),M.Stock,Before+M.Cargo(1));
    TestTrue(TEXT("remote beacon"),M.Action("MapSector5",4) && M.Action("MapBeacon",4));
    TestTrue(TEXT("non-occupying scout"),M.bSouthBeacon && M.Owned()==1 && M.Sites[13].bSeen);
    TestTrue(TEXT("dispatch north"),M.Action("MapSector4",4) && M.Action("MapGo",4));
    M.Advance(30,4);
    TestTrue(TEXT("fort"),M.Action("MapFort",4) && M.Action("MapBlock",4) && M.Action("MapRail",4) && M.Action("MapFlak",4));
    TestTrue(TEXT("armed"),M.Owned()==2 && M.bNorthFortified && M.Action("MapHold",4));
    TestTrue(TEXT("first jump"),M.Action("MapSector9",5) && M.Action("MapGo",5));
    M.Advance(35,5);
    TestTrue(TEXT("cygnus"),M.bCygnusJump && M.FleetSector==9);
    TestTrue(TEXT("blocked run"),M.Action("MapSector13",6) && M.Action("MapGo",6));
    M.Advance(200,6);
    TestTrue(TEXT("safe stop"),M.bAutoPause && M.StoppedAtGate() && M.ReturnGate==5 && M.bInterdicted && FMap::SafeBoundaryMetres>1750);
    M.bAutoPause=false;
    TestFalse(TEXT("confirm warning first"),M.Action("MapRetreat",6));
    TestTrue(TEXT("charge"),M.Action("MapConfirm",6) && M.Action("MapRetreat",6));
    M.Advance(34,6);
    TestFalse(TEXT("still charging"),M.bRetreated);
    M.Advance(1,6);
    TestTrue(TEXT("retreat"),M.bRetreated && M.FleetSector==5);
    TestTrue(TEXT("Only training orders a beacon at the bypass"),M.Notice.Contains(TEXT("S2-G2")));
    TestTrue(TEXT("bypass"),M.Action("MapSector10",6) && M.Action("MapBeacon",6) && M.bBypassScouted);
    TestTrue(TEXT("singularity"),M.Action("MapSector7",7) && M.Action("MapGo",7));
    M.Advance(220,7);
    TestEqual(TEXT("arrived"),M.FleetSector,7);
    M.CoreTier=3;
    TestTrue(TEXT("handover"),M.Action("MapLogistics",8) && M.bDirector && M.bDirectiveChosen && M.IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignBreachTest,"OrbitalVanguard.Campaign.Atlas.AegisBreach",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVCampaignBreachTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    for (bool bFlank : {false,true})
    {
        FMap M;
        M.StartAegis();
        M.Stock=FVector(1000,300,0);
        TestTrue(TEXT("northern dock"),M.Sites[FMap::North].Count(FMap::EModule::Dock)==1);
        if (bFlank)
        {
            TestTrue(TEXT("start flanking"),M.Action("MapFlank",6));
            M.Advance(150,6);
            TestTrue(TEXT("northern arrival"),M.FleetSector==FMap::AegisNorth && M.bFlanked && M.SelectedSector==FMap::Blockade);
        }
        TestTrue(TEXT("approach"),M.Action("MapGo",6));
        M.Advance(35,6);
        TestTrue(TEXT("ambush"),M.bInterdicted && M.bAutoPause && M.bFlanked==bFlank && M.IsValid());
        M.bAutoPause=false;
        TestTrue(TEXT("confirm"),M.Action("MapConfirm",6));
        M.BattleSector=FMap::Blockade;
        M.ResolveBattle(true);
        TestFalse(TEXT("blockade lifted"),M.StoppedAtGate());
        TestTrue(TEXT("ore route"),M.Action("MapSector17",9) && M.Action("MapGo",9));
        M.Advance(60,9);
        TestTrue(TEXT("occupation"),M.FleetSector==17 && M.Action("MapMine",9) && M.Sites[17].Post==FMap::EPost::Mine && M.IsValid());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignFrontTest,"OrbitalVanguard.Campaign.Atlas.Front",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVCampaignFrontTest::RunTest(const FString&)
{
    FOVCampaignMap M;
    M.StartSandbox();
    M.Stock=FVector(10000,2000,500);
    M.CoreTier=4;
    TestTrue(TEXT("command"),M.Action("MapCommand",9) && M.Action("MapCommand",9) && M.Action("MapCommand",9));
    TestEqual(TEXT("expanded"),M.Limit(),12);
    TestTrue(TEXT("raid policy"),M.Action("MapHold",9));
    M.Advance(180,9);
    TestTrue(TEXT("target"),M.bAutoPause && M.RaidTarget==1);
    M.bAutoPause=false;
    const FVector Before=M.Stock;
    M.Advance(45,9);
    TestEqual(TEXT("cargo held"),M.Stock,Before);
    TestTrue(TEXT("escort"),M.Action("MapEscort",9));
    M.Advance(45,9);
    TestTrue(TEXT("escort partial"),M.Stock.X>Before.X && M.Stock.X<(Before.X+M.Cargo(1).X));
    M.Advance(30,9);
    TestTrue(TEXT("adjacent fortress repels raid"),M.Owned()==2 && M.RaidTarget==INDEX_NONE);
    M.bAutoPause=false;
    TestTrue(TEXT("cannot skip gate"),M.Action("MapSector34",9) && !M.Action("MapGo",9));
    M.FleetSector=26;
    TestTrue(TEXT("attack west"),M.Action("MapSector38",9) && M.Action("MapGo",9));
    M.Advance(35,9);
    M.bAutoPause=false;
    TestTrue(TEXT("gate combat"),M.Action("MapConfirm",9) && M.Action("MapAttack",9) && M.BattleSector==38);
    M.ResolveBattle(true);
    TestTrue(TEXT("continue"),!M.bVictory && M.Action("MapSector34",9) && M.Action("MapGo",9));
    M.Advance(30,9);
    M.bFinalUnlocked=false;
    TestTrue(TEXT("HQ access without attack"),M.FleetSector==34 && !M.Action("MapAttack",9) && M.BattleSector==INDEX_NONE);
    M.bFinalUnlocked=true;
    TestTrue(TEXT("actual battle needed"),!M.bVictory && M.Action("MapAttack",9) && M.BattleSector==34);
    M.ResolveBattle(true);
    TestTrue(TEXT("campaign won"),M.bVictory && M.IsValid());
    M.SelectedSector=40;
    TestFalse(TEXT("invalid save index"),M.IsValid());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisDefenseTest,"OrbitalVanguard.Campaign.Atlas.ConvoyAndLegacy",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOVSolarisDefenseTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap M;
    M.StartSandbox();
    M.Stock=FVector(5000,1000,0);
    M.FleetSector=M.SelectedSector=FMap::North;
    TestTrue(TEXT("Only guns cover the adjacent belt"),M.DefenseAt(FMap::Belt)==2);
    for (int32 N=0;N<2;++N)
        TestTrue(TEXT("Battery upgrade"),M.Action("MapUpgrade1",9) && M.Action("MapUpgrade2",9));
    M.RaidNumber=12;
    M.Advance(180,9);
    TestTrue(TEXT("Veteran gunners cover a full raid"),M.RaidTarget==FMap::Belt && M.DefenseAt(M.RaidTarget)==M.RaidStrength());
    M.bAutoPause=false;
    M.Advance(120,9);
    TestTrue(TEXT("Mine and transport preserved"),M.Sites[FMap::Belt].bShuttle && M.RaidTarget==INDEX_NONE);
    M.Sites[FMap::Flagship].bHostile=false;
    M.Sites[FMap::Flagship].Post=FMap::EPost::Mine;
    TArray<uint8> Legacy;
    FMemoryWriter Out(Legacy);
    M.Serialize(Out);
    FMap Read;
    FMemoryReader In(Legacy);
    Read.Serialize(In);
    Read.SerializeFront(In);
    TestTrue(TEXT("An old outpost is not a free flagship kill"),!In.IsError() &&
        Read.Sites[FMap::Flagship].Post==FMap::EPost::Mine && !Read.bFlagshipDown &&
        Read.Sites[FMap::Flagship].bHostile);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisBranchTest,"OrbitalVanguard.Campaign.Atlas.LateBranches",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisBranchTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap M;
    M.StartSandbox();
    M.bGuided=true;
    M.bFinalUnlocked=false;
    M.CoreTier=3;
    TestTrue(TEXT("choose bypass"),M.Action("MapBreakthrough",9) && M.FrontGoal()==FMap::AegisNorth);
    const float Blocked=M.ShuttlePeriod(17);
    M.FleetSector=FMap::Bypass;
    M.SelectedSector=FMap::AegisNorth;
    TestTrue(TEXT("dispatch"),M.Action("MapGo",9));
    M.Advance(35,9);
    TestTrue(TEXT("supply cut"),M.bFlanked && M.FrontGoal()==FMap::Blockade);
    M.SelectedSector=FMap::Blockade;
    TestTrue(TEXT("outflank"),M.Action("MapGo",9));
    M.Advance(30,9);
    TestTrue(TEXT("intercept and attack"),M.Action("MapConfirm",9) && M.Action("MapAttack",9));
    M.ResolveBattle(true);
    TestTrue(TEXT("restored direct trade"),M.ShuttlePeriod(17)<Blocked);
    TestTrue(TEXT("redirect to Helix"),M.Action("MapOffensive",9) && M.FrontGoal()==FMap::Helix);
    TestTrue(TEXT("redirect to Vega"),M.Action("MapLogistics",9) && M.FrontGoal()==FMap::Vega);
    TestTrue(TEXT("rich mine"),M.Cargo(FMap::Vega).Z>M.Cargo(FMap::Helix).Z);
    const float LongRoute=M.ShuttlePeriod(FMap::Vega);
    M.BattleSector=FMap::Helix;
    M.ResolveBattle(true);
    TestTrue(TEXT("shortened logistics"),M.ShuttlePeriod(FMap::Vega)<LongRoute);
    M.FleetSector=M.SelectedSector=FMap::SouthFort;
    TestFalse(TEXT("no gate attack while support network offline"),M.Action("MapAttack",9));
    M.bFinalUnlocked=true;
    M.SelectedSector=FMap::Omega;
    TestFalse(TEXT("cannot depart hostile gate for HQ"),M.Action("MapGo",9));
    M.SelectedSector=FMap::SouthFort;
    TestTrue(TEXT("southern siege"),M.Action("MapAttack",9));
    M.ResolveBattle(true);
    TestTrue(TEXT("single gate opens a route"),M.GateOpen() && !M.Pincer());
    FMap Sandbox=M;
    Sandbox.bGuided=false;
    TestFalse(TEXT("sandbox has no surrender order"),Sandbox.Action("MapHunt",9));
    TestTrue(TEXT("pursuit"),M.Action("MapHunt",9) && M.FrontGoal()==FMap::Vega);
    for (FMap* Run : {&M,&Sandbox})
    {
        Run->BattleSector=FMap::Vega;
        Run->ResolveBattle(true);
        if (Run->bGuided)
        {
            TArray<int32> Hops;
            TestTrue(TEXT("South only: the shipyard is blocked by Krell"),Run->Route(FMap::Shipyard,9,Hops)==0);
            TestTrue(TEXT("Follow the open rim to Krell"),Run->FrontGoal()==FMap::Flagship && Run->Route(Run->FrontGoal(),9,Hops)>0);
            Run->FleetSector=FMap::Flagship;
        }
        Run->BattleSector=FMap::Flagship;
        Run->ResolveBattle(true);
        TestTrue(TEXT("Krell alone insufficient"),Run->bFlagshipDown && !Run->bVictory);
        if (Run->bGuided) TestEqual(TEXT("Shipyard follows Krell"),Run->FrontGoal(),FMap::Shipyard);
        Run->BattleSector=FMap::Shipyard;
        Run->ResolveBattle(true);
        TestEqual(TEXT("guided capitulation only"),Run->bVictory,Run->bGuided);
        TestEqual(TEXT("alternative ending"),Run->bAlternativeVictory,Run->bGuided);
        TestTrue(TEXT("HQ remains intact"),Run->Sites[FMap::Omega].bHostile);
    }
    Sandbox.BattleSector=FMap::Omega;
    Sandbox.ResolveBattle(true);
    TestTrue(TEXT("sandbox must take HQ"),Sandbox.bVictory && !Sandbox.bAlternativeVictory);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisDiversionTest,"OrbitalVanguard.Campaign.Atlas.DiversionAndSupply",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisDiversionTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap M;
    M.StartSandbox();
    M.CoreTier=3;
    M.bFinalUnlocked=false;
    M.Stock=FVector(1000,200,0);
    M.RaidSeconds=900;
    M.FleetSector=7;
    TestTrue(TEXT("Cygnus handover still targets the northern gate"),
        M.Action("MapBreakthrough",9) && M.SelectedSector==FMap::AegisNorth);
    TestTrue(TEXT("First liberate Vega"),M.Action("MapLogistics",9) && M.Action("MapGo",9));
    M.Advance(180,9);
    if (!TestTrue(TEXT("Vega battle"),M.FleetSector==FMap::Vega && M.Action("MapAttack",9))) return false;
    M.ResolveBattle(true);
    M.bAutoPause=false;
    TestTrue(TEXT("Redirect via Cygnus rather than entering Aegis from Vega"),
        M.Action("MapBreakthrough",9) && M.SelectedSector==FMap::Bypass && M.Action("MapGo",9));
    M.Advance(180,9);
    TestTrue(TEXT("The next hop crosses the supply line"),M.FleetSector==FMap::Bypass && !M.bFlanked &&
        M.FrontGoal()==FMap::AegisNorth && M.SelectedSector==FMap::AegisNorth && M.Action("MapGo",9));
    M.Advance(35,9);
    TestTrue(TEXT("Cut reinforcements and target the blockade"),M.bFlanked && M.SelectedSector==FMap::Blockade &&
        M.FrontGoal()==FMap::Blockade && M.Action("MapGo",9));
    M.Advance(30,9);
    if (!TestTrue(TEXT("Attack the blockade"),M.Action("MapConfirm",9) && M.Action("MapAttack",9))) return false;
    M.ResolveBattle(true);
    M.bAutoPause=false;
    TestTrue(TEXT("Return to the liberated ore field"),M.SelectedSector==FMap::Vega && M.Action("MapGo",9));
    M.Advance(180,9);
    TestTrue(TEXT("Foundation still needs specialization"),M.Action("MapPost",9) && M.FrontGoal()==FMap::Vega);
    TestTrue(TEXT("Mine still needs transport"),M.Action("MapMine",9) && M.FrontGoal()==FMap::Vega);
    TestTrue(TEXT("Operating supply frees the industrial objective"),M.Action("MapShuttle",9) &&
        M.FrontGoal()==FMap::Home && M.IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisWingsTest,"OrbitalVanguard.Campaign.Atlas.WingHandoff",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisWingsTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap M;
    M.StartSandbox();
    M.StartOmega();
    TestTrue(TEXT("two rally points"),M.FleetSector==25 && M.ReserveSector==32);
    TestTrue(TEXT("choose south"),M.Action("MapSouthWing",9) && M.FrontGoal()==39);
    TestTrue(TEXT("coordinated departure"),M.Action("MapPincer",9) && M.Destination==38);
    TestFalse(TEXT("cannot swap in transit"),M.Action("MapSouthWing",9));
    TestFalse(TEXT("no partial joint orders"),M.Action("MapStop",9));
    M.Advance(65,9);
    TestTrue(TEXT("both lines intercepted"),M.StoppedAtGate() && M.FleetSector==38 && M.ReserveSector==39);
    TestTrue(TEXT("north combat"),M.Action("MapConfirm",9) && M.Action("MapAttack",9));
    M.ResolveBattle(true);
    TestTrue(TEXT("south now pending"),M.StoppedAtGate() && M.FleetSector==39 && M.bSouthWing && M.IsValid());
    TArray<uint8> Save;
    FMemoryWriter Out(Save);
    M.Serialize(Out);
    M.SerializeFront(Out);
    FMemoryReader In(Save);
    FMap Read;
    Read.bTwoWings=true;
    Read.Serialize(In);
    Read.SerializeFront(In);
    TestTrue(TEXT("handoff restored"),!In.IsError() && In.AtEnd() && Read.bJointAdvance &&
        Read.bSouthWing && Read.FleetSector==39 && Read.ReserveSector==38);
    TestTrue(TEXT("south combat"),Read.Action("MapConfirm",9) && Read.Action("MapAttack",9));
    Read.ResolveBattle(true);
    TestTrue(TEXT("pincer ready"),Read.Pincer() && Read.FrontGoal()==FMap::Omega && !Read.bJointAdvance);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisWingRetreatTest,"OrbitalVanguard.Campaign.Atlas.SplitRetreat",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisWingRetreatTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap M;
    auto Reload=[&M]()
    {
        TArray<uint8> Save;
        FMemoryWriter Out(Save);
        M.Serialize(Out);
        M.SerializeFront(Out);
        FMemoryReader In(Save);
        FMap Read;
        Read.bTwoWings=true;
        Read.Serialize(In);
        Read.SerializeFront(In);
        if (Out.IsError() || In.IsError() || !In.AtEnd() || !Read.IsValid()) return false;
        M=Read;
        return true;
    };
    M.StartSandbox();
    M.StartOmega();
    TestTrue(TEXT("Joint jump"),M.Action("MapPincer",9));
    M.Advance(65,9);
    M.bAutoPause=false;
    TestTrue(TEXT("Withdraw north only"),M.Action("MapConfirm",9) && M.Action("MapRetreat",9));
    M.Advance(35,9);
    TestTrue(TEXT("South is still pending after reload"),M.ReserveSector==FMap::SouthFort &&
        !M.StoppedAtGate() && !M.Notice.Contains(TEXT("비콘")) && Reload());
    TestTrue(TEXT("South requires its own confirmation"),M.Action("MapSouthWing",9) && M.StoppedAtGate() &&
        M.ReturnGate==FMap::GatePeer(FMap::SouthFort) && M.bAutoPause && !M.bAcknowledged);
    M.bAutoPause=false;
    TestTrue(TEXT("Pending warning survives reload"),Reload() && !M.Action("MapAttack",9) && !M.Action("MapRetreat",9));
    // A pre-fix save written after switching to the reserve had no return gate.
    M.ReturnGate=INDEX_NONE;
    M.bAcknowledged=true;
    TestTrue(TEXT("Legacy pending wing restored"),Reload() && M.StoppedAtGate() && !M.bAcknowledged);
    M.bAutoPause=false;
    TestTrue(TEXT("Confirmed wing remains confirmed"),M.Action("MapConfirm",9) && Reload() && M.bAcknowledged);
    TestTrue(TEXT("South can also withdraw"),M.Action("MapRetreat",9) && Reload() && M.bRetreating);
    M.Advance(35,9);
    TestTrue(TEXT("Both wings out of danger"),M.FleetSector==FMap::GatePeer(FMap::SouthFort) &&
        !M.StoppedAtGate() && !M.Notice.Contains(TEXT("비콘")) && M.IsValid());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisJointOutcomeTest,"OrbitalVanguard.Campaign.Atlas.JointOutcome",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisJointOutcomeTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    FMap M;
    M.StartOmega();
    TestTrue(TEXT("Coordinated jump"),M.Action("MapPincer",9));
    M.Advance(M.JointTravelTime(),9);
    TestTrue(TEXT("Both fronts intercepted"),M.JointFronts() && M.StoppedAtGate());
    M.ResolveJointBattle(true,true);
    TestFalse(TEXT("Cannot resolve before combat starts"),M.GateOpen());
    M.bAutoPause=false;
    TestTrue(TEXT("One acknowledgement commits both fronts"),M.Action("MapConfirm",9) &&
        M.Action("MapSector39",9) && M.Action("MapAttack",9) && M.BattleSector==FMap::NorthFort);
    for (bool bNorth : {false,true})
    for (bool bSouth : {false,true})
    {
        FMap Outcome=M;
        Outcome.ResolveJointBattle(bNorth,bSouth);
        Outcome.ResolveJointBattle(!bNorth,!bSouth);
        TestTrue(TEXT("Only cleared fortresses fall once"),Outcome.Sites[FMap::NorthFort].bHostile!=bNorth &&
            Outcome.Sites[FMap::SouthFort].bHostile!=bSouth && Outcome.Pincer()==(bNorth && bSouth));
        TestTrue(TEXT("No stale combat or interception"),Outcome.IsValid() && !Outcome.bJointAdvance &&
            Outcome.BattleSector==INDEX_NONE && !Outcome.StoppedAtGate() && !Outcome.InTransit());
        const int32 Lead=bNorth ? FMap::NorthFort : bSouth ? FMap::SouthFort : FMap::VegaStaging;
        const int32 Other=bNorth && bSouth ? FMap::SouthFort : bSouth ? FMap::VegaStaging : FMap::HelixStaging;
        TestTrue(TEXT("Choose a successful wing for the next operation"),
            Outcome.FleetSector==Lead && Outcome.ReserveSector==Other && Outcome.bSouthWing==(!bNorth && bSouth));
        if (bNorth || bSouth)
            TestTrue(TEXT("Victorious wing can move on"),Outcome.FrontGoal()==FMap::Omega && Outcome.Action("MapGo",9));
        else TestTrue(TEXT("Failed wings may try again"),Outcome.Action("MapPincer",9));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVSolarisGuidedPincerTest,"OrbitalVanguard.Campaign.Atlas.GuidedPincer",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVSolarisGuidedPincerTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    auto Reload=[](FMap& M,bool bGuided=true)
    {
        TArray<uint8> Save;
        FMemoryWriter Out(Save);
        M.Serialize(Out);
        M.SerializeFront(Out);
        FMemoryReader In(Save);
        FMap Read;
        Read.bGuided=bGuided;
        Read.Serialize(In);
        Read.SerializeFront(In);
        if (Out.IsError() || In.IsError() || !In.AtEnd() || !Read.IsValid()) return false;
        M=Read;
        return true;
    };
    FMap Start;
    Start.StartSandbox();
    Start.bGuided=true;
    Start.bFinalUnlocked=false;
    Start.CoreTier=4;
    Start.FleetSector=FMap::VegaStaging;
    Start.Sites[FMap::Blockade].bHostile=false;
    Start.Sites[FMap::Vega].bHostile=false;
    TestFalse(TEXT("No pincer without clearance"),Start.Action("MapPincer",9));
    Start.bFinalUnlocked=true;
    TestFalse(TEXT("Both industrial hubs required"),Start.Action("MapPincer",9));
    Start.Sites[FMap::Helix].bHostile=false;
    Start.RaidTarget=FMap::GatePeer(FMap::SouthFort);
    TestFalse(TEXT("Threat at either approach blocks the order"),Start.Action("MapPincer",9));
    Start.RaidTarget=INDEX_NONE;
    Start.FleetSector=FMap::Home;
    TestFalse(TEXT("No instant staging from home"),Start.Action("MapPincer",9));
    for (const int32 From : {FMap::VegaStaging,FMap::HelixStaging})
    {
        FMap M=Start;
        M.FleetSector=From;
        M.SlowestSpeed=50.f;
        TestTrue(TEXT("Deploy from either rally point"),M.Action("MapPincer",9) && M.JointTravelTime()==130.f);
        M.Advance(34.f,9);
        TestTrue(TEXT("Actual FTL split"),M.FleetSector==From && M.ReserveSector==From &&
            M.Remaining==1.f && Reload(M));
        TestFalse(TEXT("Free campaign rejects split save"),Reload(M,false));
        M.Advance(1.f,9);
        TestTrue(TEXT("Parallel approach after rendezvous"),M.FleetSector==FMap::VegaStaging &&
            M.ReserveSector==FMap::HelixStaging && M.Remaining==60.f && Reload(M));
        M.Advance(60.f,9);
        TestTrue(TEXT("Both wings reach their jump gates"),M.FleetSector==FMap::GatePeer(FMap::NorthFort) &&
            M.ReserveSector==FMap::GatePeer(FMap::SouthFort) && M.Remaining==35.f && Reload(M));
        M.Advance(35.f,9);
        M.bAutoPause=false;
        TestTrue(TEXT("Both gates pause together"),M.JointFronts() && M.StoppedAtGate() && Reload(M));
        TestFalse(TEXT("No attack without confirmation"),M.Action("MapAttack",9));
        TestTrue(TEXT("Confirm joint interception"),M.Action("MapConfirm",9));
        FMap Retreat=M;
        TestTrue(TEXT("Full withdrawal starts"),Retreat.Action("MapRetreat",9) && Reload(Retreat));
        Retreat.Advance(35.f,9);
        TestTrue(TEXT("Approach legs are charged on return"),Retreat.Remaining==60.f && Reload(Retreat));
        Retreat.Advance(60.f,9);
        TestTrue(TEXT("Reunion requires final inter-system leg"),Retreat.Remaining==35.f && Reload(Retreat));
        Retreat.Advance(35.f,9);
        TestTrue(TEXT("Regular orders restored after withdrawal"),!Retreat.InTransit() && !Retreat.bJointAdvance &&
            !Retreat.StoppedAtGate() && Retreat.FleetSector==FMap::VegaStaging && Retreat.Action("MapPincer",9));
        TestTrue(TEXT("Dual assault persists in guided save"),M.Action("MapAttack",9) && Reload(M) &&
            M.JointFronts() && M.BattleSector==FMap::NorthFort && !M.bTwoWings);
        M.ResolveJointBattle(false,true);
        TestTrue(TEXT("Guided survivors enter through south"),M.FleetSector==FMap::SouthFort && !M.bSouthWing &&
            M.GateOpen() && !M.Pincer() && M.Action("MapGo",9));
    }
    return true;
}
#endif
