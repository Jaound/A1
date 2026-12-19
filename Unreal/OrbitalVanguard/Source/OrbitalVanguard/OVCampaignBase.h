#pragma once

#include "CoreMinimal.h"
#include "OVBaseBuildState.h"

class AOVBasePresentation;
class AOVController;
class AOVShip;

/** The station owns the build grid, balance, production orders and dock reservations. */
struct FOVCampaignBase
{
    bool Initialize(AOVController& PC, bool bSkip, bool bRestoring = false);
    void Shutdown(AOVController& PC);
    void Advance(AOVController& PC, float Seconds);
    bool Act(AOVController& PC);
    bool Satisfied(int32 Chapter, int32 Objective) const;
    void PromoteToTier3();
    void Serialize(FArchive& Ar, AOVController& PC);
    void SetView(AOVController& PC, bool bOpen);
    bool IsOpen(AOVController& PC) const;

    OVBase::Resources Stock() const;
    bool Spend(OVBase::Resources Price);
    void Deposit(OVBase::Resources Cargo);
    void ApplyDelta(FVector Change);
    FVector Balance() const;
    int32 CoreTier() const;
    int32 ActiveMiners() const;
    FString Status() const;
    FString ActionLabel(int32 Chapter, int32 Objective) const;
    bool AssignMiners(AOVController& PC);
    bool HasTransport(const AOVController& PC) const;
    bool HasCapitalYard() const;
    bool HasCapitalDock() const;
    TWeakObjectPtr<AOVBasePresentation> Station;

private:
    struct FMiner
    {
        TWeakObjectPtr<AOVShip> Ship;
        bool bInbound = false;
        float Extraction = 0;
    };
    TArray<FMiner> Miners;
    int32 AsteroidId = 0;
    int32 LastChapter = 0;
    bool bEmergencySupply = false;
    bool bCoreSupplied = false;
    bool bYardSupplied = false;
    bool bFrigateBuilt = false;
    bool bDestroyersRequested = false;
    bool bTransportGranted = false;
    bool bShuttleInbound = false;
    void UpdateTransport(AOVController& PC);
    void AdvanceMining(AOVController& PC, float Seconds);
    void ApplyChapter(AOVController& PC);
    bool OrderShip(FName Hull);
    bool ExpandStorage();
};
