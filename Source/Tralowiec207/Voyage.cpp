#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"

bool AHarborController::BuildRegion()
{
    TArray<uint8> Bytes;
    const FString Dir=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Data"));
    if (!FFileHelper::LoadFileToArray(Bytes,*FPaths::Combine(Dir,TEXT("Swina.nav"))) ||
        !Region.load(Bytes.GetData(),Bytes.Num())) return false;
    if (!FFileHelper::LoadFileToArray(Bytes,*FPaths::Combine(Dir,TEXT("Swina.map3"))) ||
        Bytes.Num()<8) return false;
    FMemoryReader Read(Bytes,true);
    uint32 Magic=0,Groups=0;
    Read << Magic << Groups;
    if (Magic!=0x32415753u || !Groups || Groups>128) return false;

    Terrain=GetWorld()->SpawnActor<AActor>();
    USceneComponent* Root=NewObject<USceneComponent>(Terrain.Get());
    Terrain->SetRootComponent(Root);
    Root->RegisterComponent();
    Terrain->SetActorHiddenInGame(true);
    // Flat water. The detailed, separate docking stage is hidden during a voyage.
    Block({3450,3300,-1},{38000,27500,2},FColor(36,103,127),Terrain.Get())->SetCastShadow(false);
    UProceduralMeshComponent* Base=NewObject<UProceduralMeshComponent>(Terrain.Get());
    Base->SetupAttachment(Root);
    Base->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Base->SetCastShadow(false);
    Base->RegisterComponent();
    // Batch small facades by 1.6 km cells. Bounds cull entire cells in one go.
    TMap<FIntPoint,UProceduralMeshComponent*> Detail;
    for (uint32 G=0;G<Groups;++G)
    {
        if (Read.TotalSize()-Read.Tell()<12) return false;
        uint8 RGBA[4];
        uint32 Points=0,Indices=0;
        Read.Serialize(RGBA,4);
        Read << Points << Indices;
        if (Points>65535 || Indices>500000 || Indices%3 || !Indices ||
            Read.TotalSize()-Read.Tell()<6*int64(Points)+2*int64(Indices)) return false;
        TArray<FVector> Source;
        Source.Reserve(Points);
        for (uint32 J=0;J<Points;++J)
        {
            int16 X=0,Y=0,Z=0;
            Read << X << Y << Z;
            Source.Add(FVector(100.0*X,-100.0*Y,10.0*Z));
        }
        struct FBatch
        {
            TArray<FVector> P,N;
            TArray<int32> I;
        };
        TMap<FIntPoint,FBatch> Cells;
        for (uint32 J=0;J<Indices;J+=3)
        {
            uint16 A=0,B=0,C=0;
            Read << A << B << C;
            if (A>=Points || B>=Points || C>=Points) return false;
            const FVector Normal=FVector::CrossProduct(Source[C]-Source[A],Source[B]-Source[A]).GetSafeNormal();
            if (Normal.IsNearlyZero()) continue;
            const FIntPoint Cell=RGBA[3] ? FIntPoint(FMath::FloorToInt(Source[A].X/160000.0),
                                                      FMath::FloorToInt(Source[A].Y/160000.0)) : FIntPoint::ZeroValue;
            FBatch& D=Cells.FindOrAdd(Cell);
            for (uint16 Idx : {A,B,C})
            {
                D.I.Add(D.P.Add(Source[Idx]));
                D.N.Add(Normal);
            }
        }
        for (const auto& Pair : Cells)
        {
            UProceduralMeshComponent* Geometry=Base;
            if (RGBA[3])
            {
                UProceduralMeshComponent*& Cell=Detail.FindOrAdd(Pair.Key);
                if (!Cell)
                {
                    Cell=NewObject<UProceduralMeshComponent>(Terrain.Get());
                    Cell->SetupAttachment(Root);
                    Cell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Cell->SetCastShadow(false);
                    Cell->SetCullDistance(480000.f);
                    Cell->RegisterComponent();
                }
                Geometry=Cell;
            }
            const FBatch& D=Pair.Value;
            const int32 Slot=Geometry->GetNumSections();
            Geometry->CreateMeshSection(Slot,D.P,D.I,D.N,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            Geometry->SetMaterial(Slot,Paint(FColor(RGBA[0],RGBA[1],RGBA[2])));
        }
    }
    for (int32 I=0;I<3;++I)
    {
        const double X=Harbor::markerX(I), Y=Harbor::markerY(I);
        Floats.Add(Block({X,Y,.6},{4,8,1.5},FColor(55,58,66),Terrain.Get()));
        Floats.Add(Block({X,Y,3.8},{1,7,5},FColor(255,77,25),Terrain.Get()));
        Floats.Add(Block({X-.55,Y,3.8},{.2,3,3},FColor::White,Terrain.Get()));
    }
    Tracer=Block({0,0,0},{1,.14,.14},FColor(255,218,85),Terrain.Get());
    Splash=Block({0,0,0},{1,1,1},FColor(223,243,255),Terrain.Get());
    if (auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>())
    {
        Fog->GetComponent()->SetFogDensity(.003f);
        Fog->GetComponent()->SetStartDistance(9000.f);
    }
    return !Read.IsError() && Read.Tell()==Read.TotalSize();
}

void AHarborController::PresentVoyage()
{
    const FRotator RotationHull(0,Sim.yaw/Harbor::Rad,0);
    const FVector Origin(Sim.x,Sim.y,0);
    const bool bBridge=ViewIndex==2;
    const FRotator RotationView(0,RotationHull.Yaw+LookDegrees,0);
    const FVector Eye=Origin+(bGunner ? RotationHull.RotateVector(FVector(11.52,0,5.3)) :
        bBridge ? RotationHull.RotateVector(FVector(8.55,0,5.63)) : RotationView.RotateVector(FVector(-58,-9,16)));
    const FRotator Sight(bGunner ? -.8 : (bBridge ? -4. : -10.)/Magnification,
                          RotationView.Yaw+(bGunner ? Sim.aim/Harbor::Rad : 0),0);
    const double HalfFOV=(bBridge ? 39. : 32.5)*Harbor::Rad;
    const double FOV=2.0*FMath::Atan(FMath::Tan(HalfFOV)/Magnification)/Harbor::Rad;
    Camera207->GetCameraComponent()->SetFieldOfView(bGunner ? 49.f : float(FOV));
    Camera207->SetActorLocationAndRotation(Eye*100,Sight);
    for (int32 I=0;I<Floats.Num();++I)
        Floats[I]->SetVisibility(Harbor::afloat(Sim,I/3));
    const double Age=Sim.time-Sim.shotTime;
    Tracer->SetVisibility(Age<.095);
    Splash->SetVisibility(Age<.44);
    if (Age<.44)
    {
        const FVector A(Sim.flashX,Sim.flashY,3.94);
        const FVector B(Sim.splashX,Sim.splashY,Sim.lastHit ? 3.8 : 0.);
        Tracer->SetWorldLocationAndRotation((A+B)*50,(B-A).Rotation());
        Tracer->SetWorldScale3D(FVector((B-A).Size(),.14,.14));
        Splash->SetWorldLocation((B+FVector(0,0,Age*5))*100);
        Splash->SetWorldScale3D(FVector(1+Age*6,1+Age*6,1+5*FMath::Sin(7*Age)));
    }
}
