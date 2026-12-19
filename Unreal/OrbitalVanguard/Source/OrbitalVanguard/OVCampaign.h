#pragma once

#include "CoreMinimal.h"
#include "OVCampaignMap.h"
#include "OVCampaignBase.h"
#include "OVCampaignCombat.h"

class AOVController;

struct FOVTransmission
{
    const TCHAR* Goal;
    const TCHAR* Orders;
    const TCHAR* Dialogue;
    const TCHAR* Command;
    const TCHAR* Caption;
    int32 Speaker;
};

// Single-player commander's active campaign. The controller owns the session, the
// world scenario subsystem owns its fleet, and changing chapters never reloads a level.
struct FOVCampaign
{
    FName Mode;
    int32 Chapter = 1;
    int32 Objective = 0;
    FOVCampaignBase Industry;
    FOVCampaignCombat Combat;
    FOVCampaignMap Map;
    bool bMapOpen = false;
    bool bFolded = false;
    // A player can expand an automatically condensed briefing for this objective.
    bool bBriefExpanded = false;
    bool CompactBrief(bool bCrowded) const { return bFolded || (bCrowded && !bBriefExpanded); }
    bool bHandover = false;
    bool bWon = false;
    bool bLost = false;
    bool bStandalone = false;
    bool bCheckpoint = false;
    FString Message;
    FString LastMessage;
    double LastTransmission = 0;
    double MessageUntil = 0;
    TSet<FName> Completed;
    TSet<FName> Grants;
    static bool IsMode(FName Name);
    static const TCHAR* Heading(int32 Stage);
    static FString Slot(bool bManual, bool bSeparate);
    static FString Preview(const FString& SlotName);
    static bool Read(const FString& SlotName,TArray<uint8>& Payload);
    const FOVTransmission& Brief() const;
    int32 GoalSector() const;
    FString CurrentGoal() const;
    FString Status() const;
    FName Primary() const;
    FString Caption() const;
    void Tick(AOVController& PC,float Seconds);
    bool Action(AOVController& PC,FName Name);
    bool Begin(AOVController& PC,FName Name,const TArray<uint8>* Save);
    void Close(AOVController& PC);
    bool SaveGame(AOVController& PC,bool bManual);
    void ShowAtlas(AOVController& PC,bool bShow);
private:
    friend class FOVGuidedIndustryResumeTest;
    void Enter(AOVController& PC);
    bool Achieved() const;
    void UpdateScene(AOVController& PC);
    void SyncStock();
    void Serialize(FArchive& Ar,AOVController& PC);
};
