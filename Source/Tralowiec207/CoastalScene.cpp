#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
constexpr int32 GlintsPerLamp=20;
FTransform SceneryPose(double X,double Y,double Z,double A,double B,double H)
{
    return FTransform(FRotator::ZeroRotator,FVector(X,Y,Z)*100,FVector(A,B,H));
}
}

void AHarborController::BuildCoastalScene()
{
    auto Batch=[this](FColor Color,int32 Distance)
    {
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Terrain.Get());
        Group->SetupAttachment(Terrain->GetRootComponent());
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(UnitBox.Get());
        Group->SetMaterial(0,Paint(Color));
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCastShadow(false);
        Group->SetCullDistances(Distance*80,Distance*100);
        Group->RegisterComponent();
        return Group;
    };
    // A small fixed pool, also on low settings. No scene capture or new lights.
    Glints=Batch(FColor(254,182,89),1100);
    Glints->SetMaterial(0,Paint(FColor(255,172,78),6));
    for (int32 I=0;I<2*GlintsPerLamp;++I)
        Glints->AddInstance(SceneryPose(0,0,-10,.01,.01,.01),true);
    ShoreFrost=Batch(FColor(192,219,237),1800);
    for (int32 I=0;I<34;++I)
        ShoreFrost->AddInstance(SceneryPose(-798+11*FMath::Sin(double(I)),-990-I*30,.12,5+I%6,8+I%9,.26),true);
    SmokePuffs=Batch(FColor(136,149,154),2200);
    for (int32 I=0;I<Harbor::Drops;++I)
        TaskMarkers.Add(Block({0,0,0},{3,3,5},FColor(255,176,54),Terrain.Get()));
    TaskMarkers.Add(Block({0,0,0},{10,3,3},FColor(212,64,44),Terrain.Get()));
}

void AHarborController::UpdateCoastalScene()
{
    const int32 Season=Harbor::seasonOf(Sim);
    if (Season!=PaintedSeason)
    {
        for (int32 I=0;I<SeasonalMeshes.Num();++I)
        {
            const FColor Base=SeasonalColors[I];
            const bool bGreen=Base.G>Base.R;
            FColor Tint=Base;
            if (Season==0 && bGreen) Tint=FColor(Base.R,uint8(FMath::Min(245,int32(Base.G)+26)),Base.B);
            if (Season==2 && bGreen) Tint=FColor(128+Base.R/2,61+Base.G/3,37+Base.B/5);
            if (Season==3) Tint=bGreen ? FColor(117+Base.R/2,128+Base.G/2,153+Base.B/2) : FColor(227,234,240);
            SeasonalMeshes[I]->SetMaterial(SeasonalSlots[I],Paint(Tint,bGreen?5:0));
        }
        if (CityMat)
        {
            const FLinearColor Turf[]={{.92f,1.12f,.85f},{1,1,1},{1.35f,1.f,.62f},{1,1,1}};
            CityMat->SetVectorParameterValue(TEXT("Turf"),Turf[FMath::Clamp(int32(Season),0,3)]);
            CityMat->SetScalarParameterValue(TEXT("Snow"),Season==3 ? 1.f : 0.f);
        }
        PresentTrees(Season);
        PaintedSeason=Season;
        PeopleCount=-1;
    }
    ShoreFrost->SetVisibility(Harbor::shoreIce(Sim));
    const bool bGlimmer=Harbor::isNight(Sim) && Sim.fog<.8 &&
        Harbor::norm2d(Sim.x+1000,Sim.y)<3700;
    Glints->SetVisibility(bGlimmer);
    if (bGlimmer && Sim.time>=NextGlint)
    {
        NextGlint=Sim.time+(QualityLevel ? .07 : .12);
        const FVector View=Camera207->GetActorLocation()*.01;
        for (int32 I=0;I<2*GlintsPerLamp;++I)
        {
            const bool bMill=I<GlintsPerLamp;
            const int32 J=I%GlintsPerLamp;
            const bool bLit=bMill ? FMath::Fmod(Sim.time,10.)<8.5 : FMath::Fmod(Sim.time,5.)<4.;
            const double DX=(bMill ? -422. : -1547.)-View.X;
            const double DY=(bMill ? -170. : 260.)-View.Y;
            const double Distance=FMath::Max(1.,Harbor::norm2d(DX,DY));
            const double Phase=Sim.time*2.7+I*3.1;
            const double Range=18.+J*5.2+1.6*FMath::Sin(Phase);
            const double Drift=(.45+.145*Sim.sea)*FMath::Sin(2.4*Phase);
            const double X=View.X+(Range*DX-Drift*DY)/Distance;
            const double Y=View.Y+(Range*DY+Drift*DX)/Distance;
            FTransform Pose=SceneryPose(0,0,-10,.01,.01,.01);
            if (bLit && Range<Distance && (QualityLevel>0 || J%2==0) &&
                Harbor::norm2d(X-Sim.x,Y-Sim.y)<130 && Harbor::wet(Region,X,Y))
            {
                Pose=SceneryPose(X,Y,Harbor::waveAt(Sim,X,Y)+.035,
                                 .12+.07*FMath::Cos(Phase),.48+.38*FMath::Sin(Phase),.025);
                Pose.SetRotation(FRotator(0,FMath::Atan2(DY,DX)/Harbor::Rad,0).Quaternion());
            }
            Glints->UpdateInstanceTransform(I,Pose,true,I==2*GlintsPerLamp-1,true);
        }
    }
    for (int32 I=0;I<Harbor::Drops;++I)
    {
        UStaticMeshComponent* Mark=TaskMarkers[I].Get();
        bool bShow=false;
        FVector At=FVector::ZeroVector;
        if (Sim.mission==7)
        {
            bShow=true;
            At=FVector(Campaign.dropX[I],Campaign.dropY[I],2);
            for (int32 J=0;J<Campaign.placed;++J)
                if (Harbor::norm2d(At.X-Campaign.objX[J],At.Y-Campaign.objY[J])<60) bShow=false;
        }
        if (Sim.mission==8 && I==0 && Campaign.stage>=3) { bShow=true; At=FVector(Campaign.zoneX,Campaign.zoneY,2); }
        if (Sim.mission==9 && I<2) { bShow=true; At=FVector(Harbor::ScreenAX,I?Harbor::ScreenBY:Harbor::ScreenAY,2); }
        Mark->SetVisibility(bShow);
        if (bShow) Mark->SetWorldLocation(At*100);
    }
    TaskMarkers.Last()->SetVisibility(Sim.mission==8 && Campaign.stage>=3 && HeliParts.IsEmpty());
    if (Sim.mission==8) TaskMarkers.Last()->SetWorldLocation(FVector(Campaign.heliX,Campaign.heliY,Campaign.heliZ)*100);
    // Simulate every puff, thin only the presentation.
    if (SmokePuffs->GetInstanceCount()) SmokePuffs->ClearInstances();
    if (Sim.mission==9)
    {
        const int32 Stride=QualityLevel>=2 ? 1 : QualityLevel==1 ? 2 : 4;
        for (int32 I=0;I<Harbor::Puffs;I+=Stride)
        {
            const double R=Campaign.pr[I]*Harbor::puffDensity(Campaign,I);
            if (R>.5) SmokePuffs->AddInstance(SceneryPose(Campaign.px[I],Campaign.py[I],Campaign.pz[I],R,R,.6*R),true);
        }
    }
}
