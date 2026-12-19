#include "OVHUD.h"
#include "OVCampaign.h"
#include "OVController.h"
#include "OVTypography.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

bool AOVHUD::HandleCampaignAction(FName Name)
{
    AOVController* PC=Cast<AOVController>(PlayerOwner);
    if(!PC || !PC->Campaign) return false;
    if(bPauseMenu)
    {
        if(Name==TEXT("PauseTitle") || Name==TEXT("PauseList"))
        {
            if(!PC->Campaign->bWon && !PC->Campaign->bLost && !PC->Campaign->Combat.bFailed && !PC->CampaignAction(TEXT("Save")))
            {
                TogglePauseMenu();
                return true;
            }
            TogglePauseMenu();
            if(Name==TEXT("PauseList")) PC->CampaignAction(TEXT("CampaignExit"));
            else { PC->LeavePlayScenario(); OpenTitleScreen(); }
            return true;
        }
        if(Name==TEXT("PauseRestart"))
        {
            TogglePauseMenu();
            if(!PC->CampaignAction(PC->Campaign->bStandalone ? TEXT("ResumeBattle") : TEXT("Resume")) && PC->Campaign)
                PC->Campaign->Message=TEXT("복원 가능한 자동 저장이 없습니다.");
            return true;
        }
        return false;
    }
    if(Name==TEXT("SolarPrimary")) PC->CampaignAction(TEXT("Primary"));
    else if(Name==TEXT("SolarFold")) PC->CampaignAction(TEXT("Fold"));
    else if(Name==TEXT("SolarResume")) PC->Action(TEXT("Pause"));
    else if(Name==TEXT("SolarSave")) PC->CampaignAction(TEXT("Save"));
    else if(Name==TEXT("SolarLoad")) PC->CampaignAction(PC->Campaign->bStandalone?TEXT("ResumeBattle"):TEXT("Resume"));
    else if(Name==TEXT("SceneMenu")) PC->CampaignAction(TEXT("Base"));
    else if(Name==TEXT("StarMapToggle") || Name==TEXT("PlotJump")) PC->CampaignAction(TEXT("Atlas"));
    else return false;
    return true;
}

void AOVHUD::DrawCampaignOrders()
{
    auto* PC=Cast<AOVController>(PlayerOwner);
    if(!PC || !PC->Campaign || bChoosingTransport || bChoosingTransfer || PC->bDeveloperMode) return;
    auto& C=*PC->Campaign;
    if(C.bMapOpen) return;
    const double Now=FPlatformTime::Seconds();
    const FLinearColor Brass(1,.63f,.23f),White(.89f,.94f,1),Silver(.53f,.71f,.80f),Aqua(.22f,.82f,.94f);
    const float W=ViewportPixels.X/UIScale, H=ViewportPixels.Y/UIScale;
    const bool Result=C.bWon||C.bLost;
    const bool Compact=!Result && (C.bFolded || H<555 || bDetailsOpen || bInteriorOpen || bHeroPanelOpen);
    const float Width=FMath::Min(463.f,W-18);
    const float X=Result?(W-Width)*.5f:10, Y=Result?H*.5f-100:64;
    auto Line=[&](const FString& Str,float L,float T,float Space,FLinearColor Tint,EOVTextRole Kind=EOVTextRole::Body,float Scale=1.f)
    {
        auto* Font=OVTypography::Font(Kind);
        DrawText(FitLabel(Font,Str,Space/Scale),Tint,X+L,Y+T,Font,Scale);
    };
    auto Command=[&](FName Action,const FString& Str,float L,float T,float Size,bool Main=false)
    {
        const bool Hover=FBox2D(FVector2D(X+L,Y+T),FVector2D(X+L+Size,Y+T+28)).IsInside(HoverCanvasPos);
        DrawRect(Main?(Hover?FLinearColor(1,.82f,.44f):Brass):(Hover?FLinearColor(.1f,.22f,.32f):FLinearColor(.028f,.068f,.102f)),X+L,Y+T,Size,28);
        Line(Str,L+8,T+5,Size-13,Main?FLinearColor(.004f,.016f,.025f):White,EOVTextRole::Button);
        AddHitBox(FVector2D(X+L,Y+T)*UIScale,FVector2D(Size,28)*UIScale,Action,true,Result?250:45);
        ActionCenters.Add(Action,FVector2D(X+L+Size*.5,Y+T+14));
    };
    const auto& Brief=C.Brief();
    if(C.Chapter==1 && C.Objective==1)
    {
        FVector2D P;
        if(PC->ProjectWorldLocationToScreen(C.Combat.Alpha,P,true))
        {
            P/=UIScale;
            const float R=14+3*FMath::Sin(Now*3);
            for(int i=0;i<4;++i)
            {
                const float Angle=i*PI*.5f;
                DrawLine(P.X+R*FMath::Cos(Angle),P.Y+R*FMath::Sin(Angle),P.X-R*FMath::Sin(Angle),P.Y+R*FMath::Cos(Angle),Brass,1.5f);
            }
            DrawText(TEXT("알파 고지"),Brass,P.X+23,P.Y-9,OVTypography::Font(EOVTextRole::Heading));
        }
    }
    if(Result) DrawRect(FLinearColor(.001f,.005f,.012f,.74f),0,0,W,H);
    const float Bottom=Compact?39.f:Result?150.f:204.f;
    DrawRect(FLinearColor(.004f,.012f,.023f,.955f),X,Y,Width,Bottom);
    DrawRect(Brass,X,Y,3,Bottom);
    if(Compact)
    {
        Line(C.CurrentGoal(),12,8,Width-231,White,EOVTextRole::Heading);
        Command(TEXT("SolarPrimary"),C.Caption(),Width-212,5,153,true);
        Command(TEXT("SolarFold"),TEXT("펼침"),Width-54,5,48);
        return;
    }
    const FString Act=C.bStandalone?TEXT("독립 전술 작전"):C.Chapter==9?TEXT("자유 전역"):
        FString::Printf(TEXT("제 %02d 장    /    %s     %d · %d"),C.Chapter,FOVCampaign::Heading(C.Chapter),C.Objective+1,C.Chapter==8?2:3);
    Line(Act,15,9,Width-85,Brass,EOVTextRole::Button);
    Line(C.CurrentGoal(),14,33,Width-26,C.bLost?FLinearColor(1,.38f,.25f):White,EOVTextRole::Heading,1.31f);
    if(Result)
    {
        Line(C.Status(),15,73,Width-28,Silver);
        Command(TEXT("SolarLoad"),TEXT("저장 지점 재개"),15,108,180);
        Command(TEXT("SolarPrimary"),TEXT("전역 선택으로"),Width-193,108,178,true);
        return;
    }
    Command(TEXT("SolarFold"),TEXT("접기"),Width-58,5,50);
    FString Orders=Brief.Orders;
    if(C.Chapter==9 && !C.bStandalone && !C.Map.bFinalUnlocked)
        Orders=C.Map.Sites[FOVCampaignMap::Blockade].bHostile ? TEXT("S3-G1 봉쇄 요새를 격파해 아이기스 직항로를 복구하세요.") : TEXT("외곽 광맥에서 최고급 자원을 조달하고 초대형 조선소와 도크를 건설하세요.");
    if(C.Mode==TEXT("ScenarioAegisBreach")) Orders=C.Chapter==6?TEXT("S3-G1 도약 후 차단 경고를 확인하고 요새를 공격하세요."):TEXT("S3-C로 이동한 뒤 전초기지를 건설하세요.");
    if(C.Chapter==9 && C.Combat.bActive) Orders=TEXT("전열을 유지하고 적 지휘부를 무력화하세요.");
    if(C.Chapter==7 && C.Combat.bCaptured) Orders=TEXT("나포한 기함을 탈출 지점까지 호위하세요.");
    Line(Orders,15,65,Width-28,White);
    DrawRect(FLinearColor(.12f,.21f,.25f),X+14,Y+89,Width-28,1);
    if(!CampaignPortraits) CampaignPortraits=LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Title/Solaris/Officers.Officers"));
    if(CampaignPortraits)
        DrawTexture(CampaignPortraits,X+14,Y+96,61,61,Brief.Speaker/3.f,0,1.f/3,1);
    const TCHAR* Names[]={TEXT("엘레나 서   /   작전 부관"),TEXT("한도진   /   수석 공병장"),TEXT("소렌 카인   /   모함 함장")};
    Line(Names[Brief.Speaker],87,95,Width-100,Aqua,EOVTextRole::Button);
    Line(!C.Message.IsEmpty() && Now<C.MessageUntil ? C.Message : C.Status(),87,139,Width-98,Brass,EOVTextRole::Body,.93f);
    Line(Brief.Dialogue,87,117,Width-96,Silver,EOVTextRole::Body,.94f);
    if(PC->bSimulationPaused)
        Command(TEXT("SolarResume"),TEXT("일시정지   /   Space 재개"),14,167,193);
    else
        Line(FString::Printf(TEXT("%02d:%02d    /    %.0f배속"),int(PC->SimulationSeconds)/60,int(PC->SimulationSeconds)%60,PC->SimulationSpeed),15,172,192,Aqua,EOVTextRole::Numeric);
    Command(TEXT("SolarPrimary"),C.Caption(),Width-240,167,226,true);
    if(C.Chapter<9) DrawRect(Brass,X,Y+Bottom-1,Width*FMath::Clamp(((C.Chapter-1)*3+C.Objective+1)/23.f,0.f,1.f),1);
}
