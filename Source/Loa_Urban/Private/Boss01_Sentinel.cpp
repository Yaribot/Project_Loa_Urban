// Fill out your copyright notice in the Description page of Project Settings.


#include "Boss01_Sentinel.h"
#include "HealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "BossAttackPattern.h"
#include "CircularProjectilePattern.h"
#include "ChargeAttackPattern.h"
#include "AreaDenialPattern.h"
#include "DrawDebugHelpers.h"

ABoss01_Sentinel::ABoss01_Sentinel()
{
    PrimaryActorTick.bCanEverTick = true;

    // Créer le mesh du bouclier
    ShieldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShieldMesh"));
    ShieldMesh->SetupAttachment(GetMesh());
    ShieldMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Créer l'effet d'aura
    AuraEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AuraEffect"));
    AuraEffect->SetupAttachment(GetRootComponent());

    // Configuration par défaut
    CurrentState = ESentinelState::Idle;
    CurrentShieldHealth = ShieldHealth;

}

void ABoss01_Sentinel::BeginPlay()
{
    Super::BeginPlay();

    InitializeSentinel();
}

void ABoss01_Sentinel::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    UpdateSentinelBehavior(DeltaTime);
}

// ========== INITIALIZATION ==========

void ABoss01_Sentinel::InitializeSentinel()
{
    // Configuration des phases si pas fait en Blueprint
    if (Phases.Num() == 0)
    {
        // Phase 1: Défensif avec bouclier
        FBossPhaseData Phase1;
        Phase1.MovementSpeedMultiplier = 1.0f;
        Phase1.AttackSpeedMultiplier = 1.0f;
        Phase1.PhaseColor = FLinearColor(0.0f, 0.5f, 1.0f); // Bleu
        Phase1.AttackPatterns.Add(UCircularProjectilePattern::StaticClass());
        Phases.Add(Phase1);

        // Phase 2: Plus agressif, téléportation
        FBossPhaseData Phase2;
        Phase2.MovementSpeedMultiplier = 1.3f;
        Phase2.AttackSpeedMultiplier = 1.2f;
        Phase2.PhaseColor = FLinearColor(1.0f, 0.5f, 0.0f); // Orange
        Phase2.AttackPatterns.Add(UCircularProjectilePattern::StaticClass());
        Phase2.AttackPatterns.Add(UChargeAttackPattern::StaticClass());
        Phases.Add(Phase2);

        // Phase 3: Enragé
        FBossPhaseData Phase3;
        Phase3.MovementSpeedMultiplier = 1.6f;
        Phase3.AttackSpeedMultiplier = 1.5f;
        Phase3.PhaseColor = FLinearColor(1.0f, 0.0f, 0.0f); // Rouge
        Phase3.AttackPatterns.Add(UCircularProjectilePattern::StaticClass());
        Phase3.AttackPatterns.Add(UChargeAttackPattern::StaticClass());
        Phase3.AttackPatterns.Add(UAreaDenialPattern::StaticClass());
        Phases.Add(Phase3);
    }

    // Activer le bouclier
    if (bHasEnergyShield)
    {
        ActivateShield();
    }

    // Initialiser les visuels
    UpdateAuraEffect(0);

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Initialized with %d phases"), Phases.Num());
}

void ABoss01_Sentinel::UpdateSentinelBehavior(float DeltaTime)
{
    // Régénération du bouclier si applicable
    if (bHasEnergyShield && bShieldActive && CurrentShieldHealth < ShieldHealth)
    {
        // La régénération est gérée par le timer
    }

    // Comportement selon l'état
    switch (CurrentState)
    {
    case ESentinelState::Idle:
        // Comportement idle
        break;

    case ESentinelState::Patrol:
        // Comportement de patrouille
        break;

    case ESentinelState::Aggressive:
        // Comportement agressif (géré par BossBase)
        break;

    case ESentinelState::Enraged:
        // Comportement enragé - plus agressif
        break;
    }
}

// ========== SHIELD MANAGEMENT ==========

void ABoss01_Sentinel::ActivateShield()
{
    if (!bHasEnergyShield)
        return;

    bShieldActive = true;
    CurrentShieldHealth = ShieldHealth;

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Shield activated"));

    UpdateShieldVisuals();
}

void ABoss01_Sentinel::DeactivateShield()
{
    bShieldActive = false;
    CurrentShieldHealth = 0.0f;

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Shield deactivated"));

    UpdateShieldVisuals();
}

void ABoss01_Sentinel::DamageShield(float Damage)
{
    if (!bShieldActive || Damage <= 0.0f)
        return;

    CurrentShieldHealth = FMath::Max(0.0f, CurrentShieldHealth - Damage);

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Shield damaged (%.1f/%.1f)"), CurrentShieldHealth, ShieldHealth);

    // Arrêter la régénération
    GetWorldTimerManager().ClearTimer(ShieldRegenTimerHandle);
    GetWorldTimerManager().ClearTimer(ShieldRegenDelayTimerHandle);

    UpdateShieldVisuals();

    // Vérifier si le bouclier est cassé
    if (CurrentShieldHealth <= 0.0f)
    {
        OnShieldBroken();
    }
    else
    {
        // Redémarrer le délai de régénération
        GetWorldTimerManager().SetTimer(ShieldRegenDelayTimerHandle, this,
            &ABoss01_Sentinel::StartShieldRegen, ShieldRegenDelay, false);
    }
}

void ABoss01_Sentinel::StartShieldRegen()
{
    if (!bShieldActive || CurrentShieldHealth >= ShieldHealth)
        return;

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Shield regeneration started"));

    // Régénérer le bouclier progressivement
    GetWorldTimerManager().SetTimer(ShieldRegenTimerHandle, this,
        &ABoss01_Sentinel::RegenerateShield, 0.1f, true);
}

void ABoss01_Sentinel::RegenerateShield()
{
    if (!bShieldActive)
    {
        GetWorldTimerManager().ClearTimer(ShieldRegenTimerHandle);
        return;
    }

    float OldHealth = CurrentShieldHealth;
    CurrentShieldHealth = FMath::Min(ShieldHealth, CurrentShieldHealth + (ShieldRegenRate * 0.1f));

    UpdateShieldVisuals();

    // Arrêter si complètement régénéré
    if (CurrentShieldHealth >= ShieldHealth)
    {
        GetWorldTimerManager().ClearTimer(ShieldRegenTimerHandle);
        OnShieldRestored();
    }
}

void ABoss01_Sentinel::OnShieldBroken()
{
    bShieldActive = false;

    UE_LOG(LogTemp, Warning, TEXT("Sentinel: Shield broken!"));

    UpdateShieldVisuals();
    BP_OnShieldBroken();

    // Téléporter en réaction
    if (bCanTeleport)
    {
        TeleportToRandomLocation();
    }

    // Régénérer après un délai plus long
    GetWorldTimerManager().SetTimer(ShieldRegenDelayTimerHandle, [this]()
        {
            ActivateShield();
        }, ShieldRegenDelay * 3.0f, false);
}

void ABoss01_Sentinel::OnShieldRestored()
{
    UE_LOG(LogTemp, Log, TEXT("Sentinel: Shield fully restored"));

    BP_OnShieldRestored();
}

float ABoss01_Sentinel::GetShieldHealthPercent() const
{
    if (ShieldHealth <= 0.0f)
        return 0.0f;

    return CurrentShieldHealth / ShieldHealth;
}

void ABoss01_Sentinel::UpdateShieldVisuals()
{
    if (!ShieldMesh)
        return;

    // Afficher/cacher le bouclier
    ShieldMesh->SetVisibility(bShieldActive);

    // Ajuster l'opacité selon la vie du bouclier
    if (bShieldActive)
    {
        float ShieldPercent = GetShieldHealthPercent();
        // TODO: Modifier le matériau du bouclier pour refléter sa vie
        // Exemple: ShieldMesh->SetScalarParameterValueOnMaterials("Opacity", ShieldPercent);
    }
}

// ========== TELEPORTATION ==========

void ABoss01_Sentinel::PerformTeleport(FVector TargetLocation)
{
    if (!bCanTeleport)
    {
        UE_LOG(LogTemp, Warning, TEXT("Sentinel: Cannot teleport (on cooldown)"));
        return;
    }

    ExecuteTeleport(TargetLocation);
}

void ABoss01_Sentinel::TeleportToRandomLocation()
{
    FVector TargetLocation = FindValidTeleportLocation();

    if (!TargetLocation.IsZero())
    {
        PerformTeleport(TargetLocation);
    }
}

void ABoss01_Sentinel::ExecuteTeleport(FVector TargetLocation)
{
    FVector FromLocation = GetActorLocation();

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Teleporting from %s to %s"),
        *FromLocation.ToString(), *TargetLocation.ToString());

    // Effet de départ
    PlayTeleportEffect(FromLocation);

    // Téléportation
    SetActorLocation(TargetLocation);

    // Effet d'arrivée
    PlayTeleportEffect(TargetLocation);

    // Événements
    BP_OnTeleport(FromLocation, TargetLocation);

    // Démarrer le cooldown
    StartTeleportCooldown();
}

void ABoss01_Sentinel::StartTeleportCooldown()
{
    bCanTeleport = false;

    GetWorldTimerManager().SetTimer(TeleportCooldownTimerHandle, [this]()
        {
            bCanTeleport = true;
            UE_LOG(LogTemp, Log, TEXT("Sentinel: Teleport ready"));
        }, TeleportCooldown, false);
}

FVector ABoss01_Sentinel::FindValidTeleportLocation()
{
    if (!CurrentTarget)
        return FVector::ZeroVector;

    FVector PlayerLocation = CurrentTarget->GetActorLocation();

    // Chercher une position aléatoire autour du joueur
    for (int32 i = 0; i < 10; i++)
    {
        float Angle = FMath::FRandRange(0.0f, 360.0f);
        float Distance = FMath::FRandRange(TeleportRange * 0.5f, TeleportRange);

        FVector Offset = FVector(
            FMath::Cos(FMath::DegreesToRadians(Angle)) * Distance,
            FMath::Sin(FMath::DegreesToRadians(Angle)) * Distance,
            0.0f
        );

        FVector TestLocation = PlayerLocation + Offset;

        // Vérifier que la position est valide (sur le sol, pas de collision)
        FHitResult HitResult;
        FVector Start = TestLocation + FVector(0, 0, 500);
        FVector End = TestLocation - FVector(0, 0, 500);

        if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility))
        {
            return HitResult.Location + FVector(0, 0, 100); // Légèrement au-dessus du sol
        }
    }

    return FVector::ZeroVector;
}

void ABoss01_Sentinel::PlayTeleportEffect(FVector Location)
{
    // TODO: Spawner effet Niagara de téléportation
    // UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), TeleportEffect, Location);

    // Debug visual
    DrawDebugSphere(GetWorld(), Location, 200.0f, 12, FColor::Cyan, false, 2.0f);
}

// ========== STATE MANAGEMENT ==========

void ABoss01_Sentinel::SetSentinelState(ESentinelState NewState)
{
    if (CurrentState == NewState)
        return;

    ESentinelState OldState = CurrentState;
    CurrentState = NewState;

    UE_LOG(LogTemp, Log, TEXT("Sentinel: State changed from %d to %d"), (int32)OldState, (int32)NewState);

    // Comportement spécifique selon l'état
    switch (NewState)
    {
    case ESentinelState::Aggressive:
        // Devenir plus agressif
        if (UCharacterMovementComponent* Movement = GetCharacterMovement())
        {
            Movement->MaxWalkSpeed *= 1.2f;
        }
        break;

    case ESentinelState::Enraged:
        EnterEnragedMode();
        break;

    default:
        break;
    }
}

// ========== PHASE TRANSITIONS ==========

void ABoss01_Sentinel::OnPhaseChangeInternal(int32 NewPhase)
{
    Super::OnPhaseChangeInternal(NewPhase);

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Entering phase %d"), NewPhase);

    // Mettre à jour les effets visuels
    UpdateAuraEffect(NewPhase);

    // Comportements spécifiques par phase
    switch (NewPhase)
    {
    case 1:
        TransitionToPhase2();
        break;

    case 2:
        TransitionToPhase3();
        break;

    default:
        break;
    }
}

void ABoss01_Sentinel::TransitionToPhase2()
{
    UE_LOG(LogTemp, Log, TEXT("Sentinel: Phase 2 - Aggressive mode"));

    SetSentinelState(ESentinelState::Aggressive);

    // Téléporter immédiatement
    if (bCanTeleport)
    {
        TeleportToRandomLocation();
    }

    // Réduire le cooldown de téléportation
    TeleportCooldown *= 0.75f;
}

void ABoss01_Sentinel::TransitionToPhase3()
{
    UE_LOG(LogTemp, Log, TEXT("Sentinel: Phase 3 - Enraged mode"));

    SetSentinelState(ESentinelState::Enraged);

    // Désactiver le bouclier de façon permanente
    if (bShieldActive)
    {
        DeactivateShield();
        bHasEnergyShield = false;
    }
}

void ABoss01_Sentinel::EnterEnragedMode()
{
    bIsEnraged = true;

    UE_LOG(LogTemp, Warning, TEXT("Sentinel: ENRAGED!"));

    // Boost de vitesse
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed *= 1.5f;
    }

    // Réduire encore plus le cooldown de téléportation
    TeleportCooldown *= 0.5f;

    BP_OnEnraged();
}

// ========== DAMAGE HANDLING ==========

float ABoss01_Sentinel::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    // Si le bouclier est actif, les dégâts vont au bouclier
    if (bShieldActive && CurrentShieldHealth > 0.0f)
    {
        DamageShield(DamageAmount);
        return 0.0f; // Pas de dégâts sur la vie
    }

    // Sinon, dégâts normaux
    return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

// ========== PATTERN SELECTION ==========

TSubclassOf<UBossAttackPattern> ABoss01_Sentinel::SelectAttackPattern()
{
    // Sélection intelligente des patterns selon la phase et l'état

    if (!Phases.IsValidIndex(CurrentPhaseIndex))
        return nullptr;

    const FBossPhaseData& CurrentPhaseData = Phases[CurrentPhaseIndex];

    if (CurrentPhaseData.AttackPatterns.Num() == 0)
        return nullptr;

    // En phase enragée, préférer les patterns agressifs
    if (bIsEnraged && CurrentPhaseData.AttackPatterns.Num() > 1)
    {
        // Utiliser les 2 derniers patterns (généralement les plus agressifs)
        int32 RandomIndex = FMath::RandRange(CurrentPhaseData.AttackPatterns.Num() - 2,
            CurrentPhaseData.AttackPatterns.Num() - 1);
        return CurrentPhaseData.AttackPatterns[RandomIndex];
    }

    // Sélection aléatoire normale
    int32 RandomIndex = FMath::RandRange(0, CurrentPhaseData.AttackPatterns.Num() - 1);
    return CurrentPhaseData.AttackPatterns[RandomIndex];
}

// ========== VISUAL EFFECTS ==========

void ABoss01_Sentinel::UpdateAuraEffect(int32 PhaseIndex)
{
    if (!AuraEffect || !Phases.IsValidIndex(PhaseIndex))
        return;

    const FBossPhaseData& PhaseData = Phases[PhaseIndex];

    // TODO: Changer la couleur de l'aura selon la phase
    // AuraEffect->SetColorParameter("AuraColor", PhaseData.PhaseColor);

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Aura updated for phase %d"), PhaseIndex);
}

// ========== DEFEAT ==========

void ABoss01_Sentinel::OnBossDefeatedInternal()
{
    Super::OnBossDefeatedInternal();

    UE_LOG(LogTemp, Log, TEXT("Sentinel: Defeated!"));

    // Désactiver le bouclier
    if (bShieldActive)
    {
        DeactivateShield();
    }

    // Arrêter tous les timers
    GetWorldTimerManager().ClearTimer(ShieldRegenTimerHandle);
    GetWorldTimerManager().ClearTimer(ShieldRegenDelayTimerHandle);
    GetWorldTimerManager().ClearTimer(TeleportCooldownTimerHandle);

    // TODO: Animation de défaite, effets, etc.
}

//#if !UE_BUILD_SHIPPING
//void ABoss01_Sentinel::DebugSetPhase(int32 PhaseIndex)
//{
//    if (PhaseIndex >= 0 && PhaseIndex < Phases.Num())
//    {
//        TransitionToPhase(PhaseIndex);
//    }
//}
//
//void ABoss01_Sentinel::DebugBreakShield()
//{
//    if (bShieldActive)
//    {
//        OnShieldBroken();
//    }
//}
//
//void ABoss01_Sentinel::DebugTeleport()
//{
//    TeleportToRandomLocation();
//}
//#endif
