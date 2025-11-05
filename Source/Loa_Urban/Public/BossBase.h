// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BossPhaseData.h"
#include "BossPhaseManager.h"
#include "BossBase.generated.h"

// Delegate pour les événements du boss
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossPhaseChanged, int32, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossDefeated);

// Forward declarations
class UHealthComponent;
class UBossPhaseManager;
class UBossAttackPattern;

UCLASS()
class LOA_URBAN_API ABossBase : public ACharacter
{
	GENERATED_BODY()

public:
    ABossBase();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // ========== COMPONENTS ==========
protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UHealthComponent* HealthComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UBossPhaseManager* PhaseManager;

    // ========== PHASES ==========
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss|Phases")
    TArray<FBossPhaseData> Phases;

    UPROPERTY(BlueprintReadOnly, Category = "Boss|Phases")
    int32 CurrentPhaseIndex = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss|Phases")
    bool bIsInvulnerableDuringTransition = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss|Phases")
    float PhaseTransitionDuration = 2.0f;

    // ========== COMBAT ==========
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss|Combat")
    float AttackRange = 500.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss|Combat")
    float DetectionRange = 2000.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Boss|Combat")
    AActor* CurrentTarget = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Boss|Combat")
    bool bIsAttacking = false;

    UPROPERTY(BlueprintReadOnly, Category = "Boss|Combat")
    bool bIsTransitioning = false;

    // Pattern d'attaque en cours
    UPROPERTY()
    UBossAttackPattern* CurrentPattern = nullptr;

    FTimerHandle AttackTimerHandle;
    FTimerHandle PatternCooldownHandle;

    // ========== EVENTS ==========
public:
    UPROPERTY(BlueprintAssignable, Category = "Boss Events")
    FOnBossPhaseChanged OnPhaseChanged;

    UPROPERTY(BlueprintAssignable, Category = "Boss Events")
    FOnBossDefeated OnBossDefeated;

    // ========== PUBLIC FUNCTIONS ==========
public:
    UFUNCTION(BlueprintCallable, Category = "Boss")
    void TransitionToNextPhase();

    UFUNCTION(BlueprintCallable, Category = "Boss")
    void SetTarget(AActor* NewTarget);

    UFUNCTION(BlueprintPure, Category = "Boss")
    int32 GetCurrentPhase() const { return CurrentPhaseIndex; }

    UFUNCTION(BlueprintPure, Category = "Boss")
    bool IsInPhaseTransition() const { return bIsTransitioning; }

    UFUNCTION(BlueprintPure, Category = "Boss")
    AActor* GetCurrentTarget() const { return CurrentTarget; }

    UFUNCTION(BlueprintCallable, Category = "Boss")
    void StartBossFight();

    UFUNCTION(BlueprintCallable, Category = "Boss")
    void EndBossFight();


    // ========== PROTECTED FUNCTIONS ==========
protected:
    // Callbacks
    UFUNCTION()
    void OnHealthChanged(float NewHealth, float MaxHealth);

    UFUNCTION()
    void OnPhaseThresholdReached(int32 PhaseIndex);

    UFUNCTION()
    void OnPhaseManagerPhaseChanged(int32 OldPhase, int32 NewPhase);

    UFUNCTION()
    void OnDeath();

    // Phase management
    void InitializePhases();
    void ApplyPhaseModifiers(int32 PhaseIndex);
    void ExecutePhaseTransition(int32 NewPhaseIndex);
    void CompletePhaseTransition();

    // Combat
    void UpdateCombatBehavior(float DeltaTime);
    void SelectAndExecutePattern();
    void ExecutePattern(UBossAttackPattern* Pattern);
    void OnPatternCompleted();

    // Target management
    void UpdateTarget();
    bool IsTargetInRange(float Range) const;
    float GetDistanceToTarget() const;

    // AI behavior
    virtual void IdleBehavior();
    virtual void CombatBehavior();
    virtual void PhaseBehavior();

    // ========== BLUEPRINT EVENTS ==========
protected:
    // Appelé quand une phase change
    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Events", meta = (DisplayName = "On Phase Changed"))
    void BP_OnPhaseChanged(int32 NewPhase);

    // Appelé au début d'une transition de phase
    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Events", meta = (DisplayName = "On Phase Transition Start"))
    void BP_OnPhaseTransitionStart(int32 OldPhase, int32 NewPhase);

    // Appelé à la fin d'une transition de phase
    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Events", meta = (DisplayName = "On Phase Transition End"))
    void BP_OnPhaseTransitionEnd(int32 NewPhase);

    // Appelé quand un pattern d'attaque commence
    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Events", meta = (DisplayName = "On Pattern Started"))
    void BP_OnPatternStarted(UBossAttackPattern* Pattern);

    // Appelé quand le boss est vaincu
    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Events", meta = (DisplayName = "On Boss Defeated"))
    void BP_OnBossDefeated();

    // ========== VIRTUAL FUNCTIONS ==========
protected:
    // Override ces fonctions dans les boss spécifiques
    virtual void OnPhaseChangeInternal(int32 NewPhase);
    virtual void OnBossDefeatedInternal();
    virtual TSubclassOf<UBossAttackPattern> SelectAttackPattern();

};
