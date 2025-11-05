// Fill out your copyright notice in the Description page of Project Settings.


#include "BossRushGameState.h"
#include "BossBase.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"

ABossRushGameState::ABossRushGameState()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ABossRushGameState::BeginPlay()
{
    Super::BeginPlay();
}

// ========== REPLICATION ==========

void ABossRushGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ABossRushGameState, CurrentBossIndex);
    DOREPLIFETIME(ABossRushGameState, TotalBosses);
    DOREPLIFETIME(ABossRushGameState, BossesDefeated);
    DOREPLIFETIME(ABossRushGameState, CurrentScore);
    DOREPLIFETIME(ABossRushGameState, HighScore);
    DOREPLIFETIME(ABossRushGameState, TotalRunTime);
    DOREPLIFETIME(ABossRushGameState, PlayerDeaths);
    DOREPLIFETIME(ABossRushGameState, TotalDamageDealt);
    DOREPLIFETIME(ABossRushGameState, TotalDamageTaken);
    DOREPLIFETIME(ABossRushGameState, bIsRunActive);
    DOREPLIFETIME(ABossRushGameState, bIsRunCompleted);
    DOREPLIFETIME(ABossRushGameState, bIsInBossFight);
}

void ABossRushGameState::OnRep_CurrentBossIndex()
{
    OnBossIndexChanged.Broadcast(CurrentBossIndex);
}

void ABossRushGameState::OnRep_Score()
{
    OnScoreChanged.Broadcast(CurrentScore);
}

// ========== RUN MANAGEMENT ==========

void ABossRushGameState::StartRun(int32 NumberOfBosses)
{
    if (bIsRunActive)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossRushGameState: Run already active"));
        return;
    }

    // Réinitialiser l'état
    CurrentBossIndex = 0;
    TotalBosses = NumberOfBosses;
    BossesDefeated = 0;
    CurrentScore = 0;
    TotalRunTime = 0.0f;
    PlayerDeaths = 0;
    TotalDamageDealt = 0;
    TotalDamageTaken = 0;
    BossStatsList.Empty();

    bIsRunActive = true;
    bIsRunCompleted = false;
    bIsInBossFight = false;

    UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Run started with %d bosses"), TotalBosses);

    BP_OnRunStarted();
}

void ABossRushGameState::StartBossFight(ABossBase* Boss)
{
    if (!Boss)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameState: Cannot start boss fight with null boss"));
        return;
    }

    CurrentBoss = Boss;
    bIsInBossFight = true;
    CurrentBossFightStartTime = GetWorld()->GetTimeSeconds();

    UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Boss fight started with %s"), *Boss->GetName());

    BP_OnBossFightStarted(Boss);
}

void ABossRushGameState::EndBossFight(bool bBossDefeated)
{
    if (!bIsInBossFight)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossRushGameState: No active boss fight to end"));
        return;
    }

    float FightDuration = GetWorld()->GetTimeSeconds() - CurrentBossFightStartTime;
    TotalRunTime += FightDuration;

    if (bBossDefeated)
    {
        BossesDefeated++;

        // Enregistrer les stats du boss
        if (CurrentBoss)
        {
            RecordBossDefeat(CurrentBoss->GetName(), FightDuration);

            // Ajouter des points bonus basés sur la performance
            int32 BasePoints = 1000;
            int32 TimeBonus = FMath::Max(0, 500 - static_cast<int32>(FightDuration * 10));
            AddScore(BasePoints + TimeBonus);
        }

        UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Boss defeated! (%d/%d)"), BossesDefeated, TotalBosses);
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Boss fight ended without victory"));
    }

    bIsInBossFight = false;
    CurrentBoss = nullptr;

    BP_OnBossFightEnded(bBossDefeated);

    // Vérifier si tous les boss sont vaincus
    if (BossesDefeated >= TotalBosses)
    {
        CompleteRun();
    }
}

void ABossRushGameState::CompleteRun()
{
    if (!bIsRunActive)
    {
        UE_LOG(LogTemp, Warning, TEXT("BossRushGameState: No active run to complete"));
        return;
    }

    bIsRunActive = false;
    bIsRunCompleted = true;

    // Mettre à jour le high score si nécessaire
    if (CurrentScore > HighScore)
    {
        HighScore = CurrentScore;
        UE_LOG(LogTemp, Log, TEXT("BossRushGameState: New high score! %d"), HighScore);
    }

    UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Run completed!"));
    UE_LOG(LogTemp, Log, TEXT("  - Total Time: %.2f seconds"), TotalRunTime);
    UE_LOG(LogTemp, Log, TEXT("  - Final Score: %d"), CurrentScore);
    UE_LOG(LogTemp, Log, TEXT("  - Deaths: %d"), PlayerDeaths);

    OnAllBossesDefeated.Broadcast();
    BP_OnRunCompleted();
}

void ABossRushGameState::ResetRun()
{
    CurrentBossIndex = 0;
    TotalBosses = 0;
    BossesDefeated = 0;
    CurrentScore = 0;
    TotalRunTime = 0.0f;
    PlayerDeaths = 0;
    TotalDamageDealt = 0;
    TotalDamageTaken = 0;
    BossStatsList.Empty();
    CurrentBoss = nullptr;

    bIsRunActive = false;
    bIsRunCompleted = false;
    bIsInBossFight = false;

    UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Run reset"));
}

// ========== BOSS MANAGEMENT ==========

void ABossRushGameState::SetCurrentBoss(ABossBase* Boss)
{
    CurrentBoss = Boss;
}

void ABossRushGameState::IncrementBossIndex()
{
    CurrentBossIndex++;
    OnBossIndexChanged.Broadcast(CurrentBossIndex);

    UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Boss index incremented to %d"), CurrentBossIndex);
}

// ========== SCORE ==========

void ABossRushGameState::AddScore(int32 Points)
{
    SetScore(CurrentScore + Points);
}

void ABossRushGameState::SetScore(int32 NewScore)
{
    CurrentScore = FMath::Max(0, NewScore);
    OnScoreChanged.Broadcast(CurrentScore);
}

// ========== STATS ==========

void ABossRushGameState::RecordDamageDealt(int32 Damage)
{
    TotalDamageDealt += Damage;
}

void ABossRushGameState::RecordDamageTaken(int32 Damage)
{
    TotalDamageTaken += Damage;
}

void ABossRushGameState::RecordPlayerDeath()
{
    PlayerDeaths++;

    // Pénalité de score
    AddScore(-500);

    UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Player death recorded (Total: %d)"), PlayerDeaths);
}

void ABossRushGameState::RecordBossDefeat(const FString& BossName, float TimeTaken)
{
    FBossStats Stats;
    Stats.BossName = BossName;
    Stats.TimeToDefeat = TimeTaken;
    Stats.bDefeated = true;

    BossStatsList.Add(Stats);

    UE_LOG(LogTemp, Log, TEXT("BossRushGameState: Boss '%s' defeated in %.2f seconds"), *BossName, TimeTaken);
}

// ========== GETTERS ==========

float ABossRushGameState::GetProgressPercent() const
{
    if (TotalBosses == 0)
        return 0.0f;

    return static_cast<float>(BossesDefeated) / static_cast<float>(TotalBosses);
}