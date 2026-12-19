#include "OVHUD.h"
#include "OVController.h"
#include "OVInteriorSubsystem.h"
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "Engine/World.h"

namespace OVMoveInstruments
{
    // Straight-line estimate in game seconds for the reference ship. No simulation steps in DrawHUD.
    static FString TravelTime(AOVShip& Ship, FVector Offset)
    {
        const double Distance = Offset.Size();
        if (Distance <= UE_SMALL_NUMBER) return TEXT("0초");
        if (!Ship.Systems || !Ship.Systems->CanMove()) return TEXT("이동 불가");

        const auto* Interior = Ship.GetWorld()->GetSubsystem<UOVInteriorSubsystem>();
        const FOVHeroDutyBonuses Duty = Interior ? Interior->GetDutyBonuses(&Ship) : FOVHeroDutyBonuses{};
        const double Engine = Ship.Systems->Layout ? Ship.Systems->GetEfficiency(EOVFacilityType::Engine) : 1.;
        const double Cruise = Ship.MoveSpeed * Engine * (1. + Duty.SpeedBonus);
        if (Cruise <= UE_SMALL_NUMBER) return TEXT("이동 불가");

        const FVector Direction = Offset / Distance;
        const double Accel = FMath::Max(1., double(Ship.Acceleration * Duty.AccelerationScale));
        const double Brake = FMath::Max(1., double(Ship.Braking * Duty.BrakingScale));
        const double Start = FMath::Clamp(Ship.Velocity.Dot(Direction), 0., Cruise);
        const double Peak = FMath::Clamp(FMath::Sqrt((2. * Distance + Start * Start / Accel) / (1. / Accel + 1. / Brake)), Start, Cruise);
        const double RampDistance = (Peak * Peak - Start * Start) / (2. * Accel) + Peak * Peak / (2. * Brake);
        double Seconds = (Peak - Start) / Accel + Peak / Brake + FMath::Max(0., Distance - RampDistance) / Cruise;
        if (!Ship.bManualAttitude)
        {
            // OVShipMotion opens the throttle once the forward dot product exceeds 0.6.
            const double Angle = FMath::Acos(FMath::Clamp(Ship.GetActorForwardVector().Dot(Direction), -1., 1.));
            Seconds += FMath::RadiansToDegrees(FMath::Max(0., Angle - FMath::Acos(.6))) /
                FMath::Max(1., Ship.TurnRate * Engine * (1. + Duty.TurnBonus));
        }
        return FString::Printf(TEXT("약 %d초"), FMath::CeilToInt(Seconds));
    }
}

void AOVHUD::DrawMoveInstruments()
{
    auto* PC = Cast<AOVController>(PlayerOwner);
    if (!PC || PC->CampaignOverlay.IsValid() || bPauseMenu || bStarMapOpen || bSceneMenuOpen ||
        bChoosingTransport || bChoosingTransfer || HasDockPrompt() || (bBaseViewOpen && HasBasePlacement())) return;

    AOVShip* Lead = PC->Selected.Get();
    FVector Goal = FVector::ZeroVector;
    const bool HasObjective = PC->MoveObjective(Goal);
    const bool Placing = IsValid(Lead) && PC->HasMovePreview();
    if (!HasObjective && !Placing) return;

    const FVector2D Size = ViewportPixels / UIScale;
    const FLinearColor Aqua(.14f,.87f,1.f), Gold(1.f,.73f,.15f), Paper(.86f,.93f,1.f);
    const FLinearColor PanelInk(.007f,.018f,.034f,.97f), Warning(1.f,.36f,.18f);
    UFont* Body = OVTypography::Font(EOVTextRole::Body);
    const auto ProjectPoint = [&](const FVector& World, FVector2D& Point)
    {
        FVector2D Pixel;
        if (!PC->ProjectWorldLocationToScreen(World, Pixel, true) || Pixel.ContainsNaN() ||
            Pixel.X < 0 || Pixel.Y < 0 || Pixel.X >= ViewportPixels.X || Pixel.Y >= ViewportPixels.Y ||
            IsOverPanel(Pixel.X, Pixel.Y)) return false;
        Point = Pixel / UIScale;
        return true;
    };
    const auto Line = [&](FVector2D A, FVector2D B, FLinearColor Tone, float Weight = 1.5f)
    {
        DrawLine(A.X,A.Y,B.X,B.Y,PanelInk,Weight+1.75f);
        DrawLine(A.X,A.Y,B.X,B.Y,Tone,Weight);
    };
    const auto Ring = [&](FVector2D Center, double Radius, double Aspect)
    {
        FVector2D Last = Center + FVector2D(Radius,0);
        for (int32 I=1; I<=24; ++I)
        {
            const double A = I * UE_DOUBLE_PI / 12.;
            const FVector2D Next = Center + FVector2D(FMath::Cos(A)*Radius, FMath::Sin(A)*Radius*Aspect);
            Line(Last,Next,Aqua);
            Last = Next;
        }
    };
    const auto ClearRect = [&](const FVector2D& At, const FVector2D& Extent)
    {
        if (At.X < 4 || At.Y < 4 || At.X+Extent.X > Size.X-4 || At.Y+Extent.Y > Size.Y-4) return false;
        for (const FVector2D& Probe : {At, At+Extent, At+Extent*.5, At+FVector2D(Extent.X,0), At+FVector2D(0,Extent.Y)})
            if (IsOverPanel(Probe.X*UIScale,Probe.Y*UIScale)) return false;
        return true;
    };

    // Practice objectives and campaign Alpha share both screen references with the controller.
    FVector2D GoalPoint(-100,-100), FootPoint(-100,-100);
    if (HasObjective)
    {
        const FLinearColor GoalTone = PC->Campaign ? Gold : Aqua;
        const double Plane = Placing ? PC->PlacementPlaneZ : (IsValid(Lead) ? Lead->GetActorLocation().Z : Goal.Z);
        const bool HasGoal = ProjectPoint(Goal,GoalPoint);
        const bool HasFoot = ProjectPoint(FVector(Goal.X,Goal.Y,Plane),FootPoint);
        const double Radius = 15. * FMath::Clamp(ViewportPixels.Y / 1080.,.85,1.65) / UIScale;
        if (HasGoal && HasFoot && FVector2D::Distance(GoalPoint,FootPoint) > Radius)
            Line(GoalPoint,FootPoint,Aqua,1.f);
        if (HasFoot) Ring(FootPoint,Radius,.68);
        if (HasGoal)
        {
            const double R = Radius*(PC->Campaign ? .78+.12*FMath::Sin(FPlatformTime::Seconds()*3.) : .72);
            for (int Side : {-1,1}) for (int Vertical : {-1,1})
                Line(GoalPoint+FVector2D(Side*R,0),GoalPoint+FVector2D(0,Vertical*R),GoalTone,2.f);
            DrawRect(GoalTone,GoalPoint.X-1.5,GoalPoint.Y-1.5,3,3);
            if (!Placing)
            {
                const FString Label = (PC->Campaign ? TEXT("알파 고지   ") : TEXT("이동 목표   ")) + OVTypography::Metres(Goal.Z/100.);
                float W=0,H=0;
                GetTextSize(Label,W,H,Body);
                const FVector2D Extent(W+18,H+8);
                const double X = FMath::Clamp(GoalPoint.X-Extent.X*.5,4.,FMath::Max(4.,Size.X-Extent.X-4.));
                for (double Y : {GoalPoint.Y-Radius-Extent.Y-7., GoalPoint.Y+Radius+7.})
                {
                    const FVector2D At(X,Y);
                    if (!ClearRect(At,Extent) || FBox2D(At,At+Extent).ExpandBy(Radius).IsInsideOrOn(FootPoint)) continue;
                    DrawPanelFrame(X,Y,Extent.X,Extent.Y,PanelInk,GoalTone,false,false,false);
                    DrawText(Label,GoalTone,X+9,Y+4,Body);
                    break;
                }
            }
        }
    }
    if (!Placing) return;
    const FVector2D Pixel = PC->MoveCursorPixel();
    if (Pixel.ContainsNaN() || Pixel.X < 0 || Pixel.Y < 0 || Pixel.X >= ViewportPixels.X ||
        Pixel.Y >= ViewportPixels.Y || IsOverPanel(Pixel.X,Pixel.Y)) return;

    const bool Valid = PC->IsMoveValid();
    const FVector Here = Lead->GetActorLocation();
    const FVector Destination = Valid ? PC->MoveDestinationFor(Lead) : Here;
    const FVector Ground(Destination.X, Destination.Y, PC->PlacementPlaneZ);
    FVector2D Bottom(-100,-100), End(-100,-100), Origin;
    if (Valid)
    {
        const bool HasBase = ProjectPoint(Ground,Bottom);
        const bool HasEnd = ProjectPoint(Destination,End);
        if (HasEnd && ProjectPoint(Here,Origin)) Line(Origin,End,Gold.CopyWithNewOpacity(.65f),1.f);
        if (HasBase && HasEnd) Line(Bottom,End,Gold,2.f);
        if (HasBase) Ring(Bottom,15.,.5);
        if (HasEnd)
        {
            for (int Sign : {-1,1})
            {
                Line(End+FVector2D(Sign*3,0),End+FVector2D(Sign*10,0),Gold,2.f);
                Line(End+FVector2D(0,Sign*3),End+FVector2D(0,Sign*10),Gold,2.f);
            }
        }
    }

    // The readout has no hit boxes. Seek clear space beside the cursor, including at the viewport edges.
    const FVector2D Mouse = Pixel / UIScale;
    FVector2D Extent(282,Valid ? (HasObjective ? 132 : 110) : 56);
    const double Gap = FMath::Max(30.,24./UIScale);
    FVector2D At;
    const auto Fits = [&](double X,double Y)
    {
        At.X = FMath::Clamp(X,4.,FMath::Max(4.,Size.X-Extent.X-4.));
        At.Y = FMath::Clamp(Y,65.,FMath::Max(65.,Size.Y-Extent.Y-4.));
        const FBox2D Area = FBox2D(At,At+Extent).ExpandBy(19.);
        return !Area.IsInsideOrOn(Mouse) && !Area.IsInsideOrOn(End) && !Area.IsInsideOrOn(Bottom) &&
            !Area.IsInsideOrOn(GoalPoint) && !Area.IsInsideOrOn(FootPoint) && ClearRect(At,Extent);
    };
    const auto FindSpace = [&]()
    {
        for (double Y : {Mouse.Y-Extent.Y*.5, Mouse.Y-Extent.Y-Gap, Mouse.Y+Gap})
            for (double X : {Mouse.X+Gap, Mouse.X-Gap-Extent.X, Mouse.X-Extent.X*.5})
                if (Fits(X,Y)) return true;
        const double AboveCommands = Size.Y-Extent.Y-(bBaseViewOpen ? 198. : CommandPanelHeight()+16.);
        return Fits(Size.X-Extent.X-8.,65.) || Fits(Size.X-Extent.X-8.,Size.Y-Extent.Y-224.) ||
            Fits(8.,AboveCommands) || Fits((Size.X-Extent.X)*.5,AboveCommands);
    };
    const bool Compact = !FindSpace();
    if (Compact)
    {
        Extent = FVector2D(248,56);
        if (!FindSpace()) return;
    }

    const float X=At.X, Y=At.Y;
    const FLinearColor Tone = Valid ? Aqua : Warning;
    DrawPanelFrame(X,Y,Extent.X,Extent.Y,PanelInk,Tone,true,true,false);
    if (!Valid)
    {
        DrawText(TEXT("이동 불가"),Warning,X+11,Y+7,OVTypography::Font(EOVTextRole::Button));
        DrawText(FitLabel(Body,PC->MoveHint(),Extent.X-20),Paper,X+11,Y+30,Body);
        return;
    }
    const bool Fine = PC->IsMoveFine();
    const FVector Offset = Destination - Here;
    const double Target = Destination.Z/100.;
    const FString Eta = OVMoveInstruments::TravelTime(*Lead,Offset);
    int32 Count=0;
    for (AOVShip* Ship : PC->Selection) if (PC->CanIssueMove(Ship)) ++Count;
    if (Compact)
    {
        DrawText(FitLabel(Body,PC->MoveHint(),138),Aqua,X+11,Y+7,Body);
        DrawNumberRight(Fine ? TEXT("정밀 켜짐") : TEXT("Shift 정밀"),Fine ? Gold : Paper,X+Extent.X-10,Y+7);
        const FString Summary = FString::Printf(TEXT("%d척   %.1f m (%+.1f)   %s   %s"),Count,Target,Offset.Z/100.,
            *OVTypography::Metres(Offset.Size()/100.),*Eta);
        DrawText(FitLabel(OVTypography::Font(EOVTextRole::Numeric),Summary,Extent.X-14),Gold,X+10,Y+30,OVTypography::Font(EOVTextRole::Numeric),.92f);
        return;
    }
    const float L=X+39, Right=X+Extent.X-11;
    DrawText(FitLabel(OVTypography::Font(EOVTextRole::Button),PC->MoveHint(),Right-L-78),Aqua,L,Y+7,OVTypography::Font(EOVTextRole::Button));
    DrawNumberRight(Fine ? TEXT("정밀 켜짐") : TEXT("Shift 정밀"),Fine ? Gold : Paper,Right,Y+7,.92f);
    DrawLine(L,Y+28,Right,Y+28,FLinearColor(.1f,.23f,.34f),1.f);

    DrawText(TEXT("고도"),Paper,L,Y+33,Body);
    DrawNumberRight(FString::Printf(TEXT("%.1f → %.1f m"),Here.Z/100.,Target),Gold,Right,Y+33);
    DrawText(TEXT("변화"),Paper,L,Y+57,Body);
    DrawNumberRight(FString::Printf(TEXT("%+.1f m"),Offset.Z/100.),Gold,L+110,Y+57);
    DrawNumberRight(OVTypography::Metres(Offset.Size()/100.),Paper,Right,Y+57);
    DrawText(TEXT("거리"),Paper,L+121,Y+57,Body);

    const FString Who = PC->Selection.Num()>1
        ? FString::Printf(TEXT("%d/%d척 · 기준함 도착"),Count,PC->Selection.Num()) : TEXT("예상 도착");
    DrawText(Who,Paper,L,Y+81,Body);
    DrawNumberRight(Eta,Paper,Right,Y+81);
    if (HasObjective)
    {
        DrawText(PC->Campaign ? TEXT("알파 고지") : TEXT("실습 목표 고도"),Aqua,L,Y+103,Body);
        DrawNumberRight(OVTypography::Metres(Goal.Z/100.),Aqua,Right,Y+103);
    }

    // Scrolling absolute altitude tape remains legible even looking straight down.
    const double Step = Fine ? 1. : 5.;
    const double Center = Y+Extent.Y*.5;
    const int32 Middle = FMath::RoundToInt(Target/Step);
    for (int32 I=Middle-6; I<=Middle+6; ++I)
    {
        const double Row = Center+(Target/Step-I)*10.;
        if (Row < Y+8 || Row > Y+Extent.Y-8) continue;
        DrawLine(X+9,Row,X+(I%5==0 ? 28 : 19),Row,Paper.CopyWithNewOpacity(.78f),1.f);
    }
    const double Current = Center+Offset.Z/(100.*Step)*10.;
    if (Current >= Y+8 && Current <= Y+Extent.Y-8) DrawRect(Aqua,X+8,Current-1,21,2);
    DrawLine(X+23,Center-4,X+31,Center,Gold,2.f);
    DrawLine(X+23,Center+4,X+31,Center,Gold,2.f);
}
