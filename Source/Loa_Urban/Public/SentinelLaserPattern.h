// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BossAttackPattern.h"
#include "SentinelLaserPattern.generated.h"


// Structure pour gérer un laser individuel
USTRUCT()
struct FLaserInstance
{
    GENERATED_BODY()

    FTimerHandle TickTimer;
    float CurrentRotation = 0.0f;
    FVector StartLocation = FVector::ZeroVector;
    FVector InitialDirection = FVector::ForwardVector;
    int32 LaserIndex = 0;
};


UCLASS()
class LOA_URBAN_API USentinelLaserPattern : public UBossAttackPattern
{
	GENERATED_BODY()
	
public:
    USentinelLaserPattern();

    virtual void ExecutePattern_Implementation(ABossBase* Boss) override;

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    float LaserDamage = 15.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    float LaserRange = 3000.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    float LaserWidth = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    float LaserChargeTime = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    float LaserDuration = 2.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    bool bRotateLaser = true;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    float RotationSpeed = 90.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    int32 NumberOfLasers = 3;

    UPROPERTY(EditDefaultsOnly, Category = "Laser Pattern")
    float AngleBetweenLasers = 45.0f; // Angle entre chaque laser

private:
    void ChargeLaser(ABossBase* Boss);
    void FireLaser(ABossBase* Boss);
    //void UpdateLaser(ABossBase* Boss, float DeltaTime);
    void TickLaser(ABossBase* Boss, int32 LaserIndex);
    void StopAllLasers(ABossBase* Boss);

    // Stocker les lasers actifs
    TArray<FLaserInstance> ActiveLasers;
    FTimerHandle LaserTickTimerHandle;
    FTimerHandle StopLasersTimerHandle;

    // Données du laser en cours
    float CurrentLaserRotation = 0.0f;
};
