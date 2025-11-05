// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BossAttackPattern.h"
#include "AreaDenialPattern.generated.h"

/**
 * 
 */
UCLASS(Blueprintable)
class LOA_URBAN_API UAreaDenialPattern : public UBossAttackPattern
{
	GENERATED_BODY()
	
public:
    UAreaDenialPattern();

    virtual void ExecutePattern_Implementation(ABossBase* Boss) override;

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Area Denial")
    int32 NumberOfZones = 5;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Area Denial")
    float ZoneRadius = 300.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Area Denial")
    float DamagePerSecond = 10.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Area Denial")
    float ZoneLifetime = 5.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Area Denial")
    float SpawnRadius = 800.0f;

private:
    void SpawnDangerZone(ABossBase* Boss, FVector Location);
};
