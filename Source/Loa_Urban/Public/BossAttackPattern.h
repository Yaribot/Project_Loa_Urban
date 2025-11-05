// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "BossBase.h"
#include "BossAttackPattern.generated.h"

/**
 * 
 */
UCLASS(Abstract, Blueprintable)
class LOA_URBAN_API UBossAttackPattern : public UObject
{
	GENERATED_BODY()

public:
    UBossAttackPattern();

    // Fonction principale à override
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Boss Pattern")
    void ExecutePattern(ABossBase* Boss);
    virtual void ExecutePattern_Implementation(ABossBase* Boss);

    // Propriétés communes à tous les patterns
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pattern Settings")
    float Duration = 3.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pattern Settings")
    float Cooldown = 2.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pattern Settings")
    FName PatternName = TEXT("Default Pattern");

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pattern Settings")
    bool bCanBeInterrupted = false;

protected:
    // Utilitaires pour les classes dérivées
    UFUNCTION(BlueprintCallable, Category = "Pattern Utilities")
    AActor* GetPlayerTarget(ABossBase* Boss) const;

    UFUNCTION(BlueprintCallable, Category = "Pattern Utilities")
    FVector GetPlayerLocation(ABossBase* Boss) const;
};
