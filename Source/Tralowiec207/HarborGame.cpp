#include "HarborGame.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    // Geometry and simulation stay in metres. Only renderer transforms use cm.
    FVector Cm(FVector M) { return M*100.0; }
    const FColor Steel(88,109,119), Tar(31,43,51), Amber(255,176,53);
}

AHarborGameMode::AHarborGameMode()
{
    PlayerControllerClass = AHarborController::StaticClass();
    HUDClass = AHarborHUD::StaticClass();
    DefaultPawnClass = nullptr;
    bStartPlayersAsSpectators = true;
}

void AHarborGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    GetWorld()->SpawnActor<APlayerStart>(FVector(0,0,5000),FRotator::ZeroRotator);
}

AHarborController::AHarborController()
{
    bAutoManageActiveCameraTarget = false;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxRef(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatRef(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UnitBox = BoxRef.Object;
    BasePaint = MatRef.Object;
}

UMaterialInterface* AHarborController::Paint(FColor Tint)
{
    const uint32 Key = Tint.ToPackedARGB();
    if (const auto* Hit = Paints.Find(Key)) return Hit->Get();
    UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BasePaint, this);
    if (!Mat) return BasePaint.Get();
    Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Tint));
    Paints.Add(Key,Mat);
    return Mat;
}

UStaticMeshComponent* AHarborController::Block(FVector At, FVector Size, FColor Tint,AActor* Parent)
{
    if (!Parent) Parent=Stage.Get();
    UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Parent);
    C->SetupAttachment(Parent->GetRootComponent());
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(UnitBox.Get());
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetMaterial(0, Paint(Tint));
    C->SetRelativeLocation(Cm(At));
    C->SetRelativeScale3D(Size); // BasicShapes cube measures 1 m.
    C->RegisterComponent();
    return C;
}

bool AHarborController::BuildVessel(UProceduralMeshComponent* Geometry)
{
    TArray<uint8> Bytes;
    const FString File = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Gardno.ship"));
    if (!FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num()<8) return false;
    FMemoryReader Reader(Bytes,true);
    uint32 Magic=0, Groups=0;
    Reader << Magic << Groups;
    if (Magic!=0x37303250u || Groups==0 || Groups>128) return false;
    for (uint32 G=0; G<Groups; ++G)
    {
        if (Reader.TotalSize()-Reader.Tell()<8) return false;
        uint8 RGBA[4];
        Reader.Serialize(RGBA,4);
        uint32 Count=0;
        Reader << Count;
        if (Count==0 || Count>150000 || Reader.TotalSize()-Reader.Tell()<int64(Count)*18) return false;
        TArray<FVector> P, N, TurretP, TurretN;
        TArray<int32> TurretI;
        TArray<int32> I;
        P.Reserve(3*Count);
        N.Reserve(3*Count);
        I.Reserve(3*Count);
        for (uint32 T=0; T<Count; ++T)
        {
            const int32 Base=P.Num();
            for (int32 J=0; J<3; ++J)
            {
                int16 X=0,Y=0,Z=0;
                Reader << X << Y << Z;
                // Blender +Y port -> Unreal +Y starboard. Mirroring changes winding.
                I.Add(P.Add(FVector(0.1*X,-0.1*Y,0.1*Z)));
            }
            const FVector Normal = FVector::CrossProduct(P[Base+2]-P[Base],P[Base+1]-P[Base]).GetSafeNormal();
            // Isolate only the movable portion of the existing Blender mesh.
            bool bMoving=true;
            for (int32 J=Base; J<Base+3; ++J)
                bMoving &= P[J].X>1030 && P[J].X<1470 && FMath::Abs(P[J].Y)<110 && P[J].Z>=235;
            if (bMoving)
            {
                for (int32 J=Base; J<Base+3; ++J)
                {
                    TurretI.Add(TurretP.Add(P[J]-FVector(1152,0,0)));
                    TurretN.Add(Normal);
                }
                P.SetNum(Base,EAllowShrinking::No);
                I.SetNum(Base,EAllowShrinking::No);
            }
            else { N.Add(Normal); N.Add(Normal); N.Add(Normal); }
        }
        UMaterialInterface* Material=Paint(FColor(RGBA[0],RGBA[1],RGBA[2]));
        auto AddPart=[&](UProceduralMeshComponent* Part,const TArray<FVector>& Pos,
                         const TArray<int32>& Ind,const TArray<FVector>& Normals)
        {
            if (Ind.IsEmpty()) return;
            int32 Slot=Part->GetNumSections();
            Part->CreateMeshSection(Slot,Pos,Ind,Normals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            Part->SetMaterial(Slot,Material);
        };
        AddPart(Geometry,P,I,N);
        AddPart(Mount.Get(),TurretP,TurretI,TurretN);
    }
    return !Reader.IsError() && Reader.Tell()==Reader.TotalSize();
}

void AHarborController::SetupPort()
{
    UWorld* W = GetWorld();
    Stage = W->SpawnActor<AActor>();
    USceneComponent* Root = NewObject<USceneComponent>(Stage.Get());
    Stage->SetRootComponent(Root);
    Root->RegisterComponent();

    auto AddSun = [W](FRotator Angle, float Brightness, FLinearColor Tint)
    {
        ADirectionalLight* Sun = W->SpawnActor<ADirectionalLight>();
        ULightComponent* Light = Sun->GetLightComponent();
        Light->SetMobility(EComponentMobility::Movable);
        Sun->SetActorRotation(Angle);
        Light->SetIntensity(Brightness);
        Light->SetLightColor(Tint);
    };
    AddSun(FRotator(-46,133,0),4.3f,FLinearColor(1.0f,.906f,.778f));
    AddSun(FRotator(-28,-37,0),1.85f,FLinearColor(.62f,.80f,1.0f));
    Block({0,0,-.55},{800,800,1.1},FColor(27,87,108));
    Block({0,16.3,.5},{235,32,1.6},FColor(114,123,128));
    Block({0,.16,.51},{235,.32,1.20},Tar);
    Block({0,1.65,1.307},{45,.12,.014},Amber);
    Block({0,1.94,1.31},{.18,3,.02},FColor::White);
    for (int32 J=-22; J<=22; ++J)
    {
        const double X=5.0*J;
        Block({X,.17,.9},{.69,.34,.92},Tar);
        Block({X,.36,1.33},{2.4,.28,.09},J%2==0?Amber:Tar);
        Block({X,7.5,1.312},{.023,14,.018},Steel);
        if (J%2==0) Block({X,5.1,1.315},{4.0,.13,.025},FColor::White);
    }
    for (double Sign : {-1.0,1.0})
    {
        const double X=Sign*Harbor::Bollard;
        Block({X,Harbor::PierY,1.56},{.45,.42,.55},Tar);
        Block({X,Harbor::PierY,1.87},{.70,.55,.16},Amber);
        Block({Sign*22.5,2.4,1.32},{.21,4.0,.028},Amber);
        // Two crew stand next to the bollards. No collision or pathfinding.
        Block({X+.77,1.48,1.72},{.31,.27,.85},Tar);
        Block({X+.77,1.48,2.42},{.47,.33,.64},FColor(227,83,34));
        Block({X+.77,1.48,2.92},{.29,.29,.32},Amber);
        Lines.Add(Block({0,0,0},{1,.062,.062},FColor(244,215,154)));
    }
    for (int32 I=-4; I<=4; ++I)
    {
        Block({23.0*I,18.0,4.24},{19,10,5.9},I%2==0?Steel:FColor(108,75,64));
        Block({23.0*I,18.0,7.3},{19.5,10.5,.25},Tar);
        Block({23.0*I,12.86,3.55},{6,.33,4.45},Tar);
    }
    Vessel=W->SpawnActor<AActor>();
    UProceduralMeshComponent* Geo=NewObject<UProceduralMeshComponent>(Vessel.Get());
    Vessel->SetRootComponent(Geo);
    Geo->SetMobility(EComponentMobility::Movable);
    Geo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Geo->RegisterComponent();
    Mount=NewObject<UProceduralMeshComponent>(Vessel.Get());
    Mount->SetupAttachment(Geo);
    Mount->SetRelativeLocation(FVector(1152,0,0));
    Mount->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mount->RegisterComponent();
    bShipReady=BuildVessel(Geo);
    bRegionReady=BuildRegion();
    if (!bRegionReady) UE_LOG(LogTemp,Error,TEXT("Missing or invalid Swina.map3 / Swina.nav"));
    if (!bShipReady)
    {
        Geo->ClearAllMeshSections();
        UE_LOG(LogTemp, Error, TEXT("Cannot load Content/Data/Gardno.ship"));
    }
    Camera207=W->SpawnActor<ACameraActor>();
    Camera207->GetCameraComponent()->bConstrainAspectRatio=false;
    Camera207->GetCameraComponent()->SetFieldOfView(67.0f);
    SetViewTarget(Camera207.Get());
}

void AHarborController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    SetInputMode(FInputModeGameOnly());
    SetupPort();
    Present();
}

void AHarborController::StartAttempt(bool bShowDemo,int32 Preset)
{
    if (Preset && !bRegionReady) return;
    Sim=Harbor::State{};
    bPausedSim=false;
    bMenu=false;
    bDemo=bShowDemo;
    if (bWind && !bDemo) { Sim.wind=4.0; Sim.currentX=.065; }
    Carry=0;
    ViewIndex=Preset ? 1 : 0;
    if (Preset) Harbor::embark(Sim,Preset);
    bChart=false;
    bGunner=Preset==4;
    Radio=0;
    RadioUntil=-1;
    TimeFactor=1;
    Magnification=1;
    LookDegrees=0;
    RadarRange=750;
}

void AHarborController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!IsLocalController() || !Camera207) return;
    auto Pressed=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    int32 Preset=0;
    if (bMenu)
    {
        const FKey Locations[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
        for (int32 J=0;J<7;++J) if (Pressed(Locations[J])) Preset=J+1;
        if (Pressed(EKeys::F)) Preset=1;
    }
    if (Preset) StartAttempt(false,Preset);
    else if (Pressed(EKeys::M)) { bMenu=true; bPausedSim=false; Sim=Harbor::State{}; }
    else if (Pressed(EKeys::T)) StartAttempt(true);
    else if (Pressed(EKeys::R) || (Pressed(EKeys::Enter) && (bMenu || Sim.phase>=Harbor::Berth))) StartAttempt(false,Sim.voyage);
    else if (bMenu && Pressed(EKeys::N)) bWind=!bWind;
    else if (!bMenu && Sim.phase<Harbor::Berth && Pressed(EKeys::P)) bPausedSim=!bPausedSim;
    if (!bMenu && !bPausedSim && Pressed(EKeys::V))
    {
        if (Sim.voyage)
        {
            if (!bGunner && !bChart) ViewIndex=ViewIndex==1 ? 2 : 1;
            LookDegrees=0;
            Magnification=1;
            bGunner=false;
            bChart=false;
        }
        else ViewIndex=(ViewIndex+1)%3;
    }
    if (!bMenu && !bPausedSim && Sim.voyage && Sim.phase==Harbor::Sailing)
    {
        if (Pressed(EKeys::Tab)) bChart=!bChart;
        if (!bGunner && !bChart && !Preset)
        {
            if (Pressed(EKeys::U)) LookDegrees=FMath::Max(-180,LookDegrees-30);
            if (Pressed(EKeys::O)) LookDegrees=FMath::Min(180,LookDegrees+30);
            if (Pressed(EKeys::F)) Magnification=Magnification==1 ? 2 : Magnification==2 ? 4 : 1;
            if (Pressed(EKeys::Y)) { LookDegrees=0; Magnification=1; }
        }
        if (Pressed(EKeys::G))
        {
            bGunner=!bGunner;
            bChart=false;
            TimeFactor=1;
            Magnification=1;
            LookDegrees=0;
        }
        if (Pressed(EKeys::H) && !bGunner) TimeFactor=TimeFactor==1 ? 5 : TimeFactor==5 ? 20 : 1;
        if (Pressed(EKeys::B)) RadarRange=RadarRange==750 ? 2000 : RadarRange==2000 ? 300 : 750;
        if (Pressed(EKeys::K)) { Radio=(Radio+1)%3; RadioUntil=-1; }
        if (Pressed(EKeys::I)) RadioUntil=Sim.time+8*TimeFactor;
    }

    if (!bMenu && !bPausedSim && Sim.phase<Harbor::Berth && bShipReady)
    {
        if (!bDemo && Sim.phase==Harbor::Sailing)
        {
            const int32 Both=int32(Pressed(EKeys::W))-int32(Pressed(EKeys::S));
            Harbor::order(Sim,Both+int32(Pressed(EKeys::Q))-int32(Pressed(EKeys::Z)),
                         Both+int32(Pressed(EKeys::E))-int32(Pressed(EKeys::C)));
            if (Pressed(EKeys::X)) Harbor::neutral(Sim);
            const bool bArrows=!Sim.voyage || !bGunner;
            Sim.helm=int32(IsInputKeyDown(EKeys::D) || (bArrows && IsInputKeyDown(EKeys::Right)))-
                     int32(IsInputKeyDown(EKeys::A) || (bArrows && IsInputKeyDown(EKeys::Left)));
            if (!Sim.voyage && Pressed(EKeys::SpaceBar)) Harbor::sendLines(Sim);
        }
        const bool bAim=Sim.voyage && bGunner && !bChart;
        const int32 Traverse=bAim ? int32(IsInputKeyDown(EKeys::Right) || IsInputKeyDown(EKeys::L))
                                   -int32(IsInputKeyDown(EKeys::Left) || IsInputKeyDown(EKeys::J)) : 0;
        const bool bFire=bAim && (IsInputKeyDown(EKeys::SpaceBar) || IsInputKeyDown(EKeys::LeftMouseButton));
        if (bAim && (Pressed(EKeys::SpaceBar) || Pressed(EKeys::LeftMouseButton))) Harbor::shoot(Sim);
        Carry+=FMath::Min(0.25, double(DeltaSeconds))*TimeFactor;
        while (Carry>=Harbor::Dt)
        {
            if (bDemo) Harbor::demoInput(Sim);
            if (Sim.voyage) Harbor::voyageTick(Sim,Region,Traverse,bFire);
            else Harbor::tick(Sim);
            Carry-=Harbor::Dt;
        }
    }
    Present();
}

void AHarborController::Present()
{
    const FVector Origin(Sim.x,Sim.y,0);
    const FRotator Heading(0,Sim.yaw/Harbor::Rad,0);
    Vessel->SetActorLocationAndRotation(Cm(Origin),Heading);
    Stage->SetActorHiddenInGame(Sim.voyage!=0);
    if (Terrain) Terrain->SetActorHiddenInGame(Sim.voyage==0);
    Mount->SetRelativeRotation(FRotator(0,Sim.aim/Harbor::Rad,0));
    if (Sim.voyage) { PresentVoyage(); return; }
    Camera207->GetCameraComponent()->SetFieldOfView(67.f);
    for (int32 I=0; I<2; ++I)
    {
        const bool bBow = I==0;
        const double X = bBow?Harbor::BowX:Harbor::SternX;
        const double Y = bBow?Harbor::BowY:Harbor::SternY;
        const FVector A(Harbor::pointX(Sim,X,Y),Harbor::pointY(Sim,X,Y),bBow?2.45:1.82);
        const FVector B(bBow?Harbor::Bollard:-Harbor::Bollard,Harbor::PierY,1.81);
        UStaticMeshComponent* Rope=Lines[I].Get();
        Rope->SetVisibility(Sim.hauling>0 && Sim.phase!=Harbor::Parted);
        Rope->SetWorldLocationAndRotation(Cm((A+B)*.5),(B-A).Rotation());
        Rope->SetWorldScale3D(FVector((B-A).Size(),.075,.075));
    }
    FVector Eye, Aim;
    if (bMenu)
    {
        Eye=Origin+FVector(27,-37,18);
        Aim=Origin+FVector(0,0,4);
    }
    else if (ViewIndex==0)
    {
        Aim=Origin+FVector(0,1.7,1);
        Eye=Aim+FVector(-20,0,73);
    }
    else if (ViewIndex==1)
    {
        Eye=Origin+Heading.RotateVector(FVector(-45,-15,22));
        Aim=Origin+Heading.RotateVector(FVector(0,2,2));
    }
    else
    {
        Eye=Origin+Heading.RotateVector(FVector(7.7,3.14,5.82));
        Aim=Origin+Heading.RotateVector(FVector(24,6.6,1.4));
    }
    Camera207->SetActorLocationAndRotation(Cm(Eye),(Aim-Eye).Rotation());
}
