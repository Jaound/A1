#include "OVControlProfile.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVRightMoveTest, "OrbitalVanguard.Controls.RightMoveAnchorAndRelease",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOVRightMoveTest::RunTest(const FString&)
{
    FOVRightMoveGesture Gesture;
    const FVector Anchor(40, 60, 300);
    Gesture.Begin({100, 100}, Anchor, true);
    TestEqual(TEXT("Sub-threshold preview equals click destination"), Gesture.Sample({103, 96}, 7.7, -1500, 4000), Anchor);
    TestEqual(TEXT("Drag changes altitude only"), Gesture.Sample({180, 80}, 8, -1500, 4000), FVector(40, 60, 396));
    TestTrue(TEXT("First valid release commits"), Gesture.Finish(true));
    TestFalse(TEXT("Repeated release is consumed"), Gesture.Finish(true));
    Gesture.Begin({100, 100}, Anchor, true);
    TestFalse(TEXT("UI release cancels"), Gesture.Finish(false));
    TestFalse(TEXT("Late release cannot revive canceled move"), Gesture.Finish(true));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVHeightScaleTest, "OrbitalVanguard.Controls.HeightSensitivityAndDeadZone",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOVHeightScaleTest::RunTest(const FString&)
{
    FOVAltitudeDrag Drag;
    Drag.Begin(100);
    TestEqual(TEXT("Dead zone includes eighth pixel"), Drag.Sample(8, 100, false,-5000,5000), 100.);
    TestEqual(TEXT("Ninth pixel adds one pixel only"), Drag.Sample(9, 100, false,-5000,5000), 200.);
    TestEqual(TEXT("Shift and zoom do not jump"), Drag.Sample(9, 200, true,-5000,5000), 200.);
    TestEqual(TEXT("Fine motion is 25 percent"), Drag.Sample(13, 200, true,-5000,5000), 400.);
    TestEqual(TEXT("Group ceiling"), Drag.Sample(200, 200, false,-5000,600), 600.);
    TestEqual(TEXT("Leaving limit responds immediately"), Drag.Sample(199, 200, false,-5000,600), 400.);
    TestTrue(TEXT("Higher zoom precision"), FOVAltitudeDrag::Rate(20000,1080,20,1) < FOVAltitudeDrag::Rate(80000,1080,20,1));
    TestEqual(TEXT("DPI-independent proportional drag"), FOVAltitudeDrag::Rate(90000,1080,20,1),
        2.*FOVAltitudeDrag::Rate(90000,2160,20,1));
    FOVRightMoveGesture Gesture;
    Gesture.Begin({100,100},FVector(80,90,25),true);
    TestEqual(TEXT("Only vertical movement activates Z"), Gesture.Sample({170,107},100,-5000,5000), FVector(80,90,25));
    TestFalse(TEXT("Lateral movement does not activate height"),Gesture.Height.bEngaged);
    TestEqual(TEXT("Descent despite mouse drift"), Gesture.Sample({170,110},100,-5000,5000), FVector(80,90,-175));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVOrbitOwnerTest, "OrbitalVanguard.Controls.OrbitOwnerAndReset",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOVOrbitOwnerTest::RunTest(const FString&)
{
    FOVOrbitGesture Gesture;
    Gesture.Begin(EOVOrbitSurface::World, false, {20, 30});
    Gesture.Begin(EOVOrbitSurface::Preview, true, {250, 300});
    TestTrue(TEXT("A second button cannot steal ownership"), Gesture.Surface==EOVOrbitSurface::World);
    TestEqual(TEXT("Crossing the panel still samples from the original anchor"), Gesture.Sample({250, 300}), FVector2D(230, 270));
    Gesture.End(true);
    TestTrue(TEXT("Unrelated release keeps orbit"), Gesture.Surface==EOVOrbitSurface::World);
    Gesture.End(false);
    Gesture.Begin(EOVOrbitSurface::Preview, true, {400, 400});
    Gesture.End(true);
    TestTrue(TEXT("Alt release ends Alt-left orbit"), Gesture.Surface==EOVOrbitSurface::None);
    Gesture.Begin(EOVOrbitSurface::World, false, {600, 600});
    TestEqual(TEXT("New gesture does not inherit delta"), Gesture.Sample({600, 600}), FVector2D::ZeroVector);
    return true;
}
#endif
