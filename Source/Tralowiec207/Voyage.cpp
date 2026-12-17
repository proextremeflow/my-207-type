#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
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
    SeaFlat=Block({3450,3300,-1},{38000,27500,2},FColor(36,103,127),Terrain.Get());
    SeaFlat->SetCastShadow(false);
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
            const FColor Color(RGBA[0],RGBA[1],RGBA[2]);
            Geometry->SetMaterial(Slot,Paint(Color));
            if ((Color.G>Color.R+10 && Color.G>Color.B) ||
                (Color.R>210 && Color.G>180 && Color.B<170) || (Color.R==145 && Color.G==166))
            {
                SeasonalMeshes.Add(Geometry);
                SeasonalSlots.Add(Slot);
                SeasonalColors.Add(Color);
            }
        }
    }
    for (int32 I=0;I<3;++I)
    {
        const double X=Harbor::markerX(I), Y=Harbor::markerY(I);
        Floats.Add(Block({X,Y,.6},{4,8,1.5},FColor(55,58,66),Terrain.Get()));
        Floats.Add(Block({X,Y,3.8},{1,7,5},FColor(255,77,25),Terrain.Get()));
        Floats.Add(Block({X-.55,Y,3.8},{.2,3,3},FColor::White,Terrain.Get()));
    }
    BuildWeather();
    BuildWorld();
    BuildBridgeRoom();
    BuildCoastalScene();
    Tracer=Block({0,0,0},{1,.14,.14},FColor(255,218,85),Terrain.Get());
    Splash=Block({0,0,0},{1,1,1},FColor(223,243,255),Terrain.Get());
    if (auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>())
    {
        FogLayer=Fog->GetComponent();
        FogLayer->SetFogDensity(.003f);
        FogLayer->SetStartDistance(9000.f);
    }
    return !Read.IsError() && Read.Tell()==Read.TotalSize();
}

namespace
{
    constexpr int32 SeaCells=48;
    constexpr double SeaStep=8.0;
}

// Grid and props for the 0.3 weather and sweep. All sizes in metres, like the rest of the layer.
void AHarborController::BuildWeather()
{
    SeaGrid=NewObject<UProceduralMeshComponent>(Terrain.Get());
    SeaGrid->SetupAttachment(Terrain->GetRootComponent());
    SeaGrid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SeaGrid->SetCastShadow(false);
    SeaGrid->RegisterComponent();
    TArray<int32> Index;
    const int32 Row=SeaCells+1;
    SeaPoints.SetNum(Row*Row);
    SeaNormals.Init(FVector::UpVector,Row*Row);
    for (int32 I=0;I<Row;++I)
        for (int32 J=0;J<Row;++J)
            SeaPoints[I*Row+J]=FVector(100.0*(I-SeaCells/2)*SeaStep,100.0*(J-SeaCells/2)*SeaStep,0);
    for (int32 I=0;I<SeaCells;++I)
        for (int32 J=0;J<SeaCells;++J)
        {
            const int32 A=I*Row+J, B=A+1, C=A+Row, D=C+1;
            Index.Append({A,B,D,A,D,C});
        }
    SeaGrid->CreateMeshSection(0,SeaPoints,Index,SeaNormals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
    SeaGrid->SetMaterial(0,Paint(FColor(36,103,127)));
    SeaGrid->SetVisibility(false);
    // Civil navigation lights, decorative: Świnoujście lighthouse and Stawa Młyny.
    auto Beacon=[this](FVector At,float Radius)
    {
        UPointLightComponent* Light=NewObject<UPointLightComponent>(Terrain.Get());
        Light->SetupAttachment(Terrain->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->RegisterComponent();
        Light->SetWorldLocation(At*100);
        Light->SetAttenuationRadius(Radius*100);
        Light->SetLightColor(FLinearColor(1.f,.93f,.78f));
        Light->SetIntensity(0.f);
        return Light;
    };
    Lighthouse=Beacon(FVector(-1547,260,66.5),900);
    MillBeacon=Beacon(FVector(-413,-176,11.5),250);
    for (int32 I=0;I<Harbor::MaxTargets;++I)
    {
        TrainingTargets.Add(Block({0,0,0},{1.5,1.5,1.3},FColor(255,115,20),Terrain.Get()));
        TrainingTargets.Add(Block({0,0,0},{1.6,1.6,.35},FColor::White,Terrain.Get()));
    }
    // Two floats, two masts and four cable segments for the abstract sweep gear.
    for (int32 I=0;I<2;++I)
    {
        GearParts.Add(Block({0,0,0},{2.6,1.2,1},FColor(255,115,20),Terrain.Get()));
        GearParts.Add(Block({0,0,0},{.12,.12,2},FColor(52,66,77),Terrain.Get()));
    }
    for (int32 I=0;I<4;++I) GearParts.Add(Block({0,0,0},{1,.07,.07},FColor(217,209,178),Terrain.Get()));
    Blast=Block({0,0,0},{1,1,1},FColor(235,245,250),Terrain.Get());
    for (UStaticMeshComponent* Part : TrainingTargets) Part->SetVisibility(false);
    for (UStaticMeshComponent* Part : GearParts) Part->SetVisibility(false);
    Blast->SetVisibility(false);
}

void AHarborController::PresentWeather()
{
    const double Amp=.5*Harbor::waveHeight(Sim);
    const double Cloud=FMath::Clamp((Harbor::cloudOf(Sim)-.15)/.85,0.,1.);
    if (FogLayer)
    {
        const float Vis=float(Harbor::visibility(Sim));
        FogLayer->SetFogDensity(.003f*FMath::Max(1.f,24000.f/Vis));
        FogLayer->SetStartDistance(9000.f*FMath::Min(1.f,Vis/24000.f));
        FogLayer->SetFogInscatteringColor(FLinearColor::LerpUsingHSV(FLinearColor(.45f,.6f,.75f),FLinearColor(.36f,.4f,.43f),float(Cloud)));
    }
    // Time of day from the shared model: sun bearing and elevation for Świnoujście.
    const double Elevation=Harbor::sunElevation(Sim.clock,Sim.day), Azimuth=Harbor::sunAzimuth(Sim.clock,Sim.day);
    const double Degrees=Elevation/Harbor::Rad;
    const float Day=float(FMath::SmoothStep(-7.0,6.0,Degrees));
    const float Dusk=float(FMath::Max(0.0,1.0-FMath::Abs(Degrees-1.0)/9.0)*(1.0-.6*Cloud));
    const float Night=1.f-float(FMath::SmoothStep(-12.0,-3.0,Degrees));
    if (Suns.Num()>0 && Suns[0])
    {
        // A directional light points away from the sun. UE yaw is clockwise from +X (north).
        Suns[0]->SetWorldRotation(FRotator(-FMath::Max(Degrees,2.0),Azimuth/Harbor::Rad+180.0,0));
        Suns[0]->SetIntensity(4.3f*Day*float(1.-.6*Cloud));
        const FLinearColor Tints[]={FLinearColor(.94f,1.f,.91f),FLinearColor(1.f,.906f,.778f),
            FLinearColor(1.f,.78f,.55f),FLinearColor(.75f,.86f,1.f)};
        Suns[0]->SetLightColor(FLinearColor::LerpUsingHSV(Tints[Harbor::seasonOf(Sim)],FLinearColor(1.f,.55f,.3f),Dusk));
    }
    if (Suns.Num()>1 && Suns[1])
    {
        Suns[1]->SetIntensity(1.85f*(.14f+.86f*Day)*float(1.-.6*Cloud));
        Suns[1]->SetLightColor(FLinearColor::LerpUsingHSV(FLinearColor(.62f,.80f,1.f),FLinearColor(.25f,.32f,.6f),Night));
    }
    if (FogLayer) FogLayer->SetFogInscatteringColor(FLinearColor::LerpUsingHSV(FLinearColor(.45f,.6f,.75f),FLinearColor(.36f,.4f,.43f),float(Cloud))*(.06f+.94f*Day));
    const float Dark=FMath::Clamp(Night+.6f*float(Sim.fog),0.f,1.f);
    if (Lighthouse) Lighthouse->SetIntensity(FMath::Fmod(Sim.time,5.0)<4.0 ? 2.0e6f*Dark : 0.f);
    if (MillBeacon) MillBeacon->SetIntensity(FMath::Fmod(Sim.time,10.0)<8.5 ? 1.5e5f*Dark : 0.f);
    SeaGrid->SetVisibility(Amp>.005);
    // Far water drops to the wave troughs so the grid can show them. The grid fades into it.
    SeaFlat->SetRelativeLocation(FVector(345000,330000,-100.0*(1.0+1.05*Amp)));
    if (Amp<=.005) return;
    const int32 Row=SeaCells+1;
    const double CX=FMath::RoundToDouble(Sim.x/SeaStep)*SeaStep, CY=FMath::RoundToDouble(Sim.y/SeaStep)*SeaStep;
    const double Half=SeaStep*SeaCells*.5;
    auto Height=[&](double X,double Y)
    {
        const double Edge=1.0-FMath::SmoothStep(.72,1.0,FMath::Max(FMath::Abs(X-CX),FMath::Abs(Y-CY))/Half);
        return Edge*Harbor::waveAt(Sim,X,Y)-(1.0-Edge)*1.05*Amp;
    };
    for (int32 I=0;I<Row;++I)
        for (int32 J=0;J<Row;++J)
        {
            const double X=CX+(I-SeaCells/2)*SeaStep, Y=CY+(J-SeaCells/2)*SeaStep;
            const double Z=Height(X,Y);
            SeaPoints[I*Row+J]=FVector(100*X,100*Y,100*Z);
            SeaNormals[I*Row+J]=FVector(Height(X-1,Y)-Height(X+1,Y),Height(X,Y-1)-Height(X,Y+1),2.0).GetSafeNormal();
        }
    SeaGrid->UpdateMeshSection(0,SeaPoints,SeaNormals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
}

void AHarborController::PresentGear()
{
    const bool bFault=Sim.gear==Harbor::GearFault;
    for (int32 I=0;I<Harbor::MaxTargets;++I)
    {
        const bool bShow=I<Sim.targets && Harbor::isFound(Sim,I) && !Harbor::isCleared(Sim,I);
        const double X=Harbor::targetX(Sim,I), Y=Harbor::targetY(Sim,I);
        const double Z=Harbor::waveAt(Sim,X,Y)+.8+.25*FMath::Sin(Sim.time*1.7+I);
        TrainingTargets[2*I]->SetVisibility(bShow);
        TrainingTargets[2*I+1]->SetVisibility(bShow);
        if (bShow)
        {
            TrainingTargets[2*I]->SetWorldLocation(FVector(X,Y,Z)*100);
            TrainingTargets[2*I+1]->SetWorldLocation(FVector(X,Y,Z+.05)*100);
        }
    }
    const uint32 Fresh=uint32(Sim.cleared)&~ShownClear;
    for (int32 I=0;I<Harbor::MaxTargets;++I)
        if (Fresh & (1u<<I)) { BlastTime=Sim.time; BlastAt=FVector(Harbor::targetX(Sim,I),Harbor::targetY(Sim,I),0); }
    ShownClear=uint32(Sim.cleared);
    const double Age=Sim.time-BlastTime;
    Blast->SetVisibility(Age>=0 && Age<4);
    if (Age>=0 && Age<4)
    {
        Blast->SetWorldLocation((BlastAt+FVector(0,0,9*Age-5*Age*Age))*100);
        Blast->SetWorldScale3D(FVector(2+3*Age,2+3*Age,2+14*FMath::Sin(FMath::Min(Age,1.5))));
    }
    const bool bOut=Sim.gearOut>.01;
    for (UStaticMeshComponent* Part : GearParts) Part->SetVisibility(bOut);
    if (!bOut) return;
    const FRotator Hull(Sim.pitch/Harbor::Rad,Sim.yaw/Harbor::Rad,Sim.roll/Harbor::Rad);
    for (int32 I=0;I<2;++I)
    {
        const double Side=I==0 ? -1.0 : 1.0;
        const double Along=-(30+190*Sim.gearOut), Off=Side*(10+45*Sim.gearOut);
        const double FX=Harbor::pointX(Sim,Along,Off), FY=Harbor::pointY(Sim,Along,Off);
        const FVector Float(FX,FY,Harbor::waveAt(Sim,FX,FY)+(bFault ? -.2 : .35));
        const FVector Stern=FVector(Sim.x,Sim.y,Sim.heave)+Hull.RotateVector(FVector(-19,Side*2.3,1.5));
        const FVector Mid((Stern.X+Float.X)*.5,(Stern.Y+Float.Y)*.5,FMath::Min(Stern.Z,Float.Z)-(bFault ? 3 : 1.2));
        GearParts[2*I]->SetWorldLocation(Float*100);
        GearParts[2*I+1]->SetWorldLocation((Float+FVector(0,0,1.4))*100);
        for (int32 K=0;K<2;++K)
        {
            const FVector A=K ? Mid : Stern, B=K ? Float : Mid;
            UStaticMeshComponent* Cable=GearParts[4+2*I+K].Get();
            Cable->SetWorldLocationAndRotation((A+B)*50,(B-A).Rotation());
            Cable->SetWorldScale3D(FVector((B-A).Size(),.07,.07));
        }
    }
}

void AHarborController::PresentVoyage()
{
    const FRotator RotationHull(0,Sim.yaw/Harbor::Rad,0);
    const FRotator Body(Sim.pitch/Harbor::Rad,Sim.yaw/Harbor::Rad,Sim.roll/Harbor::Rad);
    const FVector Origin(Sim.x,Sim.y,0);
    const FVector Deck=Origin+FVector(0,0,Sim.heave);
    const bool bRoom=InBridge();
    const bool bBridge=(ViewIndex==2 || bRoom) && !bOperator;
    const bool bAboard=bGunner || bBridge || bOperator;
    const double Rel=bGunner ? Sim.aim/Harbor::Rad : (bOperator ? 180. : 0.)+LookDegrees+LookPad;
    const FRotator RotationView(0,RotationHull.Yaw+LookDegrees+LookPad,0);
    const bool bWalk=bDeckWalk && !bGunner && !bChart;
    const FVector Eye=bWalk ? Deck+Body.RotateVector(FVector(DeckX,DeckY,4.35)) :
        bGunner ? Deck+Body.RotateVector(FVector(11.52,0,5.3)) :
        bRoom ? Deck+Body.RotateVector(FVector(6.45,0,5.6)) :
        bBridge ? Deck+Body.RotateVector(FVector(8.55,0,5.63)) :
        bOperator ? Deck+Body.RotateVector(FVector(-13,0,9.5)) :
        Origin+FVector(0,0,.5*Sim.heave)+RotationView.RotateVector(FVector(-58,-9,16));
    // On-board views follow the hull. The chase camera keeps half of the motion.
    const double K=bAboard || bWalk ? 1.0 : .5;
    const double RelView=bWalk ? DeckYaw/Harbor::Rad : Rel;
    const double C=FMath::Cos(RelView*Harbor::Rad), S=FMath::Sin(RelView*Harbor::Rad);
    const double Tilt=K*(Sim.pitch*C-Sim.roll*S)/Harbor::Rad, Bank=K*(Sim.roll*C+Sim.pitch*S)/Harbor::Rad;
    // Engine load and sea state are felt as a slight vibration in the bridge room.
    const double Shake=bRoom ? (.07*(FMath::Abs(Sim.port)+FMath::Abs(Sim.stbd))*FMath::Sin(Sim.time*41)+.035*Sim.sea*FMath::Sin(Sim.time*7.3)) : 0.;
    const FRotator Sight((bWalk ? -3. : bGunner ? -.8 : bOperator ? -11.5 : bRoom ? -8./Magnification : (bBridge ? -4. : -10.)/Magnification)+Tilt+Shake,
                          RotationHull.Yaw+RelView,Bank);
    const double HalfFOV=(bRoom ? 45. : bBridge ? 39. : 32.5)*Harbor::Rad;
    const double FOV=2.0*FMath::Atan(FMath::Tan(HalfFOV)/Magnification)/Harbor::Rad;
    Camera207->GetCameraComponent()->SetFieldOfView(bGunner ? 49.f : float(FOV));
    Camera207->SetActorLocationAndRotation(Eye*100,Sight);
    for (int32 I=0;I<Floats.Num();++I)
        Floats[I]->SetVisibility(!Sim.coastalMode && Harbor::afloat(Sim,I/3));
    PresentWeather();
    PresentGear();
    PresentWorld();
    PresentBridgeRoom();
    UpdateCoastalScene();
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
