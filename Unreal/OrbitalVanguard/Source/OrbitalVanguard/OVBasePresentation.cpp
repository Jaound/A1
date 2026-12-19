#include "OVBasePresentation.h"

#include "OVController.h"
#include "OVShip.h"
#include "OVCalibration.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Math/OrientedBox.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace
{
FName SocketName(OVBase::Cell worldDirection,int turns)
{
    const auto d=OVBase::Rotate(worldDirection,(4-turns)%4);
    if (d.X) return d.X>0?TEXT("XP"):TEXT("XN");
    if (d.Y) return d.Y>0?TEXT("YP"):TEXT("YN");
    return d.Z>0?TEXT("ZP"):TEXT("ZN");
}

// 두 원본 끝면을 측정해 허브 수평 포트 외곽을 직선 통로의 약 4.3×5.3m에 맞춘다.
FVector ModuleScale(OVBase::Kind kind)
{
    if (kind==OVBase::Kind::Junction) return FVector(.38,.38,.27);
    if (kind==OVBase::Kind::Storage) return FVector(.92);
    if (kind==OVBase::Kind::Core) return FVector(1,1,.91);
    return FVector::OneVector;
}

// The access block on several source hulls faces local +Y. Keep the saved grid
// orientation and rotate the hull about its footprint centre before socket snapping.
FTransform HullAtGrid(const OVBase::Module& item, const UStaticMesh* asset, FVector gridAnchor)
{
    const FRotator gridRotation(0,90*item.Turns,0);
    FRotator hullRotation=gridRotation;
    if (asset && item.Type>OVBase::Kind::Dock)
    {
        if (const auto* inlet=asset->FindSocket(TEXT("XN")))
            hullRotation.Yaw+=FMath::FindDeltaAngleDegrees(inlet->RelativeRotation.Yaw,180.);
    }
    const auto dimensions=OVBase::Dimensions(item.Type);
    const FVector pivot((dimensions.X-1)*OVBase::CellCm*.5,(dimensions.Y-1)*OVBase::CellCm*.5,0);
    return FTransform(hullRotation,gridAnchor+gridRotation.RotateVector(pivot)-hullRotation.RotateVector(pivot),ModuleScale(item.Type));
}

const TCHAR* const MeshesByKind[] = {
    TEXT("/Game/Presentation/Base/SM_OV_Base_CoreHub_5x5x5.SM_OV_Base_CoreHub_5x5x5"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_CorridorStraight_1x1x1.SM_OV_Base_CorridorStraight_1x1x1"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_CorridorHub_1x1x1.SM_OV_Base_CorridorHub_1x1x1"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_StorageVault.SM_OV_Base_StorageVault"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_YardSmall.SM_OV_Base_YardSmall"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_DockStandard.SM_OV_Base_DockStandard"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_YardMedium.SM_OV_Base_YardMedium"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_YardLarge.SM_OV_Base_YardLarge"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_YardSuperheavy.SM_OV_Base_YardSuperheavy"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_DockMedium.SM_OV_Base_DockMedium"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_DockLarge.SM_OV_Base_DockLarge"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_DockSuperheavy.SM_OV_Base_DockSuperheavy"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_LogisticsTerminal.SM_OV_Base_LogisticsTerminal"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_ResearchLab.SM_OV_Base_ResearchLab"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_HeroAcademy.SM_OV_Base_HeroAcademy"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_CrewSupport.SM_OV_Base_CrewSupport"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_DefensePlatform.SM_OV_Base_DefensePlatform"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_RadarArray.SM_OV_Base_RadarArray"),
    TEXT("/Game/Presentation/Base/SM_OV_Base_ShieldBastion.SM_OV_Base_ShieldBastion"),
};
static_assert(UE_ARRAY_COUNT(MeshesByKind)==static_cast<int32>(OVBase::Kind::Count));

FOrientedBox MakeBox(const FBox& local, const FTransform& transform)
{
    FOrientedBox box;
    box.Center=transform.TransformPosition(local.GetCenter());
    box.AxisX=transform.GetUnitAxis(EAxis::X);
    box.AxisY=transform.GetUnitAxis(EAxis::Y);
    box.AxisZ=transform.GetUnitAxis(EAxis::Z);
    const FVector extent=local.GetExtent()*transform.GetScale3D().GetAbs();
    box.ExtentX=extent.X; box.ExtentY=extent.Y; box.ExtentZ=extent.Z;
    return box;
}

bool BoxesOverlap(const FOrientedBox& a,const FOrientedBox& b)
{
    const auto separated=[&](const FVector& axis) {
        const auto left=a.Project(axis),right=b.Project(axis);
        return left.Max<right.Min || right.Max<left.Min;
    };
    const FVector axesA[]={a.AxisX,a.AxisY,a.AxisZ}, axesB[]={b.AxisX,b.AxisY,b.AxisZ};
    for (const auto& axis:axesB) if (separated(axis)) return false;
    for (const auto& axis:axesA)
    {
        if (separated(axis)) return false;
        for (const auto& other:axesB)
            if (separated(FVector::CrossProduct(axis,other))) return false;
    }
    return true;
}
}

AOVBasePresentation::AOVBasePresentation()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AOVBasePresentation::ConfigureTrialShadows()
{
    if (!OriginalShadowRanges.IsEmpty()) return;
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        auto* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
        if (!Light || !Light->CastShadows || Light->Mobility != EComponentMobility::Movable) continue;
        OriginalShadowRanges.Add({Light, Light->DynamicShadowDistanceMovableLight, Light->ShadowDistanceFadeoutFraction});
        // The key carries the distant silhouette. Keep the fill's original cascade budget.
        if (Light->ForwardShadingPriority > 0)
            Light->SetDynamicShadowDistanceMovableLight(FMath::Max(120000.f, Light->DynamicShadowDistanceMovableLight));
        Light->SetShadowDistanceFadeoutFraction(FMath::Max(.3f, Light->ShadowDistanceFadeoutFraction));
    }
}

void AOVBasePresentation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    for (const auto& Previous : OriginalShadowRanges)
    {
        if (auto* Light = Previous.Light.Get())
        {
            Light->SetDynamicShadowDistanceMovableLight(Previous.Distance);
            Light->SetShadowDistanceFadeoutFraction(Previous.Fade);
        }
    }
    Super::EndPlay(EndPlayReason);
}

void AOVBasePresentation::InitializeModules()
{
    Assets.SetNum(UE_ARRAY_COUNT(MeshesByKind));
    SleeveAssets.SetNum(Assets.Num());
    ExteriorAssets.SetNum(Assets.Num());
    ConfigureTrialShadows();
    OriginalModels.Reset();
    for (const TCHAR* path : MeshesByKind)
        OriginalModels.Add(FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(path))));
    for (int32 i=0; i<=static_cast<int32>(OVBase::Kind::Dock); ++i)
        if (OriginalModels[i]) Assets[i]=LoadObject<UStaticMesh>(nullptr,MeshesByKind[i],nullptr,LOAD_NoWarn);
    RefreshMeshes();
}

FVector AOVBasePresentation::ModuleCenter(int32 index) const
{
    return Meshes.IsValidIndex(index) && Meshes[index] ? Meshes[index]->Bounds.Origin : GetActorLocation();
}

FVector AOVBasePresentation::CellCenter(OVBase::Cell Cell) const
{
    return GetActorLocation() + FVector(Cell.X,Cell.Y,Cell.Z)*OVBase::CellCm;
}


FTransform AOVBasePresentation::PlacementTransform(const OVBase::Module& candidate,const OVBase::BuildState& state,
    const TArray<FTransform>& transforms,bool& seam) const
{
    TOptional<FVector> anchor;
    const auto type=static_cast<int32>(candidate.Type);
    const UStaticMesh* asset=Assets.IsValidIndex(type)?Assets[type].Get():nullptr;
    if (!asset && HasOriginalModel(candidate.Type))
        asset=LoadObject<UStaticMesh>(nullptr,MeshesByKind[type],nullptr,LOAD_NoWarn);
    FTransform hull=HullAtGrid(candidate,asset,CellCenter(candidate.Origin));
    // 끊어진 가지는 격자에 남고, 재연결 시 코어 쪽 소켓을 기준으로 다시 맞춘다.
    const auto anchored=state.Network(true);
    for (int32 i=0; i<transforms.Num(); ++i)
    {
        if (!anchored[i]) continue;
        const auto& other=state.Modules()[i];
        const int32 otherType=static_cast<int32>(other.Type);
        if (!asset || !OVBase::Connected(other,candidate) || !Assets.IsValidIndex(otherType) || !Assets[otherType]) continue;
        for (const auto& a:OVBase::Ports(candidate))
            for (const auto& b:OVBase::Ports(other))
            {
                if (!(a.At+a.Direction==b.At) || !(a.Direction+b.Direction==OVBase::Cell{})) continue;
                const auto* socket=asset->FindSocket(SocketName(a.Direction,candidate.Turns));
                const auto* otherSocket=Assets[otherType]->FindSocket(SocketName(b.Direction,other.Turns));
                if (!socket || !otherSocket) { seam=true; continue; }
                const FVector offset=hull.TransformVector(socket->RelativeLocation);
                const FVector origin=transforms[i].TransformPosition(otherSocket->RelativeLocation)-offset;
                if (anchor.IsSet() && FVector::DistSquared(anchor.GetValue(),origin)>25.) seam=true;
                if (!anchor.IsSet()) anchor=origin;
            }
    }
    if (anchor.IsSet()) hull.SetTranslation(anchor.GetValue());
    return hull;
}

OVBase::Error AOVBasePresentation::CheckPlan(const std::vector<OVBase::Module>& plan,OVBase::BuildState* result,FString* blockingName) const
{
    if (plan.empty()) return OVBase::Error::NoConnection;
    auto pending=Build;
    TArray<FTransform> transforms;
    for (const auto& mesh:Meshes) transforms.Add(mesh->GetComponentTransform());
    for (const auto& candidate:plan)
    {
        const bool force=result && bIgnorePlacement;
        const auto logical=pending.Check(candidate,bUnlimitedConstruction,force);
        if (logical!=OVBase::Error::None) return logical;
        bool seam=false;
        const auto transform=PlacementTransform(candidate,pending,transforms,seam);
        if (seam && !force) return OVBase::Error::Seam;
        if (const auto* ship=BlockingShip(candidate,&transform); ship && !force)
        {
            if (blockingName) *blockingName=ship->ShipName;
            return OVBase::Error::Ship;
        }
        if (!pending.Start(candidate,bUnlimitedConstruction,bInstantConstruction,force)) return OVBase::Error::Outside;
        transforms.Add(transform);
    }
    if (result) *result=std::move(pending);
    return OVBase::Error::None;
}

OVBase::Error AOVBasePresentation::CheckPlacement(const OVBase::Module& candidate,FString* blockingName) const
{
    return CheckPlan({candidate},nullptr,blockingName);
}

std::vector<OVBase::Module> AOVBasePresentation::PlanConnection(const OVBase::Module& candidate) const
{
    using namespace OVBase;
    if (RouteTarget.IsSet() && RouteTarget->Type==candidate.Type && RouteTarget->Origin==candidate.Origin &&
        RouteTarget->Turns==candidate.Turns) return Route;
    RouteTarget=candidate;
    Route.clear();
    if (Build.CheckSpace(candidate)!=OVBase::Error::None || IsLink(candidate.Type)) return {};
    struct Node { Cell At, From; int32 Parent, Steps; };
    const auto key=[](Cell at){return FIntVector(at.X,at.Y,at.Z);};
    TMap<FIntVector,int32> visited;
    TArray<Node> queue;
    const auto reachable=Build.Network(true);
    const auto targetPorts=Ports(candidate);
    const auto add=[&](const Node& node){
        if (visited.Contains(key(node.At)) || Contains(candidate,node.At) || InFlightLane(candidate,node.At) ||
            Build.CheckSpace({Kind::Junction,node.At})!=OVBase::Error::None) return;
        visited.Add(key(node.At),queue.Add(node));
    };
    for (size_t i=0; i<reachable.size(); ++i)
    {
        if (!reachable[i]) continue;
        for (const auto& port:Ports(Build.Modules()[i]))
        {
            const auto at=port.At+port.Direction;
            if (std::none_of(targetPorts.begin(),targetPorts.end(),[&](const auto& target){
                const auto d=at-(target.At+target.Direction);
                return std::abs(d.X)+std::abs(d.Y)+std::abs(d.Z)<16;
            })) continue;
            if (port.Direction.Z && Build.Modules()[i].Turns!=0) continue;
            add({at,port.At,INDEX_NONE,1});
        }
    }
    constexpr Cell directions[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for (int32 cursor=0; cursor<queue.Num(); ++cursor)
    {
        const Node node=queue[cursor];
        for (const auto& port:targetPorts)
        {
            if (!(node.At==port.At+port.Direction) || node.From==port.At ||
                (port.Direction.Z && candidate.Turns!=0)) continue;
            std::vector<Module> path;
            Cell next=port.At;
            for (int32 i=cursor; i!=INDEX_NONE; i=queue[i].Parent)
            {
                const auto& link=queue[i];
                const Cell incoming=link.At-link.From;
                const Cell outgoing=next-link.At;
                if (incoming==outgoing && !incoming.Z)
                    path.push_back({Kind::Corridor,link.At,incoming.Y?1:0});
                else
                    path.push_back({Kind::Junction,link.At});
                next=link.At;
            }
            std::reverse(path.begin(),path.end());
            path.push_back(candidate);
            Route=std::move(path);
            return Route;
        }
        if (node.Steps>=16) continue;
        for (const auto& direction:directions)
            add({node.At+direction,node.At,cursor,node.Steps+1});
    }
    return {};
}

bool AOVBasePresentation::ReservePlan(const std::vector<OVBase::Module>& plan)
{
    OVBase::BuildState next;
    if (CheckPlan(plan,&next)!=OVBase::Error::None) return false;
    bTestLayout |= bUnlimitedConstruction || bInstantConstruction || bIgnorePlacement;
    Build=std::move(next);
    RefreshMeshes();
    return true;
}

AOVShip* AOVBasePresentation::BlockingShip(const OVBase::Module& candidate,const FTransform* transform) const
{
    const auto* pc=Cast<AOVController>(GetWorld()->GetFirstPlayerController());
    if (pc)
    {
        const auto cells=OVBase::Dimensions(candidate.Type);
        const FVector halfCell(OVBase::CellCm*.5);
        const FBox footprint(-halfCell,FVector(cells.X,cells.Y,cells.Z)*OVBase::CellCm-halfCell);
        const FRotator rotation(0,90*candidate.Turns,0);
        const auto reserved=MakeBox(footprint,FTransform(rotation,CellCenter(candidate.Origin)));
        TOptional<FOrientedBox> snapped;
        const int32 index=static_cast<int32>(candidate.Type);
        if (transform && Assets.IsValidIndex(index) && Assets[index])
            snapped=MakeBox(Assets[index]->GetBoundingBox(),*transform);
        for (AOVShip* ship:pc->Ships)
        {
            if (!IsValid(ship) || ship->IsHidden() || !ship->Hull || !ship->Hull->GetStaticMesh()) continue;
            const auto hull=MakeBox(ship->Hull->GetStaticMesh()->GetBoundingBox(),ship->Hull->GetComponentTransform());
            if (BoxesOverlap(reserved,hull) || (snapped.IsSet() && BoxesOverlap(*snapped,hull)))
                return ship;
        }
    }
    return nullptr;
}

AOVShip* AOVBasePresentation::ConstructionBlocker(int32 index) const
{
    if (!Meshes.IsValidIndex(index) || Build.Modules()[index].Remaining<=0) return nullptr;
    return BlockingShip(Build.Modules()[index],&Meshes[index]->GetComponentTransform());
}

void AOVBasePresentation::AdvanceConstruction(float seconds)
{
    AdvanceOperations(seconds);
    SyncYardVisuals();
    const auto& items=Build.Modules();
    if (std::none_of(items.begin(),items.end(),[](const auto& m){return m.Remaining>0;})) return;
    std::vector<bool> blocked(items.size());
    for (int32 i=1;i<Meshes.Num();++i) blocked[i]=ConstructionBlocker(i)!=nullptr;
    Build.Advance(seconds*ProductionRate,blocked);
    UpdateConstructionVisuals();
}


bool AOVBasePresentation::ReserveModule(FName id,FIntVector origin,int32 turns)
{
    for (int32 i=1; i<static_cast<int32>(OVBase::Kind::Count); ++i)
    {
        const auto kind=static_cast<OVBase::Kind>(i);
        if (id==FName(UTF8_TO_TCHAR(OVBase::Def(kind).Key)))
            return ReservePlan({{kind,{origin.X,origin.Y,origin.Z},turns}});
    }
    return false;
}

bool AOVBasePresentation::DemolishModule(int32 index)
{
    if (index<0 || index>=ModuleCount() || InService(index) || !Build.Demolish(index)) return false;
    RefreshMeshes();
    return true;
}

bool AOVBasePresentation::UpgradeModule(int32 index)
{
    return index>=0 && Build.StartUpgrade(index);
}

OVBase::Error AOVBasePresentation::ExpandYard(int32 index)
{
    if (!bCampaignBase || index < 0 || index >= ModuleCount()) return OVBase::Error::Upgrade;
    if (InService(index)) return OVBase::Error::Busy;
    auto pending = Build;
    if (const auto result = pending.ExpandYard(index); result != OVBase::Error::None) return result;
    if (BlockingShip(pending.Modules()[index],nullptr)) return OVBase::Error::Ship;
    Build = std::move(pending);
    RefreshMeshes();
    return OVBase::Error::None;
}

bool AOVBasePresentation::PrepareTrialTechnology(int32 id)
{
    return !Science.ContainsByPredicate([id](const auto& j){return j.Tech==id;}) && id>0 && id<static_cast<int32>(OVBase::Technology::Count) &&
        Build.UnlockTestTechnology(static_cast<OVBase::Technology>(id));
}

void AOVBasePresentation::SetTrialAccounting(bool bCharge,bool bFill)
{
    Build.SetTestAccounting(bCharge);
    if (bFill) Build.FillTestStock();
}

int32 AOVBasePresentation::ModuleLevel(int32 index) const
{
    return index>=0 && index<ModuleCount()?Build.Modules()[index].Level:0;
}

bool AOVBasePresentation::IsModuleConnected(int32 index) const
{
    return index>=0 && index<ModuleCount() && Build.Network(false)[index];
}

bool AOVBasePresentation::CancelConstruction(int32 index)
{
    if (index<0 || (bCampaignBase && InService(index)) || !Build.Cancel(index)) return false;
    RefreshMeshes();
    return true;
}

float AOVBasePresentation::RemainingSeconds(int32 index) const
{
    return index>=0 && index<ModuleCount()?float(Build.Modules()[index].Remaining):-1.f;
}

void AOVBasePresentation::HighlightModule(int32 index)
{
    auto* mesh=Meshes.IsValidIndex(index)?Meshes[index].Get():nullptr;
    if(SelectionRim && SelectionRim->GetAttachParent()==mesh && mesh) return;
    if(SelectionRim){SelectionRim->DestroyComponent();SelectionRim=nullptr;}
    if(!mesh || !mesh->GetStaticMesh()) return;
    auto* surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Presentation/Base/M_SelectionRim.M_SelectionRim"));
    if(!surface) return;
    SelectionRim=NewObject<UStaticMeshComponent>(this);
    SelectionRim->SetupAttachment(mesh);
    SelectionRim->SetStaticMesh(mesh->GetStaticMesh());
    SelectionRim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SelectionRim->SetCastShadow(false);
    SelectionRim->SetCanEverAffectNavigation(false);
    SelectionRim->SetReverseCulling(true);
    const FVector origin=mesh->GetStaticMesh()->GetBounds().Origin;
    SelectionRim->SetRelativeScale3D(FVector(1.026));
    SelectionRim->SetRelativeLocation(-.026*origin);
    for(int slot=0;slot<mesh->GetNumMaterials();++slot)SelectionRim->SetMaterial(slot,surface);
    SelectionRim->RegisterComponent();
}

void AOVBasePresentation::RefreshMeshes()
{
    HighlightModule(INDEX_NONE);
    RouteTarget.Reset();
    Route.clear();
    for(auto& fixture:BayFixtures)fixture->DestroyComponent();
    BayFixtures.Reset();
    for (const auto& sleeve:PortSleeves) if (sleeve) sleeve->DestroyComponent();
    PortSleeves.Reset();
    for (const auto& Exterior : Exteriors) if (Exterior) Exterior->DestroyComponent();
    Exteriors.Reset();
    for (const auto& Mesh : Meshes) Mesh->DestroyComponent();
    Meshes.Reset();
    const auto& modules=Build.Modules();
    for (const auto& Item : modules)
    {
        const auto Dim = OVBase::Dimensions(Item.Type);
        const auto D = FVector(Dim.X,Dim.Y,Dim.Z) * OVBase::CellCm;
        const auto Rotation = FRotator(0,90*Item.Turns,0);
        const auto PlanarCenter = Rotation.RotateVector(FVector((D.X-OVBase::CellCm)*.5,(D.Y-OVBase::CellCm)*.5,0));
        const auto BottomCenter = CellCenter(Item.Origin)+PlanarCenter-FVector(0,0,OVBase::CellCm*.5);
        auto* Mesh = NewObject<UStaticMeshComponent>(this);
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(true);
        Mesh->RegisterComponent();
        Meshes.Add(Mesh);
        const int32 index=static_cast<int32>(Item.Type);
        if (HasOriginalModel(Item.Type) && !Assets[index])
            Assets[index]=LoadObject<UStaticMesh>(nullptr,MeshesByKind[index],nullptr,LOAD_NoWarn);
        auto* Asset = Assets.IsValidIndex(index)?Assets[index].Get():nullptr;
        if (!Asset)
        {
            Asset = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
            Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Presentation/Base/M_PortSteel.M_PortSteel")));
            Mesh->SetWorldScale3D(D * (Item.Remaining > 0 ? .007 : .009));
            Mesh->SetWorldLocationAndRotation(BottomCenter+FVector(0,0,D.Z*.5),Rotation);
        }
        else
        {
            Mesh->SetStaticMesh(Asset);
            const auto LocalAnchor = Item.Type == OVBase::Kind::Core ? GetActorLocation() : CellCenter(Item.Origin);
            Mesh->SetWorldTransform(HullAtGrid(Item,Asset,LocalAnchor));
        }
        Mesh->SetStaticMesh(Asset);
        UStaticMeshComponent* sleeve=nullptr;
        if (index>static_cast<int32>(OVBase::Kind::Dock) && Assets[index])
        {
            if (!SleeveAssets[index])
            {
                FString path(MeshesByKind[index]);
                path.ReplaceInline(TEXT("SM_OV_Base_"),TEXT("SM_OV_Ports_"));
                SleeveAssets[index]=LoadObject<UStaticMesh>(nullptr,*path);
            }
            if (SleeveAssets[index])
            {
                sleeve=NewObject<UStaticMeshComponent>(this);
                sleeve->SetupAttachment(Mesh);
                sleeve->SetStaticMesh(SleeveAssets[index]);
                sleeve->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                sleeve->RegisterComponent();
            }
        }
        PortSleeves.Add(sleeve);
        UStaticMeshComponent* Exterior = nullptr;
        if (Assets[index] && index >= static_cast<int32>(OVBase::Kind::Storage))
        {
            if (!ExteriorAssets[index])
            {
                FString Path(MeshesByKind[index]);
                Path.ReplaceInline(TEXT("/Base/"),TEXT("/Base/Exterior/"));
                Path.ReplaceInline(TEXT("SM_OV_Base_"),TEXT("SM_OV_Trim_"));
                ExteriorAssets[index] = LoadObject<UStaticMesh>(nullptr,*Path);
            }
            if (ExteriorAssets[index])
            {
                Exterior = NewObject<UStaticMeshComponent>(this);
                Exterior->SetupAttachment(Mesh);
                Exterior->SetStaticMesh(ExteriorAssets[index]);
                Exterior->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Exterior->RegisterComponent();
            }
        }
        Exteriors.Add(Exterior);
        if (Asset)
        {
            Mesh->SetCollisionProfileName(TEXT("BlockAll"));
            Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
            Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel18,ECR_Block);
            if (OVBase::HasBay(Item.Type)) Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        }
    }

    // 중간 공사가 취소돼 다른 경로로 연결된 경우에도 코어에서 바깥쪽 순서로 접합한다.
    TArray<int32> queue{0};
    TSet<int32> placed{0};
    for (int32 step=0; step<queue.Num(); ++step)
    {
        const int32 parent=queue[step];
        for (int32 i=1; i<Meshes.Num(); ++i)
        {
            if (placed.Contains(i) || !OVBase::Connected(modules[parent],modules[i])) continue;
            for (const auto& a:OVBase::Ports(modules[parent]))
                for (const auto& b:OVBase::Ports(modules[i]))
                {
                    if (!(a.At+a.Direction==b.At) || !(a.Direction+b.Direction==OVBase::Cell{})) continue;
                    const FName sa=SocketName(a.Direction,modules[parent].Turns);
                    const FName sb=SocketName(b.Direction,modules[i].Turns);
                    if (Meshes[parent]->DoesSocketExist(sa) && Meshes[i]->DoesSocketExist(sb))
                        Meshes[i]->AddWorldOffset(Meshes[parent]->GetSocketLocation(sa)-Meshes[i]->GetSocketLocation(sb));
                }
            queue.Add(i);
            placed.Add(i);
        }
    }
    InstallBayLights();
    SyncYardVisuals();
    UpdateConstructionVisuals();
}

void AOVBasePresentation::UpdateConstructionVisuals()
{
    const auto& items=Build.Modules();
    for (int32 i=1;i<Meshes.Num();++i)
    {
        auto* mesh=Meshes[i].Get();
        const auto& item=items[i];
        const auto box=mesh->Bounds.GetBox();
        const double progress=OVBase::Completed(item)?1.:1.-item.Remaining/OVBase::Duration(item.Type);
        const double top=FMath::Lerp(box.Min.Z,box.Max.Z,.015+.985*progress);
        for(const auto& child:mesh->GetAttachChildren())
            if(child && child->ComponentHasTag(TEXT("BayFixture")))
                child->SetVisibility(child->GetComponentLocation().Z<=top,true);
        if (auto* Exterior = Exteriors[i].Get())
        {
            Exterior->SetCustomPrimitiveDataFloat(0,top);
            Exterior->SetCustomPrimitiveDataFloat(1,OVBase::Completed(item)?0.f:1.f);
        }
        if (OVBase::Completed(item))
        {
            mesh->SetCustomPrimitiveDataFloat(1,0.f);
            if (PortSleeves[i]) PortSleeves[i]->SetVisibility(true);
            continue;
        }
        mesh->SetCustomPrimitiveDataFloat(0,top);
        if (PortSleeves[i]) PortSleeves[i]->SetVisibility(top>=PortSleeves[i]->Bounds.Origin.Z);
        mesh->SetCustomPrimitiveDataFloat(1,1.f);
    }
}

void AOVBasePresentation::InstallBayLights()
{
    // Centimetres in each imported bay mesh. The four sockets sit just inside
    // the wall surface, measured by casting from the approach lane into LOD geometry.
    static const FVector fixtures[][4]={
        {FVector(-500,2286,2484), FVector(-500,-2234,2464), FVector(-2000,2325,2500), FVector(-2000,-2314,2496)}, // YardSmall
        {FVector(-1393,0,2797), FVector(1385,0,2794), FVector(-2577,1500,3271), FVector(2537,1500,3255)}, // DockStandard
        {FVector(6532,6759,3124), FVector(6532,1549,2760), FVector(3593,6736,3114), FVector(3593,1574,2750)}, // YardMedium
        {FVector(10423,11255,4222), FVector(10423,1482,4087), FVector(5733,11252,4221), FVector(5733,1482,4087)}, // YardLarge
        {FVector(14314,13647,4999), FVector(14314,3979,6269), FVector(7873,13647,4999), FVector(7873,3946,6282)}, // YardSuperheavy
        {FVector(1216,3603,2414), FVector(9176,3603,2570), FVector(1242,5853,2403), FVector(9107,5853,2543)}, // DockMedium
        {FVector(1987,4840,3305), FVector(13020,4840,3308), FVector(1822,8215,3371), FVector(13180,8215,3372)}, // DockLarge
        {FVector(773,7265,7611), FVector(19735,7265,6774), FVector(1565,12350,7294), FVector(20150,12350,6940)}, // DockSuperheavy
    };
    static_assert(UE_ARRAY_COUNT(fixtures)==int(OVBase::Kind::DockSuperheavy)-int(OVBase::Kind::Yard)+1);
    UStaticMesh* housing=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Presentation/Effects/M_EffectGlow.M_EffectGlow"));
    for(int i=1;i<Meshes.Num();++i){
        const auto kind=Build.Modules()[i].Type;
        if(!OVBase::HasBay(kind) || kind==OVBase::Kind::Logistics)continue;
        FVector berth,mouth;
        BayPath(i,berth,mouth);
        const FVector forward=(mouth-berth).GetSafeNormal();
        auto* mesh=Meshes[i].Get();
        const auto& transform=mesh->GetComponentTransform();
        for(const auto& local:fixtures[int(kind)-int(OVBase::Kind::Yard)]){
            const FVector mount=transform.TransformPosition(local);
            const FVector lane=FMath::ClosestPointOnInfiniteLine(berth,mouth,mount);
            const FVector inward=(lane-mount).GetSafeNormal();
            auto* lamp=NewObject<UStaticMeshComponent>(this);
            lamp->SetupAttachment(mesh);
            lamp->ComponentTags.Add(TEXT("BayFixture"));
            lamp->SetStaticMesh(housing);
            lamp->SetMaterial(0,glow);
            lamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            lamp->SetGenerateOverlapEvents(false);
            lamp->SetCastShadow(false);
            lamp->RegisterComponent();
            lamp->SetWorldLocationAndRotation(mount,forward.Rotation());
            lamp->SetWorldScale3D(FVector(1.3,.3,.35));
            auto* light=NewObject<UPointLightComponent>(this);
            light->SetupAttachment(lamp);
            light->SetIntensityUnits(ELightUnits::Candelas);
            light->SetIntensity(1600.f);
            light->SetAttenuationRadius(4500.f);
            light->SetLightColor(FLinearColor(.79f,.90f,1.f));
            light->SetCastShadows(false);
            light->MaxDrawDistance=65000.f;
            light->MaxDistanceFadeRange=12000.f;
            light->RegisterComponent();
            light->SetWorldLocation(mount+inward*100);
            BayFixtures.Add(light);
            BayFixtures.Add(lamp);
        }
    }
}

void AOVBasePresentation::SyncYardVisuals()
{
    TSet<FGuid> visible;
    for(const auto& order:Orders){
        const bool inBay=order.Phase==EOVBayPhase::Building || order.Phase==EOVBayPhase::Ready ||
            (order.Phase==EOVBayPhase::Departing && order.Ship.IsValid() && order.Ship->IsHidden());
        if(!inBay)continue;
        const int index=ModuleIndex(order.Facility);
        if(!Meshes.IsValidIndex(index))continue;
        visible.Add(order.Id);
        auto& slot=YardVisuals.FindOrAdd(order.Id);
        if(!slot){
            auto* hull=OVCalibration::LoadHullMesh(order.Hull);
            if(!hull)continue;
            slot=NewObject<UStaticMeshComponent>(this);
            slot->SetupAttachment(GetRootComponent());
            slot->SetStaticMesh(hull);
            const FString name=TEXT("M_Build_")+order.Hull.ToString().ToLower();
            auto* surface=LoadObject<UMaterialInterface>(nullptr,*(TEXT("/Game/Presentation/Base/Construction/")+name+TEXT(".")+name));
            if(surface)for(int m=0;m<slot->GetNumMaterials();++m)slot->SetMaterial(m,surface);
            slot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            slot->SetGenerateOverlapEvents(false);
            slot->RegisterComponent();
        }
        FVector berth,exit;
        BayPath(index,berth,exit,order.LateralCm,order.BayAlignment);
        const FRotator rotation=(berth-exit).Rotation();
        const auto bounds=slot->GetStaticMesh()->GetBounds();
        const double scale=OVCalibration::GetHullWorldHalfExtent(order.Hull).X/FMath::Max(1.,bounds.BoxExtent.X);
        slot->SetWorldTransform(FTransform(rotation,berth-rotation.RotateVector(bounds.Origin*scale),FVector(scale)));
        const auto box=slot->Bounds.GetBox();
        const float progress=order.Phase==EOVBayPhase::Building ? FMath::Clamp(1.f-order.Time/order.Total,0.f,1.f) : 1.f;
        slot->SetCustomPrimitiveDataFloat(0,FMath::Lerp(box.Min.Z,box.Max.Z+1.,progress));
    }
    for(auto it=YardVisuals.CreateIterator();it;++it){
        if(visible.Contains(it.Key()))continue;
        if(it.Value())it.Value()->DestroyComponent();
        it.RemoveCurrent();
    }
}

int32 AOVBasePresentation::PickModule(FVector origin,FVector direction) const
{
    FHitResult hit;
    int closest=INDEX_NONE;
    double distance=TNumericLimits<double>::Max();
    const FCollisionQueryParams query(SCENE_QUERY_STAT(PickBaseModule),true);
    for(int i=0;i<Meshes.Num();++i){
        if(Meshes[i]->LineTraceComponent(hit,origin,origin+direction*10000000.,query) && hit.Distance<distance){
            closest=i;
            distance=hit.Distance;
        }
    }
    return closest;
}
