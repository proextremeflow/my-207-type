#include "HarborGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Unreal presentation of the shared world (WorldSim.h): seabirds as instanced boxes
// (body and two wings each), civilian craft as procedural box silhouettes with a mast light.
namespace
{
const FColor CivilHull[]={FColor(237,240,242),FColor(51,107,87),FColor(245,245,247),FColor(46,82,140),FColor(242,242,245),FColor(230,230,224)};
const FColor CivilBand[]={FColor(41,77,140),FColor(242,209,64),FColor(51,64,82),FColor(217,51,38),FColor(191,38,38),FColor(26,89,153)};
const double CivilBeam[]={24,13,3.6,5.6,8,3.2};
const double CivilHeight[]={9,3,1.4,2.4,2.6,1.2};
const double CivilTop[]={18,4,1.6,3,3.4,1.4};
const double CivilMast[]={0,0,13,0,0,11};
constexpr int32 PartsPerCivil=18;
}

void AHarborController::BuildWorld()
{
    Birds=NewObject<UInstancedStaticMeshComponent>(Terrain.Get());
    Birds->SetupAttachment(Terrain->GetRootComponent());
    Birds->SetStaticMesh(UnitBox.Get());
    Birds->SetMaterial(0,Paint(FColor(214,219,224)));
    Birds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Birds->SetCastShadow(false);
    Birds->SetMobility(EComponentMobility::Movable);
    Birds->RegisterComponent();
    for (int32 I=0;I<3*Harbor::MaxBirds;++I) Birds->AddInstance(FTransform(FVector::ZeroVector),true);
    for (int32 K=0;K<Harbor::MaxCivil;++K)
    {
        CivilParts.Add(Block({0,0,0},{1,1,1},CivilHull[K],Terrain.Get()));
        CivilParts.Add(Block({0,0,0},{1,1,1},CivilBand[K],Terrain.Get()));
        CivilParts.Add(Block({0,0,0},{1,1,1},FColor(240,240,236),Terrain.Get()));
        CivilParts.Add(Block({0,0,0},{1,1,1},FColor(200,200,205),Terrain.Get()));
        CivilParts.Last(1)->SetMaterial(0,Paint(CivilHull[K],3));
        for (int32 J=4;J<PartsPerCivil;++J)
        {
            FColor Tint=J==4 || J==6 || J==9?CivilHull[K]:J>9?FColor(237,117,43):CivilBand[K];
            CivilParts.Add(Block({0,0,0},{1,1,1},Tint,Terrain.Get()));
        }
        UPointLightComponent* Light=NewObject<UPointLightComponent>(Terrain.Get());
        Light->SetupAttachment(Terrain->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->RegisterComponent();
        Light->SetAttenuationRadius(K==0 ? 25000.f : 8000.f);
        Light->SetLightColor(FLinearColor(1.f,.95f,.85f));
        Light->SetIntensity(0.f);
        CivilLights.Add(Light);
    }
}

void AHarborController::PresentWorld()
{
    const Harbor::World& W=WorldState;
    const double Night=1.0-FMath::SmoothStep(-12.0,-3.0,Harbor::sunElevation(Sim.clock,Sim.day)/Harbor::Rad);
    if (Birds)
    {
        const int32 Count=Harbor::visibleGulls(Sim,QualityLevel);
        if (Birds->GetInstanceCount()!=3*Count)
        {
            Birds->ClearInstances();
            for (int32 I=0;I<3*Count;++I) Birds->AddInstance(FTransform(FVector::ZeroVector),true);
        }
        for (int32 I=0;I<Count;++I)
        {
            const bool bRest=W.bmode[I]>=1;
            const double Yaw=bRest ? FMath::Fmod(I*97.0,360.0) : FMath::Atan2(W.bvy[I],W.bvx[I])/Harbor::Rad;
            const FVector At(W.bx[I],W.by[I],W.bz[I]+(bRest ? .12 : 0.));
            const double Span=bRest ? .22 : .68;
            const double Flap=bRest ? 3.0 : FMath::Sin(W.bflap[I])*32.0;
            const FRotator Heading(0,Yaw,0);
            Birds->UpdateInstanceTransform(3*I,FTransform(Heading,At*100,FVector(.55,.16,.16)),true,false,true);
            for (int32 Side=0;Side<2;++Side)
            {
                const double Sign=Side ? 1.0 : -1.0;
                const FRotator Wing(0,Yaw,Sign*Flap);
                const FVector Root=At+Heading.RotateVector(FVector(0,Sign*.05,0));
                const FVector Mid=Root+Wing.RotateVector(FVector(0,Sign*Span*.5,0));
                Birds->UpdateInstanceTransform(3*I+1+Side,FTransform(Wing,Mid*100,FVector(.26,Span,.025)),true,Side==1 && I==Count-1,true);
            }
        }
    }
    for (int32 K=0;K<Harbor::MaxCivil && PartsPerCivil*K+3<CivilParts.Num();++K)
    {
        const double L=Harbor::CivilLength[K], B=CivilBeam[K], H=CivilHeight[K];
        const double Z=Harbor::waveAt(Sim,W.cx[K],W.cy[K]);
        const FRotator Heading(0,W.cyaw[K]/Harbor::Rad,0);
        const FVector At(W.cx[K],W.cy[K],Z);
        auto Place=[&](int32 Part,FVector Local,FVector Size)
        {
            UStaticMeshComponent* C=CivilParts[PartsPerCivil*K+Part].Get();
            C->SetWorldLocationAndRotation((At+Heading.RotateVector(Local))*100,Heading);
            C->SetWorldScale3D(Size);
        };
        Place(0,FVector(0,0,H*.35),FVector(L,B,H));
        Place(1,FVector(0,0,H*.62),FVector(L*1.002,B*1.004,H*.12));
        Place(2,FVector(-.08*L,0,H*.85+CivilTop[K]*.5),FVector(L*.6,B*.7,CivilTop[K]));
        Place(3,FVector(.08*L,0,H+FMath::Max(CivilMast[K],2.0)*.5),FVector(.18,.18,FMath::Max(CivilMast[K],2.0)));
        const double Upper=H*.85+CivilTop[K];
        Place(4,{.214*L,0,Upper+.017*L},{L*.17,B*.84,L*.034});
        Place(5,{.215*L,0,Upper+.023*L},{L*.172,B*.85,L*.011});
        Place(6,{.215*L,0,Upper+.036*L},{L*.18,B*.89,L*.005});
        Place(7,{-.25*L,0,Upper+.031*L},{L*.07,B*.33,L*.062});
        Place(8,{-.25*L,0,Upper+.065*L},{L*.07,B*.34,L*.012});
        Place(9,{0,0,H*.86},{L*.85,B*.97,.09*H});
        for (int32 J=0;J<8;++J)
            Place(J+10,{(.12-.093*(J/2))*L,(J%2?1.:-1.)*B*.39,H*.89+CivilTop[K]*.51},
                  {.072*L,.09*B,.14*CivilTop[K]});
        if (CivilLights.IsValidIndex(K) && CivilLights[K])
        {
            CivilLights[K]->SetWorldLocation((At+FVector(0,0,H+FMath::Max(CivilMast[K],CivilTop[K]+2)))*100);
            CivilLights[K]->SetIntensity(float(FMath::Clamp(Night+.6*Sim.fog,0.0,1.0))*(K==0 ? 4.0e5f : 6.0e4f));
        }
    }
}

// Walk the main deck of the 207P model: the deckhouse and the sweep gear are passed on the side
// walkways and the deck narrows towards both ends. Local Y is starboard here.
void AHarborController::DeckStep(float DeltaSeconds)
{
    const double Dt=FMath::Min(.25,double(DeltaSeconds));
    const double Walk=int32(IsInputKeyDown(EKeys::W))-int32(IsInputKeyDown(EKeys::S));
    const double Turn=int32(IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::O))-int32(IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::U));
    DeckYaw=FMath::Fmod(DeckYaw+Turn*1.6*Dt+3*Harbor::Pi,2*Harbor::Pi)-Harbor::Pi;
    const double Step=Walk*1.4*Dt;
    struct Obstacle { double Aft,Fore,Port,Starboard; };
    static const Obstacle Solid[]={
        {-10.9,10.2,-2.75,2.75},   // sweep floats, cable reel and deckhouse
        {10.2,13.2,-1.35,1.35},    // gun
        {-12.5,-10.9,-2.1,2.1},    // auxiliary casing and drums
        {-14.7,-12.5,-1.45,1.45},  // sweep winch
        {-16.8,-15.7,.95,1.95},    // crane
        {-18.2,-17.3,-1.1,1.1}};   // roller frame
    const auto Clear=[](double X,double Y)
    {
        for (const Obstacle& O : Solid) if (X>O.Aft && X<O.Fore && Y>O.Port && Y<O.Starboard) return false;
        return true;
    };
    const double X=FMath::Clamp(DeckX+FMath::Cos(DeckYaw)*Step,-18.6,17.0);
    const double Fore=FMath::Max(0.,X-9), Aft=FMath::Max(0.,-13-X);
    const double Half=3.1-.1*Aft-.16*Fore-.009*Fore*Fore;
    const double Y=FMath::Clamp(DeckY+FMath::Sin(DeckYaw)*Step,-Half,Half);
    // Slide along an obstacle instead of stopping dead.
    if (Clear(X,Y)) { DeckX=X; DeckY=Y; }
    else if (const double Kept=FMath::Clamp(DeckY,-Half,Half); Clear(X,Kept)) { DeckX=X; DeckY=Kept; }
    else if (Clear(DeckX,Y)) DeckY=Y;
}
