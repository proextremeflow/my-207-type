#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "WorldSim.h"
#include "HarborGame.generated.h"

class ACameraActor;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UProceduralMeshComponent;
class ULightComponent;
class UExponentialHeightFogComponent;
class UPointLightComponent;
class UInstancedStaticMeshComponent;

// Gamepad axis calibration, stored in GameUserSettings.ini.
struct FHarborPadAxis
{
    float Dead = .12f;
    float Gain = 1.f;
    bool bInvert = false;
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
    void PerfTick(float DeltaSeconds);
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
    TArray<FVector> SeaPoints;
    TArray<FVector> SeaNormals;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SeaGrid;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SeaFlat;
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
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Mount;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Floats;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tracer;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Splash;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lines;
    UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInterface>> Paints;
    UMaterialInterface* Paint(FColor Tint);
    UStaticMeshComponent* Block(FVector At, FVector Size, FColor Tint, AActor* Parent=nullptr);
    bool BuildVessel(UProceduralMeshComponent* Geometry);
    void SetupPort();
    bool BuildRegion();
    void PresentVoyage();
    void Present();
    void StartAttempt(bool bShowDemo,int32 Preset=0);
};

UCLASS()
class TRALOWIEC207_API AHarborHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void DrawVoyage(const AHarborController& PC);
    void DrawPanels(const AHarborController& PC);
};
