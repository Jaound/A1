#pragma once

#include "CoreMinimal.h"

class AOVController;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;

/** Destination hulls use only the controller's transient presentation actor. */
struct FOVMoveGhosts
{
    void Update(AOVController& PC, bool bShow);
    void Clear();

private:
    struct FBatch
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
        TArray<FTransform> Transforms;
        int32 Count = 0;
        bool bChanged = false;
    };

    TMap<TWeakObjectPtr<UStaticMesh>, FBatch> Batches;
    TWeakObjectPtr<UMaterialInstanceDynamic> Hologram;
    bool bShown = false;
};
