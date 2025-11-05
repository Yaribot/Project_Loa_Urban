// Fill out your copyright notice in the Description page of Project Settings.


#include "CombatComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HealthComponent.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraShakeBase.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "DrawDebugHelpers.h"

UCombatComponent::UCombatComponent()
{
    PrimaryComponentTick.bCanEverTick = true;

    // Configuration par défaut des attaques
    LightAttackData.Damage = 10.0f;
    LightAttackData.Range = 200.0f;
    LightAttackData.Radius = 80.0f;
    LightAttackData.AttackDuration = 0.4f;
    LightAttackData.Cooldown = 0.2f;

    HeavyAttackData.Damage = 25.0f;
    HeavyAttackData.Range = 250.0f;
    HeavyAttackData.Radius = 120.0f;
    HeavyAttackData.AttackDuration = 0.8f;
    HeavyAttackData.Cooldown = 0.5f;
    HeavyAttackData.KnockbackForce = 1000.0f;
}

void UCombatComponent::BeginPlay()
{
    Super::BeginPlay();

    // Récupérer le personnage propriétaire
    OwnerCharacter = Cast<ACharacter>(GetOwner());

    if (!OwnerCharacter)
    {
        UE_LOG(LogTemp, Error, TEXT("CombatComponent: Owner is not a Character!"));
    }
}

void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // Update le dash si actif
    if (bIsDashing)
    {
        UpdateDash(DeltaTime);
    }
}

// ========== MELEE COMBAT ==========

void UCombatComponent::PerformMeleeAttack(EMeleeAttackType AttackType)
{
    if (!CanPerformAction() || bIsAttacking)
    {
        // Si on peut faire un combo, enregistrer l'input pour le prochain
        if (bCanPerformNextCombo && bCanCombo)
        {
            bCanPerformNextCombo = false;
            CurrentComboCount++;

            if (CurrentComboCount >= MaxComboCount)
            {
                CurrentComboCount = 0;
            }
        }
        return;
    }

    const FMeleeAttackData* AttackData = nullptr;

    switch (AttackType)
    {
    case EMeleeAttackType::Light:
        AttackData = &LightAttackData;
        break;
    case EMeleeAttackType::Heavy:
        AttackData = &HeavyAttackData;
        break;
    default:
        AttackData = &LightAttackData;
        break;
    }

    if (AttackData)
    {
        ExecuteMeleeAttack(*AttackData);
    }
}

void UCombatComponent::PerformLightAttack()
{
    PerformMeleeAttack(EMeleeAttackType::Light);
}

void UCombatComponent::PerformHeavyAttack()
{
    PerformMeleeAttack(EMeleeAttackType::Heavy);
}

void UCombatComponent::ExecuteMeleeAttack(const FMeleeAttackData& AttackData)
{
    if (!OwnerCharacter)
        return;

    bIsAttacking = true;

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Performing melee attack (Combo: %d)"), CurrentComboCount);

    // Jouer l'animation
    if (AttackData.AnimMontage && OwnerCharacter->GetMesh())
    {
        UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
        if (AnimInstance)
        {
            AnimInstance->Montage_Play(AttackData.AnimMontage);
        }
    }

    // Effectuer le trace après un court délai (milieu de l'animation)
    FTimerHandle TraceDelayTimer;
    GetWorld()->GetTimerManager().SetTimer(TraceDelayTimer, [this, AttackData]()
        {
            if (IsValid(this))
            {
                PerformMeleeTrace(AttackData);
            }
        }, AttackData.AttackDuration * 0.5f, false);

    // Notifier
    OnMeleeAttackStarted.Broadcast();

    // Ouvrir la fenêtre de combo
    if (bCanCombo)
    {
        OpenComboWindow();
    }

    // Timer pour terminer l'attaque
    GetWorld()->GetTimerManager().SetTimer(AttackTimerHandle, this,
        &UCombatComponent::EndAttack, AttackData.AttackDuration, false);
}

void UCombatComponent::PerformMeleeTrace(const FMeleeAttackData& AttackData)
{
    if (!OwnerCharacter)
        return;

    FVector StartLocation = OwnerCharacter->GetActorLocation();
    FVector ForwardVector = GetForwardVector();
    FVector EndLocation = StartLocation + (ForwardVector * AttackData.Range);

    // Sphere trace pour détecter les ennemis
    TArray<FHitResult> HitResults;
    FCollisionShape CollisionSphere = FCollisionShape::MakeSphere(AttackData.Radius);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(OwnerCharacter);
    QueryParams.bTraceComplex = false;

    bool bHit = GetWorld()->SweepMultiByChannel(
        HitResults,
        StartLocation,
        EndLocation,
        FQuat::Identity,
        ECC_Pawn,
        CollisionSphere,
        QueryParams
    );

    // Debug visuel
#if WITH_EDITOR
    DrawDebugSphere(GetWorld(), EndLocation, AttackData.Radius, 12, bHit ? FColor::Green : FColor::Red, false, 1.0f);
#endif

    if (bHit)
    {
        TArray<AActor*> HitActors;

        for (const FHitResult& Hit : HitResults)
        {
            AActor* HitActor = Hit.GetActor();

            if (HitActor && HitActor != OwnerCharacter && !HitActors.Contains(HitActor))
            {
                HitActors.Add(HitActor);
                ApplyMeleeDamage(HitActor, AttackData, Hit.Location);

                // Événement Blueprint
                BP_OnMeleeHit(HitActor, Hit.Location);
            }
        }
    }
}

void UCombatComponent::ApplyMeleeDamage(AActor* HitActor, const FMeleeAttackData& AttackData, const FVector& HitLocation)
{
    if (!HitActor || !OwnerCharacter)
        return;

    // Appliquer les dégâts via le système Unreal
    UGameplayStatics::ApplyDamage(
        HitActor,
        AttackData.Damage,
        OwnerCharacter->GetController(),
        OwnerCharacter,
        UDamageType::StaticClass()
    );

    // Appliquer le knockback
    if (AttackData.KnockbackForce > 0.0f)
    {
        ACharacter* HitCharacter = Cast<ACharacter>(HitActor);
        if (HitCharacter && HitCharacter->GetCharacterMovement())
        {
            FVector KnockbackDirection = (HitActor->GetActorLocation() - OwnerCharacter->GetActorLocation()).GetSafeNormal();
            KnockbackDirection.Z = 0.5f; // Légère composante verticale

            HitCharacter->LaunchCharacter(KnockbackDirection * AttackData.KnockbackForce, true, true);
        }
    }

    // Effets visuels et sonores
    PlayMeleeEffects(HitLocation);

    // Camera shake
    if (HitCameraShake)
    {
        UGameplayStatics::PlayWorldCameraShake(GetWorld(), HitCameraShake,
            OwnerCharacter->GetActorLocation(), 0, 1000.0f);
    }

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Hit %s for %.1f damage"), *HitActor->GetName(), AttackData.Damage);
}

void UCombatComponent::EndAttack()
{
    bIsAttacking = false;

    OnMeleeAttackEnded.Broadcast();

    // Cooldown avant la prochaine attaque
    const FMeleeAttackData& LastAttackData = LightAttackData; // Ou stocker le dernier type utilisé
    GetWorld()->GetTimerManager().SetTimer(AttackCooldownTimerHandle, []() {}, LastAttackData.Cooldown, false);

    // Reset le combo si pas d'input pendant la fenêtre
    if (!bCanPerformNextCombo)
    {
        ResetCombo();
    }
}

void UCombatComponent::OpenComboWindow()
{
    bCanPerformNextCombo = true;

    // Fermer la fenêtre après un délai
    GetWorld()->GetTimerManager().SetTimer(ComboWindowTimerHandle, this,
        &UCombatComponent::CloseComboWindow, ComboWindowDuration, false);
}

void UCombatComponent::CloseComboWindow()
{
    bCanPerformNextCombo = false;
}

void UCombatComponent::ResetCombo()
{
    CurrentComboCount = 0;
    bCanPerformNextCombo = false;

    GetWorld()->GetTimerManager().ClearTimer(ComboWindowTimerHandle);
}

void UCombatComponent::CancelAttack()
{
    if (!bIsAttacking)
        return;

    bIsAttacking = false;
    ResetCombo();

    GetWorld()->GetTimerManager().ClearTimer(AttackTimerHandle);
    GetWorld()->GetTimerManager().ClearTimer(ComboWindowTimerHandle);

    // Arrêter l'animation
    if (OwnerCharacter && OwnerCharacter->GetMesh())
    {
        UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
        if (AnimInstance)
        {
            AnimInstance->Montage_Stop(0.2f);
        }
    }
}

// ========== DASH ==========

void UCombatComponent::PerformDash(FVector Direction)
{
    if (!CanPerformAction() || !bCanDash || bIsDashing)
    {
        UE_LOG(LogTemp, Warning, TEXT("CombatComponent: Cannot dash"));
        return;
    }

    if (Direction.IsNearlyZero())
    {
        Direction = GetForwardVector();
    }
    else
    {
        Direction.Normalize();
    }

    DashDirection = Direction;

    ExecuteDash();
}

void UCombatComponent::ExecuteDash()
{
    if (!OwnerCharacter)
        return;

    bIsDashing = true;
    bCanDash = false;

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Dashing"));

    // Jouer l'animation
    if (DashMontage && OwnerCharacter->GetMesh())
    {
        UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
        if (AnimInstance)
        {
            AnimInstance->Montage_Play(DashMontage);
        }
    }

    // Effets
    PlayDashEffects();

    // Notifier
    OnDashStarted.Broadcast();
    BP_OnDashPerformed(DashDirection);

    // Timer pour terminer le dash
    GetWorld()->GetTimerManager().SetTimer(DashTimerHandle, this,
        &UCombatComponent::EndDash, DashDuration, false);
}

void UCombatComponent::UpdateDash(float DeltaTime)
{
    if (!OwnerCharacter || !bIsDashing)
        return;

    // Calculer la vitesse du dash
    float DashSpeed = DashDistance / DashDuration;

    // Déplacer le personnage
    FVector DashVelocity = DashDirection * DashSpeed * DeltaTime;
    OwnerCharacter->AddActorWorldOffset(DashVelocity, true);
}

void UCombatComponent::EndDash()
{
    bIsDashing = false;

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Dash ended"));

    // Notifier
    OnDashEnded.Broadcast();

    // Démarrer le cooldown
    StartDashCooldown();
}

void UCombatComponent::StartDashCooldown()
{
    GetWorld()->GetTimerManager().SetTimer(DashCooldownTimerHandle, [this]()
        {
            bCanDash = true;
            UE_LOG(LogTemp, Log, TEXT("CombatComponent: Dash ready"));
        }, DashCooldown, false);
}

void UCombatComponent::CancelDash()
{
    if (!bIsDashing)
        return;

    bIsDashing = false;

    GetWorld()->GetTimerManager().ClearTimer(DashTimerHandle);

    OnDashEnded.Broadcast();
}

// ========== PARRY ==========

bool UCombatComponent::AttemptParry()
{
    if (!CanPerformAction() || !bCanParry || bIsParrying)
    {
        UE_LOG(LogTemp, Warning, TEXT("CombatComponent: Cannot parry"));
        return false;
    }

    ExecuteParry();
    return true;
}

void UCombatComponent::ExecuteParry()
{
    if (!OwnerCharacter)
        return;

    bIsParrying = true;
    bCanParry = false;

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Parry window opened"));

    // Jouer l'animation
    if (ParryMontage && OwnerCharacter->GetMesh())
    {
        UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
        if (AnimInstance)
        {
            AnimInstance->Montage_Play(ParryMontage);
        }
    }

    // Effets
    PlayParryEffects();

    // Événement Blueprint
    BP_OnParryAttempted();

    // Ouvrir la fenêtre de parade
    StartParryWindow();
}

void UCombatComponent::StartParryWindow()
{
    // Timer pour fermer la fenêtre
    GetWorld()->GetTimerManager().SetTimer(ParryWindowTimerHandle, this,
        &UCombatComponent::OnParryWindowExpired, ParryWindowDuration, false);
}

void UCombatComponent::EndParryWindow()
{
    bIsParrying = false;

    GetWorld()->GetTimerManager().ClearTimer(ParryWindowTimerHandle);
}

void UCombatComponent::OnParryWindowExpired()
{
    if (!bIsParrying)
        return;

    // La parade a échoué (pas d'attaque pendant la fenêtre)
    bIsParrying = false;

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Parry window expired (failed)"));

    OnParryFailed.Broadcast();

    // Démarrer le cooldown
    StartParryCooldown();
}

bool UCombatComponent::CheckParrySuccess(AActor* Attacker)
{
    if (!bIsParrying || !Attacker)
        return false;

    // Parade réussie !
    bIsParrying = false;

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Parry successful!"));

    // Fermer la fenêtre
    EndParryWindow();

    // Notifier
    OnParrySuccessful.Broadcast();

    // Exécuter le contre
    ExecuteParryCounter(Attacker);

    // Démarrer le cooldown
    StartParryCooldown();

    return true;
}

void UCombatComponent::ExecuteParryCounter(AActor* Attacker)
{
    if (!Attacker || !OwnerCharacter)
        return;

    // Infliger des dégâts augmentés à l'attaquant
    float CounterDamage = LightAttackData.Damage * ParryCounterDamageMultiplier;

    UGameplayStatics::ApplyDamage(
        Attacker,
        CounterDamage,
        OwnerCharacter->GetController(),
        OwnerCharacter,
        UDamageType::StaticClass()
    );

    // Repousser l'attaquant
    ACharacter* AttackerCharacter = Cast<ACharacter>(Attacker);
    if (AttackerCharacter && AttackerCharacter->GetCharacterMovement())
    {
        FVector KnockbackDirection = (Attacker->GetActorLocation() - OwnerCharacter->GetActorLocation()).GetSafeNormal();
        KnockbackDirection.Z = 0.3f;

        AttackerCharacter->LaunchCharacter(KnockbackDirection * 1500.0f, true, true);
    }

    UE_LOG(LogTemp, Log, TEXT("CombatComponent: Parry counter executed on %s for %.1f damage"),
        *Attacker->GetName(), CounterDamage);
}

void UCombatComponent::StartParryCooldown()
{
    GetWorld()->GetTimerManager().SetTimer(ParryCooldownTimerHandle, [this]()
        {
            bCanParry = true;
            UE_LOG(LogTemp, Log, TEXT("CombatComponent: Parry ready"));
        }, ParryCooldown, false);
}

// ========== EFFECTS ==========

void UCombatComponent::PlayMeleeEffects(const FVector& Location)
{
    if (!OwnerCharacter)
        return;

    // Particules
    if (MeleeHitEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), MeleeHitEffect, Location);
    }

    // Son
    if (MeleeHitSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), MeleeHitSound, Location);
    }
}

void UCombatComponent::PlayDashEffects()
{
    if (!OwnerCharacter)
        return;

    // Particules
    if (DashEffect)
    {
        UGameplayStatics::SpawnEmitterAttached(
            DashEffect,
            OwnerCharacter->GetRootComponent(),
            NAME_None,
            FVector::ZeroVector,
            FRotator::ZeroRotator,
            EAttachLocation::KeepRelativeOffset,
            true
        );
    }

    // Son
    if (DashSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), DashSound,
            OwnerCharacter->GetActorLocation());
    }
}

void UCombatComponent::PlayParryEffects()
{
    if (!OwnerCharacter)
        return;

    // Particules
    if (ParryEffect)
    {
        FVector EffectLocation = OwnerCharacter->GetActorLocation() +
            (GetForwardVector() * 100.0f);

        UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ParryEffect, EffectLocation);
    }

    // Son
    if (ParrySound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), ParrySound,
            OwnerCharacter->GetActorLocation());
    }
}

// ========== UTILITIES ==========

bool UCombatComponent::CanPerformAction() const
{
    if (!OwnerCharacter)
        return false;

    // Ne pas autoriser les actions pendant un dash
    if (bIsDashing)
        return false;

    // Vérifier si le personnage est en mouvement contrôlable
    if (OwnerCharacter->GetCharacterMovement() &&
        OwnerCharacter->GetCharacterMovement()->MovementMode == MOVE_None)
        return false;

    return true;
}

FVector UCombatComponent::GetForwardVector() const
{
    if (!OwnerCharacter)
        return FVector::ForwardVector;

    // Utiliser la direction de la caméra si disponible
    if (APlayerController* PC = Cast<APlayerController>(OwnerCharacter->GetController()))
    {
        return PC->GetControlRotation().Vector();
    }

    return OwnerCharacter->GetActorForwardVector();
}
