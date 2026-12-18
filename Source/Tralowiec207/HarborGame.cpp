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

    UnitBox = BoxRef.Object;

}

UMaterialInterface* AHarborController::Paint(FColor Tint, uint8 Style)
{
    Tint.A=Style;
    const uint32 Key = Tint.ToPackedARGB();
    Tint.A=255;
    if (const auto* Hit = Paints.Find(Key)) return Hit->Get();
    UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BasePaint, this);
    if (!Mat) return BasePaint.Get();
    Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Tint));
    Mat->SetScalarParameterValue(TEXT("TypeID"),float(Style));
    FLinearColor Surface(.67f,.06f,0.f);
    if (Style==1)
    {
        Surface=FLinearColor(.46f,.19f,0);
        if (Tint==FColor(171,186,192) || Tint==FColor(170,135,85)) Surface=FLinearColor(.28f,.65f,0);
        if (Tint==FColor(57,69,75)) Surface=FLinearColor(.81f,.08f,0);
        if (Tint==FColor(26,36,46)) Surface=FLinearColor(.88f,0,0);
    }
    if (Style==2) Surface=FLinearColor(.105f,.48f,0);
    if (Style==4) Surface=FLinearColor(.39f,.18f,0);
    if (Style==6) Surface=FLinearColor(.25f,.03f,7.f);
    Mat->SetVectorParameterValue(TEXT("Finish"),Surface);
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
    AddSun(FRotator(-46,133,0),8.5f,FLinearColor(1.f,.965f,.92f));
    AddSun(FRotator(-25,-66,0),0.f,FLinearColor(.62f,.77f,1.f));      // moon
    BuildBaltic();
    BuildOcean();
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

        Lines.Add(Block({0,0,0},{1,.062,.062},FColor(244,215,154)));
    }
    for (double X : {-4.0,4.0})                 // bollards of the two springs
    {
        Block({X,Harbor::PierY,1.56},{.45,.42,.55},Tar);
        Block({X,Harbor::PierY,1.87},{.70,.55,.16},Amber);
    }
    for (int32 I=-4; I<=4; ++I)
    {
        const FColor Warehouse=I%2==0?Steel:FColor(108,75,64);
        Block({23.0*I,18.0,4.24},{19,10,5.9},Warehouse)->SetMaterial(0,Paint(Warehouse,4));
        Block({23.0*I,18.0,7.3},{19.5,10.5,.25},Tar);
        Block({23.0*I,12.86,3.55},{6,.33,4.45},Tar);
    }
    Vessel=W->SpawnActor<AActor>();
    USceneComponent* Keel=NewObject<USceneComponent>(Vessel.Get());
    Vessel->SetRootComponent(Keel);
    Keel->SetMobility(EComponentMobility::Movable);
    Keel->RegisterComponent();
    bShipReady=BuildVessel();
    bRegionReady=BuildRegion();
    BuildCrew();
    BuildQuays(Stage.Get(),false);
    if (bRegionReady) BuildQuays(Terrain.Get(),true);
    if (!bRegionReady) UE_LOG(LogTemp,Error,TEXT("Missing or invalid Swina.map3 / Swina.nav"));
    if (!bShipReady) UE_LOG(LogTemp, Error, TEXT("Missing ship meshes in /Game/Baltic/Mesh. See Docs/Model.md"));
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
    if (FParse::Value(FCommandLine::Get(),TEXT("Level="),QualityLevel)) { QualityLevel=FMath::Clamp(QualityLevel,0,3); bAutoQuality=false; }      // for measurements
    ApplyQuality();
    ApplyVideo();
    SelectProfile(ProfileIndex);
    BasePaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_Coast"));
    SetupPort();
    MenuScene();
    Present();
    if (FParse::Param(FCommandLine::Get(),TEXT("BalticReview"))) ReviewIndex=0;
    if (FParse::Param(FCommandLine::Get(),TEXT("CityReview"))) CityShot=0;
    bPerfRun=FParse::Param(FCommandLine::Get(),TEXT("PerfRun"));
    if (FParse::Param(FCommandLine::Get(),TEXT("MenuTest"))) TestFrame=0;
}

void AHarborController::StartAttempt(bool bShowDemo,int32 Preset)
{
    if (Preset && !bRegionReady) return;
    Sim=Harbor::State{};
    Campaign=Harbor::Play{};
    CampaignId=0;
    bHaveCheckpoint=false;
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
    bOrbit=false;
    OrbitTarget=OrbitYaw=0;
    bDemo=bShowDemo;
    if (bWind && !bDemo) { Sim.wind=4.0; Sim.currentX=.065; }
    Carry=0;
    ViewIndex=Preset ? 1 : 0;
    if (Preset) Harbor::embark(Sim,Preset);
    WorldState=Harbor::World{};
    Harbor::initWorld(WorldState,Sim);
    BridgeState=Harbor::Bridge{};
    Harbor::initBridge(BridgeState,Sim);
    bWakeReset=true;
    bDeckWalk=false;
    if (!bDemo) { Sim.sea=MenuWeather; Sim.seaGoal=Sim.sea; Sim.maxSea=Sim.sea; }
    LaunchMission=0;
    LaunchPreset=Preset;
    bOperator=false;
    ResetLook();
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
    if (Preset==1) LookYaw=50;          // the voyage opens with Stawa Młyny beside the ship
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
    GConfig->GetInt(Section,TEXT("RenderScale"),RenderScale,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("FieldAdd"),FieldAdd,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("CameraMotion"),CameraMotion,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("Volume"),Volume,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("MouseRate"),MouseRate,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("MouseInvert"),bMouseInvert,GGameUserSettingsIni);
    MouseRate=FMath::Clamp(MouseRate,20,300);
    RenderScale=RenderScale ? FMath::Clamp(RenderScale,50,100) : 0;
    FieldAdd=FMath::Clamp(FieldAdd,0,25);
    CameraMotion=FMath::Clamp(CameraMotion,0,100);
    Volume=FMath::Clamp(Volume,0,100);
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
    GConfig->SetInt(Section,TEXT("RenderScale"),RenderScale,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("FieldAdd"),FieldAdd,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("CameraMotion"),CameraMotion,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Volume"),Volume,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("MouseRate"),MouseRate,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("MouseInvert"),bMouseInvert,GGameUserSettingsIni);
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
    if (Pressed(EKeys::Gamepad_RightThumbstick)) ResetLook();
    if (!Sim.coastalMode && !bTriggers && Pressed(EKeys::Gamepad_DPad_Left)) { bOperator=!bOperator; bGunner=false; bChart=false; }
    if (!bTriggers && Pressed(EKeys::Gamepad_DPad_Right)) { ViewIndex=ViewIndex==1 ? 2 : 1; bOperator=false; }
    if (bGunner)
    {
        Traverse=FMath::Clamp(Traverse+Look,-1.0,1.0);
        bFire|=IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
        if (Pressed(EKeys::Gamepad_FaceButton_Bottom)) Harbor::shoot(Sim);
    }
    else
    {
        LookPad=FRotator::NormalizeAxis(LookPad+Look*2.f);
        const float Nod=Shape(GetInputAnalogKeyState(EKeys::Gamepad_RightY),PadAxis[1]);
        if (Nod!=0) LookPitch=FMath::Clamp(LookPitch+Nod*1.2,-60.,28.);
    }
}

void AHarborController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!IsLocalController() || !Camera207) return;
    if (bPerfRun) PerfTick(DeltaSeconds);
    if (ReviewIndex>=0) ReviewStep(DeltaSeconds);
    if (CityShot>=0) CityReviewStep(DeltaSeconds);
    if (TestFrame>=0) MenuTestStep();
    const double Aimed=MouseLook(DeltaSeconds);
    if (!bMenu && WasInputKeyJustPressed(EKeys::F11)) bInstruments=!bInstruments;
    if (!bMenu && Sim.voyage && ViewIndex==1 && !bOperator && !bGunner && !bDeckWalk && !bChart && !bPhoto)
    {
        if (WasInputKeyJustPressed(EKeys::F12)) { bOrbit=!bOrbit; OrbitTarget=bOrbit?67.:0.; }
        if (bOrbit && !bPausedSim) OrbitTarget+=5.*DeltaSeconds;
        OrbitYaw=FMath::FixedTurn(OrbitYaw,OrbitTarget,DeltaSeconds*45.);
    }
    auto Pressed=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    if (bPhoto || (!bMenu && Sim.coastalMode && !bPausedSim && Sim.phase==Harbor::Sailing && Pressed(EKeys::J)))
    {
        PhotoStep(DeltaSeconds);
        return;
    }
    if (bMenu && Sim.voyage)                // the town behind the menu lives on, the ship lies still
    {
        Carry+=FMath::Min(.1,double(DeltaSeconds));
        for (;Carry>=Harbor::Dt;Carry-=Harbor::Dt)
        {
            Sim.time+=Harbor::Dt;
            Harbor::worldTick(WorldState,Sim,Region);
        }
    }
    if (MenuStep(DeltaSeconds) || bPausedSim || (bMenu && bAbout)) { Present(); return; }
    if (bMenu && !bControlsPage && !bCalibrate)
    {
        if (Pressed(EKeys::O)) { bAbout=true; return; }
        if (Pressed(EKeys::A)) { OpenMenu(MenuCampaign); return; }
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
        ApplyVideo();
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
    else if (Pressed(EKeys::M) || (!bMenu && Sim.phase>=Harbor::Berth && (Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_FaceButton_Right))))
    {
        LeaveToMenu();
    }
    else if (Pressed(EKeys::T)) StartAttempt(true);
    else if (!bMenu && (Pressed(EKeys::R) || (bPausedSim && Pressed(EKeys::Gamepad_FaceButton_Top)) ||
             (Sim.phase>=Harbor::Berth && Pressed(EKeys::Gamepad_FaceButton_Bottom)) || (Pressed(EKeys::Enter) && Sim.phase>=Harbor::Berth)))
    {
        RestartAttempt();
    }
    else if (bMenu && Pressed(EKeys::R)) StartAttempt(false,0);
    else if (bMenu && Pressed(EKeys::N)) bWind=!bWind;
    else if (!bMenu && Sim.phase<Harbor::Berth && (Pressed(EKeys::P) || Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_Special_Right) ||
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
            ResetLook();
            Magnification=1;
            bGunner=false;
            bChart=false;
            bOperator=false;
        }
        else ViewIndex=(ViewIndex+1)%4;
    }
    if (!bMenu && !bPausedSim && Sim.voyage && Sim.phase==Harbor::Sailing)
    {
        if (Pressed(EKeys::Tab)) bChart=!bChart;
        if (!bGunner && !bChart && !Preset)
        {
            if (Pressed(EKeys::U)) LookDegrees=FMath::Max(-180,LookDegrees-30);
            if (Pressed(EKeys::O)) LookDegrees=FMath::Min(180,LookDegrees+30);
            if (Pressed(EKeys::F)) Magnification=Magnification==1 ? 2 : Magnification==2 ? 4 : 1;
            if (Pressed(EKeys::Y)) { ResetLook(); Magnification=1; }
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
        if (Pressed(EKeys::Seven)) { bDeckWalk=!bDeckWalk; DeckX=-15.4; DeckY=0; DeckYaw=0; bGunner=false; bOperator=false; bChart=false; Magnification=1; ResetLook(); }
        if (bDeckWalk && Pressed(EKeys::Y)) { DeckYaw=0; LookPitch=0; }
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
        Traverse=FMath::Clamp(Traverse+Aimed,-1.,1.);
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
    if (Mount) Mount->SetRelativeRotation(FRotator(0,Sim.aim/Harbor::Rad,0));
    PresentShip();
    if (Sim.voyage)
    {
        PresentVoyage();
        PresentCrew();
        auto* Lens=Camera207->GetCameraComponent();
        if (FieldAdd && Magnification==1 && !bGunner) Lens->SetFieldOfView(Lens->FieldOfView+FieldAdd);
        UpdateBaltic();
        CoastalAudio();
        return;
    }
    CoastalAudio();
    Camera207->GetCameraComponent()->SetFieldOfView(67.f);
    for (int32 I=0; I<2; ++I)
    {
        const bool bBow = I==0;
        const double X = bBow?Harbor::BowX:Harbor::SternX;
        const double Y = bBow?Harbor::BowY:Harbor::SternY;
        const FVector A(Harbor::pointX(Sim,X,Y),Harbor::pointY(Sim,X,Y),bBow?2.45:1.82);
        const FVector B(bBow?Harbor::Bollard:-Harbor::Bollard,Harbor::PierY,1.81);
        UStaticMeshComponent* Rope=Lines[I].Get();
        Rope->SetVisibility(CrewGroups.IsEmpty() && Sim.hauling>0 && Sim.phase!=Harbor::Parted);
        Rope->SetWorldLocationAndRotation(Cm((A+B)*.5),(B-A).Rotation());
        Rope->SetWorldScale3D(FVector((B-A).Size(),.075,.075));
    }
    FVector Eye, Aim;
    if (bMenu)
    {
        Camera207->GetCameraComponent()->SetFieldOfView(56.f);
        const double Phase=GetWorld()->GetTimeSeconds()*.067;
        Eye=Origin+FVector(34+2*FMath::Sin(Phase),-49,6.65+.56*FMath::Cos(Phase));
        Aim=Origin+FVector(8.7,5.1,4.25);
    }
    else if (ViewIndex==0)
    {
        Aim=Origin+FVector(0,1.7,1);
        Eye=Aim+FVector(-20,0,73);
    }
    else if (ViewIndex==3)
    {
        // From the quay, over the shoulder of the party at the head rope.
        Eye=FVector(23.5,5.6,3.6);
        Aim=FVector(FMath::Clamp(Sim.x+9,2.,14.),Sim.y+2,2.2);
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
    if (CityShot>=0) { Eye=ReviewEye; Aim=ReviewAt; Camera207->GetCameraComponent()->SetFieldOfView(ReviewFov); }
    Camera207->SetActorLocationAndRotation(Cm(Eye),(Aim-Eye).Rotation());
    PresentCrew();
    UpdateBaltic();
}
