	// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

class ACharacter;
class UAnimMontage;
class UParticleSystem;
class USoundBase;
class UCameraShakeBase;

// Delegates pour les événements de combat
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMeleeAttackStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMeleeAttackEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDashStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDashEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnParrySuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnParryFailed);

// Enum pour les types d'attaque
UENUM(BlueprintType)
enum class EMeleeAttackType : uint8
{
    Light       UMETA(DisplayName = "Light Attack"),
    Heavy       UMETA(DisplayName = "Heavy Attack"),
    Special     UMETA(DisplayName = "Special Attack")
};

// Structure pour les données d'attaque
USTRUCT(BlueprintType)
struct FMeleeAttackData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Damage = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Range = 200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Radius = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float KnockbackForce = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AttackDuration = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Cooldown = 0.3f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UAnimMontage* AnimMontage = nullptr;
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LOA_URBAN_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()
public:
    UCombatComponent();

protected:
    virtual void BeginPlay() override;

public:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // ========== MELEE COMBAT ==========
protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Melee")
    FMeleeAttackData LightAttackData;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Melee")
    FMeleeAttackData HeavyAttackData;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Melee")
    bool bCanCombo = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Melee")
    float ComboWindowDuration = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Melee")
    int32 MaxComboCount = 3;

    UPROPERTY(BlueprintReadOnly, Category = "Combat|Melee")
    bool bIsAttacking = false;

    UPROPERTY(BlueprintReadOnly, Category = "Combat|Melee")
    int32 CurrentComboCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Combat|Melee")
    bool bCanPerformNextCombo = false;

    FTimerHandle AttackTimerHandle;
    FTimerHandle ComboWindowTimerHandle;
    FTimerHandle AttackCooldownTimerHandle;

    // ========== DASH ==========
protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Dash")
    float DashDistance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Dash")
    float DashDuration = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Dash")
    float DashCooldown = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Dash")
    bool bIsDashInvulnerable = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Dash")
    UAnimMontage* DashMontage = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Combat|Dash")
    bool bIsDashing = false;

    UPROPERTY(BlueprintReadOnly, Category = "Combat|Dash")
    bool bCanDash = true;

    FTimerHandle DashTimerHandle;
    FTimerHandle DashCooldownTimerHandle;
    FVector DashDirection;

    // ========== PARRY ==========
protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Parry")
    float ParryWindowDuration = 0.3f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Parry")
    float ParryCooldown = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Parry")
    float ParryCounterDamageMultiplier = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Parry")
    UAnimMontage* ParryMontage = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Combat|Parry")
    bool bIsParrying = false;

    UPROPERTY(BlueprintReadOnly, Category = "Combat|Parry")
    bool bCanParry = true;

    FTimerHandle ParryWindowTimerHandle;
    FTimerHandle ParryCooldownTimerHandle;

    // ========== VFX & SFX ==========
protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Effects")
    UParticleSystem* MeleeHitEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Effects")
    UParticleSystem* DashEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Effects")
    UParticleSystem* ParryEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Effects")
    USoundBase* MeleeHitSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Effects")
    USoundBase* DashSound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Effects")
    USoundBase* ParrySound;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Effects")
    TSubclassOf<UCameraShakeBase> HitCameraShake;

    // ========== REFERENCES ==========
protected:
    UPROPERTY()
    ACharacter* OwnerCharacter = nullptr;

    // ========== EVENTS ==========
public:
    UPROPERTY(BlueprintAssignable, Category = "Combat Events")
    FOnMeleeAttackStarted OnMeleeAttackStarted;

    UPROPERTY(BlueprintAssignable, Category = "Combat Events")
    FOnMeleeAttackEnded OnMeleeAttackEnded;

    UPROPERTY(BlueprintAssignable, Category = "Combat Events")
    FOnDashStarted OnDashStarted;

    UPROPERTY(BlueprintAssignable, Category = "Combat Events")
    FOnDashEnded OnDashEnded;

    UPROPERTY(BlueprintAssignable, Category = "Combat Events")
    FOnParrySuccessful OnParrySuccessful;

    UPROPERTY(BlueprintAssignable, Category = "Combat Events")
    FOnParryFailed OnParryFailed;

    // ========== PUBLIC FUNCTIONS - MELEE ==========
public:
    UFUNCTION(BlueprintCallable, Category = "Combat|Melee")
    void PerformMeleeAttack(EMeleeAttackType AttackType = EMeleeAttackType::Light);

    UFUNCTION(BlueprintCallable, Category = "Combat|Melee")
    void PerformLightAttack();

    UFUNCTION(BlueprintCallable, Category = "Combat|Melee")
    void PerformHeavyAttack();

    UFUNCTION(BlueprintCallable, Category = "Combat|Melee")
    void CancelAttack();

    UFUNCTION(BlueprintPure, Category = "Combat|Melee")
    bool IsAttacking() const { return bIsAttacking; }

    UFUNCTION(BlueprintPure, Category = "Combat|Melee")
    int32 GetCurrentCombo() const { return CurrentComboCount; }

    // ========== PUBLIC FUNCTIONS - DASH ==========
public:
    UFUNCTION(BlueprintCallable, Category = "Combat|Dash")
    void PerformDash(FVector Direction);

    UFUNCTION(BlueprintCallable, Category = "Combat|Dash")
    void CancelDash();

    UFUNCTION(BlueprintPure, Category = "Combat|Dash")
    bool IsDashing() const { return bIsDashing; }

    UFUNCTION(BlueprintPure, Category = "Combat|Dash")
    bool CanDash() const { return bCanDash; }

    // ========== PUBLIC FUNCTIONS - PARRY ==========
public:
    UFUNCTION(BlueprintCallable, Category = "Combat|Parry")
    bool AttemptParry();

    UFUNCTION(BlueprintCallable, Category = "Combat|Parry")
    void StartParryWindow();

    UFUNCTION(BlueprintCallable, Category = "Combat|Parry")
    void EndParryWindow();

    UFUNCTION(BlueprintCallable, Category = "Combat|Parry")
    bool CheckParrySuccess(AActor* Attacker);

    UFUNCTION(BlueprintPure, Category = "Combat|Parry")
    bool IsParrying() const { return bIsParrying; }

    UFUNCTION(BlueprintPure, Category = "Combat|Parry")
    bool CanParry() const { return bCanParry; }

    // ========== PROTECTED FUNCTIONS ==========
protected:
    // Melee
    void ExecuteMeleeAttack(const FMeleeAttackData& AttackData);
    void PerformMeleeTrace(const FMeleeAttackData& AttackData);
    void ApplyMeleeDamage(AActor* HitActor, const FMeleeAttackData& AttackData, const FVector& HitLocation);
    void EndAttack();
    void ResetCombo();
    void OpenComboWindow();
    void CloseComboWindow();

    // Dash
    void ExecuteDash();
    void UpdateDash(float DeltaTime);
    void EndDash();
    void StartDashCooldown();

    // Parry
    void ExecuteParry();
    void OnParryWindowExpired();
    void StartParryCooldown();
    void ExecuteParryCounter(AActor* Attacker);

    // Effects
    void PlayMeleeEffects(const FVector& Location);
    void PlayDashEffects();
    void PlayParryEffects();

    // Utilities
    bool CanPerformAction() const;
    FVector GetForwardVector() const;

    // ========== BLUEPRINT EVENTS ==========
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Combat Events", meta = (DisplayName = "On Melee Hit"))
    void BP_OnMeleeHit(AActor* HitActor, const FVector& HitLocation);

    UFUNCTION(BlueprintImplementableEvent, Category = "Combat Events", meta = (DisplayName = "On Combo Increased"))
    void BP_OnComboIncreased(int32 ComboCount);

    UFUNCTION(BlueprintImplementableEvent, Category = "Combat Events", meta = (DisplayName = "On Dash Performed"))
    void BP_OnDashPerformed(FVector Direction);

    UFUNCTION(BlueprintImplementableEvent, Category = "Combat Events", meta = (DisplayName = "On Parry Attempted"))
    void BP_OnParryAttempted();
		
};
