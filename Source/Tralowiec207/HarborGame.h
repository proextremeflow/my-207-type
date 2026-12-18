#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "VoyageSave.h"
#include "BridgeSim.h"
#include "HarborGame.generated.h"

class ACameraActor;
class USoundWaveProcedural;
class UAudioComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class ULightComponent;
class UExponentialHeightFogComponent;
class UPointLightComponent;
class UInstancedStaticMeshComponent;
class UTextureRenderTarget2D;
class USkyAtmosphereComponent;
class UVolumetricCloudComponent;
class UPostProcessComponent;

// Gamepad axis calibration, stored in GameUserSettings.ini.
struct FHarborPadAxis
{
    float Dead = .12f;
    float Gain = 1.f;
    bool bInvert = false;
};

// Menu.cpp: one row of the main menu, the pause screen or the settings.
enum EHarborMenu : int32 { MenuHome, MenuPause, MenuFree, MenuMissions, MenuCampaign, MenuSettings };
struct FHarborMenuRow
{
    int32 Id = 0;
    FString Text, Value, Hint;
    FKey Key;
    bool bValue = false;
    static float Top(int32 Page,int32 Index);
};

UCLASS()
class TRALOWIEC207_API AHarborGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHarborGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};

UCLASS()
class TRALOWIEC207_API AHarborController : public APlayerController
{
    GENERATED_BODY()
public:
    AHarborController();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    Harbor::State Sim;
    bool bMenu = true;
    bool bPausedSim = false;
    bool bDemo = false;
    bool bWind = false;
    bool bShipReady = false;
    int32 ViewIndex = 0;
    Harbor::Coast Region;
    bool bRegionReady = false;
    bool bChart = false;
    bool bGunner = false;
    int32 TimeFactor = 1;
    int32 Magnification = 1;
    int32 LookDegrees = 0;
    int32 Radio = 0;
    int32 RadarRange = 750;
    double RadioUntil = -1;
    // 0.3: missions, weather, sweep gear, cameras and settings.
    bool bOperator = false;
    bool bClean = false;
    bool bControlsPage = false;
    bool bCalibrate = false;
    int32 CalibrateAxis = 0;
    int32 QualityLevel = 2;
    int32 MenuWeather = 0;
    int32 MenuTargets = 4;
    int32 LaunchMission = 0;
    int32 LaunchPreset = 0;
    float LookPad = 0.f;
    FHarborPadAxis PadAxis[2];
    float PadRaw[2] = {0.f,0.f};
    float Shape(float Value,const FHarborPadAxis& Axis) const;
    // 0.5: systemic world (seabirds, civilian traffic) shared with the browser, and the deck walk.
    Harbor::World WorldState;
    Harbor::Play Campaign;
    int32 CampaignId=0;
    int32 SelectedCampaign=1;
    int32 ProfileIndex=1;
    int32 ProfileBest[Harbor::NightReturn+1]={};
    bool bAbout=false;
    // Menu and settings, see Menu.cpp.
    int32 MenuPage=MenuHome;
    int32 MenuCursor=1;
    int32 RenderScale=0;        // percent, 0 follows the quality level
    int32 FieldAdd=0;           // degrees added to the voyage cameras
    int32 CameraMotion=100;     // percent of the hull motion passed to the camera
    int32 Volume=100;
    TArray<FHarborMenuRow> MenuRows() const;
    bool bEnglishRadio=false;
    bool bPhoto=false;
    bool bAutoQuality=true;
    float PhotoFov=54.f;
    float PhotoEv=0.f;
    FString SaveNotice;
    FString PortText() const;
    FString CampaignName(int32 Id) const;
    FString CampaignHint() const;
    bool bDeckWalk = false;
    double DeckX = -12.0;
    double DeckY = 0.0;
    double DeckYaw = 0.0;
    // 0.4: scripted performance run started with -PerfRun. See Docs/NativeBuild.md.
    bool bPerfRun = false;
    int32 PerfStage = -1;
    double PerfClock = 0.0;
    bool bPerfShot = false;
    TArray<float> PerfFrames;
    FString PerfReport;
private:
    void StartCampaign(int32 Id);
    void CampaignStep();
    void PhotoStep(float DeltaSeconds);
    void ApplyQuality();
    void ApplyVideo();
    void OpenMenu(int32 Page);
    bool MenuStep(float DeltaSeconds);
    void MenuAccept(int32 Id);
    void MenuAdjust(int32 Id,int32 Step);
    void MenuBack();
    void RestartAttempt();
    void LeaveToMenu();
    FIntPoint MenuHeld=FIntPoint::ZeroValue;
    float MenuRepeat=0;
    FVector2D MenuMouse=FVector2D(-1,-1);
    void MenuTestStep();
    int32 TestFrame=-1;
    int32 TestPassed=0;
    bool bInjecting=false;
    FVector2D TestMouse=FVector2D(-1,-1);
    void SelectProfile(int32 Index);
    void SaveVoyage(bool bAutomatic);
    bool LoadVoyage(bool bAutomatic);
    Harbor::VoyageSave CaptureVoyage() const;
    Harbor::VoyageSave Checkpoint;
    double NextAutoSave=60;
    double NoticeUntil=0;
    bool bHaveCheckpoint=false;
    FVector PhotoOrigin=FVector::ZeroVector;
    FRotator PhotoRotation=FRotator::ZeroRotator;
    void BuildCoastalScene();
    void UpdateCoastalScene();
    void CoastalAudio();
    void PerfTick(float DeltaSeconds);
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BeachPeople;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> BeachProps;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ShoreLamps;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Glints;
    double NextGlint=0;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ShoreFrost;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SmokePuffs;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> TaskMarkers;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SeasonalMeshes;
    TArray<int32> SeasonalSlots;
    TArray<FColor> SeasonalColors;
    int32 PaintedSeason=-1;
    // Greenery.cpp: instanced trees that follow the season and the wind.
    void PlantTree(int32 Kind,FVector At,double Height,double Turn);
    void PresentTrees(int32 Season);
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> TreeGroups;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LeafMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> NeedleMat;
    int32 PeopleCount=-1;
    double BeachUpdate=-1;
    UPROPERTY() TObjectPtr<UAudioComponent> SeaSound;
    UPROPERTY() TObjectPtr<UAudioComponent> GullSound;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> SeaWave;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> GullWave;
    int64 AudioSample=0;
    double NextGull=0;
    uint32 AudioSeed=207;
    void BuildWorld();
    void PresentWorld();
    void DeckStep(float DeltaSeconds);
    void PerfStart(int32 Index);
    void PerfFinish();
    void LoadSettings();
    void SaveSettings() const;
    void StartMission(int32 Mission,int32 Preset);
    void HandleWeatherKeys();
    void ReadGamepad(double& Traverse,bool& bFire);
    void BuildWeather();
    void PresentWeather();
    void PresentGear();
    uint32 ShownClear = 0;
    double BlastTime = -100;
    FVector BlastAt = FVector::ZeroVector;
    // Ocean.cpp: camera-centred surface and the persistent wake map.
    void BuildOcean();
    void PresentOcean();
    UPROPERTY() TObjectPtr<AActor> OceanActor;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> OceanRings;
    UPROPERTY() TArray<TObjectPtr<UTextureRenderTarget2D>> WakeMaps;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WakeMat;
    TArray<FVector2D> WakeLast;
    FVector2D WakeCentre=FVector2D::ZeroVector;
    double WakeTime=0;
    int32 WakeFront=0;
    bool bWakeReset=true;
    // ShipModel.cpp and BridgeScreens.cpp: the vessel, its moving parts and the live displays.
    UMaterialInterface* ShipCoat(FName Slot);
    UStaticMeshComponent* ShipPart(const TCHAR* Name,FVector At,USceneComponent* Parent=nullptr);
    void PresentShip();
    void PaintScreens();
    UPROPERTY() TMap<FName, TObjectPtr<UMaterialInstanceDynamic>> ShipCoats;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HullMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HouseMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CabinMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RadarBar;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Flag;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FlagMat;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CabinParts;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> CabinLamps;
    UPROPERTY() TArray<TObjectPtr<UTextureRenderTarget2D>> ScreenPages;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> ScreenMats;
    UPROPERTY() TObjectPtr<UFont> ScreenFont;
    double FlagYaw=0;
    double NextScreens=0;
    float ShipWet=0;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> TrainingTargets;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GearParts;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Blast;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> FogLayer;
    UPROPERTY() TArray<TObjectPtr<ULightComponent>> Suns;
    UPROPERTY() TObjectPtr<UPointLightComponent> Lighthouse;
    UPROPERTY() TObjectPtr<UPointLightComponent> MillBeacon;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Birds;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CivilParts;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> CivilLights;
    double Carry = 0.0;
    UPROPERTY() TObjectPtr<UStaticMesh> UnitBox;
    UPROPERTY() TObjectPtr<UMaterialInterface> BasePaint;
    UPROPERTY() TObjectPtr<ACameraActor> Camera207;
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TObjectPtr<AActor> Vessel;
    UPROPERTY() TObjectPtr<AActor> Terrain;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Mount;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Floats;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tracer;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Splash;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lines;
    UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> Paints;
    UMaterialInterface* Paint(FColor Tint, uint8 Style=0);
    void BuildBaltic();
    void BuildQuays(AActor* Parent, bool bCity);
    void UpdateBaltic();
    void ReviewStep(float Dt);
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RainMat;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SkyDome;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
    UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Clouds;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudMat;
    UPROPERTY() TObjectPtr<UPostProcessComponent> Grade;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> RainCards;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> DockLights;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> DeckLights;
    int32 ReviewIndex=-1;
    double ReviewClock=0;
    int32 RainLevel=-1;
    float ShownCloud=-1;
    float ShownStorm=-1;
    double OrbitYaw=0;
    double OrbitTarget=0;
    bool bOrbit=false;
public:
    bool bInstruments=false;
private:
    UStaticMeshComponent* Block(FVector At, FVector Size, FColor Tint, AActor* Parent=nullptr);
    bool BuildVessel();
    void SetupPort();
    bool BuildRegion();
    void PresentVoyage();
    void Present();
    void StartAttempt(bool bShowDemo,int32 Preset=0);
public:
    // Integrated bridge of the fictional next-generation ship (BridgeSim.h). View 4 is the room.
    Harbor::Bridge BridgeState;
    bool InBridge() const { return Sim.voyage && ViewIndex==4 && !bGunner && !bChart && !bOperator && !bDeckWalk; }
private:
    void HandleBridgeKeys();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeverPort;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeverStbd;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wheel;
};

UCLASS()
class TRALOWIEC207_API AHarborHUD : public AHUD
{
    GENERATED_BODY()
public:
    AHarborHUD();
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<UFont> Typeface;
    void Caption(const FString& Value,float X,float Y,float Pixels,FLinearColor Color,bool Heavy=false);
    void DrawNavigation(const AHarborController& PC);
    void DrawVoyage(const AHarborController& PC);
    void DrawPanels(const AHarborController& PC);
    void DrawBridge(const AHarborController& PC);
    void DrawMenu(const AHarborController& PC);
};
