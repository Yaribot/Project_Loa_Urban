// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BossPhaseData.generated.h"


USTRUCT(BlueprintType)
struct FBossPhaseData
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<TSubclassOf<class UBossAttackPattern>> AttackPatterns;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MovementSpeedMultiplier = 1.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AttackSpeedMultiplier = 1.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FLinearColor PhaseColor = FLinearColor::White;
};

