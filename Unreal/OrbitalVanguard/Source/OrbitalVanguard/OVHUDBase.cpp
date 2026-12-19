#include "OVHUD.h"

#include "Components/LineBatchComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "OVBasePresentation.h"
#include "OVCampaign.h"
#include "OVCalibration.h"
#include "OVShipSystemsComponent.h"
#include "OVController.h"
#include "OVShip.h"

namespace
{
const FLinearColor PanelColor(.012f,.023f,.042f,.97f);
const FLinearColor AccentColor(.22f,.83f,.95f);
const TCHAR* ModuleName(OVBase::Kind type) { return OVBase::Def(type).Name; }

int CrewMissing(const UOVShipSystemsComponent& systems,int slot)
{
    const auto& room=systems.Slots[slot];
    return room.HP>0 && room.OccupyingFaction<0?FMath::Max(0,static_cast<int>(systems.Layout->Slots[slot].RequiredCrew-room.Crew)):0;
}
int CrewMissing(const AOVShip& ship)
{
    int missing=0;
    for(int i=0;i<ship.Systems->Slots.Num();++i) missing+=CrewMissing(*ship.Systems,i);
    return missing;
}
TArray<const FOVBayOrder*> CrewBerths(const AOVBasePresentation& station)
{
    TArray<const FOVBayOrder*> berths;
    for(const auto& order:station.Orders)
        if(order.Phase==EOVBayPhase::Berthed && order.Ship.IsValid() && station.IsModuleConnected(station.ModuleIndex(order.Facility)))
            berths.Add(&order);
    return berths;
}

FString ResourceText(OVBase::Resources value)
{
    return FString::Printf(TEXT("%d / %d / %d"),value.Common,value.Advanced,value.Rare);
}

const TCHAR* TechnologyName(OVBase::Technology tech)
{
    return OVBase::Technologies[static_cast<int>(tech)].Name;
}

constexpr const TCHAR* CatalogGroups[]={TEXT("코어·연결"),TEXT("저장·물류"),TEXT("조선소"),TEXT("접안"),TEXT("연구·인원"),TEXT("방어")};
// Logical coordinates shared by tree rendering and horizontal navigation.
constexpr int TreeLeft=220, TreeRight=810, TreeStride=165, TreeNodeWidth=143;
constexpr int TechCount=static_cast<int>(OVBase::Technology::Count);
int TechDepth(int id)
{
    if(!id) return -1;
    const auto& rule=OVBase::Technologies[id];
    return 1+FMath::Max(TechDepth(int(rule.Prior)),TechDepth(int(rule.AdditionalPrior)));
}
int MaxTreeScroll()
{
    int last=0;
    for(int i=1;i<TechCount;++i) last=FMath::Max(last,TechDepth(i));
    return FMath::Max(0,last*TreeStride+TreeNodeWidth+12-(TreeRight-TreeLeft));
}

int CatalogGroup(OVBase::Kind kind)
{
    using OVBase::Kind;
    switch(kind) {
    case Kind::Core: case Kind::Corridor: case Kind::Junction: return 0;
    case Kind::Storage: case Kind::Logistics: return 1;
    case Kind::Yard: case Kind::YardMedium: case Kind::YardLarge: case Kind::YardSuperheavy: return 2;
    case Kind::Dock: case Kind::DockMedium: case Kind::DockLarge: case Kind::DockSuperheavy: return 3;
    case Kind::Research: case Kind::Academy: case Kind::Crew: return 4;
    default: return 5;
    }
}
FName CatalogAction(int index) { return FName(*FString::Printf(TEXT("BaseCatalog_%d"),index)); }
FName TechnologyAction(int index) { return FName(*FString::Printf(TEXT("BaseTech_%d"),index)); }
const TCHAR* const WindowLabels[]={TEXT("운영"),TEXT("건설"),TEXT("연구"),TEXT("저장"),TEXT("개발도구"),TEXT("선택 시설")};
const FName WindowActions[]={TEXT("BaseOperations"),TEXT("BaseBuild"),TEXT("BaseResearch"),TEXT("BaseFiles")};
FString PlacementStatus(OVBase::Error error, const FString& shipName)
{
    switch (error)
    {
    case OVBase::Error::None: return TEXT("건설 가능");
    case OVBase::Error::Ship: return FString::Printf(TEXT("%s이(가) 건설 공간에 있습니다 · 함대 화면에서 이동시키세요."),*shipName);
    case OVBase::Error::Occupied: return TEXT("공간이 이미 사용 중입니다.");
    case OVBase::Error::Seam: return TEXT("양쪽 연결면이 어긋납니다 · 다른 칸이나 방향을 선택하세요.");
    case OVBase::Error::Direction: return TEXT("연결구 방향이 맞지 않습니다 · Q/E 회전");
    case OVBase::Error::NoConnection: return TEXT("맞물리는 연결 포트가 없습니다.");
    case OVBase::Error::Clearance: return TEXT("함선 출입로가 막힙니다 · 전방 여유와 바깥 비행선을 비워 주세요.");
    case OVBase::Error::Funds: return TEXT("보유 자원이 부족합니다.");
    case OVBase::Error::Tier: return TEXT("코어 등급이 필요합니다.");
    case OVBase::Error::Research: return TEXT("선행 연구가 필요합니다.");
    case OVBase::Error::Capacity: return TEXT("저장 공간이 부족합니다.");
    case OVBase::Error::Dependency: return TEXT("다른 예약 공사가 이 연결을 사용 중입니다.");
    case OVBase::Error::UniqueResearch: return TEXT("연구소는 기지당 한 동만 건설할 수 있습니다.");
    case OVBase::Error::Upgrade: return TEXT("증설 가능 상태를 확인하세요.");
    case OVBase::Error::Limit: return TEXT("현재 코어의 설치 한도에 도달했습니다.");
    case OVBase::Error::Busy: return TEXT("시설 건설 슬롯을 사용 중입니다.");
    default: return TEXT("시험 배치 범위를 벗어났습니다.");
    }
}

OVBase::Module UnderPointer(const OVBase::BuildState& build,int32 pick,OVBase::Cell cell,int turns)
{
    OVBase::Module candidate{static_cast<OVBase::Kind>(pick),cell,turns};
    if (!OVBase::HasBay(candidate.Type)) return candidate;
    const auto ports=OVBase::Ports({candidate.Type,{},turns});
    for (const auto& module:build.Modules())
        for (const auto& other:OVBase::Ports(module))
            if (other.At+other.Direction==cell)
                for (const auto& port:ports)
                    if (port.Direction+other.Direction==OVBase::Cell{})
                    {
                        candidate.Origin=cell+OVBase::Cell{-port.At.X,-port.At.Y,-port.At.Z};
                        return candidate;
                    }
    return candidate;
}

bool PointerCell(AOVController& pc,const AOVBasePresentation& base,int32 layer,OVBase::Cell& result)
{
    FVector rayOrigin,rayDirection;
    if (!pc.DeprojectMousePositionToWorld(rayOrigin,rayDirection) || FMath::IsNearlyZero(rayDirection.Z)) return false;
    const FVector origin = base.GetActorLocation();
    const double t = (origin.Z + layer*OVBase::CellCm - rayOrigin.Z) / rayDirection.Z;
    if (t < 0) return false;
    const auto point = (rayOrigin + rayDirection*t - origin) / OVBase::CellCm;
    if (point.ContainsNaN() || FMath::Abs(point.X) > 30 || FMath::Abs(point.Y) > 30) return false;
    result = {FMath::RoundToInt32(point.X),FMath::RoundToInt32(point.Y),layer};
    return true;
}
}

bool AOVHUD::BeginBaseTrial()
{
    auto* pc=Cast<AOVController>(PlayerOwner);
    if (!pc || !pc->RangeCamera) return false;
    BasePresentation=GetWorld()->SpawnActor<AOVBasePresentation>(FVector(0,0,2000),FRotator::ZeroRotator);
    if (!BasePresentation) return false;
    BasePresentation->InitializeModules();
    for (AOVShip* ship:pc->Ships) if (ship) {ship->TrialStation=BasePresentation;ship->BaseVesselId=FGuid(0,0,0,1);}
    pc->bFollow=false;
    pc->CameraFocus=BasePresentation->GetActorLocation();
    pc->CameraDistance=25500;
    pc->CameraPitch=-38;
    pc->CameraYaw=-145;
    pc->UpdateCamera();
    ToggleBaseView();
    return bBaseViewOpen;
}

FBox AOVHUD::GetBaseBounds() const
{
    if (!IsValid(BasePresentation) || BasePresentation->IsHidden()) return FBox(ForceInit);
    if (BasePresentation->bCampaignBase && !bBaseViewOpen) return FBox(ForceInit);
    return BasePresentation->GetComponentsBoundingBox(true);
}

void AOVHUD::ToggleBaseView()
{
    if (!IsValid(BasePresentation)) return;
    CloseDockPrompt();
    bBaseViewOpen=!bBaseViewOpen;
    if(!bBaseViewOpen) BasePresentation->HighlightModule(INDEX_NONE);
    BaseDragWindow=INDEX_NONE;
    BaseNotice.Reset();
    bStarMapOpen=false;
    CancelPointerDrag();
}

FBox2D AOVHUD::BaseCommandBarBounds() const
{
    const FVector2D screen=ViewportPixels/UIScale;
    const double half=FMath::Min(screen.X*.5,352.);
    return FBox2D(FVector2D(screen.X*.5-half,screen.Y-44),FVector2D(screen.X*.5+half,screen.Y-4));
}

int32 AOVHUD::BaseWindowAt(FVector2D point) const
{
    if(BaseCommandBarBounds().IsInsideOrOn(point)) return INDEX_NONE;
    for (int i=BaseWindowOrder.Num()-1;i>=0;--i)
    {
        const int id=BaseWindowOrder[i];
        const auto& window=BaseWindows[id];
        const FVector2D local=point-window.Position;
        if (local.X>=0 && local.Y>=0 && local.X<window.Size.X && local.Y<(window.bMinimized?32:window.Size.Y)) return id;
    }
    return INDEX_NONE;
}

void AOVHUD::OpenBaseWindow(int32 id)
{
    if(id<4) {
        for(int other=0;other<4;++other)
            if(other!=id && BaseWindowOrder.Remove(other) && other==1) CancelBasePlacement();
    }
    auto& window=BaseWindows[id];
    if (window.Size.IsZero())
    {
        window.Size=id<2?FVector2D(500,455):id==2?FVector2D(500,408):FVector2D(235,id==4?446:190);
        if(id<4)
        {
            const float width=ViewportPixels.X/UIScale, height=ViewportPixels.Y/UIScale;
            const float tabWidth=FMath::Min(width/4.f,176.f);
            window.Position=FVector2D(width*.5f+(id-1.5f)*tabWidth-window.Size.X*.5f,height-50-window.Size.Y);
        }
        else window.Position=FVector2D(12,78);
        if(id==2){window.Size=FVector2D(FMath::Clamp(ViewportPixels.X/UIScale-497.,610.,830.),430);window.Position=FVector2D(12,ViewportPixels.Y/UIScale-480);}
        if(id==5){window.Size=FVector2D(475,468);window.Position=FVector2D(ViewportPixels.X/UIScale-window.Size.X,68);}
    }
    window.bMinimized=false;
    BaseWindowOrder.Remove(id);
    BaseWindowOrder.Add(id);
}

int32 AOVHUD::ModuleAtPixel(FVector2D pixel) const
{
    auto* pc=Cast<AOVController>(PlayerOwner);
    FVector origin,dir;
    if (!pc || !IsValid(BasePresentation) || !pc->DeprojectScreenPositionToWorld(pixel.X,pixel.Y,origin,dir)) return INDEX_NONE;
    return BasePresentation->PickModule(origin,dir);
}

bool AOVHUD::InspectBaseAt(FVector2D pixel)
{
    const int index=ModuleAtPixel(pixel);
    if (index==INDEX_NONE) return false;
    InspectBaseModule(index);
    return true;
}

void AOVHUD::InspectBaseModule(int32 index)
{
    BaseInspect=index;
    BaseRemoval=0;
    BaseLabPage=0;
    BaseHullChoice=0;
    BaseNotice.Reset();
    BaseBerthChoice=0;
    BaseDockVessel.Invalidate();
    bBaseShipCommands=false;
    OpenBaseWindow(5);
}

void AOVHUD::DeselectBaseBuilding()
{
    BaseWindowOrder.Remove(5);
    BaseInspect=INDEX_NONE;
    BaseRemoval=0;
    if(IsValid(BasePresentation)) BasePresentation->HighlightModule(INDEX_NONE);
}

void AOVHUD::CancelBasePlacement()
{
    BasePick=0;
    BaseRemoval=0;
    BaseRouteCell.Reset();
    BaseNotice.Reset();
}

void AOVHUD::CloseDockPrompt()
{
    DockTargetId=INDEX_NONE;
    DockPage=0;
    DockSelection.Reset();
    DockAccepted.Reset();
    DockRows.Reset();
}

void AOVHUD::RefreshDockPlan()
{
    DockAccepted.Reset();
    DockRows.Reset();
    const int index=BasePresentation->ModuleIndex(DockTargetId);
    TArray<FOVBayOrder> occupied=BasePresentation->Orders;
    for (const auto& weak:DockSelection)
    {
        auto* ship=weak.Get();
        FOVBayOrder berth;
        const FString reason=BasePresentation->PlanDockBerth(index,ship,occupied,berth);
        const FString name=ship?ShipDisplayName(ship):TEXT("이탈한 함선");
        if (reason.IsEmpty())
        {
            DockRows.Add(name+TEXT("  ·  접안"));
            DockAccepted.Add(weak);
            occupied.Add(berth);
        }
        else DockRows.Add(name+TEXT("  ·  명령 유지  ·  ")+reason);
    }
}

bool AOVHUD::RequestDockAt(FVector2D pixel)
{
    return OpenDockConfirmation(ModuleAtPixel(pixel),pixel);
}

bool AOVHUD::OpenDockConfirmation(int32 index,FVector2D pixel)
{
    auto* pc=Cast<AOVController>(PlayerOwner);
    if (!pc || !IsValid(BasePresentation) || !BasePresentation->IsDock(index) || pc->Selection.IsEmpty()) return false;
    CloseDockPrompt();
    for (AOVShip* ship:pc->Selection) if (IsValid(ship) && ship->bFriendly) DockSelection.Add(ship);
    if (DockSelection.IsEmpty()) return false;
    DockTargetId=BasePresentation->Build.Modules()[index].Id;
    DockAnchor=pixel/UIScale;
    RefreshDockPlan();
    return true;
}

void AOVHUD::DrawDockPrompt()
{
    if (!HasDockPrompt() || !IsValid(BasePresentation)) return;
    const int index=BasePresentation->ModuleIndex(DockTargetId);
    if (!BasePresentation->IsDock(index)) { CloseDockPrompt(); return; }
    const float width=ViewportPixels.X/UIScale, height=ViewportPixels.Y/UIScale;
    const int rows=FMath::Min(4,DockRows.Num());
    const float w=FMath::Min(415.f,width-8.f),h=112.f+rows*23.f;
    const float x=FMath::Clamp(float(DockAnchor.X)+8.f,4.f,FMath::Max(4.f,width-w-4.f));
    const float y=FMath::Clamp(float(DockAnchor.Y)+8.f,4.f,FMath::Max(4.f,height-h-4.f));
    DrawPanelFrame(x,y,w,h,PanelColor,AccentColor,true,true,true);
    AddHitBox(FVector2D::ZeroVector,ViewportPixels,TEXT("DockPromptBackdrop"),true,400);
    auto* body=OVTypography::Font(EOVTextRole::Body);
    DrawText(FString(ModuleName(BasePresentation->Build.Modules()[index].Type))+TEXT("에 접안할까요?"),AccentColor,x+10,y+8,OVTypography::Font(EOVTextRole::Heading));
    DrawText(FString::Printf(TEXT("%d척 접안  ·  %d척 기존 명령 유지"),DockAccepted.Num(),DockRows.Num()-DockAccepted.Num()),FLinearColor::White,x+10,y+34,body);
    for(int r=0;r<rows && DockPage*4+r<DockRows.Num();++r)
        DrawText(FitLabel(body,DockRows[DockPage*4+r],w-22),FLinearColor::White,x+10,y+59+r*23,body);
    auto action=[&](FName id,const TCHAR* label,float left,float size){
        const float top=y+h-36;
        DrawRect(id==TEXT("DockPromptConfirm")?AccentColor*.45f:FLinearColor(.10f,.18f,.24f),left,top,size,27);
        DrawText(label,FLinearColor::White,left+7,top+4,body);
        AddHitBox(FVector2D(left,top)*UIScale,FVector2D(size,27)*UIScale,id,true,410);
        ActionCenters.Add(id,FVector2D(left+size*.5f,top+13));
    };
    if(DockRows.Num()>4)action(TEXT("DockPromptPage"),TEXT("다음 목록"),x+8,85);
    action(TEXT("DockPromptCancel"),TEXT("취소"),x+w-165,72);
    if(!DockAccepted.IsEmpty())action(TEXT("DockPromptConfirm"),TEXT("접안"),x+w-85,76);
}

bool AOVHUD::HandleBaseAction(FName action)
{
    if (HasDockPrompt())
    {
        if(action==TEXT("DockPromptCancel")) CloseDockPrompt();
        else if(action==TEXT("DockPromptPage")) DockPage=(DockPage+1)%FMath::Max(1,FMath::DivideAndRoundUp(DockRows.Num(),4));
        else if(action==TEXT("DockPromptConfirm") && IsValid(BasePresentation))
        {
            const auto previous=DockAccepted;
            RefreshDockPlan();
            if(previous!=DockAccepted) return true; // Review changed availability before issuing any orders.
            const int index=BasePresentation->ModuleIndex(DockTargetId);
            int assigned=0;
            for(const auto& ship:DockAccepted) if(BasePresentation->DockVessel(index,ship.Get())) ++assigned;
            BaseNotice=FString::Printf(TEXT("%s %d척 · 기존 명령 유지 %d척"),CastChecked<AOVController>(PlayerOwner)->bSimulationPaused?TEXT("접안 예약 · 재개하면 이동"):TEXT("접안 접근 중"),assigned,DockRows.Num()-assigned);
            if(auto* pc=Cast<AOVController>(PlayerOwner)) pc->LastAction=BaseNotice;
            CloseDockPrompt();
        }
        return true;
    }
    if (action == TEXT("BaseView"))
    {
        if (!bTitleScreenOpen && !bPauseMenu && !bStarMapOpen && !IsDebriefOpen() && !PickingShip())
        {
            if (auto* pc=Cast<AOVController>(PlayerOwner); pc && pc->Campaign) pc->CampaignAction(TEXT("Base"));
            else ToggleBaseView();
        }
        return true;
    }
    if (action==TEXT("BaseDockSelected") && IsValid(BasePresentation))
    {
        auto* pc=Cast<AOVController>(PlayerOwner);
        for(int i=1;pc && i<BasePresentation->ModuleCount();++i)
            if(BasePresentation->DockVessel(i,pc->Selected)){pc->LastAction=TEXT("복귀 · 도크로 접근");return true;}
        if(pc)pc->LastAction=TEXT("선택함을 받을 가동 도크나 빈 베이가 없습니다.");
        return true;
    }
    if (!bBaseViewOpen || !IsValid(BasePresentation)) return false;
    if (action == TEXT("PlaySceneExit") || action == TEXT("RestartScene")) return false;
    if (action == TEXT("Pause") || action == TEXT("Speed1") || action == TEXT("Speed2") || action == TEXT("Speed3"))
    {
        if (auto* pc=Cast<AOVController>(PlayerOwner)) pc->Action(action);
        return true;
    }
    const FString tagged=action.ToString();
    if (tagged.StartsWith(TEXT("BaseWin")) && tagged.Len()>9 && tagged[8]==TCHAR('_'))
    {
        const int32 id=tagged[7]-TCHAR('0');
        if (id<0 || id>=6 || !BaseWindowOrder.Contains(id)) return true;
        auto& window=BaseWindows[id];
        BaseWindowOrder.Remove(id);
        BaseWindowOrder.Add(id);
        action=FName(*tagged.Mid(9));
        if (action==TEXT("Pin")) { window.bPinned=!window.bPinned; return true; }
        if (action==TEXT("Min") || action==TEXT("Close"))
        {
            if (action==TEXT("Close")) {BaseWindowOrder.Remove(id); if(id==5) DeselectBaseBuilding();}
            else window.bMinimized=!window.bMinimized;
            if (id==1) { BasePick=0; BaseRouteCell.Reset(); }
            if (id==5) BaseRemoval=0;
            BaseDragWindow=INDEX_NONE;
            return true;
        }
        if (action==TEXT("Frame")) return true;
    }
    auto& build=BasePresentation->Build;
    const auto hulls=BasePresentation->YardHulls(BaseInspect);
    auto* pc=Cast<AOVController>(PlayerOwner);
    if (BasePresentation->bCampaignBase)
    {
        if (!pc || !pc->Campaign) return true;
        if (action==TEXT("BaseMission"))
        {
            CancelBasePlacement();
            pc->CampaignAction(TEXT("Primary"));
            if (pc->Campaign) BaseNotice=pc->Campaign->Message;
            return true;
        }
        if (action==TEXT("BaseMine"))
        {
            BaseNotice=pc->Campaign->Industry.AssignMiners(*pc)
                ? TEXT("채굴선이 솔라리스 소행성과 기지 사이를 왕복합니다.") : TEXT("투입할 채굴선이 없습니다.");
            return true;
        }
        if (action==TEXT("BaseCapital") && pc->Campaign->Chapter==9)
        {
            CancelBasePlacement();
            pc->Campaign->Industry.Act(*pc);
            BaseNotice=pc->Campaign->Message;
            return true;
        }
        if (action==TEXT("BaseAtlas")) { pc->CampaignAction(TEXT("Atlas")); return true; }
        if (action==TEXT("BaseCampaignExit"))
        {
            if (pc->CampaignAction(TEXT("Save")) || pc->Campaign->bWon || pc->Campaign->bLost || pc->Campaign->Combat.bFailed)
                pc->CampaignAction(TEXT("CampaignExit"));
            else BaseNotice=pc->Campaign->Message;
            return true;
        }
        if (action==TEXT("BaseFiles"))
        {
            pc->CampaignAction(TEXT("Save"));
            BaseNotice=pc->Campaign->Message;
            return true;
        }
        if (action==TEXT("BaseDeveloper") || action==TEXT("BaseUnlimited") || action==TEXT("BaseInstant") ||
            action==TEXT("BaseIgnoreSpace") || action==TEXT("BaseTrialOps") || action==TEXT("BaseDamageExercise") ||
            action==TEXT("BaseResearchMode") || action==TEXT("BaseFunded") || action==TEXT("BaseFill") ||
            action==TEXT("BaseSave") || action==TEXT("BaseLoad")) return true;
        if (action==TEXT("BaseYardExpand"))
        {
            const auto result=BasePresentation->ExpandYard(BaseInspect);
            BaseNotice=result==OVBase::Error::None ? TEXT("연결구를 유지하며 조선소를 승급합니다.") :
                result==OVBase::Error::Busy ? TEXT("점유 함선 또는 동시 공사 슬롯을 먼저 비우세요.") :
                result==OVBase::Error::Ship ? TEXT("승급 공간에 있는 함선을 이동하세요.") : PlacementStatus(result,FString());
            return true;
        }
    }
    auto selectedOrder=[&]() -> FOVBayOrder* {
        TArray<FOVBayOrder*> found;
        for(auto& o:BasePresentation->Orders)
            if(BasePresentation->ModuleIndex(o.Facility)==BaseInspect)found.Add(&o);
        if(BasePresentation->IsDock(BaseInspect)){
            for(auto* order:found) if(order->Id==BaseDockVessel) return order;
            return nullptr;
        }
        return found.IsEmpty()?nullptr:found[BaseBerthChoice%found.Num()];
    };
    const FString command=action.ToString();
    if(command.StartsWith(TEXT("BaseFacility_"))){
        const int index=BasePresentation->ModuleIndex(FCString::Atoi(*command.Mid(13)));
        if(index>=0){
            InspectBaseModule(index);
            if(tagged.StartsWith(TEXT("BaseWin0_")) && pc){
                pc->bFollow=false;
                pc->CameraFocus=BasePresentation->ModuleCenter(index);
                pc->UpdateCamera();
            }
        }
        return true;
    }
    if(action==TEXT("BaseLocate") && pc && BaseInspect>=0 && BaseInspect<BasePresentation->ModuleCount()){
        pc->bFollow=false;
        pc->CameraFocus=BasePresentation->ModuleCenter(BaseInspect);
        pc->UpdateCamera();
        return true;
    }
    if(command.StartsWith(TEXT("BaseBerthPick_"))){
        FGuid chosen;
        if(FGuid::ParseExact(command.Mid(14),EGuidFormats::Digits,chosen)){
            int slot=0;
            for(const auto& order:BasePresentation->Orders){
                if(BasePresentation->ModuleIndex(order.Facility)!=BaseInspect) continue;
                if(order.Id==chosen){BaseDockVessel=chosen;BaseBerthChoice=slot;break;}
                ++slot;
            }
        }
        return true;
    }
    if(action==TEXT("BaseOpsFilter")){bBaseAllFacilities=!bBaseAllFacilities;BaseOpsPage=0;return true;}
    if(action==TEXT("BaseOpsNext")){++BaseOpsPage;return true;}
    if(action==TEXT("BaseLabPage")){++BaseLabPage;return true;}
    if(action==TEXT("BaseLabTree") || command.StartsWith(TEXT("BaseLabJob_"))){
        if(command.StartsWith(TEXT("BaseLabJob_"))){
            const int tech=FCString::Atoi(*command.Mid(11));
            if(tech<=0 || tech>=TechCount) return true;
            BaseTechChoice=tech;
            BaseTreeScroll=FMath::Clamp(TechDepth(tech)*TreeStride,0,MaxTreeScroll());
        }
        OpenBaseWindow(2);
        return true;
    }
    if(action==TEXT("BaseConstructionShip") && pc){
        if(auto* ship=BasePresentation->ConstructionBlocker(BaseInspect)){
            pc->SelectShip(ship); pc->CameraFocus=ship->GetActorLocation(); pc->UpdateCamera();
            bBaseShipCommands=true; DeselectBaseBuilding();
        }
        return true;
    }
    if(action==TEXT("BaseBlocker")){
        for(const auto& order:BasePresentation->Orders)
            if(BasePresentation->ModuleIndex(order.Facility)==BaseInspect && order.ExitBlocker.IsValid() && pc){
                auto* ship=order.ExitBlocker.Get();
                pc->SelectShip(ship); pc->CameraFocus=ship->GetActorLocation(); pc->UpdateCamera();
                bBaseShipCommands=true; DeselectBaseBuilding();break;
            }
        return true;
    }
    if(command.StartsWith(TEXT("BaseShip"))){
        CancelBasePlacement();
        if(pc) pc->Action(FName(*command.Mid(8)));
        return true;
    }
    if(command.StartsWith(TEXT("QueueCancel_")) || command.StartsWith(TEXT("YardLaunch_"))){
        FGuid id;
        if(FGuid::ParseExact(command.Mid(command.Find(TEXT("_"))+1),EGuidFormats::Digits,id)){
            if(command.StartsWith(TEXT("QueueCancel_")))BasePresentation->CancelQueuedHull(id);
            else BasePresentation->LaunchVessel(id);
            BaseNotice=BasePresentation->OperationStatus();
        }
    }
    else if(command.StartsWith(TEXT("YardQuote_"))){
        FGuid id;
        if(FGuid::ParseExact(command.Mid(10),EGuidFormats::Digits,id))
            for(const auto& order:BasePresentation->Orders)if(order.Id==id){
                BaseNotice=BasePresentation->ShipOffer(order.Hull).Replace(TEXT("\n"),TEXT(" · "))+TEXT(" · ")+order.Wait;
                break;
            }
    }
    else if(action==TEXT("BaseDeveloper"))OpenBaseWindow(4);
    else if(action==TEXT("BaseUnlimited"))BasePresentation->bUnlimitedConstruction=!BasePresentation->bUnlimitedConstruction;
    else if(action==TEXT("BaseInstant"))BasePresentation->bInstantConstruction=!BasePresentation->bInstantConstruction;
    else if(action==TEXT("BaseIgnoreSpace"))BasePresentation->bIgnorePlacement=!BasePresentation->bIgnorePlacement;
    else if(action==TEXT("BaseYardPage"))BaseBerthChoice+=3;
    else if(action==TEXT("BaseTrialOps")) {BasePresentation->PrepareOperationsTrial();BaseNotice=BasePresentation->OperationStatus();}
    else if(action==TEXT("BaseInspectNext")){
        InspectBaseModule((BaseInspect+1)%BasePresentation->ModuleCount());
    }
    else if(action==TEXT("BaseAcademyRoster")&&BaseInspect>=0&&BaseInspect<BasePresentation->ModuleCount()&&build.Modules()[BaseInspect].Type==OVBase::Kind::Academy&&BasePresentation->IsModuleConnected(BaseInspect)){
        ToggleBaseView();ExecuteUIAction(TEXT("HeroPanel"));
    }
    else if(action==TEXT("BaseCrewNext") || action==TEXT("BaseRecruitCrew") || action==TEXT("BaseRecruitAll")){
        if(BaseInspect<0 || BaseInspect>=BasePresentation->ModuleCount() || build.Modules()[BaseInspect].Type!=OVBase::Kind::Crew || !BasePresentation->IsModuleConnected(BaseInspect))return true;
        const auto berths=CrewBerths(*BasePresentation);
        const int chosen=berths.IndexOfByPredicate([&](const FOVBayOrder* row){return row->Id==BaseCrewVessel;});
        if(action==TEXT("BaseCrewNext") && berths.Num()) BaseCrewVessel=berths[(chosen+1)%berths.Num()]->Id;
        else if(berths.IsValidIndex(chosen)){
            auto& ship=*berths[chosen]->Ship.Get();
            int number=CrewMissing(ship);
            if(action==TEXT("BaseRecruitCrew")) number=FMath::Min(1,number);
            if(!number) BaseNotice=TEXT("충원할 결원이 없습니다.");
            else if(!build.Pay({10*number,0,0})) BaseNotice=TEXT("충원 자원 부족");
            else {
                int left=number;
                for(int slot=0;left && slot<ship.Systems->Slots.Num();++slot){
                    const int add=FMath::Min(left,CrewMissing(*ship.Systems,slot));
                    ship.Systems->Slots[slot].Crew+=add; left-=add;
                }
                ship.Systems->RefreshDerivedState();
                BaseNotice=FString::Printf(TEXT("%s · 승무원 %d명 충원"),*ship.ShipName,number);
            }
        } else BaseNotice=TEXT("먼저 정박함을 선택하세요.");
    }
    else if(action==TEXT("BaseRoomsRefit")){if(auto* o=selectedOrder())BasePresentation->RefitFacilities(o->Id);BaseNotice=BasePresentation->OperationStatus();}
    else if(command.StartsWith(TEXT("BaseHullPick_"))){
        const int choice=hulls.IndexOfByKey(FName(*command.Mid(13)));
        if(choice!=INDEX_NONE) BaseHullChoice=choice;
    }
    else if(action==TEXT("BaseHullPage") && !hulls.IsEmpty()) BaseHullChoice=(BaseHullChoice/4*4+4)%hulls.Num();
    else if(action==TEXT("BaseHullNext"))++BaseHullChoice;
    else if(action==TEXT("BaseBerthNext")){
        auto ids=BasePresentation->FacilityOrders(BaseInspect);
        if(!ids.IsEmpty()) BaseDockVessel=ids[(ids.IndexOfByKey(BaseDockVessel)+1)%ids.Num()];
    }
    else if(action==TEXT("BaseOrderHull")&&!hulls.IsEmpty()){BasePresentation->OrderHull(BaseInspect,hulls[BaseHullChoice%hulls.Num()]);BaseNotice=BasePresentation->OperationStatus();}
    else if(action==TEXT("BaseBerthSelected")){BasePresentation->DockVessel(BaseInspect,pc?pc->Selected:nullptr);BaseNotice=BasePresentation->OperationStatus();}
    else if(action==TEXT("BaseBayLaunch")||action==TEXT("BaseBayRepair")||action==TEXT("BaseBayRefit")){
        if(auto* o=selectedOrder()){
            if(action==TEXT("BaseBayLaunch"))BasePresentation->LaunchVessel(o->Id);
            else BasePresentation->ServiceVessel(o->Id,action==TEXT("BaseBayRefit"));
            BaseNotice=BasePresentation->OperationStatus();
        }
    }
    else if(action==TEXT("BaseTreeRight") || action==TEXT("BaseTreeLeft"))
        BaseTreeScroll=FMath::Clamp(BaseTreeScroll+(action==TEXT("BaseTreeRight")?TreeStride:-TreeStride),0,MaxTreeScroll());
    else if(action==TEXT("BaseDamageExercise")){
        if(auto* o=selectedOrder();o&&o->Phase==EOVBayPhase::Berthed&&o->Ship.IsValid()){
            auto* sys=o->Ship->Systems.Get();sys->HullHP=FMath::Min(sys->HullHP,sys->MaxHullHP*.8f);BaseNotice=TEXT("시험 손상 · 선체 20%");
        }
    }
    else if(action==TEXT("BaseResearchMode"))bBaseInstantResearch=!bBaseInstantResearch;
    else if(action==TEXT("BaseResearchStart")){
        if(bBaseInstantResearch)BaseNotice=BasePresentation->PrepareTrialTechnology(BaseTechChoice)?TEXT("시험 해금 완료"):TEXT("선행 조건을 확인하세요");
        else{BasePresentation->QueueResearch(BaseTechChoice);BaseNotice=BasePresentation->OperationStatus();}
    }
    else if (action==TEXT("BaseBack")) ToggleBaseView();
    else if (action==TEXT("BaseOperations") || action==TEXT("BaseBuild") || action==TEXT("BaseResearch") || action==TEXT("BaseFiles"))
    {
        for(int id=0;id<4;++id) if(action==WindowActions[id] && BaseWindowOrder.Contains(id) && !BaseWindows[id].bMinimized)
        {
            BaseWindowOrder.Remove(id);
            if(id==1) CancelBasePlacement();
            if(id==0) BaseRemoval=0;
            return true;
        }
        for (int id=0;id<4;++id) if (action==WindowActions[id]) OpenBaseWindow(id);
    }
    else if (action==TEXT("BaseCorridor") || action==TEXT("BaseJunction") || action==TEXT("BaseStorage") ||
        action==TEXT("BaseYard") || action==TEXT("BaseDock"))
    {
        OpenBaseWindow(1);
        BasePick=action==TEXT("BaseCorridor")?1:action==TEXT("BaseJunction")?2:action==TEXT("BaseStorage")?3:action==TEXT("BaseYard")?4:5;
        BasePage=CatalogGroup(static_cast<OVBase::Kind>(BasePick)); BaseRouteCell.Reset(); BaseRemoval=0;
    }
    else if(command.StartsWith(TEXT("BaseGroup_")))
    {
        BasePage=FMath::Clamp(FCString::Atoi(*command.Mid(10)),0,int32(UE_ARRAY_COUNT(CatalogGroups))-1);
        CancelBasePlacement();
    }
    else if (action==TEXT("BasePrevious") || action==TEXT("BaseNext"))
    {
        BasePage=FMath::Clamp(BasePage+(action==TEXT("BaseNext")?1:-1),0,5);
        BasePick=0; BaseRouteCell.Reset();
    }
    else if (action==TEXT("BaseCore"))
    {
        InspectBaseModule(0); BasePick=0; BaseRouteCell.Reset();
    }
    else if (action==TEXT("BaseInspect"))
    {
        BasePick=0; BaseRemoval=0; BaseRouteCell.Reset();
    }
    else if (action==TEXT("BaseAutoConnect"))
    {
        bBaseAutoConnect=!bBaseAutoConnect; BaseRouteCell.Reset();
    }
    else if (action==TEXT("BaseRouteConfirm") && BaseRouteCell.IsSet() && BasePick>0)
    {
        const auto anchor=BaseRouteCell.GetValue();
        const auto candidate=UnderPointer(build,BasePick,{anchor.X,anchor.Y,anchor.Z},BaseTurns);
        const auto route=BasePresentation->PlanConnection(candidate);
        FString blocker;
        const auto result=BasePresentation->CheckPlan(route,nullptr,&blocker);
        if (result==OVBase::Error::None && BasePresentation->ReservePlan(route))
        {

            BaseNotice=TEXT("모듈과 연결 통로를 예약했습니다.");
        }
        else BaseNotice=PlacementStatus(result,blocker);
        BaseRouteCell.Reset();
    }
    else if (action==TEXT("BaseUpgrade") && BaseInspect>=0)
    {
        const auto result=build.CheckUpgrade(BaseInspect);
        BaseNotice=PlacementStatus(result,FString());
        if (BasePresentation->UpgradeModule(BaseInspect)) BaseNotice=TEXT("증설을 예약했습니다.");
    }
    else if (action==TEXT("BaseRemoveConfirm") && BaseInspect>=0 && BaseRemoval)
    {
        if(BaseRemoval==2 && BasePresentation->InService(BaseInspect)){
            BaseNotice=TEXT("진행 중인 작업을 마치고 점유 함선을 출격시켜 주세요.");
            return true;
        }
        const bool cancel=BaseRemoval==1;
        const auto preview=build.InspectRemoval(BaseInspect,cancel);
        const bool removed=cancel?BasePresentation->CancelConstruction(BaseInspect):BasePresentation->DemolishModule(BaseInspect);
        BaseNotice=removed?TEXT("처리했습니다."):PlacementStatus(preview.Result,FString());
        if (removed) DeselectBaseBuilding();
        BaseRemoval=0;
    }
    else if (action==TEXT("BaseCancel") || action==TEXT("BaseDemolish"))
        BaseRemoval=action==TEXT("BaseCancel")?1:2;
    else if (action==TEXT("BaseDismiss") || action==TEXT("BaseRouteDismiss"))
    {
        BaseRemoval=0; BaseRouteCell.Reset();
    }
    else if (action==TEXT("BaseFunded"))
    {
        build.SetTestAccounting(!build.Charges());
        BaseNotice=build.Charges()?TEXT("비용 검사를 켰습니다."):TEXT("새 공사가 자원을 소모하지 않습니다.");
    }
    else if (action==TEXT("BaseFill"))
    {
        build.FillTestStock();
        BaseNotice=TEXT("현재 저장 한도까지 시험 자원을 채웠습니다.");
    }
    else if (action==TEXT("BaseSave")) BasePresentation->SaveTrial(BaseNotice);
    else if (action==TEXT("BaseLoad"))
    {
        if (BasePresentation->LoadTrial(BaseNotice))
        {
            DeselectBaseBuilding(); BasePick=0; BaseRemoval=0; BaseRouteCell.Reset();
        }
    }
    else
    {
        for (int32 i=1;i<static_cast<int32>(OVBase::Kind::Count);++i)
            if (action==CatalogAction(i))
            {
                BasePick=i; BaseRouteCell.Reset(); BaseRemoval=0; BaseNotice.Reset(); return true;
            }
        for (int32 i=1;i<static_cast<int32>(OVBase::Technology::Count);++i)
            if (action==TechnologyAction(i))
            {
                BaseTechChoice=i;
                return true;
            }
    }
    return true;
}

void AOVHUD::AdvanceBaseConstruction(float gameSeconds)
{
    if (IsValid(BasePresentation) && !BasePresentation->bCampaignBase) BasePresentation->AdvanceConstruction(gameSeconds);
}

bool AOVHUD::BaseWindowPointer(FVector2D pixel,bool press)
{
    const FVector2D mouse=pixel/UIScale;
    if (!press)
    {
        if (BaseDragWindow==INDEX_NONE) return false;
        auto& window=BaseWindows[BaseDragWindow];
        if (pixel.X>=0 && pixel.Y>=0)
            (bResizeBaseWindow?window.Size:window.Position)=mouse-BaseDragOffset;
        BaseDragWindow=INDEX_NONE;
        return true;
    }
    const int id=BaseWindowAt(mouse);
    if (id==INDEX_NONE) return false;
    auto& window=BaseWindows[id];
    const FVector2D local=mouse-window.Position;
    const bool resize=!window.bMinimized && local.X>=window.Size.X-20 && local.Y>=window.Size.Y-20;
    if (window.bPinned || (!resize && (local.Y>=32 || local.X>=window.Size.X-102))) return false;
    BaseDragWindow=id;
    bResizeBaseWindow=resize;
    BaseDragOffset=mouse-(resize?window.Size:window.Position);
    BaseWindowOrder.Remove(id);
    BaseWindowOrder.Add(id);
    return true;
}

void AOVHUD::UpdateBaseView()
{
    auto* pc = Cast<AOVController>(PlayerOwner);
    if (!pc || !IsValid(BasePresentation)) return;
    auto pressed = [&](FKey key) { return pc->WasInputKeyJustPressed(key); };
    if (HasDockPrompt()) return;
    if (pressed(EKeys::Escape)) {
        if(HasBasePlacement()) CancelBasePlacement();
        else if(BaseWindowOrder.Num()) {
            const int top=BaseWindowOrder.Last();
            if(top==5) DeselectBaseBuilding(); else BaseWindowOrder.Pop();
        } else ToggleBaseView();
        return;
    }
    float mx,my;
    if (pc->GetMousePosition(mx,my))
    {
        const FVector2D mouse=FVector2D(mx,my)/UIScale;
        if(BaseWindowAt(mouse)==2 && !BaseWindows[2].bMinimized){
            const int wheel=int(pressed(EKeys::MouseScrollDown))-int(pressed(EKeys::MouseScrollUp));
            BaseTreeScroll=FMath::Clamp(BaseTreeScroll+wheel*72,0,MaxTreeScroll());
        }else if(BaseWindowAt(mouse)==5 && !BaseWindows[5].bMinimized && !BaseRemoval && BaseInspect>=0 && BaseInspect<BasePresentation->ModuleCount()){
            auto& window=BaseWindows[5];
            const float scale=FMath::Min((window.Size.X-5)/495.,(window.Size.Y-38)/429.);
            const auto local=(mouse-window.Position-FVector2D(0,32))/scale+FVector2D(0,60);
            const int wheel=int(pressed(EKeys::MouseScrollDown))-int(pressed(EKeys::MouseScrollUp));
            const auto kind=BasePresentation->Build.Modules()[BaseInspect].Type;
            if(wheel && local.X>=228 && local.Y>=279 && local.Y<445 && OVBase::Def(kind).YardBay){
                const int count=BasePresentation->FacilityOrders(BaseInspect).Num();
                BaseBerthChoice=3*FMath::Clamp(BaseBerthChoice/3+wheel,0,FMath::Max(0,(count-1)/3));
            }else if(wheel && local.X<214 && local.Y>=277 && local.Y<407 && BasePresentation->IsDock(BaseInspect)){
                const auto ids=BasePresentation->FacilityOrders(BaseInspect);
                if(!ids.IsEmpty()) BaseDockVessel=ids[FMath::Clamp(ids.IndexOfByKey(BaseDockVessel)+wheel,0,ids.Num()-1)];
            }
        }
        if (BaseDragWindow!=INDEX_NONE)
        {
            auto& window=BaseWindows[BaseDragWindow];
            (bResizeBaseWindow?window.Size:window.Position)=mouse-BaseDragOffset;
            return;
        }
    }
    if ((pressed(EKeys::SpaceBar) || pressed(EKeys::F1))) pc->Action(TEXT("Pause"));
    if ((pressed(EKeys::One) || pressed(EKeys::F2))) pc->Action(TEXT("Speed1"));
    if ((pressed(EKeys::Two) || pressed(EKeys::F3))) pc->Action(TEXT("Speed2"));
    if ((pressed(EKeys::Three) || pressed(EKeys::F4))) pc->Action(TEXT("Speed3"));
    if (pressed(EKeys::Home)) pc->FrameEngagement();
    const int turn=IsBaseBuildMode()?int(pressed(EKeys::E))-int(pressed(EKeys::Q)):0;
    const int layerDelta=BasePresentation->bCampaignBase
        ? int(pressed(EKeys::PageUp))-int(pressed(EKeys::PageDown))
        : int(pressed(EKeys::R))-int(pressed(EKeys::F));
    if (turn || layerDelta) BaseRouteCell.Reset();
    BaseTurns=(BaseTurns+4+turn)%4;
    BaseLayer = FMath::Clamp(BaseLayer+layerDelta,-8,8);
    float x,y;
    if (pc->IsInputKeyDown(EKeys::MiddleMouseButton) || !pressed(EKeys::LeftMouseButton) || !pc->GetMousePosition(x,y)) return;
    if (IsOverPanel(x,y) || BaseRemoval || BaseRouteCell.IsSet()) return;
    OVBase::Cell cell;
    if (BasePick==0 || !PointerCell(*pc,*BasePresentation,BaseLayer,cell)) return;
    auto& build = BasePresentation->Build;
    const auto candidate=UnderPointer(build,BasePick,cell,BaseTurns);
    FString blocker;
    const auto placement=BasePresentation->CheckPlacement(candidate,&blocker);
    BaseNotice=placement==OVBase::Error::Ship ? FString() : PlacementStatus(placement,blocker);
    if (!BasePresentation->bIgnorePlacement && (placement==OVBase::Error::NoConnection || placement==OVBase::Error::Direction))
    {
        if (bBaseAutoConnect && !BasePresentation->PlanConnection(candidate).empty())
            BaseRouteCell=FIntVector(cell.X,cell.Y,cell.Z);
        return;
    }
    if ((placement==OVBase::Error::None || BasePresentation->bIgnorePlacement) && BasePresentation->ReservePlan({candidate}))
    {
        BaseNotice = TEXT("건설을 예약했습니다.");

    }
}

void AOVHUD::DrawBaseView()
{
    auto* pc = Cast<AOVController>(PlayerOwner);
    if (!pc || !IsValid(BasePresentation)) return;
    const float width = ViewportPixels.X/UIScale;
    const float height = ViewportPixels.Y/UIScale;
    const auto project = [&](FVector world,FVector2D& out) {
        if (!pc->ProjectWorldLocationToScreen(world,out,true)) return false;
        out /= UIScale;
        return true;
    };
    const auto plane = [&](double x,double y) {
        return BasePresentation->CellCenter({0,0,BaseLayer})+FVector(x,y,0)*OVBase::CellCm;
    };
    const auto line = [&](FVector a,FVector b,FLinearColor color,float thickness) {
        FVector2D p,q;
        if (project(a,p) && project(b,q)) DrawLine(p.X,p.Y,q.X,q.Y,color,thickness);
    };
    BasePresentation->HighlightModule(BaseWindowOrder.Contains(5)?BaseInspect:INDEX_NONE);
    const bool showPorts=BaseWindowOrder.Contains(1) && !BaseWindows[1].bMinimized;
    if(BaseWindowOrder.Contains(5) && BaseInspect>=0 && BaseInspect<BasePresentation->ModuleCount() && OVBase::HasBay(BasePresentation->Build.Modules()[BaseInspect].Type)){
        FVector in,out;BasePresentation->BayPath(BaseInspect,in,out);
        line(in,out,AccentColor,2);
        FVector2D pt;if(project(out,pt))DrawText(TEXT("베이 진입"),AccentColor,pt.X,pt.Y,OVTypography::Font(EOVTextRole::Body));
        for(const auto& order:BasePresentation->Orders) if(BasePresentation->ModuleIndex(order.Facility)==BaseInspect && order.ExitBlocker.IsValid()){
            const FVector pos=order.ExitBlocker->GetActorLocation();
            line(out,pos,FLinearColor::Yellow,2);
            if(project(pos,pt))DrawText(TEXT("출입로 차단 · ")+order.ExitBlocker->ShipName,FLinearColor::Yellow,pt.X,pt.Y,OVTypography::Font(EOVTextRole::Button));
            break;
        }
    }
    if (auto* batch=showPorts?GetWorld()->GetLineBatcher(UWorld::ELineBatcherType::World):nullptr)
    {
        TArray<FBatchedLine> grid;
        grid.Reserve(50);
        const FLinearColor color(.07f,.19f,.23f);
        for (int i=-12;i<=12;++i)
        {
            const double edge=i+.5;
            grid.Emplace(plane(edge,-11.5),plane(edge,12.5),color,0.f,0.f,SDPG_World);
            grid.Emplace(plane(-11.5,edge),plane(12.5,edge),color,0.f,0.f,SDPG_World);
        }
        batch->DrawLines(grid);
    }

    // Port arrows mark outward normals on the exposed end caps.
    if (showPorts) for(const auto& module : BasePresentation->Build.Modules())
        for(const auto& port : OVBase::Ports(module))
        {
            const FVector d(port.Direction.X,port.Direction.Y,port.Direction.Z);
            const FVector face=BasePresentation->CellCenter(port.At)+d*(OVBase::CellCm*.5);
            FVector2D p;
            if(project(face,p)) DrawRect(AccentColor,p.X-3,p.Y-3,6,6);
            line(face,face+d*(OVBase::CellCm*.25),AccentColor,2);
        }
    float x,y;
    OVBase::Cell cell;
    auto& build = BasePresentation->Build;
    const bool pointing=pc->GetMousePosition(x,y) && !IsOverPanel(x,y) &&
        PointerCell(*pc,*BasePresentation,BaseLayer,cell);
    if (BaseRouteCell.IsSet()) cell={BaseRouteCell->X,BaseRouteCell->Y,BaseRouteCell->Z};
    if (BasePick != 0 && (pointing || BaseRouteCell.IsSet()))
    {
        const auto candidate=UnderPointer(build,BasePick,cell,BaseTurns);
        const auto dim = OVBase::Dimensions(candidate.Type);
        const auto center = BasePresentation->CellCenter(candidate.Origin);
        const auto rotation = FRotator(0,90*BaseTurns,0);
        const auto point = [&](double bx,double by) { return center+rotation.RotateVector(FVector(bx,by,0))*OVBase::CellCm; };
        const FVector corners[]{point(-.5,-.5),point(dim.X-.5,-.5),point(dim.X-.5,dim.Y-.5),point(-.5,dim.Y-.5)};
        FString blocker;
        auto error = BasePresentation->CheckPlacement(candidate,&blocker);
        std::vector<OVBase::Module> path;
        if (!BasePresentation->bIgnorePlacement && bBaseAutoConnect && (error==OVBase::Error::NoConnection || error==OVBase::Error::Direction || BaseRouteCell.IsSet()))
        {
            path=BasePresentation->PlanConnection(candidate);
            if (!path.empty())
            {
                error=BasePresentation->CheckPlan(path,nullptr,&blocker);
                for (std::size_t i=0; i+1<path.size(); ++i)
                {
                    const auto routeCenter=BasePresentation->CellCenter(path[i].Origin);
                    const auto next=BasePresentation->CellCenter(path[i+1].Origin);
                    line(routeCenter,next,FLinearColor(1.f,.64f,.22f),4);
                    FVector2D marker;
                    if (project(routeCenter,marker)) DrawRect(FLinearColor(1.f,.64f,.22f),marker.X-4,marker.Y-4,8,8);
                }
            }
        }
        const FLinearColor color = error == OVBase::Error::None ? FLinearColor::Green : FLinearColor::Red;
        const FVector bottom(0,0,-.5*OVBase::CellCm), top(0,0,(dim.Z-.5)*OVBase::CellCm);
        for (int i=0; i<4; ++i)
        {
            line(corners[i]+bottom,corners[(i+1)%4]+bottom,color,2);
            line(corners[i]+top,corners[(i+1)%4]+top,color,2);
            line(corners[i]+bottom,corners[i]+top,color,2);
        }
        for(const auto& port:OVBase::Ports(candidate))
        {
            const FVector d(port.Direction.X,port.Direction.Y,port.Direction.Z);
            const FVector face=BasePresentation->CellCenter(port.At)+d*(OVBase::CellCm*.5);
            line(face,face+d*(OVBase::CellCm*.45),color,4);
        }
        if (OVBase::HasBay(candidate.Type))
        {
            const auto mouth=candidate.Origin+OVBase::Rotate(OVBase::BayMouth(candidate.Type),BaseTurns);
            const auto forward=OVBase::Rotate(OVBase::BayForward(candidate.Type),BaseTurns);
            const auto localMouth=OVBase::BayMouth(candidate.Type);
            const auto bayPath=OVBase::Approach(candidate.Type);
            const bool yard=OVBase::Def(candidate.Type).YardBay;
            const int lateralOffset=bayPath.AcrossCm-(yard ? localMouth.Y : localMouth.X)*OVBase::CellCm;
            const auto offset=OVBase::Rotate({yard ? 0 : lateralOffset,yard ? lateralOffset : 0,
                bayPath.HeightCm-localMouth.Z*OVBase::CellCm},BaseTurns);
            const FVector start=BasePresentation->CellCenter(mouth)+FVector(offset.X,offset.Y,offset.Z);
            const FVector d(forward.X,forward.Y,0), side(-forward.Y,forward.X,0);
            for (int sign: {-1,1})
                line(start+(d*.5+side*.5*sign)*OVBase::CellCm,start+(d*(OVBase::Def(candidate.Type).FlightCells+.5)+side*.5*sign)*OVBase::CellCm,AccentColor,2);
            const FVector tip=start+d*(OVBase::Def(candidate.Type).FlightCells+1)*OVBase::CellCm;
            line(start,tip,AccentColor,3);
            for (int sign: {-1,1})
                line(tip,tip+(-d*.42+side*.28*sign)*OVBase::CellCm,AccentColor,3);
        }
        FString preview=PlacementStatus(error,blocker);
        if(BasePresentation->bIgnorePlacement && error!=OVBase::Error::None)preview=TEXT("강제 배치 · ")+preview;
        if (!path.empty() && error==OVBase::Error::None)
        {
            const int count=static_cast<int>(path.size())-1;
            const auto price=OVBase::Def(candidate.Type).Price+OVBase::Resources{40*count,0,0};
            preview=FString::Printf(TEXT("연결 %d칸 · 총 %s%s"),count,*ResourceText(price),build.Charges()?TEXT(""):TEXT(" · 무료 시험"));
        }
        float pw=0,ph=0;GetTextSize(preview,pw,ph,OVTypography::Font(EOVTextRole::Body));
        DrawPanelFrame(10,height-76,FMath::Min(width-20.f,pw+20.f),24,FLinearColor(.008f,.018f,.034f,.95f),color,false,false,true);
        DrawText(FitLabel(OVTypography::Font(EOVTextRole::Body),preview,width-34.f),color,18,height-72,OVTypography::Font(EOVTextRole::Body));
    }

    const auto stock=build.Available(), cap=build.Capacity();
    DrawPanelFrame(0,0,width,63,FLinearColor(.008f,.018f,.034f,.98f),AccentColor,false,false,true);
    DrawLine(0,62,width,62,AccentColor.CopyWithNewOpacity(.55f),1.5f);
    Button(TEXT("BaseBack"),TEXT("함대 화면"),8,5,85);
    Button(TEXT("Pause"),pc->bSimulationPaused?TEXT("재개 ▷"):TEXT("정지 Ⅱ"),98,5,60);
    for (int speed=1;speed<=3;++speed)
        Button(FName(*FString::Printf(TEXT("Speed%d"),speed)),FString::Printf(TEXT("%d×"),speed),
            162+(speed-1)*38,5,35,!pc->bSimulationPaused && pc->SimulationSpeed==speed);
    const bool campaign=BasePresentation->bCampaignBase && pc->Campaign.IsValid();
    const FString balance=FString::Printf(TEXT("일반  %d / %d      고급  %d / %d      최고급  %d / %d"),
        stock.Common,cap.Common,stock.Advanced,cap.Advanced,stock.Rare,cap.Rare);
    DrawText(balance,AccentColor,12,38,OVTypography::Font(EOVTextRole::Numeric));
    if (campaign)
    {
        const auto& session=*pc->Campaign;
        auto* body=OVTypography::Font(EOVTextRole::Body);
        const float tools=build.CoreTier()>=2 ? 254.f : 178.f;
        const float primaryW=FMath::Clamp(width-284.f-tools,120.f,207.f);
        const FString capital=session.Chapter==9 && !session.bStandalone && !session.Combat.bActive
            ? session.Industry.ActionLabel(9,0) : FString();
        if (capital.IsEmpty()) Button(TEXT("BaseMission"),session.Caption(),278,5,primaryW,true);
        else Button(TEXT("BaseCapital"),capital,278,5,primaryW,true);
        Button(TEXT("BaseMine"),TEXT("채굴 배정"),width-tools,5,80);
        if (build.CoreTier()>=2) Button(TEXT("BaseAtlas"),TEXT("전역도"),width-168,5,70);
        Button(TEXT("BaseCampaignExit"),TEXT("저장·종료"),width-92,5,84);
        const float goalWidth=width-tools-292-primaryW;
        const FString goal=session.CurrentGoal();
        if (goalWidth>80) DrawText(FitLabel(body,goal,goalWidth),FLinearColor::White,286+primaryW,9,body);
        float stockWidth=0,stockHeight=0;
        GetTextSize(balance,stockWidth,stockHeight,OVTypography::Font(EOVTextRole::Numeric));
        FString detail=pc->bSimulationPaused ? TEXT("Ⅱ 정지 · Space 재개") : session.Industry.Status();
        if (BasePresentation->ProductionRate>1.f) detail+=TEXT("  ·  생산 3×");
        if (goalWidth<=80) detail=goal+TEXT("  ·  ")+detail;
        if (stockWidth+80<width) DrawText(FitLabel(body,detail,width-stockWidth-46),FLinearColor::White,stockWidth+32,38,body);
    }
    else
    {
        Button(TEXT("RestartScene"),TEXT("재시작"),width-162,5,70);
        Button(TEXT("PlaySceneExit"),TEXT("목록 복귀"),width-88,5,80);
        FString flags;
        if(BasePresentation->bUnlimitedConstruction)flags+=TEXT(" · 무제한");
        if(BasePresentation->bInstantConstruction)flags+=TEXT(" · 즉시 완공");
        if(BasePresentation->bIgnorePlacement)flags+=TEXT(" · 검사 무시");
        Button(TEXT("BaseDeveloper"),TEXT("개발도구")+flags,280,5,flags.IsEmpty()?85:240,!flags.IsEmpty());
    }
    int building=0,waiting=0,ready=0;
    for(const auto& o:BasePresentation->Orders){
        building+=o.Phase==EOVBayPhase::Building;
        waiting+=o.Phase==EOVBayPhase::Queued;
        ready+=o.Phase==EOVBayPhase::Ready;
    }
    if (bBaseShipCommands)
    {
        for(AOVShip* ship:pc->Selection) {
            if(!IsValid(ship) || ship->IsHidden()) continue;
            FVector2D at;
            if(!project(ship->GetActorLocation(),at)) continue;
            DrawLine(at.X-14,at.Y-11,at.X-6,at.Y-11,AccentColor,2);
            DrawLine(at.X-14,at.Y-11,at.X-14,at.Y-3,AccentColor,2);
            DrawLine(at.X+14,at.Y+11,at.X+6,at.Y+11,AccentColor,2);
            DrawLine(at.X+14,at.Y+11,at.X+14,at.Y+3,AccentColor,2);
            DrawText(ShipDisplayName(ship),AccentColor,at.X+17,at.Y-14,OVTypography::Font(EOVTextRole::Body));
        }
    }
    if (pc->bFleetDrag)
    {
        const FVector2D lo=pc->FleetDragStart.ComponentMin(pc->FleetDragEnd)/UIScale;
        const FVector2D hi=pc->FleetDragStart.ComponentMax(pc->FleetDragEnd)/UIScale;
        DrawRect(AccentColor.CopyWithNewOpacity(.18f),lo.X,lo.Y,hi.X-lo.X,hi.Y-lo.Y);
        DrawLine(lo.X,lo.Y,hi.X,lo.Y,AccentColor); DrawLine(lo.X,hi.Y,hi.X,hi.Y,AccentColor);
        DrawLine(lo.X,lo.Y,lo.X,hi.Y,AccentColor); DrawLine(hi.X,lo.Y,hi.X,hi.Y,AccentColor);
    }
    if(bBaseShipCommands && IsValid(pc->Selected) && !pc->Selected->IsHidden())
    {
        const float panelY=height-190;
        const float panelW=FMath::Min(width-16.f,610.f);
        DrawPanelFrame(8,panelY,panelW,136,PanelColor,AccentColor,true,true,true);
        auto* ship=pc->Selected.Get();
        DrawText(FString::Printf(TEXT("%s  ·  선택 %d척"),*ShipDisplayName(ship),pc->Selection.Num()),AccentColor,17,panelY+6,OVTypography::Font(EOVTextRole::Heading));
        FString status=TEXT("빈 공간 우클릭 · 이동   |   도크 우클릭 · 접안");
        for(const auto& order:BasePresentation->Orders)
            if(order.Ship.Get()==ship && order.Phase==EOVBayPhase::Returning) {status=pc->bSimulationPaused?TEXT("접안 예약 · 재개하면 이동"):TEXT("도크로 접근 중");break;}
        DrawText(status,FLinearColor::White,17,panelY+32,OVTypography::Font(EOVTextRole::Body));
        Button(TEXT("BaseShipFocus"),TEXT("추적"),panelW-66,panelY+4,65,pc->bFollow);
        DrawShipCommandGrid(17,panelY+62,panelW-25);
    }
    TArray<FString> labels;
    for(const TCHAR* name:WindowLabels) labels.Emplace(name);
    if(campaign) labels[3]=TEXT("전역 저장");
    else if(pc->bSimulationPaused) DrawText(TEXT("Ⅱ 일시정지"),FLinearColor::Yellow,width*.5f-40,8,OVTypography::Font(EOVTextRole::Heading));
    if(building) labels[0]+=FString::Printf(TEXT(" · 건조 %d"),building);
    if(waiting) labels[0]+=FString::Printf(TEXT(" · 대기 %d"),waiting);
    if(ready) labels[0]+=FString::Printf(TEXT(" · 출격 가능 %d"),ready);
    int works=0;
    for(const auto& module:build.Modules()) if(module.Remaining>0) ++works;
    if(works) labels[1]+=FString::Printf(TEXT(" · 공사 %d"),works);
    if(!BasePresentation->Science.IsEmpty()){
        const auto& job=BasePresentation->Science[0];
        const float duration=BasePresentation->ResearchSeconds(job.Tech);
        if(duration>0) labels[2]+=FString::Printf(TEXT(" · %d%%"),FMath::Clamp(FMath::FloorToInt(100.f*(1.f-job.Time/duration)),0,100));
    }
    for (int z=0;z<BaseWindowOrder.Num();++z) DrawBaseWindow(BaseWindowOrder[z],30+z*3);
    if (!BaseNotice.IsEmpty() && !HasDockPrompt()){
        float nw=0,nh=0;GetTextSize(BaseNotice,nw,nh,OVTypography::Font(EOVTextRole::Body));
        DrawPanelFrame(10,height-104,FMath::Min(width-20.f,nw+24.f),24,FLinearColor(.010f,.024f,.044f,.96f),AccentColor,false,false,true);
        DrawRect(AccentColor,11,height-103,3,22);
        DrawText(FitLabel(OVTypography::Font(EOVTextRole::Body),BaseNotice,width-38.f),FLinearColor::White,20,height-100,OVTypography::Font(EOVTextRole::Body));
    }
    const FBox2D bar=BaseCommandBarBounds();
    const float slot=bar.GetSize().X*.25f;
    constexpr int barPriority=90; // Above floating windows, below the docking modal.
    DrawPanelFrame(bar.Min.X,bar.Min.Y,4*slot,bar.GetSize().Y,PanelColor.CopyWithNewOpacity(1.f),AccentColor,true,true,true);
    AddHitBox(bar.Min*UIScale,bar.GetSize()*UIScale,TEXT("BaseBarFrame"),true,barPriority);
    for(int id=0;id<4;++id)
        Button(WindowActions[id],labels[id],bar.Min.X+id*slot+2,bar.Min.Y+7,slot-4,BaseWindowOrder.Contains(id),
            EOVTextRole::Button,FLinearColor::Transparent,barPriority+1);
    if(HasDockPrompt()) DrawDockPrompt();
}

void AOVHUD::DrawBaseWindow(int32 id,int32 priority)
{
    auto& win=BaseWindows[id];
    const float screenW=ViewportPixels.X/UIScale, screenH=ViewportPixels.Y/UIScale;
    const float designW=id==2?820.f:(id<=1 || id==5)?495.f:225.f;
    const float designH=(id<2 || id==5)?429.f:id==2?375.f:id==4?405.f:140.f;
    win.Size.X=FMath::Clamp(win.Size.X,FMath::Min(designW*.72,double(screenW)),double(screenW));
    win.Size.Y=FMath::Clamp(win.Size.Y,FMath::Min(designH*.72+38,double(screenH-64)),double(screenH-64));
    win.Position.X=FMath::Clamp(win.Position.X,0.,FMath::Max(0.,screenW-win.Size.X));
    win.Position.Y=FMath::Clamp(win.Position.Y,64.,FMath::Max(64.,screenH-(win.bMinimized?32.:win.Size.Y)));
    const float X=win.Position.X,Y=win.Position.Y,W=win.Size.X,H=win.bMinimized?32:win.Size.Y;
    const auto tag=[id](FName n){return FName(*FString::Printf(TEXT("BaseWin%d_%s"),id,*n.ToString()));};
    DrawPanelFrame(X,Y,W,H,FLinearColor(.008f,.018f,.034f,1.f),AccentColor,true,true,true);
    AddHitBox(win.Position*UIScale,FVector2D(W,H)*UIScale,tag(TEXT("Frame")),true,priority);
    DrawRect(FLinearColor(.020f,.048f,.084f,1.f),X+1,Y+2,W-2,30);
    DrawLine(X+1,Y+32,X+W-1,Y+32,FLinearColor(.16f,.42f,.58f,.85f),1.f);
    const auto body=OVTypography::Font(EOVTextRole::Body);
    const auto heading=OVTypography::Font(EOVTextRole::Heading);
    const bool hasBuilding=id==5 && BaseInspect>=0 && BaseInspect<BasePresentation->ModuleCount();
    const FString windowTitle=hasBuilding?FString::Printf(TEXT("%s %02d"),ModuleName(BasePresentation->Build.Modules()[BaseInspect].Type),BasePresentation->Build.Modules()[BaseInspect].Id):FString(WindowLabels[id]);
    DrawText(windowTitle,AccentColor,X+12,Y+6,heading);
    const auto control=[&](FName n,const FString& label,float left,float top,float w,float h,bool active,float factor)
    {
        const bool hovered=HoverCanvasPos.X>=left && HoverCanvasPos.X<=left+w && HoverCanvasPos.Y>=top && HoverCanvasPos.Y<=top+h;
        const FLinearColor fill=active?FLinearColor(.032f,.25f,.34f,1.f):hovered?FLinearColor(.055f,.15f,.23f,1.f):FLinearColor(.026f,.064f,.105f,1.f);
        const FLinearColor border=active?AccentColor:hovered?FLinearColor(.24f,.72f,.88f,1.f):FLinearColor(.13f,.30f,.44f,.92f);
        DrawPanelFrame(left,top,w,h,fill,border,false,false,false);
        if(active||hovered)DrawRect(AccentColor,left+1,top+1,2.5f,FMath::Max(1.f,h-2.f));
        DrawText(FitLabel(body,label,w/factor-10),FLinearColor::White,left+6*factor,top+4*factor,body,factor);
        const FVector2D center(left+w*.5f,top+h*.5f);
        ActionCenters.Add(n,center);
        ActionCenters.Add(tag(n),center);
        AddHitBox(FVector2D(left,top)*UIScale,FVector2D(w,h)*UIScale,tag(n),true,priority+1);
    };
    control(TEXT("Pin"),TEXT("핀"),X+W-99,Y+2,31,27,win.bPinned,1);
    control(TEXT("Min"),win.bMinimized?TEXT("+"):TEXT("−"),X+W-65,Y+2,30,27,false,1);
    control(TEXT("Close"),TEXT("×"),X+W-32,Y+2,30,27,false,1);
    if (win.bMinimized) return;
    if (!win.bPinned)
        for (float length : {6.f,11.f,16.f}) DrawLine(X+W-length,Y+H-2,X+W-2,Y+H-length,AccentColor.CopyWithNewOpacity(.75f),1.2f);
    const float factor=FMath::Min((W-5)/designW,(H-38)/designH);
    const auto px=[&](float v){return X+v*factor;};
    const auto py=[&](float v){return Y+32+(v-60)*factor;};
    if (id<=2) DrawLine(px(214),Y+38,px(214),Y+H-10,FLinearColor(.12f,.30f,.44f,.70f),1.f);
    const auto label=[&](const FString& t,FLinearColor c,float x,float y,UFont* f)
        {
            const float maxColW=(id<=2 && x<214.f)?(206.f-x):(designW-x-8.f);
            const FString safe=t.Contains(TEXT("\n"))?t:FitLabel(f,t,FMath::Max(40.f,maxColW));
            DrawText(safe,c,px(x),py(y),f,factor);
        };
    const auto button=[&](FName n,const FString& t,float x,float y,float w,bool active=false)
        {control(n,t,px(x),py(y),w*factor,27*factor,active,factor);};
    const auto rect=[&](FLinearColor c,float x,float y,float w,float h)
        {DrawRect(c,px(x),py(y),w*factor,h*factor);};
    const float right=228;
    const float height=designH+60;
    const TCHAR* roman[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV")};
    auto& build=BasePresentation->Build;
    const auto capacity=build.Capacity();
    if (id==1)
    {
        label(TEXT("건설 분류"),AccentColor,12,66,heading);
        for (int group=0;group<UE_ARRAY_COUNT(CatalogGroups);++group)
            button(FName(*FString::Printf(TEXT("BaseGroup_%d"),group)),CatalogGroups[group],12+(group%2)*97,90+(group/2)*30,93,BasePage==group);
        if (!BaseCatalogAtlas)
            BaseCatalogAtlas=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Presentation/Base/T_BaseCatalog.T_BaseCatalog"));
        label(CatalogGroups[BasePage],AccentColor,right,66,heading);
        int slot=0;
        for (int i=0;i<static_cast<int>(OVBase::Kind::Count);++i)
        {
            const auto kind=static_cast<OVBase::Kind>(i);
            if(CatalogGroup(kind)!=BasePage) continue;
            const auto& def=OVBase::Def(kind);
            const bool hasLab=kind==OVBase::Kind::Research && std::any_of(build.Modules().begin(),build.Modules().end(),
                [](const OVBase::Module& m){return m.Type==OVBase::Kind::Research;});
            const bool open=!hasLab && (BasePresentation->bUnlimitedConstruction || (build.CoreTier()>=def.CoreTier && build.HasTechnology(def.Required)));
            const float x=right+(slot%2)*128, y=94+(slot/2)*110;
            ++slot;
            const FName action=i==0?FName(TEXT("BaseCore")):CatalogAction(i);
            control(action,FString(),px(x),py(y),123*factor,104*factor,BasePick==i && i>0,factor);
            if(BaseCatalogAtlas)
                DrawTexture(BaseCatalogAtlas,px(x+24),py(y+2),75*factor,75*factor,(i%5)/5.f,(i/5)/4.f,1.f/5,1.f/4,FLinearColor::White,BLEND_Translucent);
            if(!open) label(hasLab?TEXT("설치됨"):TEXT("잠김"),FLinearColor::Yellow,x+5,y+3,body);
            DrawText(FitLabel(body,def.Name,115),FLinearColor::White,px(x+4),py(y+77),body,factor);
        }
        button(TEXT("BaseInspect"),TEXT("시설 선택"),12,319,190,BasePick==0);
        button(TEXT("BaseAutoConnect"),bBaseAutoConnect?TEXT("자동 연결 켜짐"):TEXT("자동 연결 꺼짐"),12,352,190,bBaseAutoConnect);
        label(FString::Printf(TEXT("고도 %d m · 방향 %d°"),BaseLayer*25,BaseTurns*90),FLinearColor::White,12,389,body);
        label(BasePresentation->bCampaignBase ? TEXT("Q/E 회전 · PgUp/PgDn 고도") : TEXT("Q/E 회전 · R/F 고도"),FLinearColor::White,12,415,body);
        if(!BasePick)
            label(TEXT("건설할 모듈을 선택하세요."),FLinearColor::White,right,328,body);
    }
    else if (id==2)
    {
        const auto& selected=OVBase::Technologies[BaseTechChoice];
        int lab=INDEX_NONE;
        for(int i=1;i<BasePresentation->ModuleCount();++i)
            if(build.Modules()[i].Type==OVBase::Kind::Research){lab=i;break;}
        const auto state=[&](int i)->FString {
            const auto tech=static_cast<OVBase::Technology>(i);
            const auto& rule=OVBase::Technologies[i];
            if(build.HasTechnology(tech)) return TEXT("완료");
            for(const auto& job:BasePresentation->Science) if(job.Tech==i)
                return &job==&BasePresentation->Science[0]?TEXT("진행 중"):TEXT("대기");
            const bool sponsored=BasePresentation->bEarlyDestroyerResearch && tech==OVBase::Technology::HullMedium;
            if(!sponsored && (!build.HasTechnology(rule.Prior) || !build.HasTechnology(rule.AdditionalPrior))) return TEXT("선행 연구 필요");
            if(!sponsored && build.CoreTier()<rule.CoreTier) return TEXT("코어 증설 필요");
            if(lab==INDEX_NONE) return TEXT("연구소 필요");
            const auto& module=build.Modules()[lab];
            if(module.Remaining>0 || !BasePresentation->IsModuleConnected(lab)) return TEXT("연구소 가동 대기");
            if(sponsored) return TEXT("연구 가능");
            if(module.Level<rule.CoreTier) return TEXT("연구소 증설 필요");
            if(!build.Available().Covers(BasePresentation->ResearchPrice(i))) return TEXT("연구 자원 부족");
            return TEXT("연구 가능");
        };
        label(selected.Name,AccentColor,12,74,heading);
        label(state(BaseTechChoice),FLinearColor::White,12,106,body);
        const bool sponsored=BasePresentation->bEarlyDestroyerResearch && BaseTechChoice==int(OVBase::Technology::HullMedium);
        label(sponsored ? FString(TEXT("기지공학 II 동시 인계")) : FString::Printf(TEXT("선행 · %s"),TechnologyName(selected.Prior)),FLinearColor::White,12,132,body);
        if(selected.AdditionalPrior!=OVBase::Technology::None)
            label(FString::Printf(TEXT("      + %s"),TechnologyName(selected.AdditionalPrior)),FLinearColor::White,12,150,body);
        const int tier=sponsored?1:selected.CoreTier;
        label(FString::Printf(TEXT("코어 %s · 연구소 %s"),roman[tier-1],roman[tier-1]),FLinearColor::White,12,168,body);
        label(sponsored ? FString(TEXT("사령부 연구비 지원")) : ResourceText(BasePresentation->ResearchPrice(BaseTechChoice)),AccentColor,12,197,body);
        label(FString::Printf(TEXT("연구 시간 %.0f초"),BasePresentation->ResearchSeconds(BaseTechChoice)),FLinearColor::White,12,224,body);
        button(TEXT("BaseResearchStart"),bBaseInstantResearch?TEXT("시험 해금"):TEXT("연구 예약"),12,261,190);
        if(!BasePresentation->Science.IsEmpty()){
            const auto& job=BasePresentation->Science[0];
            label(OVBase::Technologies[job.Tech].Name,AccentColor,12,310,heading);
            label(FString::Printf(TEXT("%.0f초 남음 · 대기 %d건"),job.Time,BasePresentation->Science.Num()-1),FLinearColor::White,12,341,body);
        }
        const auto tech=static_cast<OVBase::Technology>(BaseTechChoice);
        label(TEXT("선택 기술의 해금 효과"),AccentColor,12,361,heading);
        static TMap<int32,FString> effects;
        if(!effects.Contains(BaseTechChoice)) effects.Add(BaseTechChoice,BasePresentation->ResearchEffect(tech));
        const FString& effect=effects.FindChecked(BaseTechChoice);
        DrawText(FitLabel(body,effect,562),FLinearColor::White,px(TreeLeft),py(361),body,factor);
        label(TEXT("연구 계통도"),AccentColor,TreeLeft,68,heading);
        // Fixed lanes keep sister projects apart; the rules determine every link and column.
        constexpr int lanes[]={0,1,0,0,2,2,2,5,5,3,1,4,3,2};
        static_assert(UE_ARRAY_COUNT(lanes)==TechCount);
        const auto nodeX=[&](int i){return float(TreeLeft+4+TreeStride*TechDepth(i)-BaseTreeScroll);};
        const auto nodeY=[&](int i){return 113.f+lanes[i]*44.f;};
        for(int i=1;i<TechCount;++i)
        for(auto prior:{OVBase::Technologies[i].Prior,OVBase::Technologies[i].AdditionalPrior}){
            const int parent=static_cast<int>(prior);
            if(!parent) continue;
            const float x1=nodeX(parent)+TreeNodeWidth, x2=nodeX(i), mid=(x1+x2)*.5f;
            if(x2<TreeLeft || x1>TreeRight) continue;
            const float y1=nodeY(parent)+16,y2=nodeY(i)+16;
            const auto tint=(i==BaseTechChoice || parent==BaseTechChoice)?AccentColor:FLinearColor(.31f,.43f,.5f);
            const auto clampX=[&](float x){return FMath::Clamp(x,float(TreeLeft),float(TreeRight));};
            DrawLine(px(clampX(x1)),py(y1),px(clampX(mid)),py(y1),tint,factor);
            if(mid>=TreeLeft && mid<=TreeRight) DrawLine(px(mid),py(y1),px(mid),py(y2),tint,factor);
            DrawLine(px(clampX(mid)),py(y2),px(clampX(x2)),py(y2),tint,factor);
        }
        for(int i=1;i<TechCount;++i){
            const float x=nodeX(i), y=nodeY(i);
            const float left=FMath::Max(x,float(TreeLeft)), span=FMath::Min(x+TreeNodeWidth,float(TreeRight))-left;
            if(span<8) continue;
            const FString status=state(i);
            control(TechnologyAction(i),span>=55?FString(OVBase::Technologies[i].Name):FString(),px(left),py(y),span*factor,32*factor,BaseTechChoice==i,factor);
            if(span>16)rect(status==TEXT("완료")?FLinearColor::Green:status==TEXT("연구 가능")?AccentColor:status==TEXT("진행 중")?FLinearColor::Yellow:FLinearColor::Gray,left+1,y+29,span-2,2);
        }
        label(TEXT("휠 위 · 이전     휠 아래 · 다음"),FLinearColor::White,TreeLeft,384,body);
        button(TEXT("BaseTreeLeft"),TEXT("◀ 이전"),609,380,92);
        button(TEXT("BaseTreeRight"),TEXT("다음 ▶"),713,380,92);
        rect(PanelColor,TreeLeft,421,TreeRight-TreeLeft,4);
        const float track=TreeRight-TreeLeft;
        const float ratio=track/(track+MaxTreeScroll());
        rect(AccentColor,TreeLeft+BaseTreeScroll*ratio,421,track*ratio,4);
    }
    else if (id==4)
    {
        label(TEXT("시험장 건설 옵션"),AccentColor,12,66,heading);
        button(TEXT("BaseUnlimited"),BasePresentation->bUnlimitedConstruction?TEXT("무제한 건설 · 켜짐"):TEXT("무제한 건설 · 꺼짐"),12,98,196,BasePresentation->bUnlimitedConstruction);
        button(TEXT("BaseInstant"),BasePresentation->bInstantConstruction?TEXT("즉시 완공 · 켜짐"):TEXT("즉시 완공 · 꺼짐"),12,136,196,BasePresentation->bInstantConstruction);
        button(TEXT("BaseIgnoreSpace"),BasePresentation->bIgnorePlacement?TEXT("배치 검사 무시 · 켜짐"):TEXT("배치 검사 무시 · 꺼짐"),12,174,196,BasePresentation->bIgnorePlacement);
        button(TEXT("BaseFunded"),build.Charges()?TEXT("비용 시험 끄기"):TEXT("비용 시험 켜기"),12,242,190,build.Charges());
        button(TEXT("BaseFill"),TEXT("시험 자원 채우기"),12,276,190);
        button(TEXT("BaseTrialOps"),TEXT("시험 · 운영 편성 준비"),12,310,190);
        if(BaseWindowOrder.Contains(5) && BasePresentation->IsDock(BaseInspect) &&
            BasePresentation->Orders.ContainsByPredicate([&](const auto& o){return o.Id==BaseDockVessel &&
                o.Facility==build.Modules()[BaseInspect].Id && o.Phase==EOVBayPhase::Berthed;}))
            button(TEXT("BaseDamageExercise"),TEXT("선택 정박함에 시험 손상"),12,382,190);
        button(TEXT("BaseResearchMode"),bBaseInstantResearch?TEXT("즉시 연구 켜짐"):TEXT("즉시 연구 꺼짐"),12,344,190,bBaseInstantResearch);
        label(TEXT("코어·연구소는 각 한 동"),FLinearColor::White,12,218,body);
    }
    else if (id==3)
    {
        label(TEXT("시험장 저장"),AccentColor,12,66,heading);
        button(TEXT("BaseSave"),TEXT("현재 기지 저장"),12,99,190);
        button(TEXT("BaseLoad"),TEXT("저장한 기지 불러오기"),12,137,190);
        label(TEXT("배치 · 자원 · 함선 · 진행 중 작업"),FLinearColor::White,12,179,body);
    }
    else if(id==0)
    {
        label(bBaseAllFacilities?TEXT("모든 시설"):TEXT("조치와 출격 대기"),AccentColor,right,66,heading);
        button(TEXT("BaseOpsFilter"),bBaseAllFacilities?TEXT("주의 시설만"):TEXT("모든 시설"),12,178,190);
        struct FacilityRow { int Index; FString State; int Priority; };
        TArray<FacilityRow> rows;
        const auto network=build.Network(false);
        for(int index=0;index<BasePresentation->ModuleCount();++index){
            const auto& m=build.Modules()[index];
            FString status=m.Remaining>0?TEXT("공사 중"):TEXT("가동");
            int rowPriority=2;
            if(!network[index] && OVBase::Completed(m)){status=TEXT("단절");rowPriority=0;}
            if(m.Remaining>0 && BasePresentation->ConstructionBlocker(index)){status=TEXT("건설 공간 차단");rowPriority=0;}
            for(const auto& order:BasePresentation->Orders){
                if(order.Facility!=m.Id) continue;
                if(order.ExitBlocker.IsValid()){status=TEXT("출입로 차단");rowPriority=0;break;}
                if(rowPriority>0 && order.Phase==EOVBayPhase::Queued && !order.Wait.IsEmpty()){
                    status=order.Wait;rowPriority=0;
                }else if(rowPriority>1 && order.Phase==EOVBayPhase::Ready){status=TEXT("출격 가능");rowPriority=1;}
            }
            if(bBaseAllFacilities || rowPriority<2) rows.Add({index,MoveTemp(status),rowPriority});
        }
        rows.StableSort([](const FacilityRow& a,const FacilityRow& b){return a.Priority<b.Priority;});
        const int pages=FMath::Max(1,FMath::DivideAndRoundUp(rows.Num(),6));
        BaseOpsPage%=pages;
        if(rows.IsEmpty()) label(TEXT("조치할 시설이 없습니다"),FLinearColor::White,right,100,body);
        for(int n=0;n<6 && BaseOpsPage*6+n<rows.Num();++n){
            const auto& row=rows[BaseOpsPage*6+n];
            const auto& m=build.Modules()[row.Index];
            button(FName(*FString::Printf(TEXT("BaseFacility_%d"),m.Id)),FString::Printf(TEXT("%s %02d · %s"),ModuleName(m.Type),m.Id,*row.State),right,99+n*41,246);
        }
        if(pages>1)button(TEXT("BaseOpsNext"),FString::Printf(TEXT("%d/%d · 다음"),BaseOpsPage+1,pages),right,353,240);
        label(TEXT("기지 운영"),AccentColor,12,66,heading);
        button(TEXT("BaseInspect"),TEXT("시설 선택"),12,99,190,BasePick==0);
        button(TEXT("BaseCore"),TEXT("중앙 코어 보기"),12,137,190,BaseInspect==0);
        button(TEXT("BaseInspectNext"),TEXT("다음 시설 보기"),12,390,190);
        int links=0,facilities=0,queue=0;
        for (const auto& item:build.Modules())
        {
            if (OVBase::IsLink(item.Type)) ++links;
            else if (item.Type!=OVBase::Kind::Core) ++facilities;
            if (item.Remaining>0) ++queue;
        }
        const auto limits=build.Limits();
        label(FString::Printf(TEXT("코어 %s · 공사 %d건"),roman[build.CoreTier()-1],queue),AccentColor,12,256,heading);
        label(FString::Printf(TEXT("시설 %d/%d · 연결 %d/%d"),facilities,limits.Facilities,links,limits.Links),FLinearColor::White,12,284,body);
        label(FString::Printf(TEXT("건설 슬롯 %d/%d"),build.ActiveFacilities(),limits.Concurrent),FLinearColor::White,12,308,body);
    }

    if (BasePick>0 && id==1)
    {
        const auto kind=static_cast<OVBase::Kind>(BasePick);
        const auto& def=OVBase::Def(kind);
        label(def.Name,AccentColor,12,194,heading);
        label(FString::Printf(TEXT("%d×%d×%d칸 · %d초"),def.Size.X,def.Size.Y,def.Size.Z,def.Seconds),FLinearColor::White,12,219,body);
        label(FString::Printf(TEXT("비용  %s"),*ResourceText(def.Price)),FLinearColor::White,12,242,body);
        label(FString::Printf(TEXT("코어 %s · %s"),roman[def.CoreTier-1],build.CoreTier()>=def.CoreTier?TEXT("충족"):TEXT("필요")),
            build.CoreTier()>=def.CoreTier?AccentColor:FLinearColor::Yellow,12,265,body);
        label(FString::Printf(TEXT("연구  %s%s"),TechnologyName(def.Required),build.HasTechnology(def.Required)?TEXT(""):TEXT(" · 필요")),
            build.HasTechnology(def.Required)?FLinearColor::White:FLinearColor::Yellow,12,288,body);
        if(!BaseRouteCell.IsSet())
            label(kind==OVBase::Kind::Research?TEXT("기지당 1동 · 기존 연구소는 증설"):TEXT("전장 클릭 · 배치   우클릭 · 취소"),FLinearColor::White,right,328,body);
    }
    else if (id==5 && BaseInspect>=0 && static_cast<std::size_t>(BaseInspect)<build.Modules().size())
    {
        const auto& item=build.Modules()[BaseInspect];
        button(TEXT("BaseLocate"),TEXT("위치 보기"),right+120,158,114);
        label(FString::Printf(TEXT("%s %s"),ModuleName(item.Type),
            item.Type==OVBase::Kind::Core || item.Type==OVBase::Kind::Storage || item.Type==OVBase::Kind::Research?roman[item.Level-1]:TEXT("")),
            FLinearColor::White,right,199,heading);
        const auto network=build.Network(false);
        bool accessible=network[BaseInspect];
        for (std::size_t i=0;i<network.size() && !accessible;++i)
            accessible=network[i] && OVBase::Connected(item,build.Modules()[i]);
        const AOVShip* blocker=BasePresentation->ConstructionBlocker(BaseInspect);
        const FString phase=blocker?FString::Printf(TEXT("%s 이동 대기"),*blocker->ShipName):
            FString(accessible?TEXT("공사 중"):TEXT("연결 대기"));
        label(item.Remaining>0?FString::Printf(TEXT("%s · %.1f초"),*phase,item.Remaining):
            FString(network[BaseInspect]?TEXT("코어 연결 · 가동 중"):TEXT("코어 단절 · 작업 정지")),
            FLinearColor::White,right,227,body);
        if(!BaseCatalogAtlas)BaseCatalogAtlas=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Presentation/Base/T_BaseCatalog.T_BaseCatalog"));
        const int kindIndex=static_cast<int>(item.Type);
        if(BaseCatalogAtlas && (item.Remaining>0 || (!OVBase::Def(item.Type).YardBay && !BasePresentation->IsDock(BaseInspect)) || BaseRemoval)) DrawTexture(BaseCatalogAtlas,px(36),py(208),135*factor,135*factor,(kindIndex%5)/5.f,(kindIndex/5)/4.f,1.f/5,1.f/4,FLinearColor::White,BLEND_Translucent);
        if(item.Remaining>0){
            const float duration=item.UpgradeLevel?build.Upgrade(BaseInspect).Seconds:OVBase::Duration(item.Type);
            const float fraction=duration>0?FMath::Clamp(1.f-float(item.Remaining)/duration,0.f,1.f):0.f;
            label(FString::Printf(TEXT("%s · %d%%"),item.UpgradeLevel?TEXT("증설"):TEXT("건설"),FMath::FloorToInt(fraction*100)),AccentColor,12,93,heading);
            rect(PanelColor,12,124,190,8);
            rect(AccentColor,12,124,fraction*190,8);
            if(blocker) button(TEXT("BaseConstructionShip"),TEXT("차단 함선 선택"),12,148,190);
        }else if(item.Type==OVBase::Kind::Storage){
            label(TEXT("이 창고의 저장 용량"),AccentColor,12,92,heading);
            label(ResourceText(OVBase::Warehouses[item.Level-1].Capacity),FLinearColor::White,12,119,body);
            label(TEXT("기지 전체 여유 공간"),AccentColor,12,153,heading);
            label(ResourceText((capacity-build.Available()).Positive()),FLinearColor::White,12,181,body);
        }
        else if(item.Type==OVBase::Kind::Core){
            const auto limits=build.Limits();
            const int links=int(std::count_if(build.Modules().begin(),build.Modules().end(),[](const auto& m){return OVBase::IsLink(m.Type);}));
            label(FString::Printf(TEXT("시설 %d/%d · 연결 %d/%d"),BasePresentation->ModuleCount()-1-links,limits.Facilities,links,limits.Links),AccentColor,12,107,body);
            label(FString::Printf(TEXT("동시 공사 %d/%d건"),build.ActiveFacilities(),limits.Concurrent),FLinearColor::White,12,137,body);
        }
        else if(item.Type==OVBase::Kind::Research){
            const auto* job=BasePresentation->Science.FindByPredicate([&](const FOVResearchOrder& j){return j.Lab==item.Id;});
            button(TEXT("BaseLabTree"),TEXT("연구 계통도 열기"),12,70,190);
            if(job){
                int waiting=0;
                for(const auto& j:BasePresentation->Science) if(j.Lab==item.Id && &j!=job) ++waiting;
                label(network[BaseInspect]?TEXT("현재 연구"):TEXT("재연결 시 연구 재개"),AccentColor,12,111,heading);
                button(FName(*FString::Printf(TEXT("BaseLabJob_%d"),job->Tech)),TechnologyName(static_cast<OVBase::Technology>(job->Tech)),12,140,190);
                label(FString::Printf(TEXT("남은 %d초 · 다음 %d건"),FMath::CeilToInt(job->Time),waiting),FLinearColor::White,12,180,body);
                const int pages=FMath::Max(1,FMath::DivideAndRoundUp(waiting,3));
                BaseLabPage%=pages;
                int number=0;
                for(const auto& j:BasePresentation->Science){
                    if(j.Lab!=item.Id || &j==job) continue;
                    const int row=number++;
                    if(row/3!=BaseLabPage) continue;
                    button(FName(*FString::Printf(TEXT("BaseLabJob_%d"),j.Tech)),
                        FString::Printf(TEXT("대기 %d · %s"),row+1,OVBase::Technologies[j.Tech].Name),
                        12,339+34*(row%3),190);
                }
                if(pages>1) button(TEXT("BaseLabPage"),TEXT("다음 연구 목록"),12,443,190);
            }else label(TEXT("예약된 연구 없음"),FLinearColor::White,12,116,body);
        }else if(OVBase::IsLink(item.Type)){
            label(TEXT("연결된 이웃 시설"),AccentColor,12,70,heading);
            int count=0;
            const auto ports=OVBase::Ports(item);
            for(const auto& port:ports){
                const auto cell=port.At+port.Direction;
                const auto neighborIt=std::find_if(build.Modules().begin(),build.Modules().end(),[&](const auto& candidate){
                    return candidate.Id!=item.Id && OVBase::Contains(candidate,cell) && OVBase::Connected(item,candidate);
                });
                if(neighborIt==build.Modules().end()) continue;
                const auto& neighbor=*neighborIt;
                const auto d=port.Direction;
                const TCHAR* axis=d.Z?(d.Z>0?TEXT("상"):TEXT("하")):d.X?(d.X>0?TEXT("+X"):TEXT("−X")):(d.Y>0?TEXT("+Y"):TEXT("−Y"));
                const float rowY=count<3?100+count*33:350+(count-3)*33;
                button(FName(*FString::Printf(TEXT("BaseFacility_%d"),neighbor.Id)),
                    FString::Printf(TEXT("%s · %s %02d"),axis,ModuleName(neighbor.Type),neighbor.Id),12,rowY,190);
                ++count;
            }
            label(FString::Printf(TEXT("연결구 %d / %d 사용"),count,int(ports.size())),FLinearColor::White,right,87,body);
            if(!count) label(TEXT("연결된 이웃이 없습니다"),FLinearColor::White,12,105,body);
        }else if(item.Type==OVBase::Kind::Logistics || item.Type==OVBase::Kind::Defense ||
                 item.Type==OVBase::Kind::Shield || item.Type==OVBase::Kind::Radar){
            const TCHAR* role=item.Type==OVBase::Kind::Logistics?TEXT("성계 간 화물 수송"):
                item.Type==OVBase::Kind::Defense?TEXT("기지 접근 함선 방어"):
                item.Type==OVBase::Kind::Shield?TEXT("기지 쉴드 방호"):TEXT("접근 함대 탐지");
            label(role,AccentColor,12,89,heading);
            label(TEXT("시설 배치 · 연결 확인 가능"),FLinearColor::White,12,125,body);
            label(TEXT("운용 기능 준비 중"),FLinearColor::Yellow,12,153,body);
        }
        if(!BaseRemoval && OVBase::HasBay(item.Type) && item.Type!=OVBase::Kind::Logistics && !item.Remaining){
            for(const auto& order:BasePresentation->Orders)
                if(order.Facility==item.Id && order.ExitBlocker.IsValid()){
                    button(TEXT("BaseBlocker"),TEXT("차단 함선 선택"),12,162,190);
                    label(order.ExitBlocker->ShipName,FLinearColor::Yellow,12,198,body);
                    break;
                }
            const bool yard=OVBase::Def(item.Type).YardBay;
            if(yard){
                auto hulls=BasePresentation->YardHulls(BaseInspect);if(!hulls.IsEmpty()){
                    const int selected=BaseHullChoice%hulls.Num();
                    const int first=selected/4*4;
                    label(TEXT("건조할 함체"),AccentColor,12,215,heading);
                    for(int n=first;n<FMath::Min(first+4,hulls.Num());++n){
                        const float x=12+((n-first)%2)*98, y=245+((n-first)/2)*77;
                        control(FName(*(FString(TEXT("BaseHullPick_"))+hulls[n].ToString())),FString(),px(x),py(y),93*factor,73*factor,n==selected,factor);
                        if(auto* portrait=HullCardImage(hulls[n])) DrawTexture(portrait,px(x+15),py(y+2),63*factor,42*factor,0,0,1,1);
                        DrawText(FitLabel(body,OVCalibration::GetHullName(hulls[n]),86),FLinearColor::White,px(x+3),py(y+47),body,factor);
                    }
                    if(hulls.Num()>4) button(TEXT("BaseHullPage"),FString::Printf(TEXT("다음 함체 · %d/%d"),first/4+1,FMath::DivideAndRoundUp(hulls.Num(),4)),12,405,190);
                    auto hull=hulls[selected];
                    label(BasePresentation->ShipOffer(hull),AccentColor,right,64,body);
                    button(TEXT("BaseHullNext"),TEXT("다음 함체"),right,115,110);
                    button(TEXT("BaseOrderHull"),TEXT("건조 주문"),right+116,115,115);
                }
            }else button(TEXT("BaseBerthSelected"),TEXT("선택함 복귀·접안"),right,115,230);
            TArray<const FOVBayOrder*> here;
            for(const auto& o:BasePresentation->Orders)if(o.Facility==item.Id)here.Add(&o);
            label(FString::Printf(TEXT("점유 %d/%d · 함선 %d척"),BasePresentation->UsedPoints(BaseInspect),BasePresentation->MaxPoints(BaseInspect),here.Num()),AccentColor,right,259,body);
            if(yard && !here.IsEmpty()){
                constexpr int perPage=3;
                const int pages=FMath::DivideAndRoundUp(here.Num(),perPage);
                const int page=(BaseBerthChoice/perPage)%pages;
                int waitingNumber=0;
                for(int row=0;row<here.Num();++row){
                    const auto& o=*here[row];
                    if(o.Phase==EOVBayPhase::Queued)++waitingNumber;
                    if(row/perPage!=page)continue;
                    const float y=280+(row%perPage)*53;
                    if(auto* image=HullCardImage(o.Hull))DrawTexture(image,px(right),py(y),43*factor,28*factor,0,0,1,1);
                    FString title=OVCalibration::GetHullName(o.Hull);
                    const int sec=FMath::CeilToInt(o.Time);
                    if(o.Phase==EOVBayPhase::Building){
                        const float fraction=FMath::Clamp(1.f-o.Time/o.Total,0.f,1.f);
                        title+=FString::Printf(TEXT(" %d%% · %02d:%02d"),FMath::RoundToInt(100*fraction),sec/60,sec%60);
                        rect(PanelColor,right+44,y+22,145,4);
                        rect(AccentColor,right+44,y+22,145*fraction,4);
                        const bool paused=CastChecked<AOVController>(PlayerOwner)->bSimulationPaused;
                        label(o.Wait.IsEmpty()?FString::Printf(TEXT("%s · 작업칸 %d칸"),paused?TEXT("정지"):TEXT("건조 중"),BasePresentation->HullWorkPoints(BaseInspect,o.Hull)):o.Wait,AccentColor,right+44,y+29,body);
                    }else if(o.Phase==EOVBayPhase::Queued){
                        title=FString::Printf(TEXT("대기 %d · %s"),waitingNumber,*title);
                        button(FName(*(TEXT("QueueCancel_")+o.Id.ToString(EGuidFormats::Digits))),TEXT("취소"),right+187,y,55);
                        label(TEXT("미차감 · ")+o.Wait,FLinearColor::Yellow,right,y+27,body);
                    }else{
                        if(o.Phase==EOVBayPhase::Ready)
                            button(FName(*(TEXT("YardLaunch_")+o.Id.ToString(EGuidFormats::Digits))),TEXT("출격"),right+187,y,55);
                        label(o.Wait.IsEmpty()?(o.Phase==EOVBayPhase::Ready?TEXT("완성 · 출격 전까지 베이 점유"):TEXT("출항 중")):o.Wait,AccentColor,right,y+27,body);
                    }
                    if(o.Phase==EOVBayPhase::Queued)
                        button(FName(*(TEXT("YardQuote_")+o.Id.ToString(EGuidFormats::Digits))),title,right+44,y,138);
                    else label(title,FLinearColor::White,right+44,y,body);
                }
                if(pages>1)button(TEXT("BaseYardPage"),FString::Printf(TEXT("다음 목록  %d / %d"),page+1,pages),right,447,220);
            }
            else if(!here.IsEmpty()){
                int selected=here.IndexOfByPredicate([&](const auto* row){return row->Id==BaseDockVessel;});
                if(selected==INDEX_NONE){selected=0; BaseDockVessel=here[0]->Id;}
                BaseBerthChoice=selected;
                const int first=selected/3*3;
                label(TEXT("접안 함선"),AccentColor,12,248,heading);
                for(int n=first;n<FMath::Min(first+3,here.Num());++n){
                    const auto& row=*here[n];
                    const FString name=row.Ship.IsValid()?row.Ship->ShipName:OVCalibration::GetHullName(row.Hull);
                    button(FName(*(FString(TEXT("BaseBerthPick_"))+row.Id.ToString(EGuidFormats::Digits))),
                        FString::Printf(TEXT("%02d · %s"),row.Berth+1,*name),12,278+(n-first)*43,190,n==selected);
                }
                const auto& o=*here[selected];
                const TCHAR* phases[]={TEXT("건조"),TEXT("출항 대기"),TEXT("출항"),TEXT("함대"),TEXT("접근"),TEXT("진입"),TEXT("정박"),TEXT("수리"),TEXT("개조")};
                FString status=(o.Ship.IsValid()?o.Ship->ShipName:OVCalibration::GetHullName(o.Hull))+TEXT(" · ")+phases[int(o.Phase)];
                if(o.Total>0 && (o.Phase==EOVBayPhase::Repairing || o.Phase==EOVBayPhase::Refitting)){
                    rect(PanelColor,right,333,220,4);
                    rect(AccentColor,right,333,220*FMath::Clamp(1.f-o.Time/o.Total,0.f,1.f),4);
                }
                if(o.Time>0)status+=FString::Printf(TEXT(" %.0f초"),o.Time);
                label(status,FLinearColor::White,right,283,body);
                const FString reason=o.Phase==EOVBayPhase::Returning && CastChecked<AOVController>(PlayerOwner)->bSimulationPaused?
                    TEXT("접안 예약 · 재개하면 이동"):(o.Wait.IsEmpty()?BasePresentation->ServiceQuote(o):o.Wait);
                label(reason,FLinearColor::Yellow,right,308,body);
                button(TEXT("BaseBerthNext"),TEXT("다음 함선"),right,338,106);
                if(o.Phase==EOVBayPhase::Ready||o.Phase==EOVBayPhase::Berthed)button(TEXT("BaseBayLaunch"),TEXT("출격"),right+114,338,110);
                if(o.Phase==EOVBayPhase::Berthed){

                    button(TEXT("BaseRoomsRefit"),TEXT("시설 재배치 · 40"),right,434,220);
                    label(BasePresentation->FacilityOffer(o.Id),FLinearColor::White,right,464,body);
                    label(FString::Printf(TEXT("기지 보관 장비 %d개"),BasePresentation->StoredEquipmentCount()),AccentColor,12,464,body);
                    label(BasePresentation->RefitOffer(o.Id),AccentColor,right,407,body);
                    button(TEXT("BaseBayRepair"),TEXT("견적 수리"),right,373,106);
                    button(TEXT("BaseBayRefit"),TEXT("무장 교체 · 40"),right+114,373,114);
                }
            }else
            {
                const auto target=OVBase::NextYard(item.Type);
                if(BasePresentation->bCampaignBase && OVBase::Known(target))
                {
                    const auto cost=OVBase::Def(target).Price-OVBase::Def(item.Type).Price;
                    label(ResourceText(cost),AccentColor,right,287,body);
                    button(TEXT("BaseYardExpand"),FString(ModuleName(target))+TEXT(" 승급"),right,317,232);
                }
                button(TEXT("BaseDemolish"),TEXT("철거 보기"),right,365,232);
            }
        }
        else if(!BaseRemoval && item.Type==OVBase::Kind::Academy && !item.Remaining && network[BaseInspect]){
            button(TEXT("BaseAcademyRoster"),TEXT("세력 영웅 명단"),right,270,230);
            label(TEXT("영입·훈련 경제 준비 중"),FLinearColor::White,right,311,body);
            button(TEXT("BaseDemolish"),TEXT("철거 보기"),right,365,232);
        }
        else if(!BaseRemoval && item.Type==OVBase::Kind::Crew && !item.Remaining && network[BaseInspect]){
            const auto berths=CrewBerths(*BasePresentation);
            const auto* choice=berths.FindByPredicate([&](const FOVBayOrder* o){return o->Id==BaseCrewVessel;});
            if(berths.IsEmpty()) label(TEXT("충원할 함선을 도크에 정박시키세요"),FLinearColor::Yellow,right,260,body);
            else button(TEXT("BaseCrewNext"),choice?(*choice)->Ship->ShipName:TEXT("정박함 선택"),right,260,230);
            if(choice){
                const int need=CrewMissing(*(*choice)->Ship.Get());
                label(FString::Printf(TEXT("운영 승무원 결원 %d명"),need),AccentColor,right,291,body);
                if(need){
                    button(TEXT("BaseRecruitCrew"),TEXT("1명 · 일반 10"),12,320,190);
                    button(TEXT("BaseRecruitAll"),FString::Printf(TEXT("결원 전체 · 일반 %d"),need*10),right,320,230);
                }
            }
            button(TEXT("BaseDemolish"),TEXT("철거 보기"),right,365,232);
        }
        else if (BaseRemoval)
        {
            const auto info=build.InspectRemoval(BaseInspect,BaseRemoval==1);
            label(FString::Printf(TEXT("%s  %s"),BaseRemoval==1?TEXT("취소 환불"):TEXT("철거 환불"),
                *ResourceText(info.Refund)),AccentColor,right,255,body);
            if (!(info.Overflow==OVBase::Resources{}))
                label(FString::Printf(TEXT("공간 초과  %s"),*ResourceText(info.Overflow)),FLinearColor::Yellow,right,277,body);
            label(info.Disconnected.empty()?FString(TEXT("다른 시설의 코어 연결 유지")):FString::Printf(TEXT("코어 연결 상실 %d동"),static_cast<int32>(info.Disconnected.size())),
                FLinearColor::White,right,300,body);
            for (std::size_t n=0;n<info.Disconnected.size() && n<3;++n)
                for (const auto& affected:build.Modules())
                    if (affected.Id==info.Disconnected[n])
                        label(FString::Printf(TEXT("정지 · %s #%d"),ModuleName(affected.Type),affected.Id),
                            FLinearColor::Yellow,right,322+21*n,body);
            if (BaseRemoval==2 && BasePresentation->InService(BaseInspect))
                label(TEXT("작업 완료 또는 함선 출격 후 철거 가능"),FLinearColor::Yellow,right,389,body);
            else if (info.Result==OVBase::Error::None) button(TEXT("BaseRemoveConfirm"),BaseRemoval==1?TEXT("취소 확정"):TEXT("철거 확정"),right,389,112);
            else label(PlacementStatus(info.Result,FString()),FLinearColor::Yellow,right,389,body);
            button(TEXT("BaseDismiss"),TEXT("닫기"),right+119,421,112);
        }
        else if (item.Remaining>0) button(TEXT("BaseCancel"),item.UpgradeLevel?TEXT("증설 취소"):TEXT("공사 취소"),right,259,232);
        else
        {
            const auto upgrade=build.Upgrade(BaseInspect);
            if (upgrade.Level)
            {
                if(item.Type==OVBase::Kind::Storage){
                    label(TEXT("증설 후 이 창고의 용량"),AccentColor,12,352,heading);
                    label(ResourceText(OVBase::Warehouses[upgrade.Level-1].Capacity),FLinearColor::White,12,380,body);
                }else if(item.Type==OVBase::Kind::Core){
                    const auto next=OVBase::Cores[upgrade.Level-1];
                    label(TEXT("증설 후 기지 한도"),AccentColor,12,352,heading);
                    label(FString::Printf(TEXT("시설 %d · 연결 %d · 공사 %d"),next.Facilities,next.Links,next.Concurrent),FLinearColor::White,12,380,body);
                }
                label(FString::Printf(TEXT("%s · %d초 · %s"),roman[upgrade.Level-1],upgrade.Seconds,*ResourceText(upgrade.Price)),
                    AccentColor,right,258,body);
                label(FString::Printf(TEXT("연구  %s"),TechnologyName(upgrade.Required)),FLinearColor::White,right,280,body);
                const auto check=build.CheckUpgrade(BaseInspect);
                const auto missing=(upgrade.Price-capacity).Positive();
                if (check==OVBase::Error::Capacity)
                    label(FString::Printf(TEXT("저장 공간 부족  %s"),*ResourceText(missing)),FLinearColor::Yellow,right,302,body);
                else if (check!=OVBase::Error::None)
                    label(PlacementStatus(check,FString()),FLinearColor::Yellow,right,302,body);
                if (check==OVBase::Error::None) button(TEXT("BaseUpgrade"),TEXT("이 시설 증설"),right,329,232);
            }
            if (item.Type!=OVBase::Kind::Core) button(TEXT("BaseDemolish"),TEXT("철거 보기"),right,365,232);
        }
    }
    if (id==1 && BaseRouteCell.IsSet())
    {
        button(TEXT("BaseRouteConfirm"),TEXT("연결과 건설 확정"),right,height-73,232);
        button(TEXT("BaseRouteDismiss"),TEXT("경로 취소"),right,height-42,232);
    }
}
