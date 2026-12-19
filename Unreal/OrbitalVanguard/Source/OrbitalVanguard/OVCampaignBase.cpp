#include "OVCampaignBase.h"

#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "OVBasePresentation.h"
#include "OVCalibration.h"
#include "OVCampaign.h"
#include "OVController.h"
#include "OVHUD.h"
#include "OVLogisticsSubsystem.h"
#include "OVShip.h"
#include "OVShipSystemsComponent.h"

namespace OVCampaignIndustry
{
using namespace OVBase;
constexpr int32 HullProject = static_cast<int32>(Technology::HullMedium);
constexpr int32 MinerLoad = 80;
constexpr float OreReserve = 250000.f;
const FVector OreSite(-62000,42000,0);
const FVector Depot(-23500,15000,0);
constexpr Module WestCorridor{Kind::Corridor,{-3,0,0},2};
constexpr Module WestStorage{Kind::Storage,{-4,0,0},2};

bool BuildStartingStation(BuildState& Base, bool bSkip, bool bSandbox=false)
{
    // Each starter module is commissioned once. Use the same footprint, socket,
    // cost and capacity validation as player construction.
    if (bSkip && (!Base.GrantCoreUpgrade() || !Base.UnlockTechnology(Technology::HullMedium))) return false;
    const auto Install = [&](Module Item)
    {
        Base.Deposit(Def(Item.Type).Price);
        return Base.Start(Item,false,true);
    };
    const Module Seed[] = {
        {Kind::Corridor,{0,3,0},1},
        bSkip ? Module{Kind::YardMedium,{-5,4,0}} : Module{Kind::Yard,{-3,4,0}},
        {Kind::Junction,{3,0,0}}, {Kind::Storage,{4,0,0}},
        {Kind::Corridor,{0,-3,0},1}, {Kind::Junction,{0,-4,0}},
        {Kind::Research,{0,-5,0},3}, {Kind::Defense,{1,-4,0}}
    };
    for (const Module& Item : Seed) if (!Install(Item)) return false;
    if (bSkip)
    {
        if (!Install(WestCorridor) || !Install(WestStorage)) return false;
        if (!Install({Kind::Corridor,{3,1,0},1}) || !Install({Kind::Corridor,{3,2,0},1}) ||
            !Install({Kind::Junction,{3,3,0}}) || !Install({Kind::DockMedium,{4,2,0}})) return false;
        if (bSandbox)
        {
            // Branch below the eastern warehouse, clear of both docking lanes.
            if (!Install({Kind::Corridor,{3,-1,0},1}) || !Install({Kind::Junction,{3,-2,0}}) ||
                !Install({Kind::Radar,{4,-2,0}}) || !Install({Kind::Academy,{3,-3,0},3})) return false;
        }
        for (size_t Index = 1; Index < Base.Modules().size(); ++Index)
        {
            if (Base.Modules()[Index].Type != Kind::Research) continue;
            const auto Order = Base.Upgrade(Index);
            Base.Deposit(Order.Price);
            if (!Base.StartUpgrade(Index)) return false;
            Base.Advance(Order.Seconds);
            break;
        }
    }
    const auto Network = Base.Network(false);
    return Base.Available() == Resources{1200,0,0} && std::all_of(Network.begin(),Network.end(),[](bool b) { return b; });
}

bool WorkingShip(const AOVShip* Ship)
{
    return IsValid(Ship) && Ship->bFriendly && Ship->Systems && !Ship->Systems->bWrecked && !Ship->Systems->bNeutral;
}

int32 FindYard(const AOVBasePresentation& Base, int32 MinTier)
{
    int32 Found = INDEX_NONE;
    for (int32 Index = 1; Index < Base.ModuleCount(); ++Index)
    {
        const auto& Item = Base.Build.Modules()[Index];
        if (!Def(Item.Type).YardBay || Item.Type == Kind::YardSuperheavy ||
            Def(Item.Type).CoreTier < MinTier || !Base.IsModuleConnected(Index)) continue;
        if (Found == INDEX_NONE || Def(Item.Type).CoreTier > Def(Base.Build.Modules()[Found].Type).CoreTier)
            Found = Index;
    }
    return Found;
}

bool HasOrder(const AOVBasePresentation& Base, FName Hull, bool bInField = false)
{
    for (const auto& Order : Base.Orders)
    {
        if (Order.Hull != Hull) continue;
        if (!bInField && (Order.Phase == EOVBayPhase::Building || Order.Phase == EOVBayPhase::Queued)) return true;
        if (WorkingShip(Order.Ship.Get()) && (!bInField || Order.Phase == EOVBayPhase::Field)) return true;
    }
    return false;
}

int32 StorageCount(const BuildState& Base, bool bPlanned)
{
    const auto Network = Base.Network(bPlanned);
    int32 Count = 0;
    for (size_t Index = 1; Index < Network.size(); ++Index)
        if (Network[Index] && Base.Modules()[Index].Type == Kind::Storage) ++Count;
    return Count;
}

FVector MiningPoint(int32 Lane, bool bInbound)
{
    if (Lane < 2) return (bInbound ? Depot : OreSite) + FVector(0,Lane ? -3000. : 3000.,0);
    const double Angle = (Lane-1)*2.39996;
    return (bInbound ? Depot : OreSite) + FVector(0,FMath::Cos(Angle)*3000,FMath::Sin(Angle)*3000);
}
}
using namespace OVCampaignIndustry;

bool FOVCampaignBase::Initialize(AOVController& PC, bool bSkip, bool bRestoring)
{
    if (Station.IsValid() || !PC.Campaign || !PC.GetWorld()) return false;
    BuildState Base;
    const bool bSandbox=PC.Campaign->Mode==TEXT("CampaignSandbox");
    if (!bRestoring && !BuildStartingStation(Base,bSkip,bSandbox)) return false;
    if (!bRestoring && PC.Campaign->Mode == TEXT("ScenarioOmegaFinale") &&
        (!Base.GrantCoreUpgrade() || !Base.GrantCoreUpgrade())) return false;
    auto* Actor = PC.GetWorld()->SpawnActor<AOVBasePresentation>(FVector::ZeroVector,FRotator::ZeroRotator);
    if (!Actor) return false;
    Station = Actor;
    Actor->bCampaignBase = true;
    Actor->Build = MoveTemp(Base);
    Actor->InitializeModules();
    if (auto* OreMesh = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Presentation/Environment/Asteroid/SM_Source.SM_Source"),nullptr,LOAD_NoWarn))
    {
        auto* Rock = NewObject<UStaticMeshComponent>(Actor);
        Rock->SetupAttachment(Actor->GetRootComponent());
        Rock->SetStaticMesh(OreMesh);
        Rock->SetRelativeLocation(OreSite);
        Rock->SetRelativeScale3D(FVector(1800./FMath::Max(1.,double(OreMesh->GetBounds().SphereRadius))));
        Rock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Rock->RegisterComponent();
    }
    if (auto* HUD = Cast<AOVHUD>(PC.GetHUD()))
    {
        HUD->BasePresentation = Actor;
        HUD->bBaseInstantResearch = false;
        HUD->BaseTechChoice = HullProject;
    }
    if (bRestoring) return true;

    auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
    AsteroidId = Logistics->AddDevNode(OreSite,OreReserve);
    for (int32 Lane = 0; Lane < 2; ++Lane)
    {
        auto* Ship = PC.Campaign->Combat.Spawn(PC,TEXT("mining"),true,MiningPoint(Lane,true)+FVector(Lane ? -1500 : 1500,0,0));
        if (!Ship) return false;
        if (!Ship->BaseVesselId.IsValid()) Ship->BaseVesselId = FGuid::NewGuid();
        if (!Logistics->FindCargo(Ship)) Logistics->RegisterDevShip(Ship,EOVDevLogisticsRole::Mining,MinerLoad,0);
        Logistics->SetDevMaterials(Ship,FVector::ZeroVector);
        Ship->SetActorHiddenInGame(!bSkip);
        Ship->SetActorEnableCollision(bSkip);
    }
    if (bSkip)
    {
        if (bSandbox)
        {
            auto& Combat=PC.Campaign->Combat;
            if (!Combat.Spawn(PC,TEXT("bastion"),true,FVector(30500,-9500,1500)) ||
                !Combat.Spawn(PC,TEXT("vector"),true,FVector(32200,5600,-1000))) return false;
            for (int32 Side : {-1,1})
            {
                if (!Combat.Spawn(PC,TEXT("frigate"),true,FVector(39000,Side*13500,0)) ||
                    !Combat.Spawn(PC,TEXT("corvette"),true,FVector(47000,Side*7500,0))) return false;
            }
            if (!Combat.GrantScenarioFleet(PC)) return false;
        }
        bCoreSupplied = bYardSupplied = true;
        AssignMiners(PC);
        if (!PC.Campaign->bStandalone) UpdateTransport(PC);
    }
    ApplyChapter(PC);
    return true;
}

void FOVCampaignBase::Shutdown(AOVController& PC)
{
    if (PC.GetWorld())
    {
        if (auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>())
            Logistics->Nodes.RemoveAll([this](const auto& Node) { return Node.Id == AsteroidId; });
    }
    if (auto* HUD = Cast<AOVHUD>(PC.GetHUD()); HUD && HUD->BasePresentation == Station.Get())
    {
        SetView(PC,false);
        HUD->BasePresentation = nullptr;
        HUD->BaseWindowOrder.Reset();
        HUD->BaseTechChoice = 1;
    }
    if (Station.IsValid()) Station->Destroy();
    *this = FOVCampaignBase{};
}

bool FOVCampaignBase::IsOpen(AOVController& PC) const
{
    const auto* HUD = Cast<AOVHUD>(PC.GetHUD());
    return HUD && Station.IsValid() && HUD->BasePresentation == Station.Get() && HUD->IsBaseViewOpen();
}

void FOVCampaignBase::SetView(AOVController& PC, bool bOpen)
{
    ApplyChapter(PC);
    auto* HUD = Cast<AOVHUD>(PC.GetHUD());
    if (!HUD || !Station.IsValid() || (bOpen && (!PC.Campaign || PC.Campaign->Chapter < 2))) return;
    HUD->BasePresentation = Station.Get();
    if (HUD->IsBaseViewOpen() == bOpen) return;
    HUD->CancelBasePlacement();
    HUD->DeselectBaseBuilding();
    HUD->ToggleBaseView();
    Station->SetActorHiddenInGame(!bOpen && PC.Campaign && PC.Campaign->Combat.bActive && PC.Campaign->Chapter>=4);
    if (bOpen)
    {
        PC.bFollow = false;
        PC.CameraFocus = Station->GetActorLocation();
        PC.CameraDistance = 43000;
        PC.CameraPitch = -38;
        PC.CameraYaw = -145;
        PC.UpdateCamera();
        if (PC.Campaign->Chapter == 2 && PC.Campaign->Objective == 0) HUD->OpenBaseWindow(1);
    }
}

Resources FOVCampaignBase::Stock() const
{
    return Station.IsValid() ? Station->Build.Available() : Resources{};
}

bool FOVCampaignBase::Spend(Resources Price)
{
    return Station.IsValid() && Station->Build.Pay(Price);
}

void FOVCampaignBase::Deposit(Resources Cargo)
{
    if (Station.IsValid()) Station->Build.Deposit(Cargo);
}

FVector FOVCampaignBase::Balance() const
{
    const auto Value = Stock();
    return FVector(Value.Common,Value.Advanced,Value.Rare);
}

void FOVCampaignBase::ApplyDelta(FVector Change)
{
    if (!Station.IsValid() || Change.ContainsNaN() || Change.IsNearlyZero()) return;
    const Resources Amount{FMath::RoundToInt32(Change.X),FMath::RoundToInt32(Change.Y),FMath::RoundToInt32(Change.Z)};
    if (Spend((Resources{} - Amount).Positive())) Deposit(Amount.Positive());
}

int32 FOVCampaignBase::CoreTier() const
{
    return Station.IsValid() ? Station->Build.CoreTier() : 1;
}

void FOVCampaignBase::PromoteToTier3()
{
    if (Station.IsValid() && CoreTier() == 2) Station->Build.GrantCoreUpgrade();
}

void FOVCampaignBase::ApplyChapter(AOVController& PC)
{
    if (!Station.IsValid() || !PC.Campaign) return;
    const int32 Stage = PC.Campaign->Chapter;
    if (LastChapter == Stage) return;
    LastChapter = Stage;
    Station->ProductionRate = Stage < 8 && !PC.Campaign->bStandalone ? 3.f : 1.f;
    Station->Build.SetFullRefund(Stage == 2);
    Station->bEarlyDestroyerResearch = Stage == 2;
    if (Stage == 2)
    {
        for (AOVShip* Ship : PC.Ships)
        {
            if (!WorkingShip(Ship) || Ship->HullDefinitionId != TEXT("mining") || Ship->bUnderBaseControl) continue;
            Ship->SetActorHiddenInGame(false);
            Ship->SetActorEnableCollision(true);
        }
    }
    if (Stage == 3 && !bCoreSupplied)
    {
        bCoreSupplied = true;
        if (CoreTier() == 1 && !Station->Build.Modules()[0].UpgradeLevel) Deposit(Cores[1].Price);
    }
    if (Stage == 5 && !bYardSupplied)
    {
        bYardSupplied = true;
        if (FindYard(*Station,2) < 0) Deposit(Def(Kind::YardMedium).Price - Def(Kind::Yard).Price);
        for (FName Hull : {FName(TEXT("bastion")), FName(TEXT("vector"))})
            if (!HasOrder(*Station,Hull)) ApplyDelta(UOVLogisticsSubsystem::StandardHullPrice(Hull));
    }
}

int32 FOVCampaignBase::ActiveMiners() const
{
    int32 Count = 0;
    for (const auto& Job : Miners)
    {
        const auto* Ship = Job.Ship.Get();
        if (WorkingShip(Ship) && !Ship->IsHidden() && !Ship->bUnderBaseControl && Ship->Systems->CanUseResources()) ++Count;
    }
    return Count;
}

namespace OVCampaignIndustry
{
AOVShip* TransportShip(const AOVController& PC)
{
    for (AOVShip* Ship : PC.Ships)
        if (WorkingShip(Ship) && Ship->HullDefinitionId == TEXT("transport") && !Ship->bUnderBaseControl &&
            !Ship->HangarHost.IsValid() && Ship->Systems->CanMove() && Ship->Systems->CanUseResources()) return Ship;
    return nullptr;
}
}

bool FOVCampaignBase::HasTransport(const AOVController& PC) const
{
    return TransportShip(PC) != nullptr;
}

namespace OVCampaignIndustry
{
bool OperationalFacility(const AOVBasePresentation* Base, Kind Type)
{
    if (!IsValid(Base)) return false;
    for (int32 Index=1; Index<Base->ModuleCount(); ++Index)
    {
        const auto& Item = Base->Build.Modules()[Index];
        if (Item.Type==Type && Item.Remaining<=0 && Base->IsModuleConnected(Index) &&
            (Type!=Kind::DockSuperheavy || Base->MaxPoints(Index)==32)) return true;
    }
    return false;
}

Kind NextCapitalFacility(const AOVBasePresentation& Base)
{
    for (const Kind Type : {Kind::YardSuperheavy,Kind::DockSuperheavy})
    {
        const auto& Modules=Base.Build.Modules();
        if (std::none_of(Modules.begin(),Modules.end(),[Type](const Module& Item) { return Item.Type==Type; })) return Type;
    }
    return Kind::Count;
}

// Use the saved station itself as the plan. A manual placement, cancellation,
// research job or reload immediately changes the next suggested paid action.
enum class ECapitalAction : uint8 { Complete, Check, Warehouse, Upgrade, Study, Build };

struct FCapitalStep
{
    ECapitalAction Action;
    FString Label;
    int32 Index = INDEX_NONE;
    Resources Price;
    int32 Seconds = 0;
};

FCapitalStep NextCapitalStep(const AOVBasePresentation& Base)
{
    using Action = ECapitalAction;
    const Kind Facility = NextCapitalFacility(Base);
    if (!Known(Facility))
    {
        if (OperationalFacility(&Base,Kind::YardSuperheavy) && OperationalFacility(&Base,Kind::DockSuperheavy))
            return {Action::Complete,{}};
        return {Action::Check,TEXT("초대형 시설 점검")};
    }

    const auto& Grid = Base.Build;
    const auto& Items = Grid.Modules();
    const auto Upgrade = [&](int32 Index) -> FCapitalStep
    {
        const auto& Item = Items[Index];
        if (Item.Remaining > 0)
            return {Action::Check,FString(Def(Item.Type).Name)+TEXT(" 증설 중")};
        const auto Order = Grid.Upgrade(Index);
        return {Action::Upgrade,FString::Printf(TEXT("%s %d단계 증설"),Def(Item.Type).Name,Order.Level),
            Index,Order.Price,Order.Seconds};
    };
    const auto Study = [&](Technology Tech) -> FCapitalStep
    {
        const int32 Project = int32(Tech);
        const int32 Tier = Technologies[Project].CoreTier;
        int32 Lab = INDEX_NONE;
        for (int32 I=1; I<Base.ModuleCount(); ++I)
            if (Items[I].Type == Kind::Research) { Lab = I; break; }
        if (Lab == INDEX_NONE) return {Action::Check,TEXT("전략 연구소 건설 필요")};
        if (!Base.IsModuleConnected(Lab)) return {Action::Check,TEXT("연구소 연결 확인")};
        if (Items[Lab].Level < Tier && Base.InService(Lab)) return {Action::Check,TEXT("연구 완료 대기")};
        if (Items[Lab].Remaining > 0 || Items[Lab].Level < Tier) return Upgrade(Lab);
        const FString Name = Technologies[Project].Name;
        if (Base.Science.ContainsByPredicate([Project](const FOVResearchOrder& Job) { return Job.Tech == Project; }))
            return {Action::Check,Name+TEXT(" 연구 중")};
        return {Action::Study,Name+TEXT(" 연구"),Project,Base.ResearchPrice(Project),
            FMath::CeilToInt(Base.ResearchSeconds(Project))};
    };

    if (Grid.CoreTier() < Def(Facility).CoreTier)
    {
        if (Items[0].Remaining > 0) return Upgrade(0);
        const auto Target = Grid.Upgrade(0);
        if (!Grid.Capacity().Covers(Target.Price))
        {
            // Two vaults at II can hold the 28k/6k/800 core project. Prefer
            // the lower grade first, and skip this if other vaults suffice.
            const auto Connected = Grid.Network(false);
            int32 Vault = INDEX_NONE;
            for (int32 I=1; I<Base.ModuleCount(); ++I)
            {
                if (Items[I].Type != Kind::Storage || !Connected[I]) continue;
                if (Items[I].Remaining > 0) return Upgrade(I);
                if (Grid.Upgrade(I).Level && (Vault == INDEX_NONE || Items[I].Level < Items[Vault].Level))
                    Vault = I;
            }
            if (StorageCount(Grid,false) < 2)
            {
                if (StorageCount(Grid,true) > StorageCount(Grid,false))
                    return {Action::Check,TEXT("창고 건설 중")};
                return {Action::Warehouse,TEXT("창고 추천 배치")};
            }
            if (Vault == INDEX_NONE) return {Action::Check,TEXT("창고 연결 확인")};
            const Technology Prereq = Grid.Upgrade(Vault).Required;
            return Grid.HasTechnology(Prereq) ? Upgrade(Vault) : Study(Prereq);
        }
        return Grid.HasTechnology(Target.Required) ? Upgrade(0) : Study(Target.Required);
    }
    if (!Grid.HasTechnology(Def(Facility).Required))
    {
        for (Technology Tech : {Technology::HullMedium,Technology::HullLarge,Technology::HullSuperheavy})
            if (!Grid.HasTechnology(Tech)) return Study(Tech);
    }
    return {Action::Build,FString(Def(Facility).Name)+TEXT(" 추천 배치"),INDEX_NONE,Def(Facility).Price,Def(Facility).Seconds};
}

FString SupplyHint(Resources Missing)
{
    FString Message = FString::Printf(TEXT("추가 자원 필요 · 일반 %d · 고급 %d · 최고급 %d"),
        Missing.Common,Missing.Advanced,Missing.Rare);
    if (Missing.Rare > 0) Message += TEXT(" · 베가·헬릭스에 자원 전초와 셔틀을 배치하세요.");
    else if (Missing.Advanced > 0) Message += TEXT(" · 자원 전초의 셔틀과 보급로를 확인하세요.");
    else Message += TEXT(" · 채굴 배정으로 소행성 채굴을 재개하세요.");
    return Message;
}

bool ReserveCapitalFacility(AOVBasePresentation& Base, FString& Feedback)
{
    const Kind Type=NextCapitalFacility(Base);
    if (!Known(Type))
    {
        Feedback=TEXT("두 시설이 이미 배치되었습니다. 운영 창에서 공사와 연결 상태를 확인하세요.");
        return false;
    }
    if (Base.Build.CoreTier()<4 || !Base.Build.HasTechnology(Def(Type).Required))
    {
        Feedback=TEXT("코어 IV와 연구소 IV에서 초대형 함체 연구를 완료하세요.");
        return false;
    }
    // The southern branch keeps the launch face clear to the west. The
    // eastern branch rises three cells above the standard docking approach.
    std::vector<Module> Plan;
    if (Type==Kind::YardSuperheavy)
        Plan={{Kind::Corridor,{-1,-4,0}}, {Kind::Junction,{-2,-4,0}}, {Type,{-13,-12,0}}};
    else
        Plan={{Kind::Junction,{3,0,1}}, {Kind::Junction,{3,0,2}}, {Kind::Junction,{3,0,3}}, {Type,{4,-1,3}}};
    FString Blocker;
    auto Check=Base.CheckPlan(Plan,nullptr,&Blocker);
    if (Check==OVBase::Error::Occupied || Check==OVBase::Error::NoConnection || Check==OVBase::Error::Direction)
    {
        auto Route=Base.PlanConnection(Plan.back());
        if (!Route.empty())
        {
            Plan=std::move(Route);
            Check=Base.CheckPlan(Plan,nullptr,&Blocker);
        }
    }
    // A returning escort may be sitting in the recommended bay. Search other
    // decks only for this assisted order. Each alternative must pass the full
    // port, approach, live hull and resource checks before it can be reserved.
    if (Check==OVBase::Error::Ship)
    {
        const Module Original=Plan.back();
        const int32 Height=OVBase::Dimensions(Type).Z;
        for (const int32 Lift : {2,4,Height+1,-Height-2})
        {
            Module Alternative=Original;
            Alternative.Origin.Z+=Lift;
            auto Route=Base.PlanConnection(Alternative);
            if (Route.empty()) continue;
            const auto Result=Base.CheckPlan(Route);
            if (Result!=OVBase::Error::None && Result!=OVBase::Error::Funds) continue;
            Plan=std::move(Route);
            Check=Result;
            break;
        }
    }
    if (Check==OVBase::Error::None && Base.ReservePlan(Plan))
    {
        Feedback=FString::Printf(TEXT("%s와 연결 통로 예약 · 고도 %d m · 운영 창에서 공사를 확인하세요."),
            Def(Type).Name,Plan.back().Origin.Z*OVBase::CellCm/100);
        return true;
    }
    if (Check==OVBase::Error::Funds)
    {
        Resources Total;
        for (const auto& Item:Plan) Total=Total+Def(Item.Type).Price;
        const auto Missing=(Total-Base.Build.Available()).Positive();
        Feedback=SupplyHint(Missing);
    }
    else if (Check==OVBase::Error::Ship) Feedback=Blocker+TEXT(" 이동 후 다시 시도하세요.");
    else if (Check==OVBase::Error::Busy) Feedback=TEXT("동시 공사 슬롯이 모두 사용 중입니다.");
    else if (Check==OVBase::Error::Limit) Feedback=TEXT("시설 또는 연결 통로 한도가 부족합니다.");
    else Feedback=TEXT("추천 위치에 건설할 수 없습니다. 건설 창에서 다른 위치를 선택하세요.");
    return false;
}
}

bool FOVCampaignBase::HasCapitalYard() const
{
    return OperationalFacility(Station.Get(),Kind::YardSuperheavy);
}

bool FOVCampaignBase::HasCapitalDock() const
{
    return OperationalFacility(Station.Get(),Kind::DockSuperheavy);
}

void FOVCampaignBase::UpdateTransport(AOVController& PC)
{
    if (CoreTier() < 2 || PC.Campaign->bStandalone) return;
    const FVector Terminal(20500,23500,0);
    if (!bTransportGranted)
    {
        auto* Shuttle = PC.Campaign->Combat.Spawn(PC,TEXT("transport"),true,Terminal);
        if (!Shuttle) return;
        PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>()->SetDevMaterials(Shuttle,FVector::ZeroVector);
        bTransportGranted = true;
    }
    // The map owns the route clock and credits cargo once per delivery.
    // Use the same clock for the visible home-system approach/departure.
    const auto& Map = PC.Campaign->Map;
    const auto& Belt = Map.Sites[FOVCampaignMap::Belt];
    if (!Belt.bShuttle || PC.Campaign->Combat.bActive) return;
    auto* Shuttle = TransportShip(PC);
    if (!Shuttle || Shuttle->IsHidden() || Station->VesselPhase(Shuttle->BaseVesselId)==int32(EOVBayPhase::Returning)) return;
    const bool bInbound = Belt.ShuttleSeconds >= .5f * Map.ShuttlePeriod(FOVCampaignMap::Belt);
    const FVector Target = bInbound ? Terminal : FVector(68500,93500,12000);
    if (bShuttleInbound != bInbound || (!Shuttle->bHasDestination && FVector::DistSquared(Shuttle->GetActorLocation(),Target)>FMath::Square(1000.)))
    {
        bShuttleInbound = bInbound;
        Shuttle->SetDestination(Target);
    }
}

bool FOVCampaignBase::AssignMiners(AOVController& PC)
{
    if (!Station.IsValid() || !AsteroidId) return false;
    auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
    for (AOVShip* Ship : PC.Ships)
    {
        if (!WorkingShip(Ship) || Ship->HullDefinitionId != TEXT("mining") || Ship->bUnderBaseControl ||
            Ship->IsHidden() || !Ship->Systems->CanMove() || !Ship->Systems->CanUseResources()) continue;
        if (Miners.ContainsByPredicate([Ship](const FMiner& Job) { return Job.Ship == Ship; })) continue;
        if (!Ship->BaseVesselId.IsValid()) Ship->BaseVesselId = FGuid::NewGuid();
        if (!Logistics->FindCargo(Ship)) Logistics->RegisterDevShip(Ship,EOVDevLogisticsRole::Mining,MinerLoad,0);
        const auto* Cargo = Logistics->FindCargo(Ship);
        if (!Cargo || Cargo->Role != EOVDevLogisticsRole::Mining) continue;
        const bool bFull = Cargo->Amount >= MinerLoad;
        const int32 Lane = Miners.Add({Ship,bFull,0});
        Ship->SetAutomation(false,false);
        Ship->SetDestination(MiningPoint(Lane,bFull));
    }
    return ActiveMiners() > 0;
}

void FOVCampaignBase::AdvanceMining(AOVController& PC, float Seconds)
{
    if (Miners.IsEmpty()) return;
    auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
    for (int32 Lane = Miners.Num()-1; Lane >= 0; --Lane)
    {
        auto& Job = Miners[Lane];
        auto* Ship = Job.Ship.Get();
        if (!WorkingShip(Ship) || Ship->bUnderBaseControl || Ship->bPlayerHold ||
            Station->VesselPhase(Ship->BaseVesselId) == int32(EOVBayPhase::Returning))
        {
            Miners.RemoveAt(Lane);
            continue;
        }
        if (Ship->IsHidden() || !Ship->Systems->CanUseResources()) continue;
        const auto* Cargo = Logistics->FindCargo(Ship);
        if (!Cargo) continue;
        const auto Target = MiningPoint(Lane,Job.bInbound);
        if (FVector::DistSquared(Ship->GetActorLocation(),Target) > FMath::Square(900.))
        {
            if (!Ship->bHasDestination) Ship->SetDestination(Target);
            continue;
        }
        if (Job.bInbound)
        {
            const int32 Units = FMath::FloorToInt(Cargo->Amount);
            const int32 Unloaded = Station->Build.Deposit({Units,0,0}).Common;
            if (Unloaded > 0) Logistics->SetDevMaterials(Ship,FVector(Cargo->Amount-Unloaded,Cargo->Advanced,Cargo->Rare));
            if (Unloaded < Units) continue;
        }
        else
        {
            Job.Extraction += Seconds;
            if (Job.Extraction < 15.f) continue;
            Job.Extraction = 0;
            const float Request = FMath::Min(float(MinerLoad),Cargo->Capacity)-Cargo->Amount;
            if (Request > 0 && Logistics->DevMine(Ship,AsteroidId,Request,4500.f) <= 0 && Cargo->Amount <= 0) continue;
        }
        Job.bInbound = !Job.bInbound;
        Ship->SetDestination(MiningPoint(Lane,Job.bInbound));
    }
}

bool FOVCampaignBase::ExpandStorage()
{
    auto& Base = *Station;
    if (StorageCount(Base.Build,true) >= 2) return true;
    // The west socket is the guided placement. A player-built route can
    // already occupy it, in which case use the normal path planner instead.
    if (Base.ReservePlan({WestCorridor,WestStorage})) return true;
    if (Base.ReservePlan({WestStorage})) return true;
    for (int32 Turn = 0; Turn < 4; ++Turn)
    {
        const Module Candidate{Kind::Storage,Rotate({6,0,0},Turn),Turn};
        if (Base.ReservePlan(Base.PlanConnection(Candidate))) return true;
    }
    return false;
}

bool FOVCampaignBase::OrderShip(FName Hull)
{
    auto& Base = *Station;
    if (HasOrder(Base,Hull)) return true;
    const int32 Index = FindYard(Base,Hull == TEXT("frigate") ? 1 : 2);
    return Index != INDEX_NONE && Base.OrderHull(Index,Hull);
}

bool FOVCampaignBase::Act(AOVController& PC)
{
    if (!Station.IsValid() || !PC.Campaign) return false;
    ApplyChapter(PC);
    auto& Campaign = *PC.Campaign;
    auto& Base = *Station;
    bool bAccepted = false;
    FString Feedback;
    if (Campaign.Chapter == 2 && Campaign.Objective == 0)
    {
        bAccepted = ExpandStorage();
        Feedback = bAccepted ? TEXT("창고 건설 예약 · 통로부터 순서대로 완공됩니다.")
            : TEXT("연결 소켓·자원·동시 공사를 확인하세요. 건설 창에서 통로와 창고를 직접 배치할 수 있습니다.");
    }
    else if (Campaign.Chapter == 2 && Campaign.Objective == 1)
    {
        AssignMiners(PC);
        bAccepted = bFrigateBuilt || OrderShip(TEXT("frigate"));
        Feedback = bAccepted ? TEXT("소행성 채굴 지시 · 호위함은 완공 후 자동 출항합니다.")
            : TEXT("소형 조선소와 코어 연결을 확인하세요.");
    }
    else if (Campaign.Chapter == 2 && Campaign.Objective == 2)
    {
        bAccepted = Base.QueueResearch(HullProject);
        Feedback = Base.OperationStatus();
    }
    else if (Campaign.Chapter == 3 && Campaign.Objective == 0)
    {
        bAccepted = Base.Build.Modules()[0].UpgradeLevel == 2 || Base.UpgradeModule(0);
        Feedback = bAccepted ? TEXT("코어 II 승격 공사 중") : TEXT("기지공학 II · 일반 2,000 · 고급 150 · 빈 공사 슬롯이 필요합니다.");
    }
    else if (Campaign.Chapter == 5 && Campaign.Objective == 0)
    {
        const int32 Yard = FindYard(Base,1);
        if (Yard != INDEX_NONE && Base.Build.Modules()[Yard].Type == Kind::Yard)
            bAccepted = Base.ExpandYard(Yard) == OVBase::Error::None;
        else
            bAccepted = Yard != INDEX_NONE || std::any_of(Base.Build.Modules().begin(),Base.Build.Modules().end(),
                [](const Module& Item) { return Item.YardAnchor != 0; });
        bDestroyersRequested |= bAccepted;
        Feedback = bAccepted ? TEXT("중형 조선소에서 바스티온과 백터를 차례로 건조하고 출항시킵니다.")
            : TEXT("중형 함체 연구·조선소 공간·잔액을 확인하고 완성함은 먼저 출항시키세요.");
    }
    else if (Campaign.Chapter == 9 && !Campaign.bStandalone && !Campaign.bWon && !Campaign.bLost && !Campaign.Combat.bActive)
    {
        const FCapitalStep Step = NextCapitalStep(Base);
        switch (Step.Action)
        {
        case ECapitalAction::Complete:
            Feedback = TEXT("초대형 조선소와 32점 접안 모듈이 모두 가동 중입니다.");
            break;
        case ECapitalAction::Check:
            Feedback = Step.Label+TEXT(" · 운영 창에서 완공 시간과 코어 연결 상태를 확인하세요.");
            break;
        case ECapitalAction::Warehouse:
            bAccepted = ExpandStorage();
            Feedback = bAccepted ? TEXT("창고와 통로를 예약했습니다.") :
                TEXT("코어 승격에 저장 공간이 더 필요합니다. 창고 두 동을 연결하세요.");
            break;
        case ECapitalAction::Study:
        case ECapitalAction::Upgrade:
            if (!Base.Build.Available().Covers(Step.Price))
                Feedback = SupplyHint((Step.Price-Base.Build.Available()).Positive());
            else
            {
                const bool bStudy = Step.Action == ECapitalAction::Study;
                bAccepted = bStudy ? Base.QueueResearch(Step.Index) : Base.UpgradeModule(Step.Index);
                if (bAccepted)
                    Feedback = FString::Printf(TEXT("%s 예약 · %d초 · 일반 %d · 고급 %d · 최고급 %d"),
                        *Step.Label,Step.Seconds,Step.Price.Common,Step.Price.Advanced,Step.Price.Rare);
                else Feedback = bStudy ? Base.OperationStatus() : TEXT("공사 슬롯과 시설의 코어 연결 상태를 확인하세요.");
            }
            break;
        case ECapitalAction::Build:
            bAccepted = ReserveCapitalFacility(Base,Feedback);
            break;
        }
    }
    if (!Feedback.IsEmpty()) Campaign.Message = Feedback;
    return bAccepted;
}

bool FOVCampaignBase::Satisfied(int32 Chapter, int32 Objective) const
{
    if (!Station.IsValid()) return false;
    const auto& Base = *Station;
    if (Chapter == 2)
    {
        if (Objective == 0)
        {
            const auto Network = Base.Build.Network(false);
            return StorageCount(Base.Build,false) >= 2 && std::all_of(Network.begin(),Network.end(),[](bool b) { return b; });
        }
        if (Objective == 1) return ActiveMiners() >= 2 && bFrigateBuilt;
        if (Objective == 2) return Base.Build.HasTechnology(Technology::HullMedium) ||
            Base.Science.ContainsByPredicate([](const auto& Job) { return Job.Tech == HullProject; });
    }
    if (Chapter == 3 && Objective == 0) return CoreTier() >= 2;
    if (Chapter == 5 && Objective == 0)
        return FindYard(Base,2) != INDEX_NONE && HasOrder(Base,TEXT("bastion"),true) && HasOrder(Base,TEXT("vector"),true);
    return false;
}

void FOVCampaignBase::Advance(AOVController& PC, float Seconds)
{
    if (!Station.IsValid() || !PC.Campaign) return;
    ApplyChapter(PC);
    const bool bRemote = PC.Campaign->Combat.bActive && LastChapter>=4 && !IsOpen(PC);
    if (bRemote != Station->IsHidden()) Station->SetActorHiddenInGame(bRemote);
    if (Seconds <= 0 || !FMath::IsFinite(Seconds)) return;
    auto& Base = *Station;
    AdvanceMining(PC,Seconds);
    Base.AdvanceConstruction(Seconds);
    UpdateTransport(PC);
    if (LastChapter == 2 && !bEmergencySupply)
    {
        int32 Need = StorageCount(Base.Build,true) < 2 ? Cost(Kind::Corridor)+Cost(Kind::Storage) : 0;
        if (!bFrigateBuilt && !Base.Orders.ContainsByPredicate([](const auto& O) {
            return O.Hull == TEXT("frigate") && O.Phase != EOVBayPhase::Queued;
        })) Need += int32(UOVLogisticsSubsystem::StandardHullPrice(TEXT("frigate")).X);
        if (Stock().Common < Need)
        {
            Deposit({600,0,0});
            bEmergencySupply = true;
            PC.Campaign->Message = TEXT("사령부 긴급 보급 · 일반 자원 600 도착");
        }
    }
    if (LastChapter == 5 && bDestroyersRequested && FindYard(Base,2) >= 0)
    {
        OrderShip(TEXT("bastion"));
        OrderShip(TEXT("vector"));
    }
    for (auto& Order : Base.Orders)
    {
        if (Order.Phase != EOVBayPhase::Ready) continue;
        const bool bFrigate = Order.Hull == TEXT("frigate") && LastChapter == 2;
        const bool bDestroyer = LastChapter == 5 && (Order.Hull == TEXT("bastion") || Order.Hull == TEXT("vector"));
        if (bFrigate) bFrigateBuilt = true;
        if (bFrigate || bDestroyer) Base.LaunchVessel(Order.Id);
    }
}

FString FOVCampaignBase::ActionLabel(int32 Chapter, int32 Objective) const
{
    if (Chapter == 2)
    {
        if (Objective == 0) return TEXT("통로와 창고 건설");
        if (Objective == 1) return TEXT("채굴 투입 · 호위함 건조");
        if (Objective == 2) return TEXT("중형 구축함 연구");
    }
    if (Chapter == 3 && Objective == 0) return TEXT("코어 II 승격");
    if (Chapter == 5 && Objective == 0) return TEXT("조선소 승급 · 구축함 건조");
    if (Chapter == 9 && Station.IsValid())
    {
        return NextCapitalStep(*Station).Label;
    }
    return {};
}

FString FOVCampaignBase::Status() const
{
    if (!Station.IsValid()) return {};
    const auto& Base = *Station;
    const float Rate = Base.ProductionRate;
    const auto& Items = Base.Build.Modules();
    for (int32 Index = 0; Index < Base.ModuleCount(); ++Index)
    {
        const auto& Item = Items[Index];
        if (Item.Remaining <= 0) continue;
        if (const AOVShip* Blocker = Index ? Base.ConstructionBlocker(Index) : nullptr)
            return FString::Printf(TEXT("%s 공사 중지 · %s 이동 필요"),Def(Item.Type).Name,*Blocker->ShipName);
        return FString::Printf(TEXT("%s 공사 · %d초"),Def(Item.Type).Name,FMath::CeilToInt32(Item.Remaining/Rate));
    }
    for (const auto& Order : Base.Orders)
    {
        if (Order.Phase == EOVBayPhase::Field || Order.Phase == EOVBayPhase::Berthed) continue;
        const FString Name = OVCalibration::GetHullName(Order.Hull);
        if (!Order.Wait.IsEmpty()) return Name + TEXT(" · ") + Order.Wait;
        if (Order.Phase == EOVBayPhase::Building)
            return FString::Printf(TEXT("%s 건조 · %d초"),*Name,FMath::CeilToInt(Order.Time/Rate));
        if (Order.Phase == EOVBayPhase::Departing) return Name + TEXT(" 출항 중");
    }
    if (!Base.Science.IsEmpty())
    {
        const auto& Job = Base.Science[0];
        return FString::Printf(TEXT("%s 연구 · %d초"),Technologies[Job.Tech].Name,FMath::CeilToInt(Job.Time/Rate));
    }
    if (LastChapter == 9)
    {
        const auto Step = NextCapitalStep(Base);
        if (Step.Seconds > 0)
            return FString::Printf(TEXT("필요 %d / %d / %d · %d초%s"),Step.Price.Common,Step.Price.Advanced,Step.Price.Rare,
                Step.Seconds,Step.Action==ECapitalAction::Build ? TEXT(" · 통로 별도") : TEXT(""));
    }
    return FString::Printf(TEXT("코어 %d단계 · 창고 %d동 · 채굴 %d척"),CoreTier(),StorageCount(Base.Build,false),ActiveMiners());
}

void FOVCampaignBase::Serialize(FArchive& Ar, AOVController& PC)
{
    if (!Station.IsValid() || !PC.Campaign) { Ar.SetError(); return; }
    Station->SerializeCampaign(Ar,PC);
    if (Ar.IsError()) return;
    bool bOpen = IsOpen(PC);
    Ar << bOpen;
    Ar << bEmergencySupply << bCoreSupplied << bYardSupplied << bFrigateBuilt << bDestroyersRequested;
    Ar << bTransportGranted << bShuttleInbound;
    auto* Logistics = PC.GetWorld()->GetSubsystem<UOVLogisticsSubsystem>();
    auto* Node = Logistics->Nodes.FindByPredicate([this](const auto& N) { return N.Id == AsteroidId; });
    float Remaining = Node ? Node->Amount : 0.f;
    Ar << Remaining;
    if (Ar.IsError() || !FMath::IsFinite(Remaining) || Remaining < 0 || Remaining > OreReserve) { Ar.SetError(); return; }
    if (Ar.IsLoading())
    {
        if (Node) Node->Amount = Remaining;
        else AsteroidId = Logistics->AddDevNode(OreSite,Remaining);
    }
    int32 Count = Miners.Num();
    Ar << Count;
    if (Ar.IsError() || Count < 0 || Count > 512) { Ar.SetError(); return; }
    if (Ar.IsLoading()) Miners.SetNum(Count);
    for (FMiner& Job : Miners)
    {
        FGuid Id = Job.Ship.IsValid() ? Job.Ship->BaseVesselId : FGuid();
        Ar << Id << Job.bInbound << Job.Extraction;
        if (Ar.IsLoading())
        {
            if (!FMath::IsFinite(Job.Extraction) || Job.Extraction < 0 || Job.Extraction > 15.f) { Ar.SetError(); return; }
            Job.Ship.Reset();
            for (AOVShip* Ship : PC.Ships)
            {
                if (!WorkingShip(Ship) || Ship->BaseVesselId != Id || Ship->HullDefinitionId != TEXT("mining")) continue;
                Job.Ship = Ship;
                break;
            }
        }
    }
    if (Ar.IsLoading() && !Ar.IsError())
    {
        Miners.RemoveAll([](const FMiner& Job) { return !Job.Ship.IsValid(); });
        LastChapter = 0;
        ApplyChapter(PC);
        if (auto* HUD = Cast<AOVHUD>(PC.GetHUD()); HUD && bOpen && !IsOpen(PC) && LastChapter >= 2)
            HUD->ToggleBaseView();
        Station->SetActorHiddenInGame(!bOpen && PC.Campaign->Combat.bActive && LastChapter>=4);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignBaseEconomy,"OrbitalVanguard.Campaign.BaseEconomy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOVCampaignBaseEconomy::RunTest(const FString&)
{
    BuildState Guided;
    if (!TestTrue(TEXT("Connected guided station"),BuildStartingStation(Guided,false))) return false;
    TestTrue(TEXT("Initial Common only"),Guided.Available()==Resources{1200,0,0});
    TestTrue(TEXT("One initial storage"),StorageCount(Guided,false)==1);
    if (!TestTrue(TEXT("Reserve C02 plan"),Guided.Start(WestCorridor) && Guided.Start(WestStorage))) return false;
    TestEqual(TEXT("A corridor does not occupy a facility slot"),Guided.ActiveFacilities(),1);
    Guided.Advance(74.9);
    TestEqual(TEXT("Incomplete storage is offline"),StorageCount(Guided,false),1);
    Guided.Advance(0.2);
    TestEqual(TEXT("Second storage online"),StorageCount(Guided,false),2);
    Guided.SetFullRefund(true);
    const auto LastIndex = Guided.Modules().size()-1;
    TestEqual(TEXT("C02 full dismantle"),Guided.InspectRemoval(LastIndex,false).Refund.Common,300);
    Guided.SetFullRefund(false);
    TestEqual(TEXT("Regular dismantle"),Guided.InspectRemoval(LastIndex,false).Refund.Common,225);
    TestTrue(TEXT("Sponsored prerequisite"),Guided.UnlockTechnology(Technology::EngineeringII));
    TestFalse(TEXT("Outside C02 the project requires Core II"),Guided.UnlockTechnology(Technology::HullMedium));
    TestTrue(TEXT("Commissioned chassis before the core finishes"),Guided.UnlockTechnology(Technology::HullMedium,true));
    Guided.Deposit(Cores[1].Price);
    if (!TestTrue(TEXT("Upgrade core"),Guided.StartUpgrade(0))) return false;
    Guided.Advance(Cores[1].Seconds);
    TestEqual(TEXT("Core II"),Guided.CoreTier(),2);
    Guided.Deposit(Def(Kind::YardMedium).Price-Def(Kind::Yard).Price);
    const auto Before = Guided.Available();
    constexpr int32 Yard = 2;
    const Module Original = Guided.Modules()[Yard];
    if (!TestTrue(TEXT("Reserve larger bay in place"),Guided.ExpandYard(Yard)==OVBase::Error::None)) return false;
    TestTrue(TEXT("Upgrade keeps facility identity"),Guided.Modules()[Yard].Id==Original.Id);
    TestTrue(TEXT("Upgrade keeps port"),Connected(Guided.Modules()[1],Guided.Modules()[Yard]));
    Guided.Advance(79);
    BuildState Restored;
    if (!TestTrue(TEXT("Restore expansion"),Restored.Restore(Guided.Modules(),Guided.Available(),
        Guided.ResearchMask(),true,Guided.NextModuleId()))) return false;
    TestEqual(TEXT("Restore remaining work"),Restored.Modules()[Yard].Remaining,161.);
    TestTrue(TEXT("Cancel expansion"),Restored.Cancel(Yard));
    TestTrue(TEXT("Cancel restores original yard"),Restored.Modules()[Yard].Type==Original.Type &&
        Restored.Modules()[Yard].Origin==Original.Origin && Restored.Available()==Before);
    Guided.Advance(161);
    TestTrue(TEXT("Finished medium yard online"),Guided.Modules()[Yard].Type==Kind::YardMedium && Guided.Network(false)[Yard]);
    TestTrue(TEXT("Core III grant"),Guided.GrantCoreUpgrade());
    TestTrue(TEXT("Large hull"),Guided.UnlockTechnology(Technology::HullLarge));
    Guided.Deposit(Def(Kind::YardLarge).Price);
    TestTrue(TEXT("Large upgrade"),Guided.ExpandYard(Yard)==OVBase::Error::None);
    Guided.Advance(Def(Kind::YardLarge).Seconds);
    TestTrue(TEXT("Superheavy requires separate construction"),Guided.ExpandYard(Yard)==OVBase::Error::Upgrade);
    Guided.Deposit({999999,999999,999999});
    TestTrue(TEXT("Warehouses limit deliveries"),Guided.Available()==Guided.Capacity());

    BuildState Skip;
    if (!TestTrue(TEXT("Connected skip station"),BuildStartingStation(Skip,true))) return false;
    TestTrue(TEXT("Skip station starts at Core II with two depots"),Skip.CoreTier()==2 && StorageCount(Skip,false)==2);
    TestTrue(TEXT("Skip supports production and docking"),Skip.HasTechnology(Technology::HullMedium) &&
        Skip.Modules().back().Type==Kind::DockMedium);
    TestTrue(TEXT("Omega core IV"),Skip.GrantCoreUpgrade() && Skip.GrantCoreUpgrade() && Skip.CoreTier()==4);
    BuildState Sandbox;
    if (!TestTrue(TEXT("Connected sandbox station"),BuildStartingStation(Sandbox,true,true))) return false;
    TestTrue(TEXT("Extra sandbox radar and academy"),Sandbox.Modules().size()==Skip.Modules().size()+4 &&
        Sandbox.Modules()[Sandbox.Modules().size()-2].Type==Kind::Radar && Sandbox.Modules().back().Type==Kind::Academy);
    return true;
}
#endif
