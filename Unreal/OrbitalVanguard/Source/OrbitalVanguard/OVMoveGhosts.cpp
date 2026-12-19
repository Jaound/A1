#include "OVMoveGhosts.h"
#include "OVController.h"
#include "OVShip.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace OVMovePreview
{
    static UInstancedStaticMeshComponent* CreateBatch(AActor& Owner, UStaticMesh& Hull, UMaterialInstanceDynamic& Material)
    {
        auto* Part = NewObject<UInstancedStaticMeshComponent>(&Owner, NAME_None, RF_Transient);
        Owner.AddInstanceComponent(Part);
        Part->SetupAttachment(Owner.GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetVisibleInRayTracing(false);
        Part->SetHiddenInSceneCapture(true);
        Part->bVisibleInReflectionCaptures = false;
        Part->bDisallowNanite = true; // The translucent outline uses the mesh's raster fallback.
        Part->SetStaticMesh(&Hull);
        for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
            Part->SetMaterial(Slot, &Material);
        Part->RegisterComponent();
        return Part;
    }

    static FTransform AtDestination(const AOVShip& Ship, const FVector& Destination)
    {
        // Preserve the imported hull's pivot offset, reversed bow and per-class scale.
        const FTransform Local = Ship.Hull->GetComponentTransform().GetRelativeTransform(Ship.GetActorTransform());
        FTransform Pose = Ship.GetActorTransform();
        const FVector Delta = Destination - Pose.GetLocation();
        if (Ship.bManualAttitude) Pose.SetRotation(Ship.ManualAttitude.Quaternion());
        else if (Delta.SizeSquared() > FMath::Square(Ship.ArrivalRadius))
            Pose.SetRotation(Delta.ToOrientationQuat());
        Pose.SetLocation(Destination);
        return Local * Pose;
    }
}

void FOVMoveGhosts::Update(AOVController& PC, bool bShow)
{
    AActor* Owner = PC.AircraftPresentationActor;
    if (!IsValid(Owner) || !IsValid(PC.Selected) || PC.Selection.IsEmpty())
    {
        if (!Batches.IsEmpty()) Clear();
        return;
    }
    if (!bShow && !bShown) return;
    bShown = bShow;
    if (!bShow)
    {
        // Keep components for repeated orders, but remove all visible instances immediately.
        for (auto& Pair : Batches)
        {
            auto* Part = Pair.Value.Mesh.Get();
            if (Part && Part->GetInstanceCount()) Part->ClearInstances();
        }
        return;
    }

    if (!Hologram.IsValid())
    {
        auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Presentation/Effects/M_ShieldBubble.M_ShieldBubble"));
        auto* Tint = Base ? UMaterialInstanceDynamic::Create(Base, Owner) : nullptr;
        if (!Tint) return;
        Tint->SetVectorParameterValue(TEXT("ShieldColor"), FLinearColor(.11f, 1.f, .76f));
        Tint->SetScalarParameterValue(TEXT("ShieldAlpha"), .36f);
        Hologram = Tint;
    }

    for (auto& Pair : Batches) Pair.Value.Count = 0;
    for (const AOVShip* Ship : PC.Selection)
    {
        if (!PC.CanIssueMove(Ship) || !IsValid(Ship->Hull)) continue;
        UStaticMesh* Hull = Ship->Hull->GetStaticMesh();
        if (!IsValid(Hull)) continue;
        FBatch& Batch = Batches.FindOrAdd(Hull);
        if (!Batch.Mesh.IsValid())
            Batch.Mesh = OVMovePreview::CreateBatch(*Owner, *Hull, *Hologram.Get());
        const FTransform Target = OVMovePreview::AtDestination(*Ship, PC.MoveDestinationFor(Ship));
        if (Batch.Count == Batch.Transforms.Num()) Batch.Transforms.Add(Target);
        else if (!Batch.Transforms[Batch.Count].Equals(Target))
        {
            Batch.Transforms[Batch.Count] = Target;
            Batch.bChanged = true;
        }
        ++Batch.Count;
    }

    for (auto& Pair : Batches)
    {
        FBatch& Batch = Pair.Value;
        auto* Part = Batch.Mesh.Get();
        if (!Part) continue;
        if (Batch.Count != Part->GetInstanceCount())
        {
            Batch.Transforms.SetNum(Batch.Count, EAllowShrinking::No);
            Part->ClearInstances();
            if (Batch.Count) Part->AddInstances(Batch.Transforms, false, true, false);
        }
        else if (Batch.Count && Batch.bChanged)
        {
            Part->BatchUpdateInstancesTransforms(0, Batch.Transforms, true, true, true);
        }
        Batch.bChanged = false;
    }
}

void FOVMoveGhosts::Clear()
{
    for (auto& Pair : Batches)
        if (auto* Part = Pair.Value.Mesh.Get()) Part->DestroyComponent();
    Batches.Reset();
    Hologram.Reset();
    bShown = false;
}
