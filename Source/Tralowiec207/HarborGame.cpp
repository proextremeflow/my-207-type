#include "HarborGame.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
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
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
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

    auto AddSun = [W,this](FRotator Angle, float Brightness, FLinearColor Tint)
    {
        ADirectionalLight* Sun = W->SpawnActor<ADirectionalLight>();
        ULightComponent* Light = Sun->GetLightComponent();
        Suns.Add(Light);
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
    LoadSettings();
    ApplyQuality();
    SelectProfile(ProfileIndex);
    SetupPort();
    Present();
    bPerfRun=FParse::Param(FCommandLine::Get(),TEXT("PerfRun"));
}

void AHarborController::StartAttempt(bool bShowDemo,int32 Preset)
{
    if (Preset && !bRegionReady) return;
    Sim=Harbor::State{};
    Campaign=Harbor::Play{};
    CampaignId=0;
    bHaveCheckpoint=false;
    bCampaignMenu=false;
    bAbout=false;
    bClean=false;
    NextAutoSave=60;
    NextGull=0;
    NextGlint=0;
    SaveNotice.Reset();
    BeachUpdate=-1;
    ShownClear=0;
    BlastTime=-100;
    bPausedSim=false;
    bMenu=false;
    bDemo=bShowDemo;
    if (bWind && !bDemo) { Sim.wind=4.0; Sim.currentX=.065; }
    Carry=0;
    ViewIndex=Preset ? 1 : 0;
    if (Preset) Harbor::embark(Sim,Preset);
    WorldState=Harbor::World{};
    Harbor::initWorld(WorldState,Sim);
    BridgeState=Harbor::Bridge{};
    Harbor::initBridge(BridgeState,Sim);
    bDeckWalk=false;
    if (!bDemo) { Sim.sea=MenuWeather; Sim.seaGoal=Sim.sea; Sim.maxSea=Sim.sea; }
    LaunchMission=0;
    LaunchPreset=Preset;
    bOperator=false;
    LookPad=0.f;
    bControlsPage=false;
    bCalibrate=false;
    bChart=false;
    bGunner=Preset==4;
    Radio=0;
    RadioUntil=-1;
    TimeFactor=1;
    Magnification=1;
    LookDegrees=0;
    RadarRange=750;
}

void AHarborController::StartMission(int32 Mission,int32 Preset)
{
    if (!bRegionReady) return;
    StartAttempt(false,1);
    Sim=Harbor::State{};
    Harbor::startMission(Sim,Mission,Preset,MenuWeather,MenuTargets);
    WorldState=Harbor::World{};
    Harbor::initWorld(WorldState,Sim);
    BridgeState=Harbor::Bridge{};
    Harbor::initBridge(BridgeState,Sim);
    LaunchMission=Mission;
    LaunchPreset=Preset;
    bGunner=false;
    ViewIndex=1;
}

float AHarborController::Shape(float Value,const FHarborPadAxis& Axis) const
{
    const float A=FMath::Abs(Value);
    if (A<Axis.Dead) return 0.f;
    const float K=FMath::Clamp((A-Axis.Dead)/(1.f-Axis.Dead)*Axis.Gain,0.f,1.f);
    return (Value<0 ? -K : K)*(Axis.bInvert ? -1.f : 1.f);
}

void AHarborController::LoadSettings()
{
    const TCHAR* Section=TEXT("/Script/Tralowiec207.Settings");
    bAutoQuality=!GConfig->GetInt(Section,TEXT("Quality"),QualityLevel,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("AutoQuality"),bAutoQuality,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("PlayerIndex"),ProfileIndex,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("EnglishVTS"),bEnglishRadio,GGameUserSettingsIni);
    QualityLevel=FMath::Clamp(QualityLevel,0,3);
    for (int32 I=0;I<2;++I)
    {
        GConfig->GetFloat(Section,*FString::Printf(TEXT("PadDead%d"),I),PadAxis[I].Dead,GGameUserSettingsIni);
        GConfig->GetFloat(Section,*FString::Printf(TEXT("PadGain%d"),I),PadAxis[I].Gain,GGameUserSettingsIni);
        GConfig->GetBool(Section,*FString::Printf(TEXT("PadInvert%d"),I),PadAxis[I].bInvert,GGameUserSettingsIni);
        PadAxis[I].Dead=FMath::Clamp(PadAxis[I].Dead,0.f,.4f);
        PadAxis[I].Gain=FMath::Clamp(PadAxis[I].Gain,.5f,2.f);
    }
}

void AHarborController::SaveSettings() const
{
    const TCHAR* Section=TEXT("/Script/Tralowiec207.Settings");
    GConfig->SetInt(Section,TEXT("Quality"),QualityLevel,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("AutoQuality"),bAutoQuality,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("PlayerIndex"),ProfileIndex,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("EnglishVTS"),bEnglishRadio,GGameUserSettingsIni);
    for (int32 I=0;I<2;++I)
    {
        GConfig->SetFloat(Section,*FString::Printf(TEXT("PadDead%d"),I),PadAxis[I].Dead,GGameUserSettingsIni);
        GConfig->SetFloat(Section,*FString::Printf(TEXT("PadGain%d"),I),PadAxis[I].Gain,GGameUserSettingsIni);
        GConfig->SetBool(Section,*FString::Printf(TEXT("PadInvert%d"),I),PadAxis[I].bInvert,GGameUserSettingsIni);
    }
    GConfig->Flush(false,GGameUserSettingsIni);
}

// Weather keys work in the docking basin and on a voyage. Mission 2 drives its own ramp.
void AHarborController::HandleWeatherKeys()
{
    auto Pressed=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    const bool bLT=IsInputKeyDown(EKeys::Gamepad_LeftTrigger), bRT=IsInputKeyDown(EKeys::Gamepad_RightTrigger);
    const int32 Level=int32(Pressed(EKeys::Equals) || (bLT && Pressed(EKeys::Gamepad_DPad_Right)))
                     -int32(Pressed(EKeys::Hyphen) || (bLT && Pressed(EKeys::Gamepad_DPad_Left)));
    if (Level && Sim.rampTime<=0) Harbor::setWeather(Sim,Sim.seaGoal+Level);
    const int32 Turn=int32(Pressed(EKeys::Period) || (bRT && Pressed(EKeys::Gamepad_DPad_Right)))
                    -int32(Pressed(EKeys::Comma) || (bRT && Pressed(EKeys::Gamepad_DPad_Left)));
    if (Turn) Harbor::setWind(Sim,Sim.windGoal+Turn*15*Harbor::Rad);
    if (Pressed(EKeys::Zero)) { Sim.randomWeather=Sim.randomWeather ? 0 : 1; Sim.nextWeather=Sim.time+5; }
    // 0.4: time of day and sea fog, same model as the browser panel.
    const int32 Hours=int32(Pressed(EKeys::PageUp))-int32(Pressed(EKeys::PageDown));
    if (Hours) Harbor::setClock(Sim,Sim.clock+30.0*Hours);
    if (Pressed(EKeys::Home)) Sim.clockRun=Sim.clockRun ? 0 : 1;
    if (Pressed(EKeys::End)) Harbor::setFog(Sim,Sim.fog>=.99 ? 0.0 : Sim.fog+.25);
    if (Pressed(EKeys::Insert)) Harbor::setSeason(Sim,(Harbor::seasonOf(Sim)+1)%4);
}

// Standard gamepad layout. Keyboard input keeps priority when both are used.
void AHarborController::ReadGamepad(double& Traverse,bool& bFire)
{
    auto Pressed=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    PadRaw[0]=GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    PadRaw[1]=GetInputAnalogKeyState(EKeys::Gamepad_RightX);
    const float Helm=Shape(PadRaw[0],PadAxis[0]);
    const float Look=Shape(PadRaw[1],PadAxis[1]);
    if (Sim.phase!=Harbor::Sailing || bDemo) return;
    if (Helm!=0.f && Sim.helm==0.0) Sim.helm=Helm;
    const bool bLB=IsInputKeyDown(EKeys::Gamepad_LeftShoulder), bRB=IsInputKeyDown(EKeys::Gamepad_RightShoulder);
    const bool bTriggers=IsInputKeyDown(EKeys::Gamepad_LeftTrigger) || IsInputKeyDown(EKeys::Gamepad_RightTrigger);
    const int32 Step=int32(Pressed(EKeys::Gamepad_DPad_Up))-int32(Pressed(EKeys::Gamepad_DPad_Down));
    if (Step) Harbor::order(Sim,bRB && !bLB ? 0 : Step,bLB && !bRB ? 0 : Step);
    if (Pressed(EKeys::Gamepad_FaceButton_Right)) Harbor::neutral(Sim);
    if (!Sim.voyage)
    {
        if (Pressed(EKeys::Gamepad_FaceButton_Bottom)) Harbor::sendLines(Sim);
        return;
    }
    if (Pressed(EKeys::Gamepad_FaceButton_Left))
    {
        if (Sim.mission==7) Harbor::dropObject(Campaign,Sim);
        else Harbor::toggleGear(Sim);
    }
    if (!Sim.coastalMode && Pressed(EKeys::Gamepad_FaceButton_Top)) { bGunner=!bGunner; bChart=false; bOperator=false; TimeFactor=1; Magnification=1; LookDegrees=0; }
    if (Pressed(EKeys::Gamepad_Special_Left)) bChart=!bChart;
    if (Pressed(EKeys::Gamepad_LeftThumbstick)) Magnification=Magnification==1 ? 2 : Magnification==2 ? 4 : 1;
    if (Pressed(EKeys::Gamepad_RightThumbstick)) { LookDegrees=0; LookPad=0.f; }
    if (!Sim.coastalMode && !bTriggers && Pressed(EKeys::Gamepad_DPad_Left)) { bOperator=!bOperator; bGunner=false; bChart=false; }
    if (!bTriggers && Pressed(EKeys::Gamepad_DPad_Right)) { ViewIndex=ViewIndex==1 ? 2 : 1; bOperator=false; }
    if (bGunner)
    {
        Traverse=FMath::Clamp(Traverse+Look,-1.0,1.0);
        bFire|=IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
        if (Pressed(EKeys::Gamepad_FaceButton_Bottom)) Harbor::shoot(Sim);
    }
    else LookPad=FMath::Clamp(LookPad+Look*2.f,-180.f,180.f);
}

void AHarborController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!IsLocalController() || !Camera207) return;
    if (bPerfRun) PerfTick(DeltaSeconds);
    auto Pressed=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    if (bPhoto || (Sim.coastalMode && !bPausedSim && Sim.phase==Harbor::Sailing && Pressed(EKeys::J)))
    {
        PhotoStep(DeltaSeconds);
        return;
    }
    if (bMenu && bAbout)
    {
        if (Pressed(EKeys::O) || Pressed(EKeys::M) || Pressed(EKeys::Enter) || Pressed(EKeys::Escape)) bAbout=false;
        return;
    }
    if (bMenu && bCampaignMenu)
    {
        if (Pressed(EKeys::M) || Pressed(EKeys::A) || Pressed(EKeys::Escape)) bCampaignMenu=false;
        const int32 Step=int32(Pressed(EKeys::Down))-int32(Pressed(EKeys::Up));
        SelectedCampaign=1+(SelectedCampaign-1+Step+Harbor::Missions)%Harbor::Missions;
        if (Pressed(EKeys::Enter)) { StartCampaign(SelectedCampaign); Present(); }
        return;
    }
    if (bMenu && (bControlsPage || bCalibrate) && Pressed(EKeys::Escape))
    {
        bControlsPage=bCalibrate=false;
        return;
    }
    if (bMenu && !bControlsPage && !bCalibrate)
    {
        if (Pressed(EKeys::O)) { bAbout=true; return; }
        if (Pressed(EKeys::A)) { bCampaignMenu=true; return; }
        if (Pressed(EKeys::Tab)) SelectProfile(ProfileIndex%3+1);
        if (Pressed(EKeys::L) || Pressed(EKeys::U))
        {
            LoadVoyage(Pressed(EKeys::U)); Present(); return;
        }
        if (Pressed(EKeys::P) || Pressed(EKeys::H))
        {
            StartCampaign(Pressed(EKeys::P) ? Harbor::Postcard : Harbor::NightReturn);
            Present(); return;
        }
        if (Pressed(EKeys::Escape)) { FPlatformMisc::RequestExit(false); return; }
    }
    if (!bMenu && !bDemo && Sim.phase<Harbor::Berth)
    {
        if (Pressed(EKeys::F9)) SaveVoyage(false);
        if (Sim.coastalMode && Pressed(EKeys::L)) { bEnglishRadio=!bEnglishRadio; SaveSettings(); }
    }
    if (!SaveNotice.IsEmpty() && !bMenu && Sim.time>NoticeUntil) SaveNotice.Reset();
    int32 Preset=0;
    int32 Mission=0;
    if (Pressed(EKeys::F8))
    {
        const bool bWasAuto=bAutoQuality;
        bAutoQuality=!bWasAuto && QualityLevel==3;
        QualityLevel=bWasAuto ? 0 : (QualityLevel+1)%4;
        ApplyQuality();
        SaveSettings();
    }
    if (bMenu)
    {
        const bool bShift=IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
        const FKey Locations[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
        for (int32 J=0;J<7;++J) if (Pressed(Locations[J])) { if (bShift) { Mission=6; LaunchPreset=J+1; } else Preset=J+1; }
        if (Pressed(EKeys::F)) Preset=1;
        const FKey Missions[]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6};
        for (int32 J=0;J<6;++J) if (Pressed(Missions[J])) { Mission=J+1; if (J==5) LaunchPreset=7; }
        if (Pressed(EKeys::Gamepad_Special_Right)) { Mission=FMath::Max(1,LaunchMission); if (Mission==6 && !LaunchPreset) LaunchPreset=7; }
        MenuWeather=FMath::Clamp(MenuWeather+int32(Pressed(EKeys::Equals))-int32(Pressed(EKeys::Hyphen)),0,10);
        MenuTargets=FMath::Clamp(MenuTargets+int32(Pressed(EKeys::RightBracket))-int32(Pressed(EKeys::LeftBracket)),0,Harbor::MaxTargets);
        if (Pressed(EKeys::C)) { bControlsPage=!bControlsPage; bCalibrate=false; }
        if (Pressed(EKeys::F10)) { bCalibrate=!bCalibrate; bControlsPage=false; }
        if (bCalibrate)
        {
            PadRaw[0]=GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
            PadRaw[1]=GetInputAnalogKeyState(EKeys::Gamepad_RightX);
            if (Pressed(EKeys::Tab)) CalibrateAxis=1-CalibrateAxis;
            FHarborPadAxis& Axis=PadAxis[CalibrateAxis];
            const float Dead=.01f*(int32(Pressed(EKeys::Right))-int32(Pressed(EKeys::Left)));
            const float Gain=.05f*(int32(Pressed(EKeys::Up))-int32(Pressed(EKeys::Down)));
            const bool bFlip=Pressed(EKeys::I);
            if (Dead!=0.f || Gain!=0.f || bFlip)
            {
                Axis.Dead=FMath::Clamp(Axis.Dead+Dead,0.f,.4f);
                Axis.Gain=FMath::Clamp(Axis.Gain+Gain,.5f,2.f);
                if (bFlip) Axis.bInvert=!Axis.bInvert;
                SaveSettings();
            }
        }
    }
    if (Mission) StartMission(Mission,Mission==6 ? LaunchPreset : 0);
    else if (Preset) StartAttempt(false,Preset);
    else if (Pressed(EKeys::M))
    {
        if (!bMenu && !bDemo && Sim.phase<Harbor::Berth) SaveVoyage(true);
        bMenu=true; bPausedSim=false; bControlsPage=bCalibrate=false; Sim=Harbor::State{};
        CampaignId=0;
    }
    else if (Pressed(EKeys::T)) StartAttempt(true);
    else if (!bMenu && (Pressed(EKeys::R) || (bPausedSim && Pressed(EKeys::Gamepad_FaceButton_Top)) ||
             (Sim.phase>=Harbor::Berth && Pressed(EKeys::Gamepad_FaceButton_Bottom)) || (Pressed(EKeys::Enter) && Sim.phase>=Harbor::Berth)))
    {
        if (CampaignId) StartCampaign(CampaignId);
        else if (LaunchMission) StartMission(LaunchMission,LaunchPreset);
        else StartAttempt(false,Sim.voyage);
    }
    else if (bMenu && (Pressed(EKeys::R) || Pressed(EKeys::Enter))) StartAttempt(false,0);
    else if (bMenu && Pressed(EKeys::N)) bWind=!bWind;
    else if (!bMenu && Sim.phase<Harbor::Berth && (Pressed(EKeys::P) || Pressed(EKeys::Gamepad_Special_Right) ||
             (bPausedSim && Pressed(EKeys::Gamepad_FaceButton_Right)))) bPausedSim=!bPausedSim;
    if (!bMenu && Pressed(EKeys::Nine)) bClean=!bClean;
    if (!bMenu && !bPausedSim && Sim.phase==Harbor::Sailing) HandleWeatherKeys();
    if (!bMenu && !bPausedSim && Sim.phase==Harbor::Sailing && InBridge()) HandleBridgeKeys();
    if (!bMenu && !bPausedSim && Pressed(EKeys::V))
    {
        if (Sim.voyage)
        {
            // Stern, bridge wing, bridge room (4), back to stern.
            if (!bGunner && !bChart) ViewIndex=ViewIndex==1 ? 2 : ViewIndex==2 ? 4 : 1;
            LookDegrees=0;
            LookPad=0.f;
            Magnification=1;
            bGunner=false;
            bChart=false;
            bOperator=false;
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
        if (Pressed(EKeys::N))
        {
            if (Sim.mission==7) Harbor::dropObject(Campaign,Sim);
            else Harbor::toggleGear(Sim);
        }
        if (Sim.gearType==1)
        {
            const int32 Step=int32(Pressed(EKeys::RightBracket))-int32(Pressed(EKeys::LeftBracket));
            if (Step) Harbor::setPower(Sim,Sim.power+Step);
        }
        if (Sim.gearType==2 && Pressed(EKeys::RightBracket)) Harbor::pulse(Sim);
        if (Sim.mission==9 && Pressed(EKeys::Four)) Campaign.smokeOn=Campaign.smokeOn ? 0 : 1;
        if (Sim.mission==8 && Campaign.stage==1)
        {
            if (Pressed(EKeys::One)) Harbor::radioCall(Campaign,Sim,1);
            if (Pressed(EKeys::Two)) Harbor::radioCall(Campaign,Sim,2);
            if (Pressed(EKeys::Three)) Harbor::radioCall(Campaign,Sim,3);
        }
        if (Pressed(EKeys::Seven)) { bDeckWalk=!bDeckWalk; DeckX=-12; DeckY=0; DeckYaw=0; bGunner=false; bOperator=false; bChart=false; Magnification=1; }
        if (bDeckWalk && Pressed(EKeys::Y)) DeckYaw=0;
        if (!Sim.coastalMode && Pressed(EKeys::Eight)) { bOperator=!bOperator; bGunner=false; bChart=false; LookDegrees=0; }
        if (!Sim.coastalMode && Pressed(EKeys::G))
        {
            bOperator=false;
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
            // In the deck walk W/S/A/D move the camera; engines stay on Q/Z/E/C and the gamepad.
            const bool bKeysToShip=!(Sim.voyage && bDeckWalk);
            const int32 Both=bKeysToShip ? int32(Pressed(EKeys::W))-int32(Pressed(EKeys::S)) : 0;
            Harbor::order(Sim,Both+int32(Pressed(EKeys::Q))-int32(Pressed(EKeys::Z)),
                         Both+int32(Pressed(EKeys::E))-int32(Pressed(EKeys::C)));
            if (Pressed(EKeys::X)) Harbor::neutral(Sim);
            const bool bArrows=!Sim.voyage || !bGunner;
            if (bKeysToShip)
                Sim.helm=int32(IsInputKeyDown(EKeys::D) || (bArrows && IsInputKeyDown(EKeys::Right)))-
                         int32(IsInputKeyDown(EKeys::A) || (bArrows && IsInputKeyDown(EKeys::Left)));
            else DeckStep(DeltaSeconds);
            if (!Sim.voyage && Pressed(EKeys::SpaceBar)) Harbor::sendLines(Sim);
        }
        const bool bAim=Sim.voyage && bGunner && !bChart;
        double Traverse=bAim ? int32(IsInputKeyDown(EKeys::Right) || IsInputKeyDown(EKeys::L))
                              -int32(IsInputKeyDown(EKeys::Left) || IsInputKeyDown(EKeys::J)) : 0;
        bool bFire=bAim && (IsInputKeyDown(EKeys::SpaceBar) || IsInputKeyDown(EKeys::LeftMouseButton));
        ReadGamepad(Traverse,bFire);
        if (bAim && (Pressed(EKeys::SpaceBar) || Pressed(EKeys::LeftMouseButton))) Harbor::shoot(Sim);
        Carry+=FMath::Min(0.25, double(DeltaSeconds))*TimeFactor;
        while (Carry>=Harbor::Dt && Sim.phase<Harbor::Berth)
        {
            if (bDemo) Harbor::demoInput(Sim);
            if (Sim.voyage)
            {
                Harbor::voyageTick(Sim,Region,Traverse,bFire);
                Harbor::worldTick(WorldState,Sim,Region);
                Harbor::bridgeTick(BridgeState,Sim,Region);
                if (CampaignId) CampaignStep();
            }
            else Harbor::tick(Sim);
            Carry-=Harbor::Dt;
        }
    }
    if (!bMenu && !bDemo && !bPerfRun && Sim.phase<Harbor::Berth && Sim.time>=NextAutoSave)
    {
        SaveVoyage(true);
        NextAutoSave=Sim.time+60;
    }
    Present();
}

void AHarborController::Present()
{
    const FVector Origin(Sim.x,Sim.y,0);
    const FRotator Heading(0,Sim.yaw/Harbor::Rad,0);
    // Display motion only: heave, pitch (bow up) and roll (starboard down) from the shared model.
    Vessel->SetActorLocationAndRotation(Cm(Origin+FVector(0,0,Sim.heave)),
        FRotator(Sim.pitch/Harbor::Rad,Sim.yaw/Harbor::Rad,Sim.roll/Harbor::Rad));
    Stage->SetActorHiddenInGame(Sim.voyage!=0);
    if (Terrain) Terrain->SetActorHiddenInGame(Sim.voyage==0);
    Mount->SetRelativeRotation(FRotator(0,Sim.aim/Harbor::Rad,0));
    if (Sim.voyage) { PresentVoyage(); CoastalAudio(); return; }
    CoastalAudio();
    if (Suns.Num()>=2)
    {
        Suns[0]->SetWorldRotation(FRotator(-46,133,0));
        Suns[0]->SetIntensity(4.3f);
        Suns[0]->SetLightColor(FLinearColor(1.f,.906f,.778f));
        Suns[1]->SetIntensity(1.85f);
        Suns[1]->SetLightColor(FLinearColor(.62f,.80f,1.f));
    }
    if (FogLayer)
    {
        FogLayer->SetFogDensity(.003f);
        FogLayer->SetStartDistance(9000.f);
        FogLayer->SetFogInscatteringColor(FLinearColor(.45f,.6f,.75f));
    }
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
