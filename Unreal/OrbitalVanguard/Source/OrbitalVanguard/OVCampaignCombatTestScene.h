#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "OVCampaign.h"
#include "OVCalibration.h"
#include "OVCarrierSubsystem.h"
#include "OVCombatSubsystem.h"
#include "OVController.h"
#include "OVHeroSubsystem.h"
#include "OVInteriorSubsystem.h"
#include "OVPointDefenseSubsystem.h"
#include "OVTransportSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace OVCampaignCombatTest
{
    struct FScene
    {
        UGameInstance* GI = NewObject<UGameInstance>();
        UWorld* World = UWorld::CreateWorld(EWorldType::Game,false);
        AOVController* PC = nullptr;
        explicit FScene(int32 Seed = 260112)
        {
            // Production and combat both destroy actors during world cleanup.
            // Keep the context registered until all subsystems have shut down.
            GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
            GI->Init();
            World->SetGameInstance(GI);
            PC = World->SpawnActor<AOVController>();
            PC->Combat = World->GetSubsystem<UOVCombatSubsystem>();
            PC->Carrier = World->GetSubsystem<UOVCarrierSubsystem>();
            PC->Transport = World->GetSubsystem<UOVTransportSubsystem>();
            PC->PointDefense = World->GetSubsystem<UOVPointDefenseSubsystem>();
            PC->Interior = World->GetSubsystem<UOVInteriorSubsystem>();
            PC->Heroes = GI->GetSubsystem<UOVHeroSubsystem>();
            PC->Campaign = MakeShared<FOVCampaign>();
            PC->Campaign->Mode = TEXT("CampaignGuided");
            OVCalibration::BeginSession(*PC->Combat,Seed);
            PC->PointDefense->Reset();
            PC->Transport->ResetScenario({});
            PC->Interior->ResetScenario({});
        }
        ~FScene()
        {
            World->DestroyWorld(false);
            GI->Shutdown();
            GEngine->DestroyWorldContext(World);
        }
    };
}
#endif
