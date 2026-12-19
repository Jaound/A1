#include "OVMoveGhosts.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "OVController.h"
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVMoveGhostTest, "OrbitalVanguard.Controls.MoveGhostDestinations",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOVMoveGhostTest::RunTest(const FString&)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!World) return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    auto* PC = World->SpawnActor<AOVController>();
    auto* Owner = World->SpawnActor<AActor>();
    auto* Lead = World->SpawnActor<AOVShip>();
    auto* Wing = World->SpawnActor<AOVShip>();
    if (!PC || !Owner || !Lead || !Wing) return false;
    Owner->SetRootComponent(NewObject<USceneComponent>(Owner));
    Owner->GetRootComponent()->RegisterComponent();
    PC->AircraftPresentationActor = Owner;
    PC->CalibrationScenario = 1;
    PC->Selected = Lead;
    PC->Selection = {Lead, Wing};
    PC->Ships = PC->Selection;
    for (AOVShip* Ship : PC->Ships)
    {
        Ship->Systems->Initialize(UShipLayoutDataAsset::MakeTestLayout(Ship, 3));
        Ship->ApplyPresentationHull(TEXT("vector"));
    }
    Wing->SetActorLocation(FVector(400, 8000, 2000));
    Wing->SetActorScale3D(FVector(1.5));
    PC->Preview = FVector(0, 0, 4000);

    FOVMoveGhosts Ghosts;
    Ghosts.Update(*PC, true);
    auto* Batch = Owner->FindComponentByClass<UInstancedStaticMeshComponent>();
    if (!TestNotNull(TEXT("Preview batch"), Batch)) return false;
    TestTrue(TEXT("Original hull"), Batch->GetStaticMesh() == Lead->Hull->GetStaticMesh());
    TestEqual(TEXT("Two ships share a batch"), Batch->GetInstanceCount(), 2);
    TestTrue(TEXT("No collision or overlaps"), Batch->GetCollisionEnabled() == ECollisionEnabled::NoCollision && !Batch->GetGenerateOverlapEvents());
    TestTrue(TEXT("Translucent material"), Batch->GetMaterial(0) && Batch->GetMaterial(0)->GetBlendMode() == BLEND_Translucent);
    TestFalse(TEXT("Preview issues no commands"), Lead->bHasDestination || Wing->bHasDestination);
    auto CheckLocation = [&](int32 Index, AOVShip* Ship)
    {
        FTransform Transform;
        if (!TestTrue(TEXT("Visible hull"), Batch->GetInstanceTransform(Index, Transform, true))) return;
        const FVector Centre = Transform.TransformPosition(Batch->GetStaticMesh()->GetBounds().Origin);
        TestTrue(TEXT("Hull centre follows command including formation offset"), Centre.Equals(PC->MoveDestinationFor(Ship), .1));
    };
    CheckLocation(0, Lead);
    CheckLocation(1, Wing);
    PC->Preview = FVector(5000, -12000, -2400);
    Ghosts.Update(*PC, true);
    CheckLocation(1, Wing);
    Wing->bFTLCharging = true;
    Ghosts.Update(*PC, true);
    TestEqual(TEXT("Unmovable ship removed"), Batch->GetInstanceCount(), 1);
    Ghosts.Update(*PC, false);
    TestEqual(TEXT("Cancel removes visible ghosts"), Batch->GetInstanceCount(), 0);
    Ghosts.Update(*PC, true);
    TestEqual(TEXT("Reuse component for next order"), Batch->GetInstanceCount(), 1);
    Ghosts.Clear();
    TestNull(TEXT("Presentation cleaned up"), Owner->FindComponentByClass<UInstancedStaticMeshComponent>());
    return true;
}
#endif
