#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

// Sea surface: nested square rings around the camera, each twice as coarse as the one inside it.
// The material moves the vertices. Its two long wave trains repeat Harbor::waveAt, so the hull,
// the floats and the visible water agree. The persistent wake lives in a 512 m render target.
namespace
{
constexpr int32 RingCells=192;     // per side, divisible by 4
constexpr int32 RingCount=11;      // reaches about 39 km
constexpr double FirstCell=.4;     // metres
constexpr int32 WakePixels=1024;
constexpr double WakeSize=512;     // metres

void Four(UMaterialInstanceDynamic* M,const TCHAR* Name,double A,double B,double C,double D)
{
    M->SetVectorParameterValue(Name,FLinearColor(float(A),float(B),float(C),float(D)));
}
}

void AHarborController::BuildOcean()
{
    OceanActor=GetWorld()->SpawnActor<AActor>();
    USceneComponent* Root=NewObject<USceneComponent>(OceanActor.Get());
    OceanActor->SetRootComponent(Root);
    Root->RegisterComponent();
    const int32 Row=RingCells+1, Half=RingCells/2;
    for (int32 Level=0;Level<RingCount;++Level)
    {
        const double Cell=100.*FirstCell*FMath::Pow(2.,Level);
        TArray<FVector> Points,Normals;
        TArray<int32> Index;
        for (int32 I=0;I<Row;++I)
            for (int32 J=0;J<Row;++J) Points.Add(FVector((I-Half)*Cell,(J-Half)*Cell,0));
        // One cell of overlap hides the seam while neighbouring rings snap to different steps.
        const int32 Hole=Level ? RingCells/4-1 : 0;
        for (int32 I=0;I<RingCells;++I)
            for (int32 J=0;J<RingCells;++J)
            {
                if (I>=Half-Hole && I<Half+Hole && J>=Half-Hole && J<Half+Hole) continue;
                const int32 A=I*Row+J,B=A+1,C=A+Row,D=C+1;
                if ((I+J)&1) Index.Append({A,B,C,B,D,C}); else Index.Append({A,B,D,A,D,C});
            }
        // Two spare points give the flat mesh the bounds of the highest wave.
        Points.Add(FVector(0,0,-1400));
        Points.Add(FVector(0,0,1400));
        Normals.Init(FVector::UpVector,Points.Num());
        auto* Ring=NewObject<UProceduralMeshComponent>(OceanActor.Get());
        Ring->SetupAttachment(Root);
        Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ring->SetCastShadow(false);
        Ring->SetAffectDistanceFieldLighting(false);
        Ring->RegisterComponent();
        Ring->CreateMeshSection(0,Points,Index,Normals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Ring->SetMaterial(0,WaterMat);
        OceanRings.Add(Ring);
    }
    for (int32 I=0;I<2;++I)
        WakeMaps.Add(UKismetRenderingLibrary::CreateRenderTarget2D(this,WakePixels,WakePixels,RTF_RGBA16f,FLinearColor::Black));
    WakeMat=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_Wake")),this);
}

void AHarborController::PresentOcean()
{
    const FVector Camera=Camera207->GetActorLocation();
    for (int32 Level=0;Level<OceanRings.Num();++Level)
    {
        const double Step=200.*FirstCell*FMath::Pow(2.,Level);
        const FVector At(FMath::RoundToDouble(Camera.X/Step)*Step,FMath::RoundToDouble(Camera.Y/Step)*Step,0);
        if (OceanRings[Level]->GetComponentLocation().Equals(At,.1)) continue;
        OceanRings[Level]->SetWorldLocation(At);
        OceanRings[Level]->ResetSceneVelocity();   // the surface did not move, only its grid
    }
    const bool bSea=Sim.voyage!=0;
    const double D=Sim.windFrom+Harbor::Pi,W=Harbor::waveOmega(Sim),K=Harbor::waveNumber(Sim);
    const double Amp=bSea ? .5*Harbor::waveHeight(Sim) : 0;
    const double Wind=bMenu && !bSea ? 2.2 : FMath::Max(1.4,bSea ? Harbor::windSpeed(Sim) : Sim.wind+1.6);
    const double Time=bMenu && !bSea ? GetWorld()->GetTimeSeconds() : Sim.time;
    Four(WaterMat,TEXT("WaveA"),FMath::Cos(D),FMath::Sin(D),K,FMath::Fmod(W*Time,2*Harbor::Pi));
    Four(WaterMat,TEXT("WaveB"),FMath::Cos(D+.35),FMath::Sin(D+.35),1.8769*K,FMath::Fmod(1.37*W*Time+1.3,2*Harbor::Pi));
    Four(WaterMat,TEXT("SeaShape"),Amp,FMath::Min(.010,.0014+.0011*Wind),FMath::Sqrt(.003+.00512*Wind)/.26,0);
    const bool bRuns=!bPausedSim && (bMenu || Sim.phase<Harbor::Berth);
    Four(WaterMat,TEXT("Clock"),Time,GetWorld()->GetTimeSeconds(),bRuns ? (bMenu ? 1 : TimeFactor) : 0,0);

    // Wake. Every vessel within the map adds a capsule between its last two positions.
    const double Dt=Sim.time-WakeTime;
    if (Dt==0 && !bWakeReset) return;
    const bool bJump=Dt<0 || Dt>6 || bWakeReset;
    const FVector2D Old=WakeCentre;
    constexpr double Texel=WakeSize/WakePixels;
    WakeCentre=FVector2D(FMath::RoundToDouble(Sim.x/Texel)*Texel,FMath::RoundToDouble(Sim.y/Texel)*Texel);
    if (bJump) for (auto* Map : {WakeMaps[0].Get(),WakeMaps[1].Get()}) UKismetRenderingLibrary::ClearRenderTarget2D(this,Map,FLinearColor::Black);
    Four(WakeMat,TEXT("Step"),(WakeCentre.X-Old.X)/WakeSize,(WakeCentre.Y-Old.Y)/WakeSize,bJump ? 0 : Dt,WakeSize);
    int32 Slot=0;
    auto Stroke=[&](int32 Id,FVector2D At,double Radius,double Foam,double Slick)
    {
        const FVector2D From=bJump || !WakeLast.IsValidIndex(Id) || FVector2D::Distance(WakeLast[Id],At)>120 ? At : WakeLast[Id];
        if (!WakeLast.IsValidIndex(Id)) WakeLast.SetNum(Id+1);
        WakeLast[Id]=At;
        if (Slot>=7 || Foam<=0 || FMath::Max(FMath::Abs(At.X-WakeCentre.X),FMath::Abs(At.Y-WakeCentre.Y))>WakeSize*.5) return;
        Four(WakeMat,*FString::Printf(TEXT("A%d"),Slot),From.X-WakeCentre.X,From.Y-WakeCentre.Y,At.X-WakeCentre.X,At.Y-WakeCentre.Y);
        Four(WakeMat,*FString::Printf(TEXT("B%d"),Slot),Foam,Radius,Slick,0);
        ++Slot;
    };
    const double Speed=FMath::Clamp((FMath::Abs(Sim.u)-.3)/5.,0.,1.);
    const double Screws=FMath::Clamp(.5*(FMath::Abs(Sim.port)+FMath::Abs(Sim.stbd)),0.,1.);
    Stroke(0,{Harbor::pointX(Sim,-19.5,0),Harbor::pointY(Sim,-19.5,0)},3.1,FMath::Max(.95*Speed,.8*Screws),FMath::Max(Speed,Screws));
    for (int32 Side=0;Side<2;++Side)
    {
        const double Y=Side ? 4.1 : -4.1;
        Stroke(1+Side,{Harbor::pointX(Sim,6,Y),Harbor::pointY(Sim,6,Y)},1.15,.62*Speed,0);
    }
    for (int32 I=0;bSea && I<Harbor::MaxCivil;++I)
    {
        const double L=Harbor::CivilLength[I]*(Harbor::cityFerry(I) && WorldState.cdir[I]<0 ? -1 : 1);     // the city ferries never turn round
        Stroke(3+I,{WorldState.cx[I]-.48*L*FMath::Cos(WorldState.cyaw[I]),WorldState.cy[I]-.48*L*FMath::Sin(WorldState.cyaw[I])},
               FMath::Clamp(.09*FMath::Abs(L),.8,9.),FMath::Clamp(WorldState.cu[I]/6.,0.,.95),FMath::Clamp(WorldState.cu[I]/5.,0.,1.));
    }
    for (;Slot<7;++Slot) Four(WakeMat,*FString::Printf(TEXT("B%d"),Slot),0,1,0,0);
    const int32 Next=1-WakeFront;
    WakeMat->SetTextureParameterValue(TEXT("Prev"),WakeMaps[WakeFront]);
    UKismetRenderingLibrary::DrawMaterialToRenderTarget(this,WakeMaps[Next],WakeMat);
    WakeFront=Next;
    WaterMat->SetTextureParameterValue(TEXT("Wake"),WakeMaps[WakeFront]);
    Four(WaterMat,TEXT("WakeAt"),WakeCentre.X,WakeCentre.Y,WakeSize,0);
    WakeTime=Sim.time;
    bWakeReset=false;
}
