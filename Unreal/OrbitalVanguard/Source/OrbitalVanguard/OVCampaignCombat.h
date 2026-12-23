#pragma once

#include "CoreMinimal.h"

class AOVController;
class AOVShip;

// The controller's ordinary combat clock owns movement, firing, PD, crew and aircraft.
// This director only deploys forces, issues AI orders and observes mission conditions.
struct FOVCampaignCombat
{
    bool Start(AOVController& PC, int32 Chapter, int32 Objective, int32 BattleSector = INDEX_NONE);
    void End(AOVController& PC);
    void Step(AOVController& PC, float GameDelta);
    bool Done(int32 Objective) const;
    bool Action(AOVController& PC, FName Name);
    FString Caption(FName Name) const;
    FString Status() const;
    void Serialize(FArchive& Ar, AOVController& PC);
    bool GrantScenarioFleet(AOVController& PC);
    AOVShip* Spawn(AOVController& PC, FName Hull, bool bFriendly, FVector Location, int32 Bays = 0);
    // Joint sieges run on the existing combat clock, never on a second simulator.
    bool bDualFront = false;
    bool CanSplitWings(AOVController& PC) const;
    bool NorthWon() const { return North.bWon; }
    bool SouthWon() const { return South.bWon; }
    FString FrontLabel(bool bSouth) const;
    void SerializeFronts(FArchive& Ar,AOVController& PC);
    bool bActive = false, bFailed = false;
    int32 Sector = INDEX_NONE;
    FVector Alpha = FVector(56500, 0, 28000);
    bool bLanded = false;
    bool bCaptured = false;
    bool bLaunched = false;
    bool bWeakened = false;
    bool bBoarding = false;
    bool bRepaired = false;
    bool bCleared = false;
    bool bQueued = false;
    int32 Stage = 0;
private:
    struct FFrontState
    {
        int32 LineShips=0;
        bool bWon=false, bLost=false;
        bool Done() const { return bWon || bLost; }
    };
    FFrontState North, South;
    TWeakObjectPtr<AOVShip> SouthFortress;
    bool PrepareWings(AOVController& PC);
    bool DeployGates(AOVController& PC);
    void UpdateFronts(AOVController& PC);
    void FocusFront(AOVController& PC,int8 Wing) const;
    bool bGranted = false, bStandalone = false, bOmega = false, bHole = false;
    bool bSurveyed = false, bReached = false, bCameraMoved = false, bAssisting = false;
    bool bHarassed = false, bWarned = false, bSafeOrbit = false, bEscaped = false;
    bool bEngaging = false, bRepairOrdered = false, bLifeDisabled = false;
    int32 Wave = 0, Targets = 0, Hulls = 0, Shields = 0;
    float Elapsed = 0, UntilDecision = 0, HarassSeconds = 0, OrbitSeconds = 0;
    FVector InitialCamera = FVector::ZeroVector;
    TWeakObjectPtr<AOVShip> Fortress, Flagship, AirDefense, Harasser, RepairTarget;
    TWeakObjectPtr<AOVShip> SuspendedApproach; // Derived from the live transport manifest.
    TArray<TWeakObjectPtr<AOVShip>> Deployed;
    TArray<TWeakObjectPtr<AOVShip>> Parked;
    TArray<uint8> Retry;
    FString Report;

    void SetupEnvironment(AOVController& PC);
    void PrepareRoster(AOVController& PC);
    bool AddHeroes(AOVController& PC, AOVShip* Ship, int32 Count, bool bBoard);
    bool Deploy(AOVController& PC);
    bool SpawnWave(AOVController& PC);
    void SetFortress(AOVController& PC, AOVShip* Ship, bool bFinal);
    void Command(AOVController& PC);
    void NavigateOrbit(AOVController& PC, float Delta);
    void ObserveBoarding(AOVController& PC);
    void ObserveTraining(AOVController& PC);
    void ObserveRepair(AOVController& PC);
    bool Repair(AOVController& PC);
    bool SendTeam(AOVController& PC);
    void SaveState(FArchive& Ar, AOVController& PC, bool bInPlace);
};
