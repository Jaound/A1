#pragma once
#include "CoreMinimal.h"

// UE distances are centimetres. Both ways to choose height use the same pointer travel.
struct FOVAltitudeDrag
{
    static constexpr double DeadZone = 8.;
    static constexpr double FineRatio = .25;
    static double Rate(double CameraDistance, int32 Height, double WorldScale, double Sensitivity)
    {
        // One pixel at the camera focus covers about 1/1080 of the viewing distance at 52 degrees.
        const double Reference = 5000. * WorldScale;
        const double Zoom = FMath::Clamp(CameraDistance / Reference, .14, 3.);
        return Reference * Zoom * Sensitivity / FMath::Max(Height, 360);
    }

    double Previous = 0;
    double Value = 0;
    bool bEngaged = false;
    void Begin(double Height)
    {
        Previous = 0;
        Value = Height;
        bEngaged = false;
    }
    double Sample(double Pixels, double UnitsPerPixel, bool bFine, double Low, double High)
    {
        const double Travel = FMath::Sign(Pixels) * FMath::Max(0., FMath::Abs(Pixels) - DeadZone);
        bEngaged |= Travel != 0.;
        // Only integrate new motion. A Shift change or zoom must not rescale previous travel.
        Value = FMath::Clamp(Value + (Travel - Previous) * UnitsPerPixel * (bFine ? FineRatio : 1.), Low, High);
        Previous = Travel;
        return Value;
    }
};
