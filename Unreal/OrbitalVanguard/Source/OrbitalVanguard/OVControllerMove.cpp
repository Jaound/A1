#include "OVController.h"
#include "OVCampaign.h"
#include "OVCombatSubsystem.h"
#include "OVHUD.h"
#include "OVLogisticsSubsystem.h"
#include "OVPlayScenarioSubsystem.h"
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "OVTransportSubsystem.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"

bool AOVController::CanIssueMove(const AOVShip* Ship) const
{
    return IsValid(Ship) && Ship->bFriendly && !Ship->IsHidden() && !Ship->bFTLCharging &&
        !Ship->HangarHost.IsValid() && Ship->Systems && Ship->Systems->CanCommand() && Ship->Systems->CanMove();
}

bool AOVController::HasMovePreview() const
{
    if (!IsValid(Selected) || CampaignOverlay || bPointerBlocked ||
        !(bPlacing || (RightMove.bActive && !bRightHeading && !bTargetClick))) return false;
    const AOVHUD* HUD = Cast<AOVHUD>(GetHUD());
    return !HUD || (!HUD->bPauseMenu && !HUD->bStarMapOpen && !HUD->IsTitleScreenOpen() &&
        !HUD->HasDockPrompt() && !(HUD->IsBaseViewOpen() && HUD->HasBasePlacement()));
}

FVector AOVController::MoveDestinationFor(const AOVShip* Ship) const
{
    // The primary position and the relative offsets are sampled together, even for a moving fleet.
    return Preview + (Ship->GetActorLocation() - Selected->GetActorLocation());
}

void AOVController::MoveAltitudeLimits(double& Low, double& High) const
{
    Low = CommandMinZ();
    High = CommandMaxZ();
    if (!Selected || Selection.Num() < 2) return;
    const double Base = Selected->GetActorLocation().Z;
    for (const AOVShip* Ship : Selection)
    {
        if (!CanIssueMove(Ship)) continue;
        const double Offset = Ship->GetActorLocation().Z - Base;
        Low = FMath::Max(Low, CommandMinZ() - Offset);
        High = FMath::Min(High, CommandMaxZ() - Offset);
    }
}

bool AOVController::IsMoveValid() const
{
    if (!CanIssueMove(Selected) || MoveAnchor == EMoveAnchor::InvalidRay ||
        MoveAnchor == EMoveAnchor::Outside || Preview.ContainsNaN()) return false;
    for (const AOVShip* Ship : Selection)
    {
        if (!CanIssueMove(Ship)) continue;
        const FVector Point = MoveDestinationFor(Ship);
        if (!Ship->InTacticalBounds(Point) || FMath::Abs(Point.X) > CommandXY() + .01 || FMath::Abs(Point.Y) > CommandXY() + .01 ||
            Point.Z < CommandMinZ() - .01 || Point.Z > CommandMaxZ() + .01) return false;
    }
    return !Selection.IsEmpty();
}

FString AOVController::MoveHint() const
{
    if (!CanIssueMove(Selected)) return TEXT("선택한 함선 이동 불가");
    if (MoveAnchor == EMoveAnchor::InvalidRay) return TEXT("시점을 위에서 내려다보세요");
    if (Selected->TacticalWing)
        for (const AOVShip* Ship : Selection)
            if (CanIssueMove(Ship) && !Ship->InTacticalBounds(MoveDestinationFor(Ship)))
                return TEXT("관문 사이를 이동할 수 없습니다 · 같은 전대 안에서 지정하세요");
    if (MoveAnchor == EMoveAnchor::Outside || !IsMoveValid()) return TEXT("전장 경계 초과 · 안쪽을 지정하세요");
    switch (MoveAnchor)
    {
        case EMoveAnchor::Vertical: return TEXT("제자리 수직 이동");
        case EMoveAnchor::Marker: return TEXT("목표 표식 고정");
        case EMoveAnchor::Waypoint: return TEXT("기존 목적지 고정");
        default: return bPlacing ? TEXT("정밀 이동") : TEXT("수평 위치 고정");
    }
}

void AOVController::ResetMoveAim()
{
    MoveAnchor = EMoveAnchor::Plane;
    bPointerBlocked = bFineMove = bTargetClick = false;
    MovePointer = FVector2D::ZeroVector;
}

double AOVController::MoveRate() const
{
    int32 Width = 0, Height = 0;
    GetViewportSize(Width, Height);
    return FOVAltitudeDrag::Rate(CameraDistance, Height > 0 ? Height : 1080, AltitudeScale(),
        FMath::Max(.01, AltitudeUnitsPerPixel / 10.));
}

bool AOVController::MoveObjective(FVector& Goal) const
{
    if (Campaign && Campaign->Chapter == 1 && Campaign->Objective == 1)
    {
        Goal = Campaign->Combat.Alpha;
        return true;
    }
    if (const auto* Play = GetPlayScenario(); Play && Play->HasPracticeMarker())
    {
        Goal = Play->PracticeGoal;
        return true;
    }
    return false;
}

bool AOVController::SnapMovePoint(FVector2D Cursor, FVector& Point)
{
    int32 Width = 0, Height = 0;
    GetViewportSize(Width, Height);
    const double Radius = 15. * FMath::Clamp(Height / 1080., .85, 1.65);
    const auto Near = [&](const FVector& Location)
    {
        FVector2D Pixel;
        return ProjectWorldLocationToScreen(Location, Pixel, true) &&
            FVector2D::DistSquared(Pixel, Cursor) <= Radius * Radius;
    };
    const auto Lock = [&](const FVector& Location, EMoveAnchor Mode)
    {
        const FVector Foot(Location.X, Location.Y, PlacementPlaneZ);
        if (!Near(Location) && !Near(Foot)) return false;
        MoveAnchor = Mode;
        Point = Foot;
        return true;
    };
    FVector Goal;
    if (MoveObjective(Goal) && Lock(Goal, EMoveAnchor::Marker)) return true;
    if (Selected && Selected->bHasDestination && Lock(Selected->Destination, EMoveAnchor::Waypoint)) return true;
    return false;
}

bool AOVController::ProjectMovePoint(FVector Origin, FVector Direction, FVector& Point)
{
    MoveAnchor = EMoveAnchor::Plane;
    if (!FOVOrderInput::Project(Origin, Direction, PlacementPlaneZ, Point, ProjectionNearDistance, CommandRayLength()) ||
        (FMath::Abs(Direction.Z) < .28 && FVector::DistSquared(Point, Origin) > FMath::Square(CameraDistance * 3.)))
    {
        MoveAnchor = EMoveAnchor::InvalidRay;
        return false;
    }
    if (FMath::Abs(Point.X) > CommandXY() || FMath::Abs(Point.Y) > CommandXY())
    {
        MoveAnchor = EMoveAnchor::Outside;
        Point.X = FMath::Clamp(Point.X, -CommandXY(), CommandXY());
        Point.Y = FMath::Clamp(Point.Y, -CommandXY(), CommandXY());
    }
    return true;
}

void AOVController::ConfirmMove()
{
    if (!bPlacing) return;
    if (!IsMoveValid())
    {
        LastAction = MoveHint();
        return;
    }
    int32 Count = 0;
    auto* Logistics = GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
    for (AOVShip* Ship : Selection)
    {
        if (!CanIssueMove(Ship)) continue;
        const FVector Destination = MoveDestinationFor(Ship);
        if (Logistics) Logistics->CancelFieldOrder(Ship);
        if (Transport) Transport->SuspendShuttle(Ship);
        Ship->SetAutomation(false, Ship->IsAttackAutomatic());
        Ship->SetDestination(Destination);
        ++Count;
    }
    bPlacing = bVRightHeld = false;
    InputMode = EOVInputMode::None;
    LastAction = FString::Printf(TEXT("이동 명령 수락 · %d/%d척 · X %.0fm  Y %.0fm  고도 %.0fm"),
        Count, Selection.Num(), Preview.X/100, Preview.Y/100, Preview.Z/100);
    UE_LOG(LogTemp, Display, TEXT("OV: %s"), *LastAction);
}

void AOVController::UpdatePreview()
{
    FVector Origin = FVector::ZeroVector, Direction = FVector::ZeroVector;
    float X = 0, Y = 0;
    int32 Width = 0, Height = 0;
    GetViewportSize(Width, Height);
    const bool Inside = GetMousePosition(X,Y) && X >= 0 && Y >= 0 && X < Width && Y < Height;
    const auto* HUD = Cast<AOVHUD>(GetHUD());
    const auto* Viewport = GetWorld()->GetGameViewport();
    const bool Blocked = !Inside || !Viewport || !Viewport->Viewport || !Viewport->Viewport->HasFocus() ||
        !DeprojectMousePositionToWorld(Origin,Direction) || (HUD && HUD->IsOverPanel(X,Y));
    MovePointer = FVector2D(X,Y);
    const bool Shift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
    bFineMove = Shift;
    TrackMoveCursor(Origin,Direction,Y,Shift || bVRightHeld || (!bPlayGame3 && IsInputKeyDown(EKeys::RightMouseButton)),Blocked,true);
    if (bPlayGame3 && !Blocked)
    {
        const int32 Steps = int32(WasInputKeyJustPressed(EKeys::Z)) - int32(WasInputKeyJustPressed(EKeys::C));
        if (Steps)
        {
            double Low, High;
            MoveAltitudeLimits(Low, High);
            Preview.Z = FMath::Clamp(Preview.Z + Steps * (Shift ? 100. : 500.), Low, High);
            OrderInput.bShowAltitude = true;
            if (OrderInput.bAltitude) OrderInput.bReanchor = true;
        }
    }
}

void AOVController::SampleOrderCursor(FVector Origin,FVector Direction,float MouseY,bool Altitude,bool Blocked)
{
    bFineMove = false;
    TrackMoveCursor(Origin,Direction,MouseY,Altitude,Blocked,false);
}

void AOVController::TrackMoveCursor(FVector Origin,FVector Direction,float MouseY,bool Altitude,bool Blocked,bool bScreen)
{
    FVector Raw = Preview;
    bPointerBlocked = Blocked;
    double Low, High;
    MoveAltitudeLimits(Low,High);
    // Once height is captured there is no need for a second intersection with the plane.
    // It may even be behind the horizon while the player drags upward.
    if (!Blocked && !Altitude)
    {
        bool Snapped = bScreen && SnapMovePoint(MovePointer,Raw);
        if (bScreen && !Snapped && Selected)
        {
            FVector2D Center;
            const FVector Here = Selected->GetActorLocation();
            if (ProjectWorldLocationToScreen(Here, Center, true) &&
                FVector2D::DistSquared(MovePointer, Center) <= FMath::Square(9.))
            {
                MoveAnchor = EMoveAnchor::Vertical;
                Raw = Here;
                Snapped = true;
            }
        }
        if (!Snapped && !ProjectMovePoint(Origin,Direction,Raw))
        {
            OrderInput.XYOffset = FVector::ZeroVector;
            OrderInput.bReanchor = false;
            return;
        }
        if (Snapped && !OrderInput.bAltitude)
        {
            OrderInput.XYOffset = FVector::ZeroVector;
            OrderInput.bBlocked = OrderInput.bReanchor = false;
        }
    }
    OrderInput.Sample(Preview,Raw,MouseY,Altitude,Blocked,MoveRate(),CommandXY(),Low,High,bFineMove);
}

void AOVController::UpdateRightMove(FVector2D Cursor, bool bShift)
{
    MovePointer = Cursor;
    bFineMove = bShift;
    if (MoveAnchor == EMoveAnchor::Vertical && Selected)
    {
        const FVector Here = Selected->GetActorLocation();
        RightMove.Anchor.X = Here.X;
        RightMove.Anchor.Y = Here.Y;
    }
    double Low, High;
    MoveAltitudeLimits(Low, High);
    Preview = RightMove.Sample(Cursor,MoveRate(),Low,High,bFineMove);
    // An actual vertical gesture has priority over the generous enemy click radius.
    bTargetClick = RightTarget.IsValid() && !RightMove.Height.bEngaged &&
        RightMove.MaxTravelSquared <= FMath::Square(25.);
    OrderInput.bShowAltitude = !bRightHeading && RightMove.Height.bEngaged;
    if (bRightHeading) Preview.Z = RightMove.Anchor.Z;
}

void AOVController::HandleRightMove(bool Pressed,FVector2D Cursor,bool InWorld,bool Shift,bool Ctrl)
{
    if (Pressed)
    {
        if (RightMove.bActive || !InWorld || bPlacing || InputMode != EOVInputMode::None ||
            OrbitGesture.Surface != EOVOrbitSurface::None || !IsValid(Selected) || !Selected->bFriendly ||
            !Selected->Systems->CanCommand()) return;
        ResetMoveAim();
        RightCommander = Selected;
        bRightHeading = Ctrl;
        RightTarget.Reset();
        const FVector Start = Selected->GetActorLocation();
        PlacementPlaneZ = Start.Z;
        FVector Origin, Direction, Point = Start;
        bool Valid = false;
        if (!Ctrl)
        {
            FHitResult Hit;
            AOVShip* HitShip = GetHitResultAtScreenPosition(Cursor,ECC_Visibility,false,Hit)
                ? Cast<AOVShip>(Hit.GetActor()) : nullptr;
            if (!Shift && HitShip && !HitShip->bFriendly && !HitShip->Systems->bWrecked)
                RightTarget = HitShip;
            if (!RightTarget.IsValid()) Valid = SnapMovePoint(Cursor,Point);
            if (!Valid && !RightTarget.IsValid())
            {
                // Small, zoomed-out hulls have a HUD marker much larger than the collision surface.
                bool OnOwnShip = HitShip && Selection.Contains(HitShip);
                if (!HitShip)
                {
                    for (const AOVShip* Ship : Selection)
                    {
                        FVector2D Center;
                        if (IsValid(Ship) && !Ship->IsHidden() && ProjectWorldLocationToScreen(Ship->GetActorLocation(),Center,true) &&
                            FVector2D::DistSquared(Cursor,Center) <= FMath::Square(9.))
                        {
                            OnOwnShip = true;
                            break;
                        }
                    }
                }
                if (OnOwnShip)
                {
                    MoveAnchor = EMoveAnchor::Vertical;
                    Valid = true;
                }
            }
        }
        if (!Valid)
        {
            Valid = DeprojectScreenPositionToWorld(Cursor.X,Cursor.Y,Origin,Direction) &&
                ProjectMovePoint(Origin,Direction,Point);
            if (!Valid) MoveAnchor = EMoveAnchor::InvalidRay;
        }
        RightMove.Begin(Cursor,Point,Valid);
        UpdateRightMove(Cursor,Shift);
        LastAction = bTargetClick ? TEXT("적 함선 표적 지정") : bRightHeading ? TEXT("방향 지정") : MoveHint();
        return;
    }

    if (!RightMove.bActive) return;
    UpdateRightMove(Cursor,Shift);
    const bool Allowed = InWorld && IsValid(Selected) && RightCommander.Get() == Selected && Selected->Systems->CanCommand();
    if (RightMove.Finish(Allowed))
    {
        if (bTargetClick && !RightTarget->Systems->bWrecked) SetTarget(RightTarget.Get());
        else if (bRightHeading && RightMove.bValidPoint) IssueHeading(Preview);
        else if (!bRightHeading && RightMove.bValidPoint && IsMoveValid())
        {
            bPlacing = true;
            ConfirmMove();
        }
        else LastAction = MoveHint();
    }
    else LastAction = TEXT("이동 취소");
    CancelRightMove();
}
