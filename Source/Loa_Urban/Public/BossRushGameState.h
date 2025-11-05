// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "BossRushGameState.generated.h"

class ABossBase;

// Delegate pour les événements du game state
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossIndexChanged, int32, NewBossIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScoreChanged, int32, NewScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllBossesDefeated);

// Structure pour les stats d'un boss
USTRUCT(BlueprintType)
struct FBossStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FString BossName;

    UPROPERTY(BlueprintReadOnly)
    float TimeToDefeat = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    int32 DamageTaken = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 DamageDealt = 0;

    UPROPERTY(BlueprintReadOnly)
    bool bDefeated = false;

    UPROPERTY(BlueprintReadOnly)
    int32 DeathCount = 0;
};

UCLASS()
class LOA_URBAN_API ABossRushGameState : public AGameStateBase
{
	GENERATED_BODY()
	
public:
    ABossRushGameState();

protected:
    virtual void BeginPlay() override;

    // ========== BOSS PROGRESSION ==========
protected:
    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Progression", ReplicatedUsing = OnRep_CurrentBossIndex)
    int32 CurrentBossIndex = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Progression", Replicated)
    int32 TotalBosses = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Progression", Replicated)
    int32 BossesDefeated = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Progression")
    ABossBase* CurrentBoss = nullptr;

    // ========== SCORE & STATS ==========
protected:
    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Score", ReplicatedUsing = OnRep_Score)
    int32 CurrentScore = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Score", Replicated)
    int32 HighScore = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Stats")
    TArray<FBossStats> BossStatsList;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Stats", Replicated)
    float TotalRunTime = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Stats")
    float CurrentBossFightStartTime = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Stats", Replicated)
    int32 PlayerDeaths = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Stats", Replicated)
    int32 TotalDamageDealt = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|Stats", Replicated)
    int32 TotalDamageTaken = 0;

    // ========== GAME STATE ==========
protected:
    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|State", Replicated)
    bool bIsRunActive = false;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|State", Replicated)
    bool bIsRunCompleted = false;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|State", Replicated)
    bool bIsInBossFight = false;

    // ========== EVENTS ==========
public:
    UPROPERTY(BlueprintAssignable, Category = "Boss Rush Events")
    FOnBossIndexChanged OnBossIndexChanged;

    UPROPERTY(BlueprintAssignable, Category = "Boss Rush Events")
    FOnScoreChanged OnScoreChanged;

    UPROPERTY(BlueprintAssignable, Category = "Boss Rush Events")
    FOnAllBossesDefeated OnAllBossesDefeated;

    // ========== PUBLIC FUNCTIONS ==========
public:
    // Progression
    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void StartRun(int32 NumberOfBosses);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void StartBossFight(ABossBase* Boss);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void EndBossFight(bool bBossDefeated);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void CompleteRun();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void ResetRun();

    // Boss management
    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void SetCurrentBoss(ABossBase* Boss);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void IncrementBossIndex();

    // Score
    UFUNCTION(BlueprintCallable, Category = "Boss Rush|Score")
    void AddScore(int32 Points);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush|Score")
    void SetScore(int32 NewScore);

    // Stats
    UFUNCTION(BlueprintCallable, Category = "Boss Rush|Stats")
    void RecordDamageDealt(int32 Damage);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush|Stats")
    void RecordDamageTaken(int32 Damage);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush|Stats")
    void RecordPlayerDeath();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush|Stats")
    void RecordBossDefeat(const FString& BossName, float TimeTaken);

    // Getters
    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    int32 GetCurrentBossIndex() const { return CurrentBossIndex; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    int32 GetTotalBosses() const { return TotalBosses; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    int32 GetBossesDefeated() const { return BossesDefeated; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    ABossBase* GetCurrentBoss() const { return CurrentBoss; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    int32 GetCurrentScore() const { return CurrentScore; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    float GetTotalRunTime() const { return TotalRunTime; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    bool IsRunActive() const { return bIsRunActive; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    bool IsRunCompleted() const { return bIsRunCompleted; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    bool IsInBossFight() const { return bIsInBossFight; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    TArray<FBossStats> GetBossStats() const { return BossStatsList; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    float GetProgressPercent() const;

    // ========== REPLICATION ==========
protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION()
    void OnRep_CurrentBossIndex();

    UFUNCTION()
    void OnRep_Score();

    // ========== BLUEPRINT EVENTS ==========
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Run Started"))
    void BP_OnRunStarted();

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Boss Fight Started"))
    void BP_OnBossFightStarted(ABossBase* Boss);

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Boss Fight Ended"))
    void BP_OnBossFightEnded(bool bBossDefeated);

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Run Completed"))
    void BP_OnRunCompleted();
};
