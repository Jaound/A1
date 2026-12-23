#include "OVWorldLabelLayout.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVWorldLabelDensityTest,"OrbitalVanguard.UI.WorldLabels.CrowdedWrecks",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVWorldLabelDensityTest::RunTest(const FString&)
{
    FOVWorldLabelLayout Layout({1280,740});
    TArray<FBox2D> Rows;
    const FVector2D Point(640,370);
    const FVector2D Desired(664,340);
    const FBox2D Marker(Point-FVector2D(11),Point+FVector2D(11));
    Layout.Reserve(Marker);
    FBox2D Warning;
    if (!TestTrue(TEXT("Selected ship including missile warning fits"),
        Layout.Place(Point,Desired,{182,77},16,true,Warning))) return false;
    Rows.Add(Warning);
    TArray<int32> Groups;
    for (int32 I=0;I<96;++I)
    {
        FBox2D Box;
        const float Countdown=(96-I)*.05f;
        if (Layout.Place(Point,Desired,{I%2?125.:182.,43},16,true,Box))
        {
            TestFalse(TEXT("Marker clear"),Box.Intersect(Marker));
            for (const auto& Other:Rows)
                TestFalse(TEXT("Full rows separated"),Box.ExpandBy(2.).Intersect(Other));
            Groups.Add(Layout.AddWreck(Point,Countdown,0));
            Rows.Add(Box);
        }
        else TestTrue(TEXT("No overwritten rows"),Layout.MergeCrowdedWreck(Point,Countdown,0));
    }
    if (!TestTrue(TEXT("Several individual names plus overflow"),Groups.Num()>3 && Groups.Num()<96))
        return false;
    int32 Total=0;
    for (int32 Index:Groups) Total+=Layout.Wreck(Index).Count;
    TestEqual(TEXT("All losses accounted for"),Total,96);
    TestTrue(TEXT("Earliest collapse on merged row"),FMath::IsNearlyEqual(Layout.Wreck(Groups[0]).Seconds,.05f));
    TestFalse(TEXT("No grouping across factions"),Layout.MergeCrowdedWreck(Point,1.f,1));
    TestFalse(TEXT("No grouping across the screen"),Layout.MergeCrowdedWreck({54,315},1.f,0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVWorldLabelEdgeTest,"OrbitalVanguard.UI.WorldLabels.PanelsAndEdges",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVWorldLabelEdgeTest::RunTest(const FString&)
{
    // Logical coordinates of a small window at 1.5x UI scale.
    FOVWorldLabelLayout Layout({853,493});
    const FBox2D Brief({10,64},{473,305});
    const FBox2D Commands({10,334},{620,483});
    Layout.Reserve(Brief);
    Layout.Reserve(Commands);
    FBox2D First,Second;
    if (!TestTrue(TEXT("Find a row at the right edge"),
        Layout.Place({848,68},{930,-20},{180,74},45,true,First))) return false;
    if (!TestTrue(TEXT("Find a row beside command panel"),
        Layout.Place({632,490},{662,488},{150,46},22,true,Second))) return false;
    for (const FBox2D& Box:{First,Second})
    {
        TestTrue(TEXT("Fits viewport"),Box.Min.X>=8 && Box.Min.Y>=64 && Box.Max.X<=845 && Box.Max.Y<=485);
        TestFalse(TEXT("Clear of command layer"),Box.Intersect(Brief)||Box.Intersect(Commands));
    }
    const FBox2D Notices({675,130},{845,300});
    Layout.Reserve(Notices);
    FBox2D Mirrored;
    TestTrue(TEXT("Use opposite side when a feed blocks the right"),
        Layout.Place({650,202},{680,184},{126,42},18,true,Mirrored) && Mirrored.Max.X<650);
    FBox2D None;
    TestFalse(TEXT("No phantom offscreen labels"),Layout.Place({-500,80},{100,80},{120,40},20,true,None));
    TestFalse(TEXT("No impossible rows"),Layout.Place({600,220},{640,220},{900,10},20,true,None));
    Layout.Reserve(FBox2D({0,0},{853,493}));
    TestFalse(TEXT("Crowded bars do not force a collision"),Layout.Place({600,220},{600,210},{36,10},16,false,None));
    return true;
}
#endif
