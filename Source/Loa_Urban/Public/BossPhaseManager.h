// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BossPhaseData.h"
#include "BossPhaseManager.generated.h"


class ABossBase;
class UBossAttackPattern;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPhaseManagerPhaseChanged, int32, OldPhase, int32, NewPhase);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LOA_URBAN_API UBossPhaseManager : public UActorComponent
{
	GENERATED_BODY()

public:
    UBossPhaseManager();

protected:
    virtual void BeginPlay() override;

public:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // ========== PHASE DATA ==========
protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Phases")
    TArray<FBossPhaseData> Phases;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Phases")
    int32 CurrentPhaseIndex = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Phases")
    bool bIsTransitioning = false;

    // Référence au boss propriétaire
    UPROPERTY()
    ABossBase* OwnerBoss = nullptr;

    // Pattern en cours d'exécution
    UPROPERTY()
    UBossAttackPattern* ActivePattern = nullptr;

    FTimerHandle PatternTimerHandle;
    FTimerHandle TransitionTimerHandle;

    // ========== EVENTS ==========
public:
    UPROPERTY(BlueprintAssignable, Category = "Phase Manager Events")
    FOnPhaseManagerPhaseChanged OnPhaseChanged;

    // ========== PUBLIC FUNCTIONS ==========
public:
    // Gestion des phases
    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void AdvancePhase();

    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void SetPhase(int32 NewPhaseIndex);

    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void ResetToFirstPhase();

    // Gestion des patterns
    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void ExecuteCurrentPhasePattern();

    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void ExecuteSpecificPattern(TSubclassOf<UBossAttackPattern> PatternClass);

    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void StopCurrentPattern();

    // Getters
    UFUNCTION(BlueprintPure, Category = "Phase Manager")
    int32 GetCurrentPhase() const { return CurrentPhaseIndex; }

    UFUNCTION(BlueprintPure, Category = "Phase Manager")
    FBossPhaseData GetCurrentPhaseData() const;

    UFUNCTION(BlueprintPure, Category = "Phase Manager")
    bool IsTransitioning() const { return bIsTransitioning; }

    UFUNCTION(BlueprintPure, Category = "Phase Manager")
    int32 GetTotalPhases() const { return Phases.Num(); }

    UFUNCTION(BlueprintPure, Category = "Phase Manager")
    bool HasMorePhases() const { return CurrentPhaseIndex < Phases.Num() - 1; }

    UFUNCTION(BlueprintPure, Category = "Phase Manager")
    UBossAttackPattern* GetActivePattern() const { return ActivePattern; }

    // Configuration
    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void SetPhases(const TArray<FBossPhaseData>& NewPhases);

    UFUNCTION(BlueprintCallable, Category = "Phase Manager")
    void AddPhase(const FBossPhaseData& NewPhase);

    // Debug
    UFUNCTION(BlueprintCallable, Category = "Phase Manager|Debug")
    void DebugPrintPhaseInfo() const;

    // ========== PROTECTED FUNCTIONS ==========
protected:
    void Initialize();

    void StartPhaseTransition(int32 NewPhaseIndex);
    void CompletePhaseTransition(int32 NewPhaseIndex);

    UBossAttackPattern* SelectRandomPattern();
    void OnPatternExecutionComplete();

    // ========== BLUEPRINT EVENTS ==========
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Phase Manager Events", meta = (DisplayName = "On Phase Transition Started"))
    void BP_OnPhaseTransitionStarted(int32 OldPhase, int32 NewPhase);

    UFUNCTION(BlueprintImplementableEvent, Category = "Phase Manager Events", meta = (DisplayName = "On Phase Transition Completed"))
    void BP_OnPhaseTransitionCompleted(int32 NewPhase);

    UFUNCTION(BlueprintImplementableEvent, Category = "Phase Manager Events", meta = (DisplayName = "On Pattern Execution Started"))
    void BP_OnPatternExecutionStarted(UBossAttackPattern* Pattern);

    UFUNCTION(BlueprintImplementableEvent, Category = "Phase Manager Events", meta = (DisplayName = "On Pattern Execution Completed"))
    void BP_OnPatternExecutionCompleted();

		
};
