#include "OVCampaign.h"
#include "OVController.h"
#include "OVAudioSubsystem.h"
#include "OVTypography.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "UObject/StrongObjectPtr.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"

namespace
{
    struct FOperation
    {
        const TCHAR* ID;
        const TCHAR* Code;
        const TCHAR* Title;
        const TCHAR* Subtitle;
        const TCHAR* Brief;
        const TCHAR* Detail;
        const TCHAR* Tag;
    };

    const FOperation Files[] = {
        {TEXT("CampaignGuided"),TEXT("SOLARIS"),TEXT("솔라리스 수복 전역"),TEXT("도입 작전부터 시작"),
        TEXT("철혈 함대의 기습으로 솔라리스의 통신이 끊겼다."),TEXT("잔존 함대를 모아 궤도 기지를 복구하고 오메가로 향하는 길을 열어라."),TEXT("첫 지휘 추천    /    도입 8장과 자유 전역")},
        {TEXT("CampaignSandbox"),TEXT("FRONTIER"),TEXT("자유 전역"),TEXT("사령부 인수"),
        TEXT("코어 II와 보급망을 인수하고 첫 공세를 준비한다."),TEXT("여섯 성계가 열려 있다. 어느 항로에 함대를 집중할지는 지휘관의 몫이다."),TEXT("전략 지휘    /    실시간 적 공세")},
        {TEXT("ScenarioAegisBreach"),TEXT("AEGIS"),TEXT("아이기스 봉쇄 돌파"),TEXT("관문 공성전"),
        TEXT("중력 차단기가 아이기스로 통하는 직항로를 막고 있다."),TEXT("봉쇄 요새를 함락하고 30분 안에 합금 광맥을 점령하라."),TEXT("독립 작전    /    제한 시간 30분")},
        {TEXT("ScenarioCygnusBoarding"),TEXT("CYGNUS"),TEXT("특이점 강습"),TEXT("적 기함 나포전"),
        TEXT("사건의 지평선을 스치는 실험함에서 신호가 잡혔다."),TEXT("기함의 방어망을 무너뜨리고 강습팀을 보내 함교를 탈취하라."),TEXT("독립 작전    /    블랙홀과 선내 전투")},
        {TEXT("ScenarioOmegaFinale"),TEXT("OMEGA"),TEXT("오메가 총공세"),TEXT("최종 결전"),
        TEXT("철혈 본거지의 마지막 방어선에 주력 함대가 집결했다."),TEXT("초대형함을 지키며 적의 요새 포대를 돌파하고 중앙 코어를 파괴하라."),TEXT("독립 작전    /    대규모 함대전")}
    };

    class SOVCampaignDesk final : public SLeafWidget
    {
        TWeakObjectPtr<AOVController> Captain;
        TStrongObjectPtr<UTexture2D> Painting;
        FSlateBrush Plate;
        int32 Choice=0;
        FName Hover,Pressed;
        FString Resume[4], HandoverRecord, Warning;
        bool bPracticeBookmark=false;
        double Opened=0;
        mutable TArray<TPair<FBox2D,FName>> Hits;

        FName Hit(const FGeometry& G,const FPointerEvent& E) const
        {
            const FVector2D P=G.AbsoluteToLocal(E.GetScreenSpacePosition());
            for(const auto& H:Hits) if(H.Key.IsInsideOrOn(P)) return H.Value;
            return NAME_None;
        }
        void Select(FName ID)
        {
            if(!Captain.IsValid() || ID.IsNone()) return;
            if(auto* Audio=UOVAudioSubsystem::Get(Captain.Get())) Audio->PlayUIClick();
            if(ID.ToString().StartsWith(TEXT("File")))
            {
                Choice=FCString::Atoi(*ID.ToString().Right(1));
                Warning.Reset();
                return;
            }
            if(ID==TEXT("Start")) ID=FName(Files[Choice].ID);
            if(!Captain->CampaignAction(ID)) Warning=TEXT("지휘 기록을 열 수 없습니다. 다른 기록을 선택하세요.");
        }
    public:
        SLATE_BEGIN_ARGS(SOVCampaignDesk) {}
            SLATE_ARGUMENT(AOVController*, Controller)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args)
        {
            Captain=Args._Controller;
            Painting.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Title/Solaris/Solaris.Solaris")));
            Plate.SetResourceObject(Painting.Get());
            Plate.DrawAs=ESlateBrushDrawType::Image;
            for(int i=0;i<4;++i) Resume[i]=FOVCampaign::Preview(FOVCampaign::Slot(i%2!=0,i>=2));
            HandoverRecord=FOVCampaign::Preview(TEXT("AutoSave_CampaignAct3_Start"));
            // A local playtest may include a copy of the tutorial handover. A player's
            // own bookmark always wins and the sample is never a write target.
            if(HandoverRecord.IsEmpty())
            {
                HandoverRecord=FOVCampaign::Preview(TEXT("OVSolarisAct3Sample"));
                bPracticeBookmark=!HandoverRecord.IsEmpty();
            }
            Opened=FPlatformTime::Seconds();
            SetCursor(EMouseCursor::Default);
            SetClipping(EWidgetClipping::ClipToBounds);
            ForceVolatile(true);
        }
        virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(1440,810);}
        virtual bool SupportsKeyboardFocus() const override {return true;}
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                                int32 Layer,const FWidgetStyle&,bool) const override
        {
            using C=FLinearColor;
            const C Frost(.80f,.90f,.97f),Muted(.40f,.57f,.68f),Gold(1,.64f,.24f),Ice(.20f,.79f,.96f),Night(.002f,.007f,.014f);
            const FVector2D Size=G.GetLocalSize();
            const float S=FMath::Min(Size.X/1440.,Size.Y/810.);
            if(S<=0) return Layer;
            const float W=Size.X/S, H=Size.Y/S;
            const float Age=float(FPlatformTime::Seconds()-Opened);
            const float X=FMath::Max(62.f,(W-1790.f)*.5f);
            const float Y=(H-810.f)*.5f;
            const float R=W-X;
            Hits.Reset();
            const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
            auto Rect=[&](float L,float T,float Width,float Height)
            {
                return G.ToPaintGeometry(FVector2f(Width,Height),FSlateLayoutTransform(S,FVector2f(L*S,T*S)));
            };
            auto Line=[&](float L,float T,float Width,float Height,C Tint)
            {
                FSlateDrawElement::MakeBox(Out,Layer+2,Rect(L,T,Width,Height),White,ESlateDrawEffect::None,Tint);
            };
            auto Label=[&](float L,float T,const FString& Str,int32 Pt,C Tint,EOVTextRole Role=EOVTextRole::Body)
            {
                FSlateDrawElement::MakeText(Out,Layer+3,Rect(L,T,W,72),Str,OVTypography::Style(Role,Pt),ESlateDrawEffect::None,Tint);
            };
            auto Target=[&](float L,float T,float Width,float Height,FName Command)
            {
                Hits.Emplace(FBox2D(FVector2D(L*S,T*S),FVector2D((L+Width)*S,(T+Height)*S)),Command);
                return Hover==Command;
            };
            auto Fade=[&](float L,float T,float Width,float Height,C A,C B,bool Across)
            {
                TArray<FSlateGradientStop> Stops;
                Stops.Emplace(FVector2f(0,0),A);
                Stops.Emplace(FVector2f(Width,Height),B);
                FSlateDrawElement::MakeGradient(Out,Layer+1,Rect(L,T,Width,Height),MoveTemp(Stops),Across?Orient_Vertical:Orient_Horizontal);
            };
            const float Aspect=Painting.IsValid() ? float(Painting->GetSizeX())/Painting->GetSizeY() : 16.f/9.f;
            const float ArtW=FMath::Max(W,H*Aspect)*(1.02f+.015f*FMath::Exp(-Age*.24f));
            if(Painting.IsValid()) FSlateDrawElement::MakeBox(Out,Layer,Rect((W-ArtW)*.5f,(H-ArtW/Aspect)*.48f,ArtW,ArtW/Aspect),&Plate);
            Fade(0,0,W*.73f,H,Night,C(0,0,0,0),true);
            Fade(0,0,W*.48f,H,C(.001f,.005f,.012f,.91f),C(0,0,0,0),true);
            Fade(0,H*.45f,W,H*.55f,C(0,0,0,0),Night,false);
            Fade(0,0,W,150,C(0,.003f,.009f,.79f),C(0,0,0,0),false);
            const FOperation& File=Files[Choice];
            Label(X,32,TEXT("ORBITAL   VANGUARD"),14,Frost,EOVTextRole::Logo);
            Label(X+274,32,TEXT("/     전역 사령부"),13,Muted);
            Label(R-246,34,TEXT("SOLARIS     /     01  —  06"),11,Frost,EOVTextRole::Numeric);
            Line(X,70,R-X,1,C(.43f,.58f,.67f,.35f));
            Line(X,69,90,2,Gold);
            Label(X,Y+110,TEXT("OPERATION     /     ")+FString(File.Code),14,Gold,EOVTextRole::Logo);
            Label(X-2,Y+138,File.Title,38,C::White,EOVTextRole::Heading);
            Label(X,Y+215,File.Brief,15,Frost);
            Label(X,Y+245,File.Detail,15,Frost);
            Label(X,Y+300,TEXT("전역 선택"),12,Muted,EOVTextRole::Heading);
            for(int i=0;i<5;++i)
            {
                const float T=Y+332+i*55+(i>=2?32:0);
                if(i==2) Label(X,T-29,TEXT("독립 전술 작전"),12,Muted,EOVTextRole::Heading);
                const bool Hot=Target(X,T,490,51,FName(*FString::Printf(TEXT("File%d"),i)));
                const bool On=Choice==i;
                if(Hot||On)
                {
                    Fade(X,T,515,51,On?C(.26f,.14f,.044f,.90f):C(.05f,.13f,.18f,.85f),C(0,0,0,0),true);
                    Line(X,T,3,51,On?Gold:Ice);
                }
                Label(X+16,T+14,FString::Printf(TEXT("%02d"),i+1),14,On?Gold:Muted,EOVTextRole::Numeric);
                Label(X+64,T+12,Files[i].Title,16,On||Hot?C::White:Frost,EOVTextRole::Heading);
                Label(X+320,T+16,Files[i].Subtitle,12,On?Gold:Muted);
                Line(X,T+51,448,.7f,C(.18f,.25f,.32f,.52f));
            }
            int Start=Choice>=2 ? 2 : 0;
            for(int i=0;i<2;++i)
            {
                if(Resume[Start+i].IsEmpty())continue;
                const float T=Y+655+i*34;
                const bool Hot=Target(X,T-3,575,33,i?(Start?"LoadBattle":"Load"):(Start?"ResumeBattle":"Resume"));
                Label(X,T,i?TEXT("수동 저장 불러오기"):TEXT("최근 작전 이어하기"),13,Hot?Gold:Ice,EOVTextRole::Button);
                Label(X+168,T+1,Resume[Start+i],12,Hot?C::White:Muted);
            }
            if(Start==0 && !HandoverRecord.IsEmpty())
            {
                const bool Hot=Target(X,Y+719,575,22,bPracticeBookmark?TEXT("LoadActIIISample"):TEXT("LoadActIII"));
                Label(X,Y+721,bPracticeBookmark?TEXT("3막부터 실습"):TEXT("3막 인계 지점"),12,Hot?Gold:Ice,EOVTextRole::Button);
                Label(X+168,Y+721,HandoverRecord,12,Hot?C::White:Muted);
            }
            Label(R-408,H-162,File.Tag,14,Frost,EOVTextRole::Heading);
            const bool Go=Target(R-408,H-119,408,61,TEXT("Start"));
            Line(R-408,H-119,408,61,Go?C(1,.79f,.41f):Gold);
            Line(R-408,H-119,408,2,C(1,.91f,.72f));
            Label(R-382,H-103,Choice>=2?TEXT("전술 작전 개시"):TEXT("새 전역 개시"),18,Night,EOVTextRole::Heading);
            Label(R-59,H-103,TEXT(">>"),16,Night,EOVTextRole::Logo);
            Label(X,H-58,TEXT("ESC    /    타이틀로 돌아가기"),13,Target(X,H-69,268,42,TEXT("Back"))?Gold:Frost,EOVTextRole::Button);
            if(!Warning.IsEmpty()) Label(X+302,H-58,Warning,13,Gold);
            return Layer+3;
        }
        virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
        {
            Hover=Hit(G,E);
            SetCursor(Hover.IsNone()?EMouseCursor::Default:EMouseCursor::Hand);
            return FReply::Handled();
        }
        virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
        {
            Pressed=E.GetEffectingButton()==EKeys::LeftMouseButton?Hit(G,E):NAME_None;
            return FReply::Handled().SetUserFocus(SharedThis(this));
        }
        virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override
        {
            const FName Key=Pressed;
            Pressed=NAME_None;
            if(E.GetEffectingButton()==EKeys::LeftMouseButton && Key==Hit(G,E)) Select(Key);
            return FReply::Handled();
        }
        virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent&) override {return FReply::Handled();}
        virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
        {
            if(E.GetKey()==EKeys::Escape) Select(TEXT("Back"));
            if(E.GetKey()==EKeys::Up) Choice=(Choice+4)%5;
            if(E.GetKey()==EKeys::Down) Choice=(Choice+1)%5;
            if(E.GetKey()==EKeys::Enter && !E.IsRepeat()) Select(TEXT("Start"));
            return FReply::Handled();
        }
    };
}

void AOVController::ShowCampaignMenu()
{
    if(Campaign || CampaignOverlay || !GetWorld()->GetGameViewport()) return;
    CampaignOverlay=SNew(SOVCampaignDesk).Controller(this);
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(CampaignOverlay.ToSharedRef(),200);
    FSlateApplication::Get().SetKeyboardFocus(CampaignOverlay,EFocusCause::SetDirectly);
}
