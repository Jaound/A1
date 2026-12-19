#include "OVSortiePlot.h"
#include "OVTitleScreenWidget.h"
#include "OVPlayScenarioSubsystem.h"
#include "OVCalibration.h"
#include "OVController.h"
#include "OVTypography.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SSpacer.h"
#include "Rendering/DrawElements.h"

namespace {
constexpr double Limit=OVCalibration::XYLimit;
FVector2D Project(FVector p,FVector2D size){return FVector2D(.5+p.X/(2*Limit),.5-(p.Y+.40*p.Z)/(2*Limit))*size;}
}
TSharedRef<SWidget> UOVSortiePlot::RebuildWidget(){return SNew(SSpacer);}
int32 UOVSortiePlot::NativePaint(const FPaintArgs&,const FGeometry& g,const FSlateRect&,FSlateWindowElementList& out,int32 layer,const FWidgetStyle&,bool)const{
 const auto size=g.GetLocalSize();const auto* pc=Cast<AOVController>(GetOwningPlayer());if(!pc)return layer;
 const auto* play=pc->GetPlayScenario();
 const auto* white=FCoreStyle::Get().GetBrush("WhiteBrush");
 const auto cyan=FLinearColor(.16f,.86f,.98f), red=FLinearColor(1.f,.34f,.26f), amber=FLinearColor(.95f,.62f,.18f);
 auto region=[&](FVector2D pos,FVector2D dim){return g.ToPaintGeometry(FVector2f(dim),FSlateLayoutTransform(FVector2f(pos)));};
 auto box=[&](FVector2D pos,FVector2D dim,int32 z,FLinearColor color){FSlateDrawElement::MakeBox(out,z,region(pos,dim),white,ESlateDrawEffect::None,color);};
 auto line=[&](TArray<FVector2D> points,FLinearColor color,float thick=1,int32 zOff=1){FSlateDrawElement::MakeLines(out,layer+zOff,g.ToPaintGeometry(),points,ESlateDrawEffect::None,color,true,thick);};
 auto circle=[&](FVector c,double radius,FLinearColor color,float thick=1.2f,int32 zOff=2){TArray<FVector2D> path;for(int z=0;z<=48;++z){double a=z*UE_TWO_PI/48;path.Add(Project(c+FVector(FMath::Cos(a)*radius,FMath::Sin(a)*radius,0),size));}line(path,color,thick,zOff);};
 // Deep tactical radar backdrop + Allied (left) / Hostile (right) zone tints.
 box(FVector2D::ZeroVector,size,layer,FLinearColor(.006f,.014f,.026f,1.f));
 box(FVector2D::ZeroVector,FVector2D(size.X*.5,size.Y),layer,FLinearColor(.008f,.052f,.078f,.24f));
 box(FVector2D(size.X*.5,0),FVector2D(size.X*.5,size.Y),layer,FLinearColor(.075f,.015f,.015f,.18f));
 for(int i=0;i<=8;++i){
  const float k=i/8.f;
  line({{size.X*k,0},{size.X*k,size.Y}},i==4?cyan.CopyWithNewOpacity(.75f):FLinearColor(.06f,.14f,.22f,.85f),i==4?1.6f:1.f);
  line({{0,size.Y*k},{size.X,size.Y*k}},i==4?FLinearColor(.09f,.20f,.30f,.9f):FLinearColor(.06f,.14f,.22f,.85f),1.f);
 }
 // Subtle radar range rings around battle center.
 circle({},Limit*.35,FLinearColor(.08f,.20f,.30f,.40f),1.f,1);
 circle({},Limit*.70,FLinearColor(.08f,.20f,.30f,.32f),1.f,1);
 if(play->Draft.Map==EOVSpaceHazardKind::BlackHole){
  circle({},100000,amber.CopyWithNewOpacity(.9f),1.8f,2);
  circle({},62000,amber.CopyWithNewOpacity(.35f),1.0f,2);
  circle({},12000,FLinearColor(1.f,.52f,.18f,.65f),1.4f,2);
  circle({},4500,red,2.2f,2);
 }
 if(play->Draft.Map==EOVSpaceHazardKind::AsteroidField)for(auto a:pc->ActiveAsteroids){
  circle(FVector(a.X,a.Y,a.Z),a.W,FLinearColor(.78f,.68f,.50f,.92f),1.4f,2);
  circle(FVector(a.X,a.Y,a.Z),a.W*.55,FLinearColor(.52f,.44f,.32f,.45f),1.f,2);
 }
 TArray<FBox2D> PlacedTags;
 for(int pass=0;pass<2;++pass)
 for(int i=0;i<play->Draft.Hulls.Num();++i){
    const bool selected=i==play->SortieSelected;
    if((pass==0)!=(!selected))continue;
    const auto& h=play->Draft.Hulls[i];const auto p=Project(h.Position,size);
    const auto base=Project(FVector(h.Position.X,h.Position.Y,0),size);
    line({base,p},selected?FLinearColor(.75f,.92f,1.f,.85f):FLinearColor(.24f,.46f,.66f,.7f),selected?1.4f:1.f,2);
    line({base-FVector2D(3,0),base+FVector2D(3,0)},FLinearColor(.24f,.46f,.66f,.75f),1.f,2);
    const auto color=selected?FLinearColor::White:cyan;
    // Project the local bow, shoulders and raised deck through the same altitude-aware view as placement.
    FVector ext=OVCalibration::GetHullWorldHalfExtent(h.Entry.Hull);
    const double magnify=FMath::Max(1.,2400./FMath::Max(1.,ext.X));ext*=magnify;
    auto tip=[&](double x,double y,double z){return Project(h.Position+FRotator(0,h.Yaw,0).RotateVector(ext*FVector(x,y,z)),size);};
    auto bow=tip(1,0,0),port=tip(-.65,-1,0),aft=tip(-1,0,0),starboard=tip(-.65,1,0),deck=tip(-.2,0,1);
    if(selected)circle(h.Position,FMath::Max(ext.X,2600.),cyan.CopyWithNewOpacity(.55f),1.2f,2);
    line({bow,port,aft,starboard,bow,deck,port},color,selected?2.0f:1.6f,3);line({deck,starboard},color,selected?1.6f:1.2f,3);
    const FVector2D tagPos(FMath::Clamp(p.X+6.,2.,FMath::Max(2.,size.X-24.)),FMath::Clamp(p.Y-11.,2.,FMath::Max(2.,size.Y-15.)));
    const FBox2D tagBox(tagPos,tagPos+FVector2D(22,13));
    const bool crowded=PlacedTags.ContainsByPredicate([&](const FBox2D& b){return b.Intersect(tagBox);});
    if(selected || !crowded){
     PlacedTags.Add(tagBox);
     FSlateDrawElement::MakeText(out,layer+(selected?5:4),region(tagPos,FVector2D(28,15)),FString::Printf(TEXT("%02d"),i+1),OVTypography::Style(EOVTextRole::Numeric,9),ESlateDrawEffect::None,color);
    }
 }
 // Crisp outer radar border.
 line({{0.5,0.5},{size.X-0.5,0.5},{size.X-0.5,size.Y-0.5},{0.5,size.Y-0.5},{0.5,0.5}},FLinearColor(.12f,.30f,.44f,.95f),1.f,4);
 return layer+5;
}
FReply UOVSortiePlot::NativeOnMouseButtonDown(const FGeometry& g,const FPointerEvent& ev){
 if(ev.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
 auto* pc=Cast<AOVController>(GetOwningPlayer());if(!pc)return FReply::Handled();auto* play=pc->GetPlayScenario();
 if(!play->Draft.Hulls.IsValidIndex(play->SortieSelected))return FReply::Handled();
 auto& h=play->Draft.Hulls[play->SortieSelected];auto uv=g.AbsoluteToLocal(ev.GetScreenSpacePosition())/g.GetLocalSize();
 play->SetSortiePosition(FVector((uv.X-.5)*2*Limit,(.5-uv.Y)*2*Limit-h.Position.Z*.40,h.Position.Z),h.Yaw);
 if(Menu.IsValid())Menu->RefreshSortie();return FReply::Handled();
}
