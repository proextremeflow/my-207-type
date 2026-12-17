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
private:
    double Carry = 0.0;
    UPROPERTY() TObjectPtr<UStaticMesh> UnitBox;
    UPROPERTY() TObjectPtr<UMaterialInterface> BasePaint;
    UPROPERTY() TObjectPtr<ACameraActor> Camera207;
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TObjectPtr<AActor> Vessel;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lines;
    UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInterface>> Paints;
    UMaterialInterface* Paint(FColor Tint);
    UStaticMeshComponent* Block(FVector At, FVector Size, FColor Tint);
    bool BuildVessel(UProceduralMeshComponent* Geometry);
    void SetupPort();
    void Present();
    void StartAttempt(bool bShowDemo);
};

UCLASS()
class TRALOWIEC207_API AHarborHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
