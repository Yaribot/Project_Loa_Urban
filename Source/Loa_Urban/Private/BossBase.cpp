// BossBase.cpp
#include "BossBase.h"
#include "HealthComponent.h"
#include "BossPhaseManager.h"
#include "BossAttackPattern.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABossBase::ABossBase()
{
    PrimaryActorTick.bCanEverTick = true;

    // Créer les composants
    HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
    PhaseManager = CreateDefaultSubobject<UBossPhaseManager>(TEXT("PhaseManager"));

    // Configuration par défaut du movement
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed = 400.0f;
        Movement->bOrientRotationToMovement = true;
        Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    }
}

void ABossBase::BeginPlay()
{
    Super::BeginPlay();

    // S'abonner aux événements du HealthComponent
    if (HealthComponent)
    {
        HealthComponent->OnHealthChanged.AddDynamic(this, &ABossBase::OnHealthChanged);
        HealthComponent->OnPhaseThresholdReached.AddDynamic(this, &ABossBase::OnPhaseThresholdReached);
        HealthComponent->OnDeath.AddDynamic(this, &ABossBase::OnDeath);
    }

    // Configurer le PhaseManager avec nos phases
    if (PhaseManager && Phases.Num() > 0)
    {
        PhaseManager->SetPhases(Phases);

        // S'abonner aux événements du PhaseManager
        PhaseManager->OnPhaseChanged.AddDynamic(this, &ABossBase::OnPhaseManagerPhaseChanged);
    }

    // Initialiser les phases
    InitializePhases();

    // Trouver le joueur comme cible initiale
    UpdateTarget();
}

void ABossBase::OnPhaseManagerPhaseChanged(int32 OldPhase, int32 NewPhase)
{
    CurrentPhaseIndex = NewPhase;

    // Appliquer les modificateurs
    ApplyPhaseModifiers(NewPhase);

    // Notifier
    OnPhaseChanged.Broadcast(NewPhase);
    BP_OnPhaseChanged(NewPhase);
    OnPhaseChangeInternal(NewPhase);
}

void ABossBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Ne pas update le comportement pendant les transitions
    if (bIsTransitioning)
        return;

    // Update le comportement de combat
    UpdateCombatBehavior(DeltaTime);
}

// ========== INITIALIZATION ==========

void ABossBase::InitializePhases()
{
    if (Phases.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossBase: No phases configured for %s"), *GetName());
        return;
    }

    // Configurer les seuils de phase dans le HealthComponent
    if (HealthComponent && Phases.Num() > 1)
    {
        TArray<float> Thresholds;
        float ThresholdStep = 1.0f / Phases.Num();

        for (int32 i = 1; i < Phases.Num(); i++)
        {
            float Threshold = 1.0f - (ThresholdStep * i);
            Thresholds.Add(Threshold);
        }

        HealthComponent->SetPhaseThresholds(Thresholds);
    }

    // Appliquer les modificateurs de la phase initiale
    ApplyPhaseModifiers(0);
}

// ========== PHASE MANAGEMENT ==========

//void ABossBase::OnPhaseManagerPhaseChanged(int32 OldPhase, int32 NewPhase)
//{
//    CurrentPhaseIndex = NewPhase;
//
//    // Appliquer les modificateurs
//    ApplyPhaseModifiers(NewPhase);
//
//    // Notifier
//    OnPhaseChanged.Broadcast(NewPhase);
//    BP_OnPhaseChanged(NewPhase);
//    OnPhaseChangeInternal(NewPhase);
//}

void ABossBase::TransitionToNextPhase()
{
    int32 NextPhase = CurrentPhaseIndex + 1;

    if (NextPhase >= Phases.Num())
    {
        UE_LOG(LogTemp, Warning, TEXT("BossBase: No more phases available"));
        return;
    }

    ExecutePhaseTransition(NextPhase);
}

void ABossBase::ExecutePhaseTransition(int32 NewPhaseIndex)
{
    if (NewPhaseIndex < 0 || NewPhaseIndex >= Phases.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("BossBase: Invalid phase index %d"), NewPhaseIndex);
        return;
    }

    int32 OldPhase = CurrentPhaseIndex;
    bIsTransitioning = true;

    // Arrêter toutes les attaques en cours
    bIsAttacking = false;
    GetWorldTimerManager().ClearTimer(AttackTimerHandle);
    GetWorldTimerManager().ClearTimer(PatternCooldownHandle);

    // Rendre invulnérable pendant la transition si configuré
    if (bIsInvulnerableDuringTransition && HealthComponent)
    {
        // TODO: Ajouter un flag d'invulnérabilité au HealthComponent
    }

    // Événement Blueprint
    BP_OnPhaseTransitionStart(OldPhase, NewPhaseIndex);

    UE_LOG(LogTemp, Log, TEXT("BossBase: Transitioning from phase %d to %d"), OldPhase, NewPhaseIndex);

    // Timer pour compléter la transition
    FTimerHandle TransitionTimer;
    GetWorldTimerManager().SetTimer(TransitionTimer, [this, NewPhaseIndex]()
        {
            if (IsValidLowLevel())
            {
                CurrentPhaseIndex = NewPhaseIndex;
                CompletePhaseTransition();
            }
        }, PhaseTransitionDuration, false);
}

void ABossBase::CompletePhaseTransition()
{
    bIsTransitioning = false;

    // Appliquer les modificateurs de la nouvelle phase
    ApplyPhaseModifiers(CurrentPhaseIndex);

    // Retirer l'invulnérabilité
    if (bIsInvulnerableDuringTransition && HealthComponent)
    {
        // TODO: Retirer le flag d'invulnérabilité
    }

    // Notifier les observateurs
    OnPhaseChanged.Broadcast(CurrentPhaseIndex);
    BP_OnPhaseChanged(CurrentPhaseIndex);
    BP_OnPhaseTransitionEnd(CurrentPhaseIndex);
    OnPhaseChangeInternal(CurrentPhaseIndex);

    UE_LOG(LogTemp, Log, TEXT("BossBase: Phase transition completed. Now in phase %d"), CurrentPhaseIndex);
}

void ABossBase::ApplyPhaseModifiers(int32 PhaseIndex)
{
    if (!Phases.IsValidIndex(PhaseIndex))
        return;

    const FBossPhaseData& PhaseData = Phases[PhaseIndex];

    // Appliquer le multiplicateur de vitesse
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        float BaseSpeed = 400.0f; // Ou stocker la vitesse de base
        Movement->MaxWalkSpeed = BaseSpeed * PhaseData.MovementSpeedMultiplier;
    }

    // TODO: Appliquer d'autres modificateurs (vitesse d'attaque, etc.)

    UE_LOG(LogTemp, Log, TEXT("BossBase: Applied phase %d modifiers (Speed: %.2f)"),
        PhaseIndex, PhaseData.MovementSpeedMultiplier);
}

// ========== COMBAT BEHAVIOR ==========

void ABossBase::UpdateCombatBehavior(float DeltaTime)
{
    // Update la cible si nécessaire
    if (!CurrentTarget || !IsValid(CurrentTarget))
    {
        UpdateTarget();
    }

    if (!CurrentTarget)
    {
        IdleBehavior();
        return;
    }

    // Comportement de combat
    CombatBehavior();
}

void ABossBase::CombatBehavior()
{
    // Si on n'attaque pas et qu'on n'est pas en cooldown, lancer une attaque
    if (!bIsAttacking && !GetWorldTimerManager().IsTimerActive(PatternCooldownHandle))
    {
        SelectAndExecutePattern();
    }
}

void ABossBase::IdleBehavior()
{
    // Comportement par défaut: chercher un joueur
    UpdateTarget();
}

void ABossBase::PhaseBehavior()
{
    // Override dans les classes dérivées pour comportement spécifique par phase
}

void ABossBase::SelectAndExecutePattern()
{
    if (!Phases.IsValidIndex(CurrentPhaseIndex))
        return;

    const FBossPhaseData& CurrentPhaseData = Phases[CurrentPhaseIndex];

    if (CurrentPhaseData.AttackPatterns.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossBase: No attack patterns for phase %d"), CurrentPhaseIndex);
        return;
    }

    // Sélectionner un pattern aléatoire pour cette phase
    int32 RandomIndex = FMath::RandRange(0, CurrentPhaseData.AttackPatterns.Num() - 1);
    TSubclassOf<UBossAttackPattern> PatternClass = CurrentPhaseData.AttackPatterns[RandomIndex];

    if (!PatternClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossBase: Invalid pattern class"));
        return;
    }

    // Créer une instance du pattern
    UBossAttackPattern* Pattern = NewObject<UBossAttackPattern>(this, PatternClass);

    if (Pattern)
    {
        ExecutePattern(Pattern);
    }
}

void ABossBase::ExecutePattern(UBossAttackPattern* Pattern)
{
    if (!Pattern)
        return;

    CurrentPattern = Pattern;
    bIsAttacking = true;

    // Événement Blueprint
    BP_OnPatternStarted(Pattern);

    UE_LOG(LogTemp, Log, TEXT("BossBase: Executing pattern: %s"), *Pattern->PatternName.ToString());

    // Exécuter le pattern
    Pattern->ExecutePattern(this);

    // Timer pour terminer l'attaque
    GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &ABossBase::OnPatternCompleted,
        Pattern->Duration, false);
}

void ABossBase::OnPatternCompleted()
{
    bIsAttacking = false;

    if (CurrentPattern)
    {
        // Commencer le cooldown
        float Cooldown = CurrentPattern->Cooldown;
        GetWorldTimerManager().SetTimer(PatternCooldownHandle, []() {}, Cooldown, false);

        UE_LOG(LogTemp, Log, TEXT("BossBase: Pattern completed. Cooldown: %.2f"), Cooldown);

        CurrentPattern = nullptr;
    }
}

// ========== TARGET MANAGEMENT ==========

void ABossBase::UpdateTarget()
{
    // Trouver le joueur le plus proche
    APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

    if (Player)
    {
        float Distance = FVector::Dist(GetActorLocation(), Player->GetActorLocation());

        if (Distance <= DetectionRange)
        {
            SetTarget(Player);
        }
    }
}

void ABossBase::SetTarget(AActor* NewTarget)
{
    CurrentTarget = NewTarget;

    if (CurrentTarget)
    {
        UE_LOG(LogTemp, Log, TEXT("BossBase: Target set to %s"), *CurrentTarget->GetName());
    }
}

bool ABossBase::IsTargetInRange(float Range) const
{
    if (!CurrentTarget)
        return false;

    return GetDistanceToTarget() <= Range;
}

float ABossBase::GetDistanceToTarget() const
{
    if (!CurrentTarget)
        return MAX_FLT;

    return FVector::Dist(GetActorLocation(), CurrentTarget->GetActorLocation());
}

// ========== EVENT CALLBACKS ==========

void ABossBase::OnHealthChanged(float NewHealth, float MaxHealth)
{
    float HealthPercent = NewHealth / MaxHealth;
    UE_LOG(LogTemp, Log, TEXT("BossBase: Health changed to %.1f (%.1f%%)"), NewHealth, HealthPercent * 100.0f);
}

void ABossBase::OnPhaseThresholdReached(int32 PhaseIndex)
{
    UE_LOG(LogTemp, Warning, TEXT("BossBase: Phase threshold reached for phase %d"), PhaseIndex);

    // Transition vers la phase suivante
    TransitionToNextPhase();
}

void ABossBase::OnDeath()
{
    UE_LOG(LogTemp, Warning, TEXT("BossBase: Boss defeated!"));

    EndBossFight();
}

// ========== BOSS FIGHT CONTROL ==========

void ABossBase::StartBossFight()
{
    UE_LOG(LogTemp, Log, TEXT("BossBase: Boss fight started!"));

    // Réinitialiser l'état
    CurrentPhaseIndex = 0;
    bIsAttacking = false;
    bIsTransitioning = false;

    // Trouver la cible
    UpdateTarget();

    // TODO: Déclencher musique, verrouiller l'arène, etc.
}

void ABossBase::EndBossFight()
{
    // Arrêter tous les timers
    GetWorldTimerManager().ClearAllTimersForObject(this);

    bIsAttacking = false;
    bIsTransitioning = false;

    // Notifier les observateurs
    OnBossDefeated.Broadcast();
    BP_OnBossDefeated();
    OnBossDefeatedInternal();

    // TODO: Récompenses, unlock arène, cinématique, etc.
}

// ========== VIRTUAL FUNCTIONS ==========

void ABossBase::OnPhaseChangeInternal(int32 NewPhase)
{
    // Override dans les boss spécifiques
}

void ABossBase::OnBossDefeatedInternal()
{
    // Override dans les boss spécifiques
}

TSubclassOf<UBossAttackPattern> ABossBase::SelectAttackPattern()
{
    // Override pour une logique de sélection custom
    return nullptr;
}
