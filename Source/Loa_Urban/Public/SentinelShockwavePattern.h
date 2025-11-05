// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BossAttackPattern.h"
#include "SentinelShockwavePattern.generated.h"

/**
 * 
 */
UCLASS()
class LOA_URBAN_API USentinelShockwavePattern : public UBossAttackPattern
{
	GENERATED_BODY()
	
public:
    USentinelShockwavePattern();

    virtual void ExecutePattern_Implementation(ABossBase* Boss) override;

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Shockwave Pattern")
    float ShockwaveDamage = 20.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Shockwave Pattern")
    float ShockwaveRadius = 800.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Shockwave Pattern")
    float ShockwaveKnockback = 2000.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Shockwave Pattern")
    int32 NumberOfWaves = 3;

    UPROPERTY(EditDefaultsOnly, Category = "Shockwave Pattern")
    float TimeBetweenWaves = 0.5f;

private:
    void SpawnShockwave(ABossBase* Boss, float Radius);
};
