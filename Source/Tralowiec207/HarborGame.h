#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "HarborSim.h"
#include "HarborGame.generated.h"

class ACameraActor;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UProceduralMeshComponent;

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
private:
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
};
