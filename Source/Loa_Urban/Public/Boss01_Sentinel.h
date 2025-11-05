// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BossBase.h"
#include "Boss01_Sentinel.generated.h"

// Forward declarations
class UNiagaraComponent;
class UStaticMeshComponent;

// Enum pour les états spécifiques du Sentinel
UENUM(BlueprintType)
enum class ESentinelState : uint8
{
    Idle        UMETA(DisplayName = "Idle"),
    Patrol      UMETA(DisplayName = "Patrol"),
    Aggressive  UMETA(DisplayName = "Aggressive"),
    Enraged     UMETA(DisplayName = "Enraged")
};

UCLASS()
class LOA_URBAN_API ABoss01_Sentinel : public ABossBase
{
	GENERATED_BODY()
	
public:
    ABoss01_Sentinel();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // ========== SENTINEL SPECIFIC COMPONENTS ==========
protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UStaticMeshComponent* ShieldMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UNiagaraComponent* AuraEffect;

    // ========== SENTINEL ABILITIES ==========
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Abilities")
    bool bHasEnergyShield = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Abilities")
    float ShieldHealth = 100.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Sentinel|Abilities")
    float CurrentShieldHealth;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Abilities")
    float ShieldRegenRate = 5.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Abilities")
    float ShieldRegenDelay = 3.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Sentinel|Abilities")
    bool bShieldActive = true;

    FTimerHandle ShieldRegenTimerHandle;
    FTimerHandle ShieldRegenDelayTimerHandle;

    // ========== SENTINEL BEHAVIOR ==========
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Behavior")
    ESentinelState CurrentState;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Behavior")
    float TeleportCooldown = 8.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Behavior")
    float TeleportRange = 1500.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Sentinel|Behavior")
    bool bCanTeleport = true;

    FTimerHandle TeleportCooldownTimerHandle;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Behavior")
    TArray<FVector> PatrolPoints;

    int32 CurrentPatrolIndex = 0;

    // ========== PHASE SPECIFIC ==========
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Phases")
    float Phase2HealthThreshold = 0.65f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Phases")
    float Phase3HealthThreshold = 0.35f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sentinel|Phases")
    bool bIsEnraged = false;

    // ========== PUBLIC FUNCTIONS ==========
public:
    // Shield management
    UFUNCTION(BlueprintCallable, Category = "Sentinel")
    void ActivateShield();

    UFUNCTION(BlueprintCallable, Category = "Sentinel")
    void DeactivateShield();

    UFUNCTION(BlueprintCallable, Category = "Sentinel")
    void DamageShield(float Damage);

    UFUNCTION(BlueprintPure, Category = "Sentinel")
    bool IsShieldActive() const { return bShieldActive; }

    UFUNCTION(BlueprintPure, Category = "Sentinel")
    float GetShieldHealthPercent() const;

    // Teleport
    UFUNCTION(BlueprintCallable, Category = "Sentinel")
    void PerformTeleport(FVector TargetLocation);

    UFUNCTION(BlueprintCallable, Category = "Sentinel")
    void TeleportToRandomLocation();

    UFUNCTION(BlueprintPure, Category = "Sentinel")
    bool CanTeleport() const { return bCanTeleport; }

    // State management
    UFUNCTION(BlueprintCallable, Category = "Sentinel")
    void SetSentinelState(ESentinelState NewState);

    UFUNCTION(BlueprintPure, Category = "Sentinel")
    ESentinelState GetSentinelState() const { return CurrentState; }

    // ========== OVERRIDE FUNCTIONS ==========
protected:
    virtual void OnPhaseChangeInternal(int32 NewPhase) override;
    virtual void OnBossDefeatedInternal() override;
    virtual TSubclassOf<UBossAttackPattern> SelectAttackPattern() override;

    // Custom damage handling
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        class AController* EventInstigator, AActor* DamageCauser) override;

    // ========== PROTECTED FUNCTIONS ==========
protected:
    void InitializeSentinel();
    void UpdateSentinelBehavior(float DeltaTime);

    // Shield
    void StartShieldRegen();
    void RegenerateShield();
    void OnShieldBroken();
    void OnShieldRestored();

    // Teleport
    void ExecuteTeleport(FVector TargetLocation);
    void StartTeleportCooldown();
    FVector FindValidTeleportLocation();

    // Phase transitions
    void TransitionToPhase2();
    void TransitionToPhase3();
    void EnterEnragedMode();

    // Visual effects
    void UpdateShieldVisuals();
    void UpdateAuraEffect(int32 PhaseIndex);
    void PlayTeleportEffect(FVector Location);

    // ========== BLUEPRINT EVENTS ==========
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Sentinel Events", meta = (DisplayName = "On Shield Broken"))
    void BP_OnShieldBroken();

    UFUNCTION(BlueprintImplementableEvent, Category = "Sentinel Events", meta = (DisplayName = "On Shield Restored"))
    void BP_OnShieldRestored();

    UFUNCTION(BlueprintImplementableEvent, Category = "Sentinel Events", meta = (DisplayName = "On Teleport"))
    void BP_OnTeleport(FVector FromLocation, FVector ToLocation);

    UFUNCTION(BlueprintImplementableEvent, Category = "Sentinel Events", meta = (DisplayName = "On Enraged"))
    void BP_OnEnraged();

};
