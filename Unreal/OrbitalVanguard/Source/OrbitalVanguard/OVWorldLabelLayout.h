#pragma once

#include "CoreMinimal.h"

// All positions and extents are logical Canvas coordinates. Reserve the whole stack
// (including any warning above the name) rather than just its text origin.
class FOVWorldLabelLayout
{
public:
    explicit FOVWorldLabelLayout(FVector2D Viewport)
        : ViewSize(Viewport), SafeArea(FVector2D(8,64),Viewport-FVector2D(8,8)) {}

    void Reserve(const FBox2D& Bounds)
    {
        Occupied.Add(Bounds);
    }

    bool Place(FVector2D Anchor, FVector2D Desired, FVector2D Size, float Radius, bool bPriority, FBox2D& Out)
    {
        if (Anchor.X<0 || Anchor.X>ViewSize.X || Anchor.Y<0 || Anchor.Y>ViewSize.Y) return false;
        if (Size.X<=0 || Size.Y<=0 || Size.X>SafeArea.GetSize().X || Size.Y>SafeArea.GetSize().Y)
            return false;

        const FVector2D Limit=SafeArea.Max-Size;
        const auto Try=[&](double X,double Y)
        {
            const FVector2D Top(FMath::Clamp(X,SafeArea.Min.X,Limit.X),FMath::Clamp(Y,SafeArea.Min.Y,Limit.Y));
            const FBox2D Bounds(Top,Top+Size);
            const FBox2D Padded=Bounds.ExpandBy(3.);
            for (const FBox2D& Box : Occupied)
                if (Padded.Intersect(Box)) return false;
            Out=Bounds;
            Reserve(Bounds);
            return true;
        };
        // Bound both work and displacement. Ordinary bars must stay near their ship.
        if (Try(Desired.X,Desired.Y)) return true;
        const double OtherSide=Anchor.X-Radius-Size.X-8;
        if (bPriority && Try(OtherSide,Desired.Y)) return true;
        const double Step=Size.Y+5;
        for (int32 Row=1;Row<=(bPriority?4:1);++Row)
        {
            for (int32 Sign : {-1,1})
            {
                const double Y=Desired.Y+Sign*Row*Step;
                if (Try(Desired.X,Y) || (bPriority && Try(OtherSide,Y))) return true;
            }
        }
        if (bPriority)
        {
            const double Center=Anchor.X-Size.X*.5;
            const double Reach=Radius*.72+10;
            if (Try(Center,Anchor.Y-Reach-Size.Y) || Try(Center,Anchor.Y+Reach)) return true;
        }
        return false;
    }

    // When all nearby rows are full the time displayed for a group is the next
    // collapse, not necessarily that of the first ship to receive a row.
    struct FWreckGroup
    {
        FVector2D Anchor;
        int32 Count;
        float Seconds;
        int32 Faction;
    };

    int32 AddWreck(FVector2D Anchor,float Seconds,int32 Faction)
    {
        return Wrecks.Add(FWreckGroup{Anchor,1,Seconds,Faction});
    }

    bool MergeCrowdedWreck(FVector2D Anchor,float Seconds,int32 Faction)
    {
        FWreckGroup* Nearest=nullptr;
        double Best=FMath::Square(180.);
        for (auto& Group : Wrecks)
        {
            if (Group.Faction!=Faction) continue;
            const double Distance=(Group.Anchor-Anchor).SizeSquared();
            if (Distance<Best)
            {
                Best=Distance;
                Nearest=&Group;
            }
        }
        if (!Nearest) return false;
        ++Nearest->Count;
        Nearest->Seconds=FMath::Min(Nearest->Seconds,Seconds);
        return true;
    }

    const FWreckGroup& Wreck(int32 Index) const { return Wrecks[Index]; }

private:
    FVector2D ViewSize;
    FBox2D SafeArea;
    TArray<FBox2D,TInlineAllocator<64>> Occupied;
    TArray<FWreckGroup,TInlineAllocator<8>> Wrecks;
};
