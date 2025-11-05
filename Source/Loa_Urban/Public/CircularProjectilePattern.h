// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BossAttackPattern.h"
#include "CircularProjectilePattern.generated.h"

class AProjectileBase;

UCLASS(Blueprintable)
class LOA_URBAN_API UCircularProjectilePattern : public UBossAttackPattern
{
	GENERATED_BODY()
	
public:
    UCircularProjectilePattern();

    virtual void ExecutePattern_Implementation(ABossBase* Boss) override;

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Circular Pattern")
    TSubclassOf<AProjectileBase> ProjectileClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Circular Pattern")
    int32 NumberOfProjectiles = 12;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Circular Pattern")
    float ProjectileSpeed = 600.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Circular Pattern")
    float Radius = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Circular Pattern")
    bool bRotateOverTime = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Circular Pattern", meta = (EditCondition = "bRotateOverTime"))
    float RotationSpeed = 90.0f;

private:
    void SpawnProjectileCircle(ABossBase* Boss, float AngleOffset = 0.0f);

};
