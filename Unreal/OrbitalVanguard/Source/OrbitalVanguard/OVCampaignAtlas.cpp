#include "OVCampaignAtlas.h"
#include "OVCampaignAtlasArt.h"
#include "OVCampaign.h"
#include "OVController.h"
#include "OVAudioSubsystem.h"
#include "OVTypography.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace OVAtlasUI
{
using FMap=FOVCampaignMap;
using FPoint=FVector2D;
using ERole=EOVTextRole;
using FInk=FLinearColor;
static const FInk Paper(.93f,.89f,.76f), Gold(1.f,.58f,.18f), Teal(.15f,.83f,.91f);
static const FInk Dim(.40f,.53f,.61f), Red(1.f,.22f,.12f), Edge(.12f,.23f,.31f), Black(.002f,.006f,.014f);
static const FPoint Galaxy[]={{.125,.51},{.365,.21},{.365,.79},{.635,.21},{.635,.79},{.875,.51}};
static const TCHAR* const Names[]={TEXT("SOLARIS"),TEXT("CYGNUS"),TEXT("AEGIS"),TEXT("VEGA"),TEXT("HELIX"),TEXT("OMEGA")};
static const TCHAR* const Mounts[]={TEXT("빈 슬롯"),TEXT("FTL 차단기"),TEXT("중레일포"),TEXT("광역 방공"),TEXT("중형 빔"),TEXT("수직 발사대"),TEXT("궤도 랜스"),TEXT("긴급 도크")};
static const int32 Hubs[]={0,6,15,20,27,34};

static int32 Priority(const FOVCampaign& State)
{
    return State.GoalSector();
}

static FName Select(int32 Sector)
{
    return FName(*FString::Printf(TEXT("MapSector%d"),Sector));
}

static float Unit(const FGeometry& G)
{
    const FVector2D Size=G.GetLocalSize();
    return float(FMath::Max(.1,FMath::Min(Size.X/1280.,Size.Y/720.)));
}

// All geometry and mouse targets share one logical coordinate space, including DPI.
struct FPen
{
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int32 Z;
    float Scale;
    const FSlateBrush* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    TSharedRef<FSlateFontMeasure> Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    FPaintGeometry Region(FPoint P, FPoint D) const
    {
        return G.ToPaintGeometry(FVector2f(D),FSlateLayoutTransform(Scale,FVector2f(P*Scale)));
    }
    void Image(const FSlateBrush& Brush,FPoint P,FPoint D,FInk Ink,int32 Layer) const
    {
        FSlateDrawElement::MakeBox(Out,Z+Layer,Region(P,D),&Brush,ESlateDrawEffect::None,Ink);
    }
    void Bar(FPoint P, FPoint D,FInk Ink,int32 Layer=10) const { Image(*White,P,D,Ink,Layer); }
    void Line(TArray<FPoint> Points,FInk Ink,float Width=1,int32 Layer=2) const
    {
        for (FPoint& P : Points) P*=Scale;
        FSlateDrawElement::MakeLines(Out,Z+Layer,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,Ink,true,Width*Scale);
    }
    void Arc(FPoint C,double R,double A,double B,FInk Ink,float Width=1,int32 Layer=4) const
    {
        TArray<FPoint> P;
        const int32 N=FMath::Max(8,FMath::CeilToInt((B-A)*R/6.));
        P.Reserve(N+1);
        for (int32 I=0; I<=N; ++I)
        {
            const double Angle=A+(B-A)*I/N;
            P.Add(C+FPoint(FMath::Cos(Angle),FMath::Sin(Angle))*R);
        }
        Line(MoveTemp(P),Ink,Width,Layer);
    }
    void Text(FPoint P,const FString& Caption,int32 Size,FInk Ink,ERole Role=ERole::Body,
              double Width=0,bool bCenter=false,int32 Layer=14) const
    {
        if (Caption.IsEmpty()) return;
        FSlateFontInfo Style=OVTypography::Style(Role,Size);
        auto Extent=Metrics->Measure(Caption,Style);
        if (Width>0 && Extent.X>Width)
        {
            Style.Size=FMath::Max(7,FMath::FloorToInt(Size*Width/Extent.X));
            Extent=Metrics->Measure(Caption,Style);
        }
        if (bCenter) P.X-=Extent.X*.5;
        P.Y-=Extent.Y*.5;
        const FPoint D(Extent.X+4,Extent.Y+4);
        FSlateDrawElement::MakeText(Out,Z+Layer,Region(P+FPoint(0,1),D),Caption,Style,ESlateDrawEffect::None,Black.CopyWithNewOpacity(.82f));
        FSlateDrawElement::MakeText(Out,Z+Layer+1,Region(P,D),Caption,Style,ESlateDrawEffect::None,Ink);
    }
};
}

void SOVCampaignAtlas::Construct(const FArguments& InArgs)
{
    Controller=InArgs._Controller;
    static TSharedPtr<FOVAtlasArtwork> Plates=MakeShared<FOVAtlasArtwork>();
    Artwork=Plates;
    SetCanTick(false);
    ForceVolatile(true);
    if (Controller.IsValid() && Controller->Campaign.IsValid())
    {
        const FOVCampaign& State=*Controller->Campaign;
        if (State.Chapter>=3 && State.Chapter<=4) Viewing=0;
    }
}

void SOVCampaignAtlas::Execute(FName Command)
{
    using namespace OVAtlasUI;
    AOVController* PC=Controller.Get();
    if (!PC || !PC->Campaign) return;
    if (auto* Audio=UOVAudioSubsystem::Get(PC)) Audio->PlayUIClick();
    const FOVCampaign& State=*PC->Campaign;
    const FMap& Map=State.Map;
    auto Focus=[&](int32 At)
    {
        Viewing=FMap::Locations[At].System;
        PC->CampaignAction(Select(At));
    };
    if (Command=="Orders") { bOrders=!bOrders; bUpgrades=false; return; }
    // Any explicit navigation returns to the sector inspector, including a wheel zoom.
    if (Command=="Overview" || Command=="Locate" || Command=="Focus" || Command.ToString().StartsWith(TEXT("MapSector")))
        bOrders=false;
    if (Command=="Overview") Viewing=INDEX_NONE;
    else if (Command=="Locate") Focus(Map.FleetSector);
    else if (Command=="Focus") Focus(Priority(State));
    else if (Command=="Upgrade") { bUpgrades=!bUpgrades; return; }
    else if (Command.ToString().StartsWith(TEXT("MapSector")))
    {
        PC->CampaignAction(Command);
        Viewing=FMap::Locations[Map.SelectedSector].System;
    }
    else
    {
        const bool bAccepted=PC->CampaignAction(Command);
        if (bAccepted && (Command=="MapHunt" || Command=="MapSiege" || Command=="MapNorthWing" ||
            Command=="MapSouthWing" || Command=="MapPincer" || Command=="MapBreakthrough" ||
            Command=="MapOffensive" || Command=="MapLogistics"))
        {
            bOrders=false;
            Viewing=INDEX_NONE;
        }
        if (Command.ToString().StartsWith(TEXT("MapUpgrade"))) return;
    }
    bUpgrades=false;
}

FReply SOVCampaignAtlas::OnMouseMove(const FGeometry& G,const FPointerEvent& Event)
{
    Cursor=G.AbsoluteToLocal(Event.GetScreenSpacePosition())/OVAtlasUI::Unit(G);
    return FReply::Handled();
}

FReply SOVCampaignAtlas::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& Event)
{
    Cursor=G.AbsoluteToLocal(Event.GetScreenSpacePosition())/OVAtlasUI::Unit(G);
    if (Event.GetEffectingButton()==EKeys::RightMouseButton) Execute("Overview");
    if (Event.GetEffectingButton()==EKeys::LeftMouseButton)
    {
        for (int32 I=Targets.Num()-1; I>=0; --I)
            if (Targets[I].Box.IsInside(Cursor)) { Execute(Targets[I].Command); break; }
    }
    return FReply::Handled();
}

FReply SOVCampaignAtlas::OnMouseWheel(const FGeometry& G,const FPointerEvent& Event)
{
    Cursor=G.AbsoluteToLocal(Event.GetScreenSpacePosition())/OVAtlasUI::Unit(G);
    if (Event.GetWheelDelta()<0) Execute("Overview");
    else if (Viewing==INDEX_NONE && Controller.IsValid() && Controller->Campaign)
    {
        for (const FTarget& T : Targets)
            if (T.Box.IsInside(Cursor) && T.Command.ToString().StartsWith(TEXT("MapSector")))
            { Execute(T.Command); return FReply::Handled(); }
        Execute(OVAtlasUI::Select(Controller->Campaign->Map.SelectedSector));
    }
    return FReply::Handled();
}

FReply SOVCampaignAtlas::OnKeyDown(const FGeometry&,const FKeyEvent& Event)
{
    if (Event.IsRepeat()) return FReply::Handled();
    const FKey K=Event.GetKey();
    if (K==EKeys::Escape || K==EKeys::M || K==EKeys::Tab) Execute("MapClose");
    else if (K==EKeys::SpaceBar) Execute("MapPause");
    else if (K==EKeys::One) Execute("Map1");
    else if (K==EKeys::Two) Execute("Map2");
    else if (K==EKeys::Three) Execute("Map3");
    else if (K==EKeys::Home) Execute("Locate");
    return FReply::Handled();
}

int32 SOVCampaignAtlas::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const
{
    using namespace OVAtlasUI;
    Targets.Reset();
    const AOVController* PC=Controller.Get();
    if (!PC || !PC->Campaign || !Artwork) return Layer;
    const FOVCampaign& State=*PC->Campaign;
    const FMap& M=State.Map;
    const int32 At=M.SelectedSector, Current=M.FleetSector, Goal=Priority(State), Stage=State.Chapter;
    const FMap::FSite& Site=M.Sites[At];
    const FMap::FLocation& Loc=FMap::Locations[At];
    const FPen Pen{G,Out,Layer,Unit(G)};
    const FPoint Size=FPoint(G.GetLocalSize())/Pen.Scale;
    const double W=Size.X,H=Size.Y, Dock=W-348, R=Dock+21;
    const double Time=FPlatformTime::Seconds();
    const float Pulse=.7f+.30f*float(FMath::Sin(Time*3));
    const double SkyW=FMath::Max(W,H*16./9.),SkyH=SkyW*9./16.;
    Pen.Image(Artwork->Sky.Brush,{(W-SkyW)/2,(H-SkyH)/2},{SkyW,SkyH},FInk::White,0);
    const FInk Fog(.003f,.009f,.017f,.92f);
    auto Target=[&](FPoint P,FPoint D,FName Action)
    {
        const FBox2D Box(P,P+D);
        Targets.Add({Box,Action});
        return Box.IsInside(Cursor);
    };
    auto Button=[&](double X,double Y,double Width,FName Action,const FString& Label,bool bPrimary=false,
                    double Height=33.,FInk Hue=Gold)
    {
        const bool Hot=Target({X,Y},{Width,Height},Action);
        const FInk Accent=Hot ? Paper : bPrimary ? Hue : Edge;
        Pen.Bar({X,Y},{Width,Height},Hot ? Hue.CopyWithNewOpacity(.22f) :
            bPrimary ? Hue.CopyWithNewOpacity(.115f) : FInk(.018f,.042f,.066f,.87f),11);
        Pen.Bar({X,Y},{bPrimary ? 3. : 1.,Height},Accent,12);
        Pen.Line({{X,Y+Height},{X+Width-6,Y+Height},{X+Width,Y+Height-6}},Accent,.9f,12);
        Pen.Text({X+Width*.5,Y+Height*.5},Label,bPrimary ? 12:11,Hot ? FInk::White : bPrimary ? Hue:Paper,
            ERole::Button,Width-13,true);
    };
    auto Node=[&](int32 I)->FPoint
    {
        const auto& L=FMap::Locations[I];
        const FPoint UV=Viewing==INDEX_NONE ? Galaxy[L.System] : L.UV;
        return FPoint(14,111)+UV*FPoint(Dock-28,H-244);
    };
    auto Matches=[&](int32 I,int32 B)
    {
        return Viewing==INDEX_NONE ? FMap::Locations[I].System==FMap::Locations[B].System : I==B;
    };
    const bool Overview=Viewing==INDEX_NONE;
    TArray<int32> Hops;
    const int32 End=M.InTransit() ? M.Destination : At;
    const float ETA=M.Route(End,Stage,Hops);
    auto Route=[&](int32 A,int32 B)
    {
        const FPoint P=Node(A),Q=Node(B);
        bool Chosen=false;
        int32 Prev=Current;
        for (int32 Step : Hops)
        {
            if ((Matches(A,Prev) && Matches(B,Step)) || (Matches(A,Step) && Matches(B,Prev))) Chosen=true;
            Prev=Step;
        }
        const bool Alert=(M.Sites[A].bSeen && M.Sites[A].bHostile) || (M.Sites[B].bSeen && M.Sites[B].bHostile);
        const FInk Hue=Chosen ? Gold : Alert ? Red : Dim;
        Pen.Line({P,Q},Hue.CopyWithNewOpacity(Chosen?.18f:.07f),Chosen ? 7.f:4.f,1);
        Pen.Line({P,Q},Hue.CopyWithNewOpacity(Chosen?.9f:.46f),Chosen ? 1.7f:.95f,2);
        const FPoint N=(Q-P).GetSafeNormal();
        const FPoint J(-N.Y,N.X);
        for (int32 K=1; K<=3; ++K)
        {
            const FPoint Mark=P+(Q-P)*(.5+double(K-2)*.022);
            Pen.Line({Mark-J*3,Mark+J*3},Hue.CopyWithNewOpacity(.55f),1.f,2);
        }
    };
    if (Overview)
    {
        for (const auto& Lane : FMap::Lanes) Route(Lane.From,Lane.To);
    }
    else
    {
        for (int32 I=0; I<FMap::Sectors; ++I) if (FMap::Locations[I].System==Viewing)
            for (int32 B=I+1; B<FMap::Sectors; ++B)
                if (FMap::Locations[B].System==Viewing && FMap::Linked(I,B)) Route(I,B);
    }
    const FPoint Center(Dock*.5,(H-18)*.5);
    const double Radar=FMath::Min(Dock*.5,H*.44);
    Pen.Arc(Center,Radar*.78,0,UE_TWO_PI,Edge.CopyWithNewOpacity(.38f),.6f,1);
    Pen.Arc(Center,Radar,0,UE_TWO_PI,Edge.CopyWithNewOpacity(.42f),.6f,1);
    for (int32 I=0; I<96; ++I)
    {
        const double Angle=I*UE_TWO_PI/96.;
        const FPoint V(FMath::Cos(Angle),FMath::Sin(Angle));
        Pen.Line({Center+V*Radar,Center+V*(Radar-(I%4==0 ? 7:3))},Dim.CopyWithNewOpacity(.28f),.8f,1);
    }
    for (int32 I=0; I<FMap::Sectors; ++I)
    {
        const auto& L=FMap::Locations[I];
        const int32 S=L.System;
        if (Overview ? I!=Hubs[S] : S!=Viewing) continue;
        const auto& Place=M.Sites[I];
        const bool Chosen=Matches(I,At), Mark=Matches(I,Goal);
        const bool Fleet=Matches(I,Current) || (M.bJointAdvance && Matches(I,M.ReserveSector));
        const bool Owned=I==FMap::Home || Place.Post!=FMap::EPost::None;
        const bool Enemy=(Place.bHostile && Place.bSeen) || (Overview && S==5) || (M.RaidTarget>=0 && Matches(I,M.RaidTarget));
        const bool Gate=FMap::GatePeer(I)!=INDEX_NONE;
        const FPoint C=Node(I);
        const double Radius=Overview ? (Chosen ? 43. : 34.) : Gate ? 17. : I==Hubs[S] ? 32. : 24.;
        int32 To=I;
        if (Overview)
        {
            if (Chosen) To=At;
            else if (Mark) To=Goal;
            else if (Fleet) To=Matches(I,Current) ? Current : M.ReserveSector;
        }
        const bool Hot=Target(C-FPoint(76,Radius+14),{152,2*Radius+75},Select(To));
        const FInk Ink=Hot ? FInk::White : Chosen ? Gold : Enemy ? Red : Owned || Fleet ? Teal : Dim;
        Pen.Image(Artwork->Shadow.Brush,C-FPoint(121,86),{242,194},Black.CopyWithNewOpacity(.8f),3);
        Pen.Image(Artwork->Flare.Brush,C-FPoint(140,76),{280,152},Ink.CopyWithNewOpacity(.62f),3);
        if (Gate)
        {
            Pen.Arc(C,Radius-5,0,UE_TWO_PI,Ink,2,5);
            Pen.Arc(C,Radius-9,.2,5.1,Paper,1,5);
            Pen.Line({C-FPoint(3,4),C+FPoint(2,0),C+FPoint(-3,4)},Ink,1.8f,6);
        }
        else
        {
            const double D=Radius*2.68;
            Pen.Image(Artwork->World[Overview ? S : (I==Hubs[S]?S:(I+S)%6)].Brush,
                C-FPoint(D/2,D/2),{D,D},FInk::White,5);
        }
        Pen.Arc(C,Radius+4,0,UE_TWO_PI,Ink.CopyWithNewOpacity(.60f),1,6);
        if (Hot || Chosen || Mark)
        {
            for (int32 T=0; T<4; ++T)
            {
                const double Start=.1*Time+T*UE_HALF_PI;
                Pen.Arc(C,Radius+9,Start,Start+.69,Mark ? Gold.CopyWithNewOpacity(Pulse) : Ink,2,6);
            }
        }
        if (Fleet)
        {
            const FPoint F=C-FPoint(Radius+13,Radius*.60);
            Pen.Line({F+FPoint(-9,-9),F+FPoint(11,0),F+FPoint(-9,9),F+FPoint(-4,0),F+FPoint(-9,-9)},Teal,2,7);
        }
        if (Mark) Pen.Text(C-FPoint(0,Radius+22),TEXT("작전 목표"),10,Gold,ERole::Heading,100,true,8);
        if (!Overview && Place.bBeacon)
            Pen.Arc(C+FPoint(Radius+14,-Radius*.55),4,0,UE_TWO_PI,Teal,2,7);
        Pen.Text(C+FPoint(0,Radius+24),Overview ? FString(FMap::SystemNames[S]) : FMap::Title(I),
            Overview ? 15:12,Enemy ? Red : Hot || Chosen ? Ink:Paper,ERole::Heading,157,true,8);
        const FString Detail=Overview ? FString(Names[S]) : Gate ?
            FString::Printf(TEXT("FTL  ·  %s"),FMap::Locations[FMap::GatePeer(I)].Code) :
            Owned ? FString(I==0?TEXT("본기지"):TEXT("전초기지")) : FString(L.Environment ? L.Environment:TEXT("일반 우주"));
        Pen.Text(C+FPoint(0,Radius+44),Detail,9,Ink,Overview?ERole::Logo:ERole::Body,139,true,8);
    }
    if (M.InTransit() && (Overview || (FMap::Locations[Current].System==Viewing && FMap::Locations[M.TransitTo].System==Viewing)))
    {
        const FPoint Ship=FMath::Lerp(Node(Current),Node(M.TransitTo),1.-M.Remaining/M.LegSeconds);
        Pen.Image(Artwork->Flare.Brush,Ship-FPoint(46,22),{92,44},Teal,8);
        Pen.Arc(Ship,5,0,UE_TWO_PI,FInk::White,3,8);
    }
    if (Overview && M.bJointAdvance && M.InTransit() &&
        ((Current==FMap::GatePeer(FMap::NorthFort) && M.TransitTo==FMap::NorthFort) || M.bRetreating))
    {
        const FPoint Start=Node(M.ReserveSector);
        const FPoint EndPoint=Node(M.bRetreating ? FMap::GatePeer(FMap::SouthFort) : FMap::SouthFort);
        const FPoint Wing=FMath::Lerp(Start,EndPoint,1.-M.Remaining/M.LegSeconds);
        Pen.Image(Artwork->Flare.Brush,Wing-FPoint(46,22),{92,44},Teal,8);
        Pen.Arc(Wing,5,0,UE_TWO_PI,FInk::White,3,8);
    }

    // Command rail, operation strip and navigation chronometer.
    Pen.Bar({0,0},{W,69},Fog);
    Pen.Bar({0,68},{W,1},Edge);
    Pen.Bar({Dock,69},{348,H-69},Fog);
    Pen.Bar({Dock,69},{1,H-69},Edge);
    Pen.Bar({0,H-91},{Dock,91},Fog);
    Pen.Bar({0,H-91},{Dock,1},Edge);
    Pen.Text({27,21},TEXT("VANGUARD    /    ASTROGRAPHY"),10,Gold,ERole::Logo);
    Pen.Text({27,47},Overview ? FString(TEXT("은하 전역도")) : FString(FMap::SystemNames[Viewing])+TEXT(" 성계"),
        16,Paper,ERole::Heading);
    Pen.Text({330,21},FString::Printf(TEXT("일반  %s     고급  %s     최고급  %s"),
        *OVTypography::Integer(int32(M.Stock.X)),*OVTypography::Integer(int32(M.Stock.Y)),
        *OVTypography::Integer(int32(M.Stock.Z))),11,Dim,ERole::Numeric,Dock-640);
    Pen.Text({330,46},FString::Printf(TEXT("본기지 코어 %d    /    전초기지  %d · %d"),M.CoreTier,M.Owned(),M.Limit()),12,Teal);
    Button(Dock-288,17,105,"MapPause",PC->bSimulationPaused ? TEXT("재개") : TEXT("일시정지"),PC->bSimulationPaused);
    for (int32 I=1; I<4; ++I)
        Button(Dock-177+54*(I-1),17,49,FName(*FString::Printf(TEXT("Map%d"),I)),
            FString::Printf(TEXT("%d×"),I),!PC->bSimulationPaused && FMath::IsNearlyEqual(PC->SimulationSpeed,float(I)));
    Pen.Text({R,20},TEXT("SECTOR   /   COMMAND"),10,Dim,ERole::Logo);
    Pen.Text({R,46},FString::Printf(TEXT("함대   %s"),FMap::Locations[Current].Code),12,Teal,ERole::Heading);
    Button(W-144,17,123,"MapClose",TEXT("전술 화면  M"),true);
    if (!Overview) Button(24,85,118,"Overview",TEXT("은하 전역도"));
    else Pen.Text({27,101},TEXT("06  SYSTEMS    /    10  LANES"),10,Dim,ERole::Logo);
    if (Stage==9 && !State.bStandalone && !M.StoppedAtGate() && !State.Combat.bActive) Button(Dock-388,85,123,"Orders",bOrders?TEXT("구역 정보"):TEXT("작전 변경"),bOrders);
    Button(Dock-251,85,104,"Locate",TEXT("함대 위치"));
    Button(Dock-140,85,119,"Focus",TEXT("목표 위치"),true);
    Pen.Text({26,H-71},TEXT("CURRENT   /   작전 목표"),10,Gold,ERole::Heading);
    Pen.Text({26,H-46},State.CurrentGoal(),14,Paper,ERole::Heading,Dock*.46);
    const bool bChallenge=State.Mode=="ScenarioAegisBreach";
    FString Hint=State.Brief().Orders;
    if (M.InTransit())
        Hint=(PC->bSimulationPaused?FString(TEXT("Space로 재개   /   ")):FString())+
            TEXT("목적지   ")+FMap::Title(M.Destination);
    else if (M.StoppedAtGate())
        Hint=!M.bAcknowledged ? TEXT("오른쪽에서 경보를 확인하세요.") :
            bChallenge ? TEXT("전술 화면으로 돌아가 봉쇄 요새를 공격하세요.") :
            M.bDirector ? TEXT("관문에서 교전하거나 출발지로 후퇴하세요.") :
            TEXT("긴급 후퇴를 누른 뒤 Space로 도약 충전을 재개하세요.");
    else if (State.Combat.bActive && Stage==9)
        Hint=TEXT("전술 화면으로 돌아가 함대를 지휘하세요.");
    else if (bChallenge)
        Hint=Stage==9 ? TEXT("S3-C로 이동해 전초기지를 건설하세요.") :
            TEXT("S3-G1로 진입하거나 시그너스를 경유해 증원을 끊으세요.");
    Pen.Text({26,H-20},Hint,11,Dim,ERole::Body,Dock*.48);
    if (M.InTransit())
    {
        const double X=Dock*.53,D=Dock-X-27;
        Pen.Text({X,H-64},FString::Printf(TEXT("%s   /   %s   %.0f초"),
            M.bRetreating?TEXT("긴급 후퇴"):FMap::GatePeer(Current)==M.TransitTo?TEXT("FTL 도약"):TEXT("아광속 항해"),
            *FMap::Title(M.TransitTo),FMath::CeilToFloat(M.Remaining)),12,Teal,ERole::Heading,D);
        Pen.Bar({X,H-44},{D,3},Edge,11);
        Pen.Bar({X,H-44},{D*(1.-M.Remaining/M.LegSeconds),3},Teal,12);
        Pen.Text({X,H-23},M.Notice,11,Paper,ERole::Body,D);
    }
    else
    {
        Pen.Text({Dock*.53,H-65},M.RaidTarget!=INDEX_NONE?
            FString::Printf(TEXT("%s   습격까지 %.0f초"),*FMap::Title(M.RaidTarget),M.RaidSeconds):
            PC->bSimulationPaused ? TEXT("시간 정지   /   Space 키로 재개") : TEXT("전역 통신"),11,
            M.RaidTarget!=INDEX_NONE ? Red:PC->bSimulationPaused ? Gold:Dim,ERole::Heading);
        Pen.Text({Dock*.53,H-35},M.Notice.IsEmpty() ? FString(TEXT("행성을 눌러 구역을 살펴보세요. 휠로 배율을 바꿉니다.")) : M.Notice,
            12,Paper,ERole::Body,Dock*.47-22);
    }
    // Inspector portrait is a larger, deliberately cropped plate of the active world.
    Pen.Image(Artwork->World[Loc.System].Brush,{W-146,71},{140,140},FInk::White,11);
    Pen.Text({R,98},FString::Printf(TEXT("%s    /    %s"),Names[Loc.System],Loc.Code),10,Gold,ERole::Logo,192);
    Pen.Text({R,135},Loc.Name,20,Paper,ERole::Heading,190);
    Pen.Text({R,170},Loc.Environment?Loc.Environment:TEXT("일반 우주"),12,Loc.Environment?Gold:Dim);
    Pen.Bar({R,202},{306,1},Edge,11);
    const int32 Peer=FMap::GatePeer(At);
    const bool Known=Site.bSeen || At==Current;
    const bool Enemy=Known && Site.bHostile;
    const TCHAR* Owner=At==0 ? TEXT("연합 본기지") : Site.Post==FMap::EPost::Mine ? TEXT("자원 전초기지") :
        Site.Post==FMap::EPost::Fort ? TEXT("전투 전초기지") : Site.Post==FMap::EPost::Foundation ? TEXT("기초 전초기지") :
        Enemy ? TEXT("철혈 방어선") : !Known ? TEXT("미정찰") : TEXT("미점령");
    Pen.Text({R,224},Owner,13,Enemy?Red:Site.Post!=FMap::EPost::None || At==0 ? Teal : Paper,ERole::Heading);
    if (Site.bBeacon) Pen.Text({R+221,224},TEXT("비콘 가동"),10,Teal);
    if (At==M.RaidTarget && At!=FMap::Home)
    {
        const int32 Defense=M.DefenseAt(At);
        Pen.Text({R,251},FString::Printf(TEXT("포대 방어력  %d / %d   ·   %s"),Defense,M.RaidStrength(),
            Defense>=M.RaidStrength()?TEXT("자동 방어 가능"):TEXT("함대 지원 필요")),11,Defense>=M.RaidStrength()?Teal:Red);
    }
    else if (Peer!=INDEX_NONE)
    {
        const bool Seen=M.Sites[Peer].bSeen;
        Pen.Text({R,251},FString::Printf(TEXT("FTL   →   %s   /   %s"),*FMap::Title(Peer),
            !Seen ? TEXT("미정찰") : M.Sites[Peer].bHostile ? TEXT("봉쇄") : TEXT("통행 가능")),11,
            Seen && M.Sites[Peer].bHostile?Red:Dim,ERole::Body,306);
    }
    else if (At!=0)
    {
        const FVector Load=M.Cargo(At);
        Pen.Text({R,251},FString::Printf(TEXT("반입량   %.0f  /  %.0f  /  %.0f     ·     %.0f초"),Load.X,Load.Y,Load.Z,M.ShuttlePeriod(At)),11,Dim);
    }
    else Pen.Text({R,251},TEXT("솔라리스 방어 사령부"),11,Dim);

    const bool bLocal=At==Current && !M.InTransit();
    const bool bLocked=!FMap::Accessible(At,Stage) && !(M.bAegisChallenge && At==FMap::AegisNorth);
    const bool bFort=Site.Post==FMap::EPost::Fort;
    const bool bOpen=Stage>=8;
    auto PincerButton=[&](double Y)
    {
        Button(R,Y,306,"MapPincer",FString::Printf(TEXT("함대 분리 · 양익 협공   /   %.0f초"),M.JointTravelTime()),true,36);
    };
    if (Stage==9 && State.Combat.bActive)
    {
        Pen.Text({R,302},M.JointFronts()?TEXT("북서 · 남서 요새 교전 중"):TEXT("함대 교전 중"),17,Red,ERole::Heading);
        Pen.Text({R,341},State.Status(),11,Paper,ERole::Body,306);
        Button(R,381,306,"MapClose",TEXT("전술 화면으로 복귀"),true,43);
    }
    else if (M.StoppedAtGate())
    {
        Pen.Text({R,301},M.JointFronts()?TEXT("양익 FTL 동시 차단"):TEXT("FTL 강제 차단"),18,Red,ERole::Heading);
        Pen.Text({R,341},TEXT("적 요새에서 2,000 m 외곽에 정지했습니다."),11,Paper,ERole::Body,304);
        const bool bReserve = Stage==9 && Current>=FMap::NorthFort && !M.bJointAdvance && !M.GateOpen();
        Pen.Text({R,366},M.JointFronts() ? TEXT("협공 성공 · 적 예비대가 분산됐습니다.") :
            bReserve ? TEXT("단독 진입 · 적 구축함과 방공함이 합류합니다.") :
            TEXT("이 위치에서는 요새 포대가 닿지 않습니다."),11,bReserve?Gold:Dim,ERole::Body,304);
        if (!M.bAcknowledged) Button(R,396,306,"MapConfirm",TEXT("경보 확인"),true,42);
        else if (bChallenge) Button(R,396,306,"MapClose",TEXT("전술 화면에서 봉쇄선 돌파"),true,42);
        else
        {
            const bool bJoint=M.JointFronts();
            const FString Retreat=bJoint && M.bGuided ?
                FString::Printf(TEXT("양익 후퇴 및 합류   /   %.0f초"),M.JointTravelTime()) :
                bJoint ? TEXT("북익만 후퇴   /   35초") : TEXT("긴급 후퇴   /   35초");
            Button(R,396,306,"MapRetreat",Retreat,true,42);
            if (M.bDirector && (bLocal || (bJoint && At==FMap::SouthFort)))
                Button(R,449,306,"MapAttack",bJoint ? TEXT("양쪽 요새 동시 돌파") : TEXT("요새 돌파"),true,40,Red);
            if (bJoint)
            {
                Pen.Text({R,526},TEXT("두 전대가 같은 시간에 교전합니다."),11,Paper,ERole::Body,306);
                Pen.Text({R,551},TEXT("전술 화면에서 북익·남익을 전환해 지휘하세요."),11,Dim,ERole::Body,306);
            }
        }
    }
    else if ((Stage==8 && State.Objective==1 && !M.bDirectiveChosen) ||
             (Stage==9 && !State.bStandalone && bOrders))
    {
        Pen.Text({R,292},Stage==8 ? TEXT("첫 작전 방향을 선택하세요") : TEXT("작전 방면과 승리 목표"),14,Gold,ERole::Heading);
        Button(R,319,306,"MapBreakthrough",TEXT("아이기스   /   봉쇄선 해방"),true,41);
        Button(R,370,306,"MapLogistics",TEXT("베가   /   최고급 광맥 선점"),true,41);
        Button(R,421,306,"MapOffensive",TEXT("헬릭스   /   대각 침투"),true,41);
        if (Stage==9 && M.bGuided)
        {
            Pen.Text({R,493},TEXT("최종 작전    /    변경해도 확보한 구역은 유지"),11,Dim,ERole::Body,306);
            Button(R,515,149,"MapSiege",TEXT("성채 함락"),!M.bHunt);
            Button(R+157,515,149,"MapHunt",TEXT("항복 유도"),M.bHunt);
            Pen.Text({R,578},TEXT("항복 조건   /   크렐 기함과 생산 거점 3곳 제압"),11,Paper,ERole::Body,306);
            Pen.Text({R,606},FString::Printf(TEXT("베가 %s    헬릭스 %s    조선소 %s    기함 %s"),
                M.Sites[FMap::Vega].bHostile?TEXT("–"):TEXT("완료"), M.Sites[FMap::Helix].bHostile?TEXT("–"):TEXT("완료"),
                M.Sites[FMap::Shipyard].bHostile?TEXT("–"):TEXT("완료"), M.bFlagshipDown?TEXT("완료"):TEXT("–")),10,Teal,ERole::Body,306);
            if (!M.GateOpen())
            {
                const FString Block=M.PincerRestriction();
                if (Block.IsEmpty()) PincerButton(627);
                else if (!M.InTransit() && M.bFinalUnlocked && !M.Sites[FMap::Vega].bHostile &&
                    !M.Sites[FMap::Helix].bHostile && Current!=FMap::VegaStaging && Current!=FMap::HelixStaging)
                {
                    Button(R,627,149,Select(FMap::VegaStaging),TEXT("협공 집결지 S4-G3"));
                    Button(R+157,627,149,Select(FMap::HelixStaging),TEXT("협공 집결지 S5-G3"));
                }
                else Pen.Text({R,646},FString(TEXT("양익 협공  /  "))+Block,11,Dim,ERole::Body,306);
            }
        }
        else Pen.Text({R,492},Stage==8?TEXT("작전을 지정하면 철혈 함대가 움직입니다."):TEXT("자유 전역은 오메가 코어 파괴 시 승리합니다."),11,Dim,ERole::Body,306);
    }
    else
    {
        if (M.InTransit())
        {
            if (!M.bRetreating && !M.bJointAdvance && M.TransitTo!=M.Destination) Button(R,276,306,"MapStop",TEXT("다음 구역에서 정지"));
            else Pen.Text({R,291},State.Status(),12,Teal,ERole::Heading,305);
        }
        else if (bLocked) Pen.Text({R,291},TEXT("작전 진행 후 항로가 열립니다."),11,Dim);
        else if (Stage==9 && At>=FMap::Omega && !M.bFinalUnlocked && !(bLocal && M.RaidTarget==At && !Site.bHostile))
            Pen.Text({R,291},TEXT("봉쇄 해제 · 코어 IV · 초대형 조선소와 도크 필요"),11,Gold,ERole::Body,306);
        else if (bLocal && (Enemy || M.RaidTarget==At) && M.bDirector)
            Button(R,276,306,"MapAttack",TEXT("전술 교전 개시"),true,35,Red);
        else if (bLocal) Pen.Text({R,291},TEXT("함대 주둔 중"),12,Teal,ERole::Heading);
        else if (ETA>0) Button(R,276,306,"MapGo",FString::Printf(TEXT("함대 이동   /   %d구간   %.0f초"),Hops.Num(),ETA),true,35);
        else Pen.Text({R,291},TEXT("진입로 봉쇄 · 인접 요새를 먼저 제압하세요."),11,Red,ERole::Body,304);
        if (M.bTwoWings)
        {
            Pen.Text({R,354},M.bSouthWing?TEXT("남익   /   헬릭스 항공전대"):TEXT("북익   /   베가 전함전대"),14,Gold,ERole::Heading,306);
            Pen.Text({R,387},FString::Printf(TEXT("북서 요새  %s    /    남서 요새  %s"),
                M.Sites[FMap::NorthFort].bHostile?TEXT("봉쇄"):TEXT("돌파"),
                M.Sites[FMap::SouthFort].bHostile?TEXT("봉쇄"):TEXT("돌파")),11,Paper,ERole::Body,303);
            if (!M.InTransit() && !M.Pincer())
            {
                Button(R,411,149,"MapNorthWing",TEXT("북익 지휘"),!M.bSouthWing);
                Button(R+157,411,149,"MapSouthWing",TEXT("남익 지휘"),M.bSouthWing);
                if (!M.GateOpen())
                {
                    const FString Block=M.PincerRestriction();
                    if (Block.IsEmpty()) Button(R,458,306,"MapPincer",
                        FString::Printf(TEXT("양익 동시 도약   /   %.0f초"),M.JointTravelTime()),true,42);
                    else Pen.Text({R,479},Block,11,Gold,ERole::Body,306);
                }
            }
            Pen.Text({R,538},M.Pincer()?TEXT("양익 합류 완료 · 중앙 성채로 이동하세요."):
                TEXT("한쪽 돌파로 진입 가능 · 양쪽 돌파 시 합류"),11,Dim,ERole::Body,303);
            Pen.Text({R,566},TEXT("두 초대형함을 모두 잃으면 작전 실패"),11,Red,ERole::Body,305);
        }
        else if (At>=FMap::Omega && !M.bFinalUnlocked)
        {
            Pen.Text({R,350},TEXT("아이기스 봉쇄를 해제한 뒤 코어 IV와"),11,Gold);
            Pen.Text({R,375},TEXT("초대형 조선소·접안 모듈을 완성하세요."),11,Gold);
        }
        else if (bChallenge && Stage==6 && !M.bFlanked && !M.InTransit())
        {
            Button(R,329,306,"MapFlank",TEXT("시그너스 우회   /   증원 차단"));
            Pen.Text({R,385},TEXT("S2-G2를 거쳐 북부 관문을 확보하면"),11,Dim);
            Pen.Text({R,410},TEXT("요새에서 상대할 적의 수가 줄어듭니다."),11,Dim);
        }
        else if (!bLocked && At!=0 && M.CoreTier>=2)
        {
            if (!Site.bBeacon && !bFort && Site.Post!=FMap::EPost::Mine)
                Button(R,319,306,"MapBeacon",TEXT("정찰 비콘   /   일반 20"),(Stage==4 && State.Objective==0) || (Stage==6 && State.Objective==2));
            if (bLocal && !Enemy && !bFort && Site.Post!=FMap::EPost::Mine && (bOpen || At==1 || At==4))
            {
                const bool Free=At==1 && Stage==3;
                Pen.Text({R,377},Free ? TEXT("첫 자원 전초   /   사령부 지원") :
                    Site.Post==FMap::EPost::Foundation ? TEXT("전문화   /   일반 80  고급 5") : TEXT("건설   /   일반 240  고급 15"),11,Dim);
                if (bOpen || At==1) Button(R,395,149,"MapMine",TEXT("자원 전초"),At==1);
                if (bOpen || At==4) Button(R+157,395,149,"MapFort",TEXT("전투 전초"),At==4);
                if (bOpen && Site.Post==FMap::EPost::None) Button(R,437,306,"MapPost",TEXT("기초 전초   /   일반 160  고급 10"));
            }
            if (Site.Post==FMap::EPost::Mine)
            {
                if (!M.bTransportReady) Pen.Text({R,343},TEXT("운항 정지 · 중형 수송선 필요"),12,Red,ERole::Heading);
                else if (!Site.bShuttle) Button(R,325,306,"MapShuttle",TEXT("중형 수송선 셔틀 배치"),true,40);
                else
                {
                    const float Period=M.ShuttlePeriod(At);
                    const bool bHeld=At==M.RaidTarget && M.Policy!=FMap::EConvoy::Escort;
                    const float SecondsLeft=FMath::Max(0.f,Period-Site.ShuttleSeconds);
                    Pen.Text({R,343},bHeld ? FString(TEXT("습격 중  /  셔틀 대기")) :
                        FString::Printf(TEXT("셔틀 하역까지 %d초"),FMath::CeilToInt(SecondsLeft)),13,bHeld?Gold:Teal,ERole::Heading);
                    Pen.Bar({R,369},{306,3},Edge,11);
                    Pen.Bar({R,369},{306*FMath::Clamp(Site.ShuttleSeconds/Period,0.f,1.f),3},bHeld?Gold:Teal,12);
                    Pen.Text({R,398},bHeld ? FString(TEXT("습격을 격퇴하거나 호위 강행을 선택하세요.")) :
                        FString::Printf(TEXT("보급 회랑   /   왕복 %.1f초"),Period),11,Dim,ERole::Body,306);
                }
            }
            if (bFort)
            {
                Pen.Text({R,336},FString::Printf(TEXT("설비   %d / %d"),Site.Used(),M.Slots(At)),12,Paper,ERole::Heading);
                if (bLocal && Site.Used()>0) Button(R+162,320,144,"Upgrade",bUpgrades?TEXT("장착 목록"):TEXT("개별 강화"));
                if (bLocal && bUpgrades)
                {
                    for (int32 I=0; I<Site.Used(); ++I)
                        Button(R+156*(I%2),365+37*(I/2),150,FName(*FString::Printf(TEXT("MapUpgrade%d"),I)),
                            FString::Printf(TEXT("%s  Mk.%d"),Mounts[int32(Site.Modules[I])],int32(Site.Marks[I])));
                    Pen.Text({R,525},TEXT("현재 단계당 일반 80 · 고급 10   /   최대 Mk.3"),10,Dim,ERole::Body,302);
                }
                else if (bLocal)
                {
                    auto Mount=[&](int32 I,FName Command,const FString& Name,FMap::EModule Type)
                    {
                        const int32 N=Site.Count(Type);
                        const bool Active=Stage==4 && N==0;
                        Button(R+156*(I%2),365+37*(I/2),150,Command,
                            N>0 ? Name+FString::Printf(TEXT(" ×%d"),N):Name,Active);
                    };
                    Mount(0,"MapBlock",TEXT("FTL 차단기"),FMap::EModule::Interdictor);
                    Mount(1,"MapRail",TEXT("레일포 1,500m"),FMap::EModule::Rail);
                    Mount(2,"MapFlak",TEXT("방공 1,000m"),FMap::EModule::Flak);
                    if (bOpen)
                    {
                        Mount(3,"MapBeam",TEXT("중형 빔"),FMap::EModule::Beam);
                        Mount(4,"MapMissile",TEXT("수직 발사대"),FMap::EModule::Missile);
                        Mount(5,"MapLance",TEXT("궤도 랜스"),FMap::EModule::Lance);
                    }
                    Pen.Text({R,bOpen ? 495.:457.},TEXT("장착 비용   /   일반 60  고급 5"),11,Dim);
                }
                else Pen.Text({R,375},TEXT("함대가 도착하면 설비를 변경할 수 있습니다."),10,Dim,ERole::Body,305);
            }
        }
        if (Stage==9 && M.bGuided && bLocal && !(bFort && bUpgrades) && M.PincerRestriction().IsEmpty())
            PincerButton(519);
        if (Stage>=4 && !bChallenge && !M.bTwoWings)
        {
            Pen.Text({R,H-154},TEXT("수송 방침"),11,Stage==4 && State.Objective==2 ? Gold : Dim,ERole::Heading);
            Button(R,H-135,96,"MapHold",TEXT("대기"),M.Policy==FMap::EConvoy::Hold);
            Button(R+104,H-135,96,"MapClear",TEXT("소탕"),M.Policy==FMap::EConvoy::Clear);
            Button(R+208,H-135,98,"MapEscort",TEXT("호위 강행"),M.Policy==FMap::EConvoy::Escort);
            if (bOpen)
            {
                Button(R,H-89,149,"MapCommand",FString::Printf(TEXT("지휘망 확장  %d/3"),M.CommandLevel));
                Button(R+157,H-89,149,"MapEngineering",FString::Printf(TEXT("슬롯 연구  %d/4"),M.EngineeringLevel));
            }
            else Pen.Text({R,H-75},TEXT("대기 시 운항 중단 · 호위 시 일부 손실"),11,Dim,ERole::Body,304);
        }
    }
    if (bChallenge)
    {
        const int32 Left=FMath::Max(0,FMath::CeilToInt(1800.-PC->SimulationSeconds));
        Pen.Text({R,H-108},TEXT("작전 시한까지"),11,Dim);
        Pen.Text({R,H-74},FString::Printf(TEXT("%02d:%02d"),Left/60,Left%60),19,Left<=120?Red:Gold,ERole::Numeric);
    }
    Pen.Bar({R,H-43},{306,1},Edge,11);
    Pen.Text({R,H-22},FString(TEXT("작전 지점    /    "))+FMap::Title(Goal),11,Gold,ERole::Heading,306);
    return Layer+16;
}
