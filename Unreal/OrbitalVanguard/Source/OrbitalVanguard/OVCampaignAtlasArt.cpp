#include "OVCampaignAtlasArt.h"
#include "Async/ParallelFor.h"

namespace OVAtlasArt
{
static float Hash(int32 X,int32 Y)
{
    uint32 H=uint32(X)*374761393u+uint32(Y)*668265263u;
    H=(H^(H>>13))*1274126177u;
    return float((H^(H>>16))&0xffffff)/16777215.f;
}

static float Noise(float U,float V)
{
    const int32 X=FMath::FloorToInt(U), Y=FMath::FloorToInt(V);
    U-=X; V-=Y;
    U=U*U*(3-2*U); V=V*V*(3-2*V);
    return FMath::Lerp(FMath::Lerp(Hash(X,Y),Hash(X+1,Y),U),
                       FMath::Lerp(Hash(X,Y+1),Hash(X+1,Y+1),U),V);
}

static float Dust(float U,float V,int32 Octaves)
{
    float Sum=0,Weight=.5f;
    for (int32 O=0; O<Octaves; ++O)
    {
        Sum+=Noise(U,V)*Weight;
        const float T=U*1.69f+V*1.18f;
        V=V*1.69f-U*1.18f;
        U=T; Weight*=.52f;
    }
    return Sum;
}

static uint8 Byte(float Value)
{
    return uint8(FMath::Clamp(Value,0.f,255.f));
}

static FColor Nebula(int32 X,int32 Y,float U,float V)
{
    const float Warp=Dust(U*3,V*4,4);
    const float Mist=Dust(U*5+Warp*2,V*6+Warp*3,7);
    const float Band=V-.80f+U*.60f+(Warp-.5f)*.41f;
    const float Ribbon=FMath::Exp(-Band*Band*13.f);
    const float Filaments=FMath::Max(0.f,Mist-.28f)*Ribbon;
    const float Density=Filaments*Filaments*280;
    const float Warm=FMath::Clamp((U-.48f)*2.f,0.f,1.f);
    const float Spark=Hash(X,Y);
    const float Intensity=Spark>.9986f ? 38+Hash(X+1,Y+1)*160 : Spark>.992f ? 18 : Spark*3.f;
    return FColor(Byte(3+Intensity+Density*(.42f+Warm*1.20f)),Byte(7+Intensity+Density*(.96f-Warm*.28f)),
                  Byte(15+Intensity+Density*(1.46f-Warm*.75f)+Warp*8));
}

static FColor Planet(int32 Index,float X,float Y)
{
    // Lit hemisphere, ocean glint, fractured continental shelves and independent cloud deck.
    const FVector3f Ocean[]={{12,70,90},{22,60,115},{106,46,23},{42,52,97},{15,87,91},{70,13,12}};
    const FVector3f Shelf[]={{90,127,112},{137,159,193},{193,128,84},{149,122,183},{92,163,146},{183,57,36}};
    const FVector3f Atmos[]={{90,213,255},{122,185,255},{255,170,86},{189,164,255},{99,248,213},{255,97,58}};
    const float R=FMath::Sqrt(X*X+Y*Y);
    const float Haze=FMath::Exp(-FMath::Max(0.f,R-1.f)*13.f);
    const float Z=FMath::Sqrt(FMath::Max(0.f,1-R*R));
    const float Light=-.68f*X-.70f*Y+.20f*Z;
    const float Day=FMath::Clamp(.14f+Light*1.6f,0.f,1.f);
    const float U=13*Index+X*2+Z*.7f;
    const float V=5*Index+Y*2+Z*1.5f;
    const float Turbulence=Dust(U*2,V*2,4);
    const float Mass=Dust(U+Turbulence,V+Turbulence*.63f,7);
    const float Land=FMath::Clamp((Mass-.48f)*56,0.f,1.f);
    const float Storm=Dust(U*3+Mass*3,V*5+Turbulence,6);
    const float Cloud=FMath::Clamp((Storm-.51f)*5.f,0.f,.94f);
    const float Glint=FMath::Exp(-28*((X+.40f)*(X+.40f)+(Y+.38f)*(Y+.38f)))*(1-Land);
    const float Lit=FMath::Clamp(Light+.05f,0.f,1.f);
    const float Rim=FMath::Exp(-Z*6.f);
    const float Edge=FMath::Clamp((1.f-R)*100.f,0.f,1.f);
    FVector3f Colour=FMath::Lerp(Ocean[Index],Shelf[Index],Land)*(.55f+Turbulence);
    Colour=FMath::Lerp(Colour,FVector3f(235,228,213),Cloud)*(.08f+Lit);
    Colour+=FVector3f(8,10,16)+FVector3f(170,190,190)*Glint*Lit;
    if (Index==5 && Day<.6f && Storm>.62f) Colour+=FVector3f(180,56,15);
    Colour+=Atmos[Index]*Rim*(.21f+Day*.97f);
    Colour=FMath::Lerp(Atmos[Index],Colour,Edge);
    const float Alpha=FMath::Lerp(Haze*(.10f+.56f*Day),1.f,Edge);
    return FColor(Byte(Colour.X),Byte(Colour.Y),Byte(Colour.Z),Byte(255*Alpha));
}
}

void FOVAtlasArtwork::FPlate::Upload(int32 Width,int32 Height,const TArray<FColor>& Pixels)
{
    const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor));
    Texture.Reset(UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,Bytes));
    if (!Texture.IsValid()) return;
    Texture->SRGB=true;
    Texture->NeverStream=true;
    Texture->UpdateResource();
    Brush.SetResourceObject(Texture.Get());
    Brush.SetImageSize(FVector2f(float(Width),float(Height)));
    Brush.DrawAs=ESlateBrushDrawType::Image;
}

FOVAtlasArtwork::FOVAtlasArtwork()
{
    using namespace OVAtlasArt;
    TArray<FColor> Pixels;
    constexpr int32 W=1536,H=864,D=256;
    Pixels.SetNumUninitialized(W*H);
    ParallelFor(H,[&](int32 Y)
    {
        for (int32 X=0; X<W; ++X) Pixels[Y*W+X]=Nebula(X,Y,float(X)/W,float(Y)/H);
    });
    FRandomStream Stars(1391);
    for (int32 I=0; I<95; ++I)
    {
        const int32 X=Stars.RandRange(15,W-16), Y=Stars.RandRange(15,H-16);
        for (int32 J=-11; J<=11; ++J)
        for (int32 K=-11; K<=11; ++K)
        {
            FColor& C=Pixels[(Y+J)*W+X+K];
            const float Light=250.f/(1+J*J+K*K)+38.f/(1+FMath::Abs(J*K)*2+FMath::Abs(K));
            C=FColor(Byte(C.R+Light*.7f),Byte(C.G+Light*.84f),Byte(C.B+Light));
        }
    }
    Sky.Upload(W,H,Pixels);
    Pixels.SetNumUninitialized(D*D);
    for (int32 I=0; I<6; ++I)
    {
        ParallelFor(D,[&](int32 Y)
        {
            for (int32 X=0; X<D; ++X)
                Pixels[Y*D+X]=Planet(I,(X+.5f-D*.5f)/(D*.375f),(Y+.5f-D*.5f)/(D*.375f));
        });
        World[I].Upload(D,D,Pixels);
    }
    for (int32 I=0; I<2; ++I)
    {
        for (int32 Y=0; Y<D; ++Y)
        for (int32 X=0; X<D; ++X)
        {
            const float U=2.f*X/D-1,V=2.f*Y/D-1;
            const float R=FMath::Sqrt(U*U+V*V);
            const float Halo=FMath::Exp(-R*5)*.58f+FMath::Exp(-FMath::Abs(V)*90-FMath::Abs(U)*4);
            const float Fade=FMath::Clamp((1.f-R)*2.1f,0.f,1.f);
            Pixels[Y*D+X]=FColor(255,255,255,Byte(255*(I==0 ? Halo : Fade*Fade*(3-2*Fade))));
        }
        (I==0?Flare:Shadow).Upload(D,D,Pixels);
    }
}
