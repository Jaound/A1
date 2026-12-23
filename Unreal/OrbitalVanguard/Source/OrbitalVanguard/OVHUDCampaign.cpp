#include "OVHUD.h"
#include "OVCampaign.h"
#include "OVController.h"
#include "OVTypography.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace OVSolarisOrders
{
    using FMap=FOVCampaignMap;

    const TCHAR* Operation(const FOVCampaign& C)
    {
        if(C.Mode==TEXT("ScenarioAegisBreach")) return TEXT("아이기스 봉쇄 돌파");
        if(C.Mode==TEXT("ScenarioCygnusBoarding")) return TEXT("특이점 강습");
        if(C.Mode==TEXT("ScenarioOmegaFinale")) return TEXT("오메가 총공세");
        if(C.Mode==TEXT("CampaignSandbox")) return TEXT("자유 전역");
        return TEXT("솔라리스 수복 전역");
    }

    const TCHAR* Debrief(const FOVCampaign& C,double Elapsed)
    {
        if(C.Mode==TEXT("ScenarioCygnusBoarding"))
        {
            if(C.bWon) return TEXT("함교를 장악했습니다. 나포한 구축전함이 특이점을 벗어났습니다.");
            if(C.Combat.bCaptured) return TEXT("나포 후에는 엔진을 확인하고 기함을 외곽으로 호위하세요.");
            return TEXT("방공망을 먼저 제압하고 강습선이 돌입하면 사격을 멈추세요.");
        }
        if(C.Mode==TEXT("ScenarioAegisBreach"))
        {
            if(C.bWon) return C.Map.bFlanked ? TEXT("적 증원을 차단했습니다. 합금 광맥으로 가는 길이 열렸습니다.")
                                              : TEXT("서부 요새를 돌파했습니다. 수송선단이 합금 광맥에 진입합니다.");
            return Elapsed>=1800. ? TEXT("30분이 지났습니다. 요새 격파 후 곧바로 합금 광맥을 점령하세요.")
                                    : TEXT("주력 함대가 궤멸했습니다. 시그너스로 우회해 증원을 끊으세요.");
        }
        if(C.bLost)
            return C.bStandalone ? TEXT("양쪽 관문에서 적 예비 함대를 분산시키고 초대형함을 지키세요.")
                                 : TEXT("솔라리스와 교신이 끊겼습니다. 전초기지 방어망을 점검하세요.");
        if(C.Map.bAlternativeVictory)
            return TEXT("기함과 생산 거점을 모두 잃은 철혈 함대가 항복을 선언합니다.");
        if(C.Map.Pincer()) return TEXT("양익이 방어선을 무너뜨렸습니다. 오메가의 중앙 코어가 멎었습니다.");
        return TEXT("오메가 중앙 코어의 신호가 사라졌습니다. 구조 작전을 개시합니다.");
    }

    FString Front(const FOVCampaign& C)
    {
        const auto& M=C.Map;
        if(C.bStandalone) return Operation(C);
        if(M.Sites[FMap::Blockade].bHostile) return TEXT("제3막   /   아이기스 봉쇄선");
        if(!M.bFinalUnlocked) return TEXT("제4막   /   중앙 항로 기동전");
        return TEXT("제5막   /   오메가 최종 결전");
    }

    FString RouteReport(const FOVCampaign& C)
    {
        const auto& M=C.Map;
        if(C.Mode==TEXT("ScenarioAegisBreach"))
            return M.bFlanked ? TEXT("시그너스 우회   /   증원 차단") : TEXT("서부 관문   /   정면 작전");
        if(C.Mode==TEXT("ScenarioCygnusBoarding"))
            return C.Combat.bCaptured ? TEXT("구축전함 나포") : C.Combat.bLanded ? TEXT("강습팀 진입") : TEXT("기함 미확보");
        if(M.bAlternativeVictory) return TEXT("기함 제압   /   생산망 마비");
        if(M.Pincer()) return TEXT("오메가 양면 협공");
        if(M.GateOpen()) return !M.Sites[FMap::NorthFort].bHostile ? TEXT("베가   /   북서 관문 돌파") : TEXT("헬릭스   /   남서 관문 돌파");
        return Front(C);
    }
}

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
            PC->CampaignAction(PC->Campaign->bStandalone ? TEXT("ResumeBattle") : TEXT("Resume"));
            return true;
        }
        return false;
    }
    if(Name==TEXT("SolarPrimary")) PC->CampaignAction(TEXT("Primary"));
    else if(Name==TEXT("SolarFold")) PC->CampaignAction(TEXT("Fold"));
    else if(Name==TEXT("SolarNorth")) PC->CampaignAction(TEXT("CampNorth"));
    else if(Name==TEXT("SolarSouth")) PC->CampaignAction(TEXT("CampSouth"));
    else if(Name==TEXT("SolarExpand")) PC->CampaignAction(TEXT("Expand"));
    else if(Name==TEXT("SolarResume")) PC->Action(TEXT("Pause"));
    else if(Name==TEXT("SolarIndustry")) PC->CampaignAction(TEXT("Industry"));
    else if(Name==TEXT("SolarDebrief")) return true;
    else if(Name==TEXT("SolarSave")) PC->CampaignAction(TEXT("Save"));
    else if(Name==TEXT("SolarLoad")) PC->CampaignAction(PC->Campaign->bStandalone?TEXT("ResumeBattle"):TEXT("Resume"));
    else if(Name==TEXT("SceneMenu")) PC->CampaignAction(TEXT("Base"));
    else if(Name==TEXT("StarMapToggle") || Name==TEXT("PlotJump")) PC->CampaignAction(TEXT("Atlas"));
    else return false;
    return true;
}

void AOVHUD::DrawCampaignOrders()
{
    using namespace OVSolarisOrders;
    auto* PC=Cast<AOVController>(PlayerOwner);
    if(!PC || !PC->Campaign) return;
    auto& C=*PC->Campaign;
    const bool Result=C.bWon||C.bLost;
    if(C.bMapOpen || (!Result && (bChoosingTransport || bChoosingTransfer || PC->bDeveloperMode))) return;
    const double Now=FPlatformTime::Seconds();
    const FLinearColor Brass(1,.63f,.23f),White(.89f,.94f,1),Silver(.53f,.71f,.80f),Aqua(.22f,.82f,.94f);
    const float W=ViewportPixels.X/UIScale, H=ViewportPixels.Y/UIScale;
    const bool Compact=!Result && C.CompactBrief(H<555 || bDetailsOpen || bInteriorOpen || bHeroPanelOpen);
    const float Width=FMath::Min(Result?652.f:463.f,W-20);
    const float X=Result?(W-Width)*.5f:10, Y=Result?(H-307.f)*.5f:64;
    const int32 Seconds=FMath::Max(0,FMath::FloorToInt32(PC->SimulationSeconds));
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
    if(!CampaignPortraits) CampaignPortraits=LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Title/Solaris/Officers.Officers"));
    const TCHAR* Names[]={TEXT("엘레나 서   /   작전 부관"),TEXT("한도진   /   수석 공병장"),TEXT("소렌 카인   /   모함 함장")};
    if(Result)
    {
        const FLinearColor AccentColor=C.bWon ? Brass : FLinearColor(1,.35f,.23f);
        DrawRect(FLinearColor(.001f,.005f,.012f,.84f),0,0,W,H);
        DrawRect(FLinearColor(.004f,.012f,.023f),X,Y,Width,307);
        // Retain the painting only for the report and let it be collected with the scene.
        static TWeakObjectPtr<UTexture2D> Artwork;
        if(!Artwork.IsValid()) Artwork=LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Title/Solaris/Solaris.Solaris"));
        if(const auto* Painting=Artwork.Get())
        {
            const float UHeight=FMath::Min(1.f,106.f*Painting->GetSizeX()/(Width*FMath::Max(1,Painting->GetSizeY())));
            DrawTexture(Artwork.Get(),X,Y,Width,106,0,(1-UHeight)*.41f,1,UHeight,C.bWon?FLinearColor::White:FLinearColor(.65f,.36f,.30f));
            DrawRect(FLinearColor(.001f,.006f,.014f,.76f),X,Y,Width*.47f,106);
        }
        DrawRect(AccentColor,X,Y,Width,2);
        Line(C.bWon?TEXT("VICTORY"):TEXT("DEFEAT"),19,16,Width*.42f,AccentColor,EOVTextRole::Logo);
        Line(C.bWon?(C.bStandalone?TEXT("작전 성공"):TEXT("전역 승리")):TEXT("작전 실패"),18,38,Width*.42f,White,EOVTextRole::Heading,1.85f);
        Line(Operation(C),20,77,Width*.42f,White,EOVTextRole::Button);
        const int32 Officer=C.Mode==TEXT("ScenarioCygnusBoarding")?2:0;
        if(CampaignPortraits) DrawTexture(CampaignPortraits,X+18,Y+119,58,58,Officer/3.f,0,1.f/3,1);
        Line(Names[Officer],86,125,Width-105,Aqua,EOVTextRole::Button);
        const bool bRetryNotice=!C.Message.IsEmpty() && Now<C.MessageUntil;
        Line(bRetryNotice?C.Message:Debrief(C,PC->SimulationSeconds),86,150,Width-102,
            bRetryNotice?Brass:White,EOVTextRole::Body,.94f);
        DrawRect(FLinearColor(.09f,.17f,.22f),X+18,Y+191,Width-36,1);
        Line(TEXT("작전 시간"),18,204,110,Silver);
        Line(FString::Printf(TEXT("%02d:%02d:%02d"),Seconds/3600,(Seconds/60)%60,Seconds%60),18,226,110,White,EOVTextRole::Numeric);
        Line(TEXT("최종 위치"),Width*.25f,204,Width*.32f,Silver);
        Line(FMap::Title(C.Map.FleetSector),Width*.25f,226,Width*.32f,White,EOVTextRole::Button);
        Line(TEXT("작전 기록"),Width*.59f,204,Width*.38f,Silver);
        Line(RouteReport(C),Width*.59f,226,Width*.38f,AccentColor,EOVTextRole::Button);
        Command(TEXT("SolarLoad"),TEXT("자동 저장에서 재개"),18,262,183);
        Command(TEXT("SolarPrimary"),TEXT("전역 선택으로"),Width-204,262,186,true);
        AddHitBox(FVector2D::ZeroVector,ViewportPixels,TEXT("SolarDebrief"),true,240);
        return;
    }
    const bool Late=C.Chapter==9 && C.Mode!=TEXT("ScenarioAegisBreach");
    const bool Joint=C.Combat.bDualFront;
    const float Bottom=Compact?(Joint?73.f:39.f):Late?241.f:204.f;
    WorldLabelObstacles.Emplace(FVector2D(X,Y),FVector2D(X+Width,Y+Bottom));
    auto Wings=[&](float Row)
    {
        const float Size=(Width-36.f)*.5f;
        Command(TEXT("SolarNorth"),C.Combat.FrontLabel(false),14,Row,Size,PC->CameraFocus.Y<0);
        Command(TEXT("SolarSouth"),C.Combat.FrontLabel(true),22+Size,Row,Size,PC->CameraFocus.Y>0);
    };
    DrawRect(FLinearColor(.004f,.012f,.023f,.955f),X,Y,Width,Bottom);
    DrawRect(Brass,X,Y,3,Bottom);
    const bool Deadline=C.Mode==TEXT("ScenarioAegisBreach");
    const int32 Remaining=FMath::Max(0,1800-Seconds);
    if(Compact)
    {
        if(Deadline)
            Line(FString::Printf(TEXT("%02d:%02d"),Remaining/60,Remaining%60),12,9,58,
                Remaining<=120?FLinearColor(1,.38f,.25f):Aqua,EOVTextRole::Numeric);
        Line(C.CurrentGoal(),Deadline?71:12,8,Width-(Deadline?290:231),White,EOVTextRole::Heading);
        Command(TEXT("SolarPrimary"),C.Caption(),Width-212,5,153,true);
        Command(TEXT("SolarExpand"),TEXT("펼침"),Width-54,5,48);
        if(Joint) Wings(38);
        return;
    }
    const FString Act=(C.bStandalone || Late)?Front(C):
        FString::Printf(TEXT("제 %02d 장    /    %s     %d · %d"),C.Chapter,FOVCampaign::Heading(C.Chapter),C.Objective+1,C.Chapter==8?2:3);
    Line(Act,15,9,Width-(Deadline?198.f:85.f),Brass,EOVTextRole::Button);
    if(Deadline)
    {
        Line(FString::Printf(TEXT("남은 시간 %02d:%02d"),Remaining/60,Remaining%60),Width-191,9,128,
             Remaining<=120?FLinearColor(1,.38f,.25f):Aqua,EOVTextRole::Numeric);
    }
    Line(C.CurrentGoal(),14,33,Width-26,White,EOVTextRole::Heading,1.31f);
    Command(TEXT("SolarFold"),TEXT("접기"),Width-58,5,50);
    FString Orders=Joint ? TEXT("아래 전대를 눌러 시점 전환 · 다른 전대도 계속 싸웁니다.") : Brief.Orders;
    if(Deadline)
        Orders=C.Chapter==9?TEXT("S3-C로 이동한 뒤 전초기지를 건설하세요."):
            C.Combat.bActive?TEXT("요새의 포격을 분산하고 전투함을 모아 차단기를 파괴하세요."):
            TEXT("S3-G1으로 진입하거나 시그너스 남부 관문으로 우회하세요.");
    if(C.Chapter==7 && C.Combat.bCaptured) Orders=TEXT("나포함 탈출을 눌러 특이점 중심에서 3.6 km 밖으로 호위하세요.");
    Line(Orders,15,65,Width-28,White);
    DrawRect(FLinearColor(.12f,.21f,.25f),X+14,Y+89,Width-28,1);
    if(CampaignPortraits)
        DrawTexture(CampaignPortraits,X+14,Y+96,61,61,Brief.Speaker/3.f,0,1.f/3,1);
    Line(Names[Brief.Speaker],87,95,Width-100,Aqua,EOVTextRole::Button);
    Line(!C.Message.IsEmpty() && Now<C.MessageUntil ? C.Message : C.Status(),87,139,Width-98,Brass,EOVTextRole::Body,.93f);
    Line(Brief.Dialogue,87,117,Width-96,Silver,EOVTextRole::Body,.94f);
    if(PC->bSimulationPaused)
        Command(TEXT("SolarResume"),TEXT("일시정지   /   Space 재개"),14,167,193);
    else
        Line(FString::Printf(TEXT("%02d:%02d    /    %.0f배속"),Seconds/60,Seconds%60,PC->SimulationSpeed),15,172,192,Aqua,EOVTextRole::Numeric);
    Command(TEXT("SolarPrimary"),C.Caption(),Width-240,167,226,true);
    if(Joint) Wings(202);
    else if(Late)
    {
        const auto& M=C.Map;
        const int32 At=C.Combat.bActive?C.Combat.Sector:C.GoalSector();
        Line((C.Combat.bActive?TEXT("교전   /   "):TEXT("목표   /   "))+FMap::Title(At),15,210,Width-250,Aqua,EOVTextRole::Button);
        const FString Build=(!C.bStandalone && !C.Combat.bActive && C.Primary()!=TEXT("Industry"))
            ? C.Industry.ActionLabel(9,0) : FString();
        if(!Build.IsEmpty())
            Command(TEXT("SolarIndustry"),Build,Width-240,202,226);
        else
        {
            FString Progress=TEXT("M   /   은하 전역도");
            if(M.bHunt)
                Progress=FString::Printf(TEXT("기함 %d / 1    생산 거점 %d / 3"),int(M.bFlagshipDown),
                    int(!M.Sites[FMap::Vega].bHostile)+int(!M.Sites[FMap::Helix].bHostile)+int(!M.Sites[FMap::Shipyard].bHostile));
            else if(M.bFinalUnlocked)
                Progress=M.Pincer()?TEXT("양면 협공   /   관문 2개 돌파"):M.GateOpen()?TEXT("오메가 진입   /   관문 1개 돌파"):TEXT("오메가 진입   /   관문 미돌파");
            else if(M.RaidTarget!=INDEX_NONE)
                Progress=FString::Printf(TEXT("%s 습격까지 %d초"),FMap::Locations[M.RaidTarget].Code,FMath::Max(0,FMath::CeilToInt(M.RaidSeconds)));
            else if(!M.Sites[FMap::Blockade].bHostile)
                Progress=FString::Printf(TEXT("코어 %d단계   /   전초 %d · %d"),M.CoreTier,M.Owned(),M.Limit());
            Line(Progress,Width-235,210,219,Silver);
        }
    }
    else if(!C.bStandalone)
        DrawRect(Brass,X,Y+Bottom-1,Width*FMath::Clamp(((C.Chapter-1)*3+C.Objective+1)/23.f,0.f,1.f),1);
}
