// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BossAttackPattern.h"
#include "ChargeAttackPattern.generated.h"

/**
 * 
 */
UCLASS(Blueprintable)
class LOA_URBAN_API UChargeAttackPattern : public UBossAttackPattern
{
	GENERATED_BODY()
	
public:
    UChargeAttackPattern();

    virtual void ExecutePattern_Implementation(ABossBase* Boss) override;

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Charge Pattern")
    float ChargeSpeed = 2000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Charge Pattern")
    float ChargeDamage = 25.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Charge Pattern")
    float TelegraphDuration = 1.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Charge Pattern")
    float MaxChargeDistance = 2000.0f;

private:
    void StartTelegraph(ABossBase* Boss);
    void ExecuteCharge(ABossBase* Boss, FVector TargetLocation);
};
