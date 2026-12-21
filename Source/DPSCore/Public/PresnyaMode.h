#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "Service.h"
#include "PresnyaMode.generated.h"

UCLASS()
class DPSCORE_API APresnyaMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APresnyaMode();
};

UCLASS()
class DPSCORE_API APatrolUnit : public APawn
{
    GENERATED_BODY()
public:
    APatrolUnit();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable,Category="DPS")
    bool Operate(int32 ActionIndex);
    UFUNCTION(BlueprintPure,Category="DPS")
    int32 CurrentPhase() const;
    dps::City Map;
    TUniquePtr<dps::Service> Shift;
    UPROPERTY() TObjectPtr<class UCameraComponent> View;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Geometry;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Beacon;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Inspector;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Vehicles;
};

UCLASS()
class DPSCORE_API APresnyaHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
