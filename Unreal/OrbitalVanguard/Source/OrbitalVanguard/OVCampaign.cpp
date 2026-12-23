#include "OVCampaign.h"
#include "OVController.h"
#include "OVHUD.h"
#include "OVShip.h"
#include "OVShipSystemsComponent.h"
#include "OVPlayScenarioSubsystem.h"
#include "OVCampaignAtlas.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
    constexpr int32 AegisMine=17;
    constexpr int32 Singularity=7;

    FName StepId(int32 Chapter,int32 Objective)
    {
        return FName(*FString::Printf(TEXT("C%02d-%d"),Chapter,Objective+1));
    }
}

bool FOVCampaign::IsMode(FName Name)
{
    return Name==TEXT("CampaignGuided") || Name==TEXT("CampaignSandbox") ||
        Name==TEXT("ScenarioAegisBreach") || Name==TEXT("ScenarioCygnusBoarding") ||
        Name==TEXT("ScenarioOmegaFinale");
}

void FOVCampaign::SyncStock()
{
    Map.bAegisChallenge=Mode==TEXT("ScenarioAegisBreach");
    Map.bGuided=Mode==TEXT("CampaignGuided");
    Map.bTwoWings=Mode==TEXT("ScenarioOmegaFinale");
    Map.Stock=Industry.Balance();
    Map.CoreTier=Industry.CoreTier();
    const bool bReady=Chapter==9 && !bStandalone && !Map.Sites[FOVCampaignMap::Blockade].bHostile &&
        Map.CoreTier>=4 && Industry.HasCapitalYard() && Industry.HasCapitalDock();
    if(bReady && !Grants.Contains(TEXT("OmegaClearance")))
    {
        Grants.Add(TEXT("OmegaClearance"));
        Message=TEXT("초대형함 지원망 완성 · 오메가 최종 공세 승인");
        bCheckpoint=true;
    }
    Map.bFinalUnlocked=bStandalone || bReady;
}

bool FOVCampaign::Begin(AOVController& PC,FName Name,const TArray<uint8>* Save)
{
    Mode=Name;
    bStandalone=Name.ToString().StartsWith(TEXT("Scenario"));
    PC.bSimulationPaused=true;
    PC.HitResultTraceDistance=2200000;
    if(Name==TEXT("CampaignSandbox")) Chapter=9;
    if(Name==TEXT("ScenarioAegisBreach")) Chapter=6;
    if(Name==TEXT("ScenarioCygnusBoarding")) Chapter=7;
    if(Name==TEXT("ScenarioOmegaFinale")) Chapter=9;
    if(!Industry.Initialize(PC,Chapter!=1,Save!=nullptr)) return false;
    Map.bTwoWings=Name==TEXT("ScenarioOmegaFinale");
    Map.bGuided=Name==TEXT("CampaignGuided");
    if(Save)
    {
        FMemoryReader Reader(*Save,true);
        Serialize(Reader,PC);
        if(Reader.IsError() || !Reader.AtEnd() || !Map.IsValid()) return false;
        SyncStock();
        PC.bSimulationPaused=true;
        PC.UpdateCamera();
        if(Chapter==9 && !Combat.bActive) ShowAtlas(PC,true);
        Message=TEXT("지휘 기록 복원 완료 · Space로 재개");
        LastTransmission=FPlatformTime::Seconds();
        return true;
    }
    if(Chapter!=1)
    {
        Map.StartSandbox();
        Map.bDirector=!bStandalone;
        if(bStandalone)
        {
            Industry.PromoteToTier3();
            if(!Combat.GrantScenarioFleet(PC)) return false;
        }
        if(Chapter==6) Map.StartAegis();
        if(Chapter==7) Map.FleetSector=Singularity;
        if(Map.bTwoWings) Map.StartOmega();
        PC.FrameEngagement();
    }
    SyncStock();
    Enter(PC);
    if(Mode==TEXT("CampaignSandbox") || Chapter==6 || Map.bTwoWings) ShowAtlas(PC,true);
    return !Combat.bFailed;
}

void FOVCampaign::Enter(AOVController& PC)
{
    LastTransmission=FPlatformTime::Seconds();
    bFolded=bBriefExpanded=false;
    Message.Reset();
    if(Chapter==7 && !Grants.Contains(TEXT("CoreIII")))
    {
        Industry.PromoteToTier3();
        Grants.Add(TEXT("CoreIII"));
    }
    if(Chapter==2 || (Chapter==3 && Objective==0) || (Chapter==5 && Objective==0))
    {
        ShowAtlas(PC,false);
        Industry.SetView(PC,true);
    }
    else if(Industry.IsOpen(PC))
    {
        Industry.SetView(PC,false);
    }
    Map.SelectedSector=GoalSector();
    if(Map.SelectedSector<0 || Map.SelectedSector>=FOVCampaignMap::Sectors) Map.SelectedSector=Map.FleetSector;
    if(Chapter==9 && !bStandalone)
    {
        Map.bDirector=true;
        SyncStock();
        Map.SelectedSector=GoalSector();
    }
    UpdateScene(PC);
    bCheckpoint=true;
    UE_LOG(LogTemp,Display,TEXT("SOLARIS %s · %s"),*StepId(Chapter,Objective).ToString(),*CurrentGoal());
}

void FOVCampaign::UpdateScene(AOVController& PC)
{
    if(Combat.bActive || Combat.bFailed || bLost || bWon) return;
    const bool bBreach=Mode==TEXT("ScenarioAegisBreach");
    const bool bAmbush=Chapter==6 && Map.bInterdicted && !Map.bRetreated &&
        (!bBreach || (Map.bAcknowledged && Map.FleetSector==FOVCampaignMap::Blockade));
    if(Chapter==1 || (Chapter==4 && Map.bPolicyChosen && Objective==2) ||
       (Chapter==5 && Objective==2) || bAmbush ||
       (Chapter==7 && Map.FleetSector==Singularity) ||
       (Chapter==9 && Map.BattleSector!=INDEX_NONE))
    {
        if(bBreach) Map.BattleSector=FOVCampaignMap::Blockade;
        if(Chapter!=6 || bBreach) ShowAtlas(PC,false);
        Industry.SetView(PC,false);
        if(!Combat.Start(PC,Chapter,Objective,Chapter==6 ? FOVCampaignMap::Blockade : Map.BattleSector))
        {
            Combat.bFailed=true;
            Message=TEXT("전력 배치 실패 · 최근 지휘 기록을 확인하세요.");
        }
    }
}

bool FOVCampaign::Achieved() const
{
    switch(Chapter)
    {
    case 1: return Combat.Done(Objective);
    case 2: return Industry.Satisfied(Chapter,Objective);
    case 3: return Objective==0 ? Industry.Satisfied(Chapter,0) : Objective==1 ? Map.bBeltResource : Map.Deliveries>=1 && Map.Sites[FOVCampaignMap::Belt].bShuttle;
    case 4: return Objective==0 ? Map.bSouthBeacon : Objective==1 ? Map.bNorthFortified : Map.bPolicyChosen && Combat.Done(Objective);
    case 5: return Objective==0 ? Industry.Satisfied(Chapter,0) : Objective==1 ? Map.bCygnusJump : Combat.Done(Objective);
    case 6: return Objective==0 ? Map.bInterdicted && Map.bAcknowledged : Objective==1 ? Map.bRetreated : Map.bBypassScouted;
    case 7: return Combat.bActive && Combat.Done(Objective);
    case 8: return Objective==0 ? bHandover && Industry.CoreTier()>=3 : Map.bDirectiveChosen && Map.bDirector;
    default: return false;
    }
}

void FOVCampaign::Tick(AOVController& PC,float Seconds)
{
    if(bWon || bLost) { PC.bSimulationPaused=true; return; }
    const auto* HUD=Cast<AOVHUD>(PC.GetHUD());
    if(HUD && (HUD->bPauseMenu || HUD->IsTitleScreenOpen())) return;
    Industry.Advance(PC,Seconds);
    Map.bTransportReady=bStandalone || Industry.HasTransport(PC);
    SyncStock();
    if(Seconds>0)
    {
        const FVector Before=Map.Stock;
        Map.Advance(Seconds,Chapter);
        if(!Before.Equals(Map.Stock)) Industry.ApplyDelta(Map.Stock-Before);
    }
    UpdateScene(PC);
    if(Map.bAutoPause)
    {
        Map.bAutoPause=false;
        PC.bSimulationPaused=true;
        Message=Map.Notice;
    }
    Combat.Step(PC,Seconds);
    const bool bBreach=Mode==TEXT("ScenarioAegisBreach");
    if(bStandalone && (Combat.bFailed || (bBreach && PC.SimulationSeconds>=1800)))
    {
        bLost=true;
        if(Map.bTwoWings && Combat.bFailed && !Map.Pincer())
        {
            // An isolated wing can be lost without ending the operation.
            for(AOVShip* Ship:PC.Ships)
                if(IsValid(Ship) && Ship->bFriendly && Ship->Systems && Ship->Systems->CanAct() &&
                   (Ship->HullDefinitionId=="dreadnought" || Ship->HullDefinitionId=="battlecarrier"))
                { bLost=false; break; }
        }
    }
    if(bBreach && !bLost)
    {
        if(Chapter==6 && Combat.bActive && Combat.Done(0))
        {
            Map.ResolveBattle(true);
            Combat.End(PC);
            Chapter=9;
            Map.SelectedSector=AegisMine;
            ShowAtlas(PC,true);
            bCheckpoint=true;
        }
        bWon=Chapter==9 && Map.Sites[AegisMine].Post!=FOVCampaignMap::EPost::None;
    }
    else if(!bLost && Chapter==9 && Combat.bActive && (Combat.bFailed || Combat.Done(0)))
    {
        const bool bSuccess=!Combat.bFailed;
        const bool bDual=Combat.bDualFront;
        if (bDual) Map.ResolveJointBattle(Combat.NorthWon(),Combat.SouthWon());
        else Map.ResolveBattle(bSuccess);
        Combat.End(PC);
        if(!Map.bVictory && !Map.bDefeat)
        {
            Message=Map.Notice;
            PC.bSimulationPaused=true;
            ShowAtlas(PC,true);
        }
        bCheckpoint=bSuccess;
        if(!bDual && Map.bTwoWings && !bSuccess && !Map.StoppedAtGate() && !Map.Pincer())
            Map.Action(Map.bSouthWing ? "MapNorthWing" : "MapSouthWing",Chapter);
    }
    else if(!bLost && !Combat.bFailed && Achieved())
    {
        Completed.Add(StepId(Chapter,Objective));
        if(Chapter==7 && Objective==0) Map.bSafeOrbit=true;
        if(Chapter==6 && Objective==1 && Combat.bActive) Combat.End(PC);
        if(++Objective >= (Chapter==8?2:3))
        {
            if(Combat.bActive) Combat.End(PC);
            if(bStandalone) { bWon=true; Objective=2; }
            else { ++Chapter; Objective=0; }
        }
        if(!bWon) Enter(PC);
    }
    if(Chapter==9 && !bStandalone)
    {
        if(!Map.Sites[FOVCampaignMap::Blockade].bHostile && !Completed.Contains(TEXT("ActIII")))
        {
            Completed.Add(TEXT("ActIII"));
            bCheckpoint=true;
            Message=TEXT("아이기스 직항로 복구 · 초대형함을 운용할 기반을 확보하세요.");
        }
        if(Map.bFinalUnlocked) Completed.Add(TEXT("ActIV"));
        if(!Combat.bActive && !Map.bDefeat) Map.CheckEnding();
    }
    bLost|=Map.bDefeat;
    bWon|=Map.bVictory;
    if(bWon||bLost)
    {
        // Do not carry a tactical order receipt into the result panel.
        Message.Reset();
        ShowAtlas(PC,false);
        Industry.SetView(PC,false);
        PC.bSimulationPaused=true;
        return;
    }
    if(Message!=LastMessage)
    {
        LastMessage=Message;
        MessageUntil=FPlatformTime::Seconds()+6.;
    }
    if(bCheckpoint)
    {
        bCheckpoint=false;
        if(!Combat.bFailed && !SaveGame(PC,false))
        {
            Message=TEXT("자동 저장 실패 · 이전 지휘 기록을 유지합니다.");
            MessageUntil=FPlatformTime::Seconds()+6.;
        }
    }
}

bool FOVCampaign::Action(AOVController& PC,FName Key)
{
    if(Key==TEXT("Primary")) Key=Primary();
    if(Key=="Fold" || Key=="Expand")
    {
        bBriefExpanded=Key=="Expand";
        bFolded=!bBriefExpanded;
        return true;
    }
    if(Key==TEXT("Save"))
    {
        if(Combat.bFailed || bLost || bWon)
        {
            Message=TEXT("종료된 교전입니다. 직전 지휘 기록에서 재개하세요.");
            MessageUntil=FPlatformTime::Seconds()+6.;
            return false;
        }
        const bool bSaved=SaveGame(PC,true);
        Message=bSaved ? TEXT("수동 저장 완료") : TEXT("저장 실패 · 저장 공간을 확인하세요.");
        MessageUntil=FPlatformTime::Seconds()+5.;
        return bSaved;
    }
    if(Key==TEXT("MapClose")) { ShowAtlas(PC,false); return true; }
    if(bWon || bLost) return false;
    if(Key==TEXT("MapPause")) { PC.Action(TEXT("Pause")); return true; }
    if(Key==TEXT("Map1")||Key==TEXT("Map2")||Key==TEXT("Map3"))
    {
        PC.Action(FName(*FString(TEXT("Speed")).Append(Key.ToString().Right(1))));
        return true;
    }
    if(Key==TEXT("Atlas"))
    {
        if(Chapter<3 && !bStandalone) { Message=TEXT("코어 II 승격 작전에서 전역도가 열립니다."); return false; }
        ShowAtlas(PC,!bMapOpen); return true;
    }
    if(Key==TEXT("Base"))
    {
        if(Chapter==1) { Message=TEXT("정찰대 격퇴 후 기지 통제권이 열립니다."); return false; }
        ShowAtlas(PC,false);
        Industry.SetView(PC,!Industry.IsOpen(PC)); return true;
    }
    if(Key.ToString().StartsWith(TEXT("Map")) && bMapOpen)
    {
        SyncStock();
        const FVector Before=Map.Stock;
        Map.bTransportReady=bStandalone || Industry.HasTransport(PC);
        if(Combat.bActive && !Key.ToString().StartsWith(TEXT("MapSector")) && Chapter==9)
        {
            Map.Notice=TEXT("교전 중입니다. 전술 화면으로 복귀하세요.");
            return false;
        }
        if (Key=="MapPincer" && Map.bGuided && !Combat.CanSplitWings(PC))
        {
            Map.Notice=TEXT("양익 협공에는 출항한 전투함이 두 척 이상 필요합니다.");
            return false;
        }
        if(!Map.Action(Key,Chapter)) return false;
        if(Chapter==9 && Key==TEXT("MapAttack")) bCheckpoint=true;
        Industry.ApplyDelta(Map.Stock-Before);
        SyncStock();
        return true;
    }
    if(Key==TEXT("Rally") && Chapter==1)
    {
        PC.ClearSelection();
        for(AOVShip* Ship:PC.Ships)
            if(IsValid(Ship) && Ship->bFriendly && (Ship->HullDefinitionId==TEXT("frigate") || Ship->HullDefinitionId==TEXT("corvette")))
                PC.SelectAdditional(Ship);
        return !PC.Selection.IsEmpty();
    }
    if(Key==TEXT("Industry") && (Primary()==Key || (Chapter==9 && !bStandalone && !Combat.bActive))) return Industry.Act(PC);
    if(Key==TEXT("Handover") && Chapter==8) { bHandover=true; return true; }
    return Combat.Action(PC,Key);
}

void FOVCampaign::ShowAtlas(AOVController& PC,bool bShow)
{
    if(bShow==bMapOpen) return;
    if(!bShow) { PC.HideCampaignOverlay(); bMapOpen=false; return; }
    if(UGameViewportClient* View=PC.GetWorld()->GetGameViewport())
    {
        PC.CancelRightMove();
        PC.bFleetDrag=false;
        PC.Action(TEXT("Cancel"));
        SyncStock();
        bMapOpen=true;
        PC.CampaignOverlay=SNew(SOVCampaignAtlas).Controller(&PC);
        View->AddViewportWidgetContent(PC.CampaignOverlay.ToSharedRef(),200);
    }
}

void FOVCampaign::Close(AOVController& PC)
{
    ShowAtlas(PC,false);
    Combat.End(PC);
    Industry.Shutdown(PC);
}

bool AOVController::IsCampaignAtlasOpen() const { return Campaign && Campaign->bMapOpen; }

void AOVController::HideCampaignOverlay()
{
    if(!CampaignOverlay) return;
    if(GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(CampaignOverlay.ToSharedRef());
    CampaignOverlay.Reset();
    if(FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocusToGameViewport();
}

void AOVController::EndCampaign()
{
    HideCampaignOverlay();
    if(Campaign) Campaign->Close(*this);
    Campaign.Reset();
}

bool AOVController::BeginCampaign(FName Mode)
{
    Campaign=MakeShared<FOVCampaign>();
    return Campaign->Begin(*this, Mode, PendingCampaignSave.IsEmpty()?nullptr:&PendingCampaignSave);
}

bool AOVController::CampaignAction(FName Command)
{
    if(Command==TEXT("Menu")) { ShowCampaignMenu(); return true; }
    if(Command==TEXT("Back")) { HideCampaignOverlay(); return true; }
    if(Command==TEXT("CampaignExit") || (Command==TEXT("Primary") && Campaign && (Campaign->bWon||Campaign->bLost)))
    {
        LeavePlayScenario();
        if(auto* HUD=Cast<AOVHUD>(GetHUD())) HUD->OpenTitleScreen();
        ShowCampaignMenu();
        return true;
    }
    if(FOVCampaign::IsMode(Command)) return StartPlayScenario(Command);
    if(Command==TEXT("LoadActIII") || Command==TEXT("LoadActIIISample") || Command==TEXT("Resume") || Command==TEXT("Load") || Command==TEXT("ResumeBattle") || Command==TEXT("LoadBattle"))
    {
        const FString SlotName=Command==TEXT("LoadActIII") ? FString(TEXT("AutoSave_CampaignAct3_Start")) :
            Command==TEXT("LoadActIIISample") ? FString(TEXT("OVSolarisAct3Sample")) :
            FOVCampaign::Slot(Command==TEXT("Load") || Command==TEXT("LoadBattle"),Command.ToString().EndsWith(TEXT("Battle")));
        if(!FOVCampaign::Read(SlotName,PendingCampaignSave))
        {
            if(Campaign)
            {
                Campaign->Message=TEXT("기록을 열 수 없습니다. 전역 선택에서 다른 저장을 선택하세요.");
                Campaign->MessageUntil=FPlatformTime::Seconds()+6.;
            }
            return false;
        }
        FMemoryReader Check(PendingCampaignSave,true);
        FName Name;
        Check<<Name;
        // Manual loads and title menu choices are explicit. An in-session retry
        // must never silently launch the last operation from a shared slot.
        const bool bRetry=Campaign && (Command=="Resume" || Command=="ResumeBattle");
        const bool bResult=!Check.IsError() && FOVCampaign::IsMode(Name) &&
            (!bRetry || Name==Campaign->Mode) && StartPlayScenario(Name);
        PendingCampaignSave.Reset();
        if(!bResult && Campaign)
        {
            Campaign->Message=TEXT("이 작전의 자동 저장이 없습니다. 전역 선택에서 기록을 확인하세요.");
            Campaign->MessageUntil=FPlatformTime::Seconds()+6.;
        }
        return bResult;
    }
    return Campaign && Campaign->Action(*this,Command);
}

FString AOVController::CampaignReport() const
{
    if(!Campaign) return TEXT("Idle");
    const auto& C=*Campaign;
    return FString::Printf(TEXT("%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%s|%s|%s|%s"),
        *C.Mode.ToString(),C.Chapter,C.Objective,C.Map.FleetSector,C.Map.CoreTier,C.Map.Deliveries,
        int(C.bMapOpen),int(C.Combat.bActive),int(C.bWon),int(C.bLost),
        *C.Primary().ToString(),*C.Status(),*C.Message,*C.Map.Notice) +
        FString::Printf(TEXT("|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%s|%d|%d|%d|%d"),
            C.GoalSector(),int(C.Map.bFinalUnlocked),int(C.Map.GateOpen()),int(C.Map.Pincer()),int(C.Map.IndustryDown()),
            int(C.Map.bFlagshipDown),int(C.Map.bAlternativeVictory),int(C.Map.StoppedAtGate()),C.Map.RaidTarget,
            C.Map.Stock.X,C.Map.Stock.Y,C.Map.Stock.Z,*C.Industry.ActionLabel(C.Chapter,C.Objective),
            int(C.Map.bSouthWing),C.Map.ReserveSector,int(C.Map.InTransit()),int(C.Map.bFlanked));
}
