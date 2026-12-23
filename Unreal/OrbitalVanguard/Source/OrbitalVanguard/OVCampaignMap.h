#pragma once
#include "CoreMinimal.h"

// A sector index is a stable save key. Never reorder the authored atlas.
struct FOVCampaignMap
{
    static constexpr int32 Systems = 6, Sectors = 40;
    static constexpr int32 Home = 0, Belt = 1, North = 4, South = 5, Cygnus = 9, Bypass = 10;
    static constexpr int32 Blockade = 13, AegisNorth = 14, Vega = 20, Helix = 27, Omega = 34;
    static constexpr int32 VegaStaging = 25, HelixStaging = 32, Shipyard = 35, Flagship = 36;
    static constexpr int32 NorthFort = 38, SouthFort = 39;
    static constexpr int32 SafeBoundaryMetres = 2000;
    enum class EPost : uint8 { None, Foundation, Mine, Fort };
    enum class EModule : uint8 { Empty, Interdictor, Rail, Flak, Beam, Missile, Lance, Dock };
    enum class EConvoy : uint8 { Undecided, Hold, Clear, Escort };
    enum class EDirective : uint8 { Undecided, Breakthrough, Logistics, Offensive };
    struct FSite
    {
        EPost Post = EPost::None;
        bool bSeen = false, bBeacon = false, bShuttle = false, bHostile = false;
        float ShuttleSeconds = 0;
        EModule Modules[8]{};
        uint8 Marks[8]{};
        int32 Count(EModule Type) const;
        int32 Guns() const;
        int32 Used() const { return 8 - Count(EModule::Empty); }
    };
    struct FLocation
    {
        int32 System;
        const TCHAR* Code;
        const TCHAR* Name;
        const TCHAR* Environment;
        FVector2D UV;
    };
    struct FLane { int32 From, To; };
    static const FLocation Locations[Sectors];
    static const FLane Lanes[10];
    static const TCHAR* const SystemNames[Systems];
    static int32 GatePeer(int32 Sector);
    static int32 Goal(int32 Chapter, int32 Objective);
    static FString Title(int32 Sector);
    static bool Accessible(int32 Sector, int32 Chapter);
    static bool Linked(int32 A, int32 B);

    FOVCampaignMap();
    FSite Sites[Sectors];
    FVector Stock = FVector::ZeroVector;
    int32 CoreTier = 1, FleetSector = Home, SelectedSector = Home;
    int32 BattleSector = INDEX_NONE, Deliveries = 0;
    bool bBeltResource = false, bSouthBeacon = false, bNorthFortified = false;
    bool bPolicyChosen = false, bCygnusJump = false, bInterdicted = false;
    bool bAcknowledged = false, bRetreated = false, bBypassScouted = false;
    bool bSafeOrbit = false, bDirectiveChosen = false, bDirector = false;
    bool bVictory = false, bDefeat = false, bAutoPause = false;
    FString Notice;

    int32 TransitTo = INDEX_NONE, Destination = INDEX_NONE, ReturnGate = INDEX_NONE;
    float LegSeconds = 0, Remaining = 0, SlowestSpeed = 100;
    int32 CommandLevel = 0, EngineeringLevel = 0, RaidTarget = INDEX_NONE, RaidNumber = 0;
    float RaidSeconds = 180;
    EConvoy Policy = EConvoy::Undecided;
    EDirective Directive = EDirective::Undecided;
    bool bRetreating = false;
    // Refreshed from the owning fleet, never persisted as a second ship.
    bool bTransportReady = true;
    bool bAegisChallenge = false;
    bool bFlanked = false;
    bool bFinalUnlocked = true;
    // Mode switches are derived by the owner, sector ownership stays in the existing save record.
    bool bGuided = false, bTwoWings = false, bSouthWing = false, bJointAdvance = false;
    bool bFlagshipDown = false, bAlternativeVictory = false, bHunt = false;
    int32 ReserveSector = HelixStaging;
    bool GateOpen() const { return !Sites[NorthFort].bHostile || !Sites[SouthFort].bHostile; }
    bool Pincer() const { return !Sites[NorthFort].bHostile && !Sites[SouthFort].bHostile; }
    bool IndustryDown() const { return !Sites[Vega].bHostile && !Sites[Helix].bHostile && !Sites[Shipyard].bHostile; }
    int32 WingGate() const { return bSouthWing ? SouthFort : NorthFort; }
    bool JointFronts() const
    {
        return bJointAdvance && !bSouthWing && FleetSector==NorthFort && ReserveSector==SouthFort && !GateOpen();
    }
    FString PincerRestriction() const;
    float JointTravelTime() const;
    int32 FrontGoal() const;
    int32 DefenseAt(int32 Sector) const;
    int32 RaidStrength() const { return 2 + FMath::Min(4,RaidNumber/3); }
    void StartOmega();
    void SerializeFront(FArchive& Ar);
    void CheckEnding();
    bool InTransit() const { return TransitTo != INDEX_NONE; }
    bool StoppedAtGate() const { return ReturnGate != INDEX_NONE && !bRetreating; }
    int32 Owned() const;
    int32 Limit() const;
    int32 Slots(int32 At) const;
    float LegTime(int32 A, int32 B) const;
    float Route(int32 To, int32 Chapter, TArray<int32>& Hops) const;
    float ShuttlePeriod(int32 At) const;
    FVector Cargo(int32 At) const;
    void StartSandbox();
    void StartAegis();
    bool Action(FName Command, int32 Chapter);
    void Advance(float GameSeconds, int32 Chapter);
    void ResolveBattle(bool bWon);
    void ResolveJointBattle(bool bNorthWon, bool bSouthWon);
    void Serialize(FArchive& Ar);
    bool IsValid() const;
private:
    bool Travel(int32 To, int32 Chapter);
    void Arrive(int32 Chapter);
    bool IsValidGuidedAdvance() const;
    void RefreshObjectives();
    void AdvanceDirector(float Seconds);
    bool Pay(int32 Common, int32 Advanced);
    bool Reject(const FString& Reason);
};
