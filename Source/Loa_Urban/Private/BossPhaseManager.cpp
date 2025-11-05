// Fill out your copyright notice in the Description page of Project Settings.


#include "BossPhaseManager.h"
#include "BossBase.h"
#include "BossAttackPattern.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UBossPhaseManager::UBossPhaseManager()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

}

void UBossPhaseManager::BeginPlay()
{
    Super::BeginPlay();

    Initialize();
}

void UBossPhaseManager::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

// ========== INITIALIZATION ==========

void UBossPhaseManager::Initialize()
{
    // Récupérer le boss propriétaire
    OwnerBoss = Cast<ABossBase>(GetOwner());

    if (!OwnerBoss)
    {
        UE_LOG(LogTemp, Error, TEXT("BossPhaseManager: Owner is not a BossBase!"));
        return;
    }

    // Vérifier qu'il y a au moins une phase
    if (Phases.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: No phases configured. Will use default phase."));

        // Créer une phase par défaut
        FBossPhaseData DefaultPhase;
        DefaultPhase.MovementSpeedMultiplier = 1.0f;
        DefaultPhase.AttackSpeedMultiplier = 1.0f;
        DefaultPhase.PhaseColor = FLinearColor::White;
        Phases.Add(DefaultPhase);
    }

    CurrentPhaseIndex = 0;
    bIsTransitioning = false;

    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Initialized with %d phases"), Phases.Num());
}

// ========== PHASE MANAGEMENT ==========

void UBossPhaseManager::AdvancePhase()
{
    if (CurrentPhaseIndex >= Phases.Num() - 1)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: Already at final phase (%d)"), CurrentPhaseIndex);
        return;
    }

    SetPhase(CurrentPhaseIndex + 1);
}

void UBossPhaseManager::SetPhase(int32 NewPhaseIndex)
{
    if (NewPhaseIndex < 0 || NewPhaseIndex >= Phases.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("BossPhaseManager: Invalid phase index %d (valid range: 0-%d)"),
            NewPhaseIndex, Phases.Num() - 1);
        return;
    }

    if (NewPhaseIndex == CurrentPhaseIndex)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: Already in phase %d"), NewPhaseIndex);
        return;
    }

    if (bIsTransitioning)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: Cannot change phase during transition"));
        return;
    }

    StartPhaseTransition(NewPhaseIndex);
}

void UBossPhaseManager::ResetToFirstPhase()
{
    if (CurrentPhaseIndex == 0)
    {
        UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Already at first phase"));
        return;
    }

    SetPhase(0);
}

void UBossPhaseManager::StartPhaseTransition(int32 NewPhaseIndex)
{
    int32 OldPhaseIndex = CurrentPhaseIndex;
    bIsTransitioning = true;

    // Arrêter le pattern en cours
    StopCurrentPattern();

    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Starting transition from phase %d to phase %d"),
        OldPhaseIndex, NewPhaseIndex);

    // Notifier via Blueprint
    BP_OnPhaseTransitionStarted(OldPhaseIndex, NewPhaseIndex);

    // Délai de transition (pour animations, effets, etc.)
    float TransitionDelay = 0.5f; // Ajustable

    if (OwnerBoss)
    {
        OwnerBoss->GetWorldTimerManager().SetTimer(TransitionTimerHandle, [this, NewPhaseIndex]()
            {
                if (IsValid(this))
                {
                    CompletePhaseTransition(NewPhaseIndex);
                }
            }, TransitionDelay, false);
    }
    else
    {
        // Si pas de boss owner, transition immédiate
        CompletePhaseTransition(NewPhaseIndex);
    }
}

void UBossPhaseManager::CompletePhaseTransition(int32 NewPhaseIndex)
{
    int32 OldPhaseIndex = CurrentPhaseIndex;
    CurrentPhaseIndex = NewPhaseIndex;
    bIsTransitioning = false;

    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Phase transition completed. Now in phase %d"), CurrentPhaseIndex);

    // Notifier les observers
    OnPhaseChanged.Broadcast(OldPhaseIndex, NewPhaseIndex);
    BP_OnPhaseTransitionCompleted(NewPhaseIndex);
}

// ========== PATTERN MANAGEMENT ==========

void UBossPhaseManager::ExecuteCurrentPhasePattern()
{
    if (bIsTransitioning)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: Cannot execute pattern during phase transition"));
        return;
    }

    if (!Phases.IsValidIndex(CurrentPhaseIndex))
    {
        UE_LOG(LogTemp, Error, TEXT("BossPhaseManager: Invalid current phase index %d"), CurrentPhaseIndex);
        return;
    }

    // Sélectionner un pattern aléatoire de la phase courante
    UBossAttackPattern* SelectedPattern = SelectRandomPattern();

    if (SelectedPattern)
    {
        ExecuteSpecificPattern(SelectedPattern->GetClass());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: No patterns available for phase %d"), CurrentPhaseIndex);
    }
}

void UBossPhaseManager::ExecuteSpecificPattern(TSubclassOf<UBossAttackPattern> PatternClass)
{
    if (!PatternClass)
    {
        UE_LOG(LogTemp, Error, TEXT("BossPhaseManager: Invalid pattern class"));
        return;
    }

    if (!OwnerBoss)
    {
        UE_LOG(LogTemp, Error, TEXT("BossPhaseManager: No owner boss to execute pattern on"));
        return;
    }

    if (ActivePattern)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: A pattern is already active. Stopping it first."));
        StopCurrentPattern();
    }

    // Créer une instance du pattern
    ActivePattern = NewObject<UBossAttackPattern>(this, PatternClass);

    if (!ActivePattern)
    {
        UE_LOG(LogTemp, Error, TEXT("BossPhaseManager: Failed to create pattern instance"));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Executing pattern '%s'"), *ActivePattern->PatternName.ToString());

    // Notifier via Blueprint
    BP_OnPatternExecutionStarted(ActivePattern);

    // Exécuter le pattern
    ActivePattern->ExecutePattern(OwnerBoss);

    // Timer pour terminer l'exécution du pattern
    float PatternDuration = ActivePattern->Duration;

    if (OwnerBoss)
    {
        OwnerBoss->GetWorldTimerManager().SetTimer(PatternTimerHandle, this,
            &UBossPhaseManager::OnPatternExecutionComplete, PatternDuration, false);
    }
}

void UBossPhaseManager::StopCurrentPattern()
{
    if (!ActivePattern)
        return;

    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Stopping active pattern '%s'"), *ActivePattern->PatternName.ToString());

    // Annuler le timer
    if (OwnerBoss)
    {
        OwnerBoss->GetWorldTimerManager().ClearTimer(PatternTimerHandle);
    }

    ActivePattern = nullptr;
}

void UBossPhaseManager::OnPatternExecutionComplete()
{
    if (!ActivePattern)
        return;

    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Pattern '%s' execution completed"), *ActivePattern->PatternName.ToString());

    // Notifier via Blueprint
    BP_OnPatternExecutionCompleted();

    // Nettoyer
    ActivePattern = nullptr;
}

UBossAttackPattern* UBossPhaseManager::SelectRandomPattern()
{
    if (!Phases.IsValidIndex(CurrentPhaseIndex))
        return nullptr;

    const FBossPhaseData& CurrentPhaseData = Phases[CurrentPhaseIndex];

    if (CurrentPhaseData.AttackPatterns.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: No attack patterns for phase %d"), CurrentPhaseIndex);
        return nullptr;
    }

    // Sélectionner un pattern aléatoire
    int32 RandomIndex = FMath::RandRange(0, CurrentPhaseData.AttackPatterns.Num() - 1);
    TSubclassOf<UBossAttackPattern> PatternClass = CurrentPhaseData.AttackPatterns[RandomIndex];

    if (!PatternClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: Invalid pattern class at index %d"), RandomIndex);
        return nullptr;
    }

    // Créer et retourner une instance
    return NewObject<UBossAttackPattern>(this, PatternClass);
}

// ========== GETTERS ==========

FBossPhaseData UBossPhaseManager::GetCurrentPhaseData() const
{
    if (Phases.IsValidIndex(CurrentPhaseIndex))
    {
        return Phases[CurrentPhaseIndex];
    }

    UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: Invalid current phase index %d"), CurrentPhaseIndex);
    return FBossPhaseData();
}

// ========== CONFIGURATION ==========

void UBossPhaseManager::SetPhases(const TArray<FBossPhaseData>& NewPhases)
{
    if (NewPhases.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossPhaseManager: Cannot set empty phases array"));
        return;
    }

    Phases = NewPhases;
    CurrentPhaseIndex = 0;
    bIsTransitioning = false;

    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Phases updated (%d phases)"), Phases.Num());
}

void UBossPhaseManager::AddPhase(const FBossPhaseData& NewPhase)
{
    Phases.Add(NewPhase);
    UE_LOG(LogTemp, Log, TEXT("BossPhaseManager: Phase added (total: %d phases)"), Phases.Num());
}

// ========== DEBUG ==========

void UBossPhaseManager::DebugPrintPhaseInfo() const
{
    UE_LOG(LogTemp, Log, TEXT("=== BOSS PHASE MANAGER DEBUG ==="));
    UE_LOG(LogTemp, Log, TEXT("Current Phase: %d / %d"), CurrentPhaseIndex, Phases.Num() - 1);
    UE_LOG(LogTemp, Log, TEXT("Is Transitioning: %s"), bIsTransitioning ? TEXT("Yes") : TEXT("No"));
    UE_LOG(LogTemp, Log, TEXT("Active Pattern: %s"), ActivePattern ? *ActivePattern->PatternName.ToString() : TEXT("None"));

    if (Phases.IsValidIndex(CurrentPhaseIndex))
    {
        const FBossPhaseData& PhaseData = Phases[CurrentPhaseIndex];
        UE_LOG(LogTemp, Log, TEXT("Phase Patterns: %d"), PhaseData.AttackPatterns.Num());
        UE_LOG(LogTemp, Log, TEXT("Movement Speed: %.2fx"), PhaseData.MovementSpeedMultiplier);
        UE_LOG(LogTemp, Log, TEXT("Attack Speed: %.2fx"), PhaseData.AttackSpeedMultiplier);
    }

    UE_LOG(LogTemp, Log, TEXT("================================"));
}
