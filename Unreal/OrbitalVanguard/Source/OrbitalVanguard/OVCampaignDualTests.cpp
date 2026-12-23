#include "OVCampaignCombatTestScene.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignJointCombatTest,"OrbitalVanguard.Campaign.Combat.JointFronts",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOVCampaignJointCombatTest::RunTest(const FString&)
{
    using FMap=FOVCampaignMap;
    OVCampaignCombatTest::FScene Scene;
    auto& PC=*Scene.PC;
    auto& Map=PC.Campaign->Map;
    auto& Combat=PC.Campaign->Combat;
    PC.Campaign->Chapter=9;
    Map.StartSandbox();
    Map.bGuided=true;
    Map.CoreTier=4;
    Map.bFinalUnlocked=true;
    Map.Sites[FMap::Blockade].bHostile=Map.Sites[FMap::Vega].bHostile=Map.Sites[FMap::Helix].bHostile=false;
    Map.FleetSector=FMap::VegaStaging;
    AOVShip* A=Combat.Spawn(PC,"battleship",true,FVector(-10000,-10000,0));
    if (!TestNotNull(TEXT("First hull"),A)) return false;
    TestFalse(TEXT("One hull cannot form two wings"),Combat.CanSplitWings(PC));
    AOVShip* B=Combat.Spawn(PC,"battleship",true,FVector(-10000,10000,0));
    if (!TestTrue(TEXT("Joint departure"),B && Combat.CanSplitWings(PC) && Map.Action("MapPincer",9))) return false;
    Map.Advance(Map.JointTravelTime(),9);
    Map.bAutoPause=false;
    if (!TestTrue(TEXT("Commit both fronts together"),Map.Action("MapConfirm",9) && Map.Action("MapAttack",9) &&
        Combat.Start(PC,9,0,Map.BattleSector) && Combat.bDualFront && PC.bSimulationPaused)) return false;

    AOVShip* North=A->TacticalWing<0 ? A : B;
    AOVShip* South=North==A ? B : A;
    AOVShip *NorthFort=nullptr,*SouthFort=nullptr;
    for (AOVShip* Ship:PC.Ships)
        if (IsValid(Ship) && !Ship->bFriendly && Ship->HullDefinitionId=="bastion")
            (Ship->TacticalWing<0 ? NorthFort : SouthFort)=Ship;
    if (!TestTrue(TEXT("A real hull and fortress per front"),NorthFort && SouthFort &&
        North->TacticalWing==-1 && South->TacticalWing==1)) return false;
    TestTrue(TEXT("Local target accepted"),PC.Combat->SetTarget(North,NorthFort));
    TestFalse(TEXT("Cross-front target rejected"),PC.Combat->SetTarget(North,SouthFort));
    TestTrue(TEXT("Existing order preserved"),North->AttackTarget==NorthFort);
    PC.SelectShipFromUser(North,false);
    PC.SetTarget(SouthFort);
    TestTrue(TEXT("Wrong gate gives feedback without replacing the order"),
        PC.LastAction.Contains(TEXT("다른 관문")) && North->AttackTarget==NorthFort);
    North->SetDestination(SouthFort->GetActorLocation());
    TestFalse(TEXT("Cannot cross into other battle"),North->bHasDestination);
    TestTrue(TEXT("Both wings receive local orders while paused"),Combat.Action(PC,"CampEngage") &&
        North->bHasDestination && South->bHasDestination && North->Destination.Y<0 && South->Destination.Y>0);
    TestTrue(TEXT("Focus changes do not cancel orders"),Combat.Action(PC,"CampSouth") && PC.CameraFocus.Y>0 &&
        Combat.Action(PC,"CampNorth") && PC.CameraFocus.Y<0 && North->bHasDestination && South->bHasDestination);

    // Inject one loss at a time so these checks do not rely on hit rolls.
    PC.bSimulationPaused=false;
    NorthFort->Systems->ForceWreckInstant();
    Combat.Step(PC,.1f);
    TestTrue(TEXT("One victory cannot commit a joint result"),Combat.NorthWon() && !Combat.SouthWon() &&
        !Combat.Done(0) && !Combat.bFailed && !Map.GateOpen());
    TestTrue(TEXT("Only the unfinished wing can resume"),Combat.Action(PC,"CampEngage") &&
        !North->IsMovementAutomatic() && South->IsMovementAutomatic());
    TArray<uint8> Saved;
    FMemoryWriter Writer(Saved,true);
    Combat.Serialize(Writer,PC);
    Combat.SerializeFronts(Writer,PC);
    if (!TestFalse(TEXT("Save half-resolved siege"),Writer.IsError())) return false;
    {
        OVCampaignCombatTest::FScene Copy;
        auto& Loaded=*Copy.PC;
        Loaded.Campaign->Map=Map;
        auto& Restored=Loaded.Campaign->Combat;
        FMemoryReader Reader(Saved,true);
        Restored.Serialize(Reader,Loaded);
        Restored.SerializeFronts(Reader,Loaded);
        if (!TestTrue(TEXT("Restore both sides by ID"),!Reader.IsError() && Reader.AtEnd() &&
            Restored.bDualFront && Restored.NorthWon() && !Restored.SouthWon() && !Restored.Done(0))) return false;
        int32 Stationary=0;
        for (AOVShip* Ship:Loaded.Ships)
            if (Ship->BaseVesselId==NorthFort->BaseVesselId || Ship->BaseVesselId==SouthFort->BaseVesselId)
            {
                if (Ship->MoveSpeed==0) ++Stationary;
                if (Ship->TacticalWing<0) TestEqual(TEXT("North fire orders restored"),Ship->IsAttackAutomatic(),NorthFort->IsAttackAutomatic());
            }
        TestEqual(TEXT("Neither fortress can sail on load"),Stationary,2);
    }
    SouthFort->Systems->bNeutral=true; // An untargetable, deserted fort cannot block the objective.
    Combat.Step(PC,.1f);
    TestTrue(TEXT("Both objectives resolved"),Combat.Done(0) && Combat.NorthWon() && Combat.SouthWon());
    Map.ResolveJointBattle(Combat.NorthWon(),Combat.SouthWon());
    Combat.End(PC);
    TestTrue(TEXT("Fleet reunited after both gates"),Map.Pincer() && !Combat.bDualFront && !Combat.bActive &&
        !North->TacticalWing && !South->TacticalWing);
    return true;
}
#endif
