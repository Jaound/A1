#include "OVCampaignCombatTestScene.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace OVCampaignBalance
{
    // The two mixed fleets swap only their capital hull. All use the live campaign loadout.
    struct FFleet
    {
        const TCHAR* Name;
        int32 Battleships, Carriers, Bastions, Vectors, Cruisers, Radars;
    };

    constexpr FFleet Fleets[] = {
        {TEXT("Line"),    2,0,0,0,0,0},
        {TEXT("Mixed"),   1,0,2,2,0,1},
        {TEXT("Screen"),  0,0,3,3,3,1},
        {TEXT("Strike"),  0,1,2,2,0,1}
    };
    constexpr int32 Budget = 50;
    constexpr int32 Sectors[] = {FOVCampaignMap::Blockade, FOVCampaignMap::Helix, FOVCampaignMap::NorthFort};

    bool Trial(FAutomationTestBase& Test, const FFleet& Fleet, int32 Sector, int32 Seed)
    {
        OVCampaignCombatTest::FScene Scene(Seed);
        auto& PC = *Scene.PC;
        auto& Session = *PC.Campaign;
        auto& Combat = Session.Combat;
        Session.Chapter = 9;
        Session.Map.FleetSector = Session.Map.BattleSector = Sector;
        Session.Map.bGuided = true;
        TArray<TPair<AOVShip*, int32>> Roster;
        int32 Total = 0;
        double FullHull = 0;
        const auto Add = [&](FName Hull, int32 Count)
        {
            FOVHullMetadata Meta;
            if (!OVCalibration::GetHullMetadata(Hull,Meta)) return false;
            for (int32 I=0; I<Count; ++I)
            {
                // Combat.Start assigns actual deployment positions and hostile waves.
                auto* Ship = Combat.Spawn(PC,Hull,true,FVector(-300000,Roster.Num()*30000,0));
                if (!Ship || !Ship->Systems) return false;
                Roster.Emplace(Ship,Meta.FleetCost);
                FullHull += Ship->Systems->MaxHullHP;
                Total += Meta.FleetCost;
            }
            return true;
        };
        if (!Test.TestTrue(TEXT("Commission calibrated campaign hulls"),
                Add(TEXT("battleship"),Fleet.Battleships) && Add(TEXT("carrier"),Fleet.Carriers) &&
                Add(TEXT("bastion"),Fleet.Bastions) && Add(TEXT("vector"),Fleet.Vectors) &&
                Add(TEXT("cruiser"),Fleet.Cruisers) && Add(TEXT("radar"),Fleet.Radars)) ||
            !Test.TestEqual(TEXT("Matched fleet cost"),Total,Budget) ||
            !Test.TestTrue(TEXT("Campaign encounter opened"),Combat.Start(PC,9,0,Sector)) ||
            !Test.TestTrue(TEXT("Automatic engagement ordered"),Combat.Action(PC,TEXT("CampEngage")))) return false;

        // Use the same director and fixed-step combat clock as the tactical game.
        // A new world per run prevents reinforcement, industry, and carry-over damage.
        constexpr float StepSeconds = .25f;
        constexpr int32 MaxSteps = int32(480 / StepSeconds);
        PC.bSimulationPaused = false;
        for (int32 Tick=0; Tick<MaxSteps; ++Tick)
        {
            Combat.Step(PC,StepSeconds);
            if (Combat.bFailed || Combat.bCleared) break;
            PC.bSimulationPaused = false; // Acknowledge orbit warnings.
            PC.Combat->Simulate(StepSeconds);
        }
        int32 Lost = 0, RemainingCost = 0;
        double Hull = 0;
        for (const auto& Entry : Roster)
        {
            AOVShip* Ship = Entry.Key;
            if (!IsValid(Ship) || !Ship->Systems->CanAct() || !Ship->bFriendly || PC.Combat->IsDeparted(Ship))
            {
                ++Lost;
                continue;
            }
            RemainingCost += Entry.Value;
            Hull += Ship->Systems->HullHP;
        }
        const TCHAR* Outcome = Combat.bFailed ? TEXT("loss") : Combat.bCleared ? TEXT("win") : TEXT("timeout");
        UE_LOG(LogTemp, Display, TEXT("OV_BALANCE sector=%d fleet=%s seed=%d result=%s seconds=%.2f ships=%d lost=%d cost=%d hullPct=%.2f shots=%d hits=%d"),
            Sector,Fleet.Name,Seed,Outcome,PC.Combat->GameTime,Roster.Num(),Lost,RemainingCost,
            100.*Hull/FullHull,PC.Combat->ShotCount,PC.Combat->HitCount);
        return Test.TestTrue(TEXT("Production weapons fired and hit"),PC.Combat->ShotCount>0 && PC.Combat->HitCount>0) &&
            Test.TestTrue(TEXT("Battle resolved within eight game minutes"),Combat.bCleared || Combat.bFailed);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignFleetBalanceTest,"OrbitalVanguard.Campaign.Combat.FleetBalance",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignFleetBalanceTest::RunTest(const FString&)
{
    using namespace OVCampaignBalance;
    // Default automation runs one encounter. Opt in to the paired matrix with
    // -OVBalanceSeeds=3, optionally split by -OVBalanceFleet=0..3 or -OVBalanceSector=13/27/38.
    int32 Count = 1, FirstSeed = 260112;
    const bool bSweep = FParse::Value(FCommandLine::Get(),TEXT("OVBalanceSeeds="),Count);
    int32 OnlyFleet = bSweep ? INDEX_NONE : 0;
    int32 OnlySector = bSweep ? INDEX_NONE : Sectors[0];
    FParse::Value(FCommandLine::Get(),TEXT("OVBalanceFleet="),OnlyFleet);
    FParse::Value(FCommandLine::Get(),TEXT("OVBalanceSector="),OnlySector);
    FParse::Value(FCommandLine::Get(),TEXT("OVBalanceFirstSeed="),FirstSeed);
    if (!TestTrue(TEXT("Safe seed range"),Count>=1 && Count<=32 && FirstSeed>=0 && FirstSeed<=MAX_int32-Count))
        return false;
    int32 Runs = 0;
    bool bPassed = true;
    for (int32 Sector : Sectors)
    {
        if (OnlySector!=INDEX_NONE && Sector!=OnlySector) continue;
        for (int32 I=0; I<int32(UE_ARRAY_COUNT(Fleets)); ++I)
        {
            if (OnlyFleet!=INDEX_NONE && OnlyFleet!=I) continue;
            for (int32 N=0; N<Count; ++N)
            {
                bPassed &= Trial(*this,Fleets[I],Sector,FirstSeed+N);
                ++Runs;
            }
        }
    }
    return TestTrue(TEXT("At least one matching campaign fleet and sector"),Runs>0) && bPassed;
}
#endif
