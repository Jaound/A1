#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class AOVController;
struct FOVAtlasArtwork;

class SOVCampaignAtlas final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SOVCampaignAtlas) {}
        SLATE_ARGUMENT(AOVController*, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1280,720); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&,
        int32, const FWidgetStyle&, bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent&) override;
    virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override;
    virtual bool SupportsKeyboardFocus() const override { return true; }

private:
    friend class FOVCampaignInterfaceTest;
    TWeakObjectPtr<AOVController> Controller;
    TSharedPtr<FOVAtlasArtwork> Artwork;
    struct FTarget { FBox2D Box; FName Command; };
    mutable TArray<FTarget> Targets;
    mutable FVector2D Cursor=FVector2D(-1,-1);
    int32 Viewing=INDEX_NONE;
    bool bOrders=false;
    bool bUpgrades=false;
    void Execute(FName Command);
};
