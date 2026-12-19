#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

struct FOVAtlasArtwork
{
    // Render original, seeded planetary plates once; no disk IO or uncooked dependencies.
    struct FPlate
    {
        TStrongObjectPtr<UTexture2D> Texture;
        FSlateBrush Brush;
        void Upload(int32 Width, int32 Height, const TArray<FColor>& Pixels);
    };
    FPlate Sky, World[6], Flare, Shadow;
    FOVAtlasArtwork();
};
