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
#endif
