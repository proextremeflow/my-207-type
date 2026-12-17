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
constexpr int32 PartsPerCivil=4;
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
        if (CivilLights.IsValidIndex(K) && CivilLights[K])
        {
            CivilLights[K]->SetWorldLocation((At+FVector(0,0,H+FMath::Max(CivilMast[K],CivilTop[K]+2)))*100);
            CivilLights[K]->SetIntensity(float(FMath::Clamp(Night+.6*Sim.fog,0.0,1.0))*(K==0 ? 4.0e5f : 6.0e4f));
        }
    }
}

// Walk the main deck. Same outline as the browser: the deckhouse (x -7.5 to 8.8) is passed
// on the side walkways and the bow narrows. Local Y is starboard here.
void AHarborController::DeckStep(float DeltaSeconds)
{
    const double Dt=FMath::Min(.25,double(DeltaSeconds));
    const double Walk=int32(IsInputKeyDown(EKeys::W))-int32(IsInputKeyDown(EKeys::S));
    const double Turn=int32(IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::O))-int32(IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::U));
    DeckYaw=FMath::Fmod(DeckYaw+Turn*1.6*Dt+3*Harbor::Pi,2*Harbor::Pi)-Harbor::Pi;
    const double Step=Walk*1.4*Dt;
    double X=FMath::Clamp(DeckX+FMath::Cos(DeckYaw)*Step,-19.0,17.0);
    const double Half=X>14 ? FMath::Max(.6,3.1-(X-14)*.45) : 3.1;
    const double Y=FMath::Clamp(DeckY+FMath::Sin(DeckYaw)*Step,-Half,Half);
    if (X>-7.5 && X<8.8 && FMath::Abs(Y)<2.5)
    {
        if (FMath::Abs(DeckY)>=2.5) { DeckX=X; DeckY=DeckY<0 ? -2.5 : 2.5; }
        return;
    }
    DeckX=X;
    DeckY=Y;
}
