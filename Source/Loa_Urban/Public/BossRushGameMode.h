// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BossRushGameMode.generated.h"

class ABossBase;
class ABossRushGameState;

// Delegate pour les événements du game mode
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossSpawned, ABossBase*, Boss);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossDefeatedDelegate, ABossBase*, Boss);

// Structure pour définir une arène de boss
USTRUCT(BlueprintType)
struct FBossArenaData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FTransform SpawnTransform;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector PlayerSpawnLocation;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<AActor*> ArenaBoundaries;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bLockArenaOnFightStart = true;
};

UCLASS()
class LOA_URBAN_API ABossRushGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
    ABossRushGameMode();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // ========== BOSS CONFIGURATION ==========
protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss Rush|Configuration")
    TArray<TSubclassOf<ABossBase>> BossSequence;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss Rush|Configuration")
    TArray<FBossArenaData> ArenaData;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss Rush|Configuration")
    float TimeBetweenBosses = 5.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss Rush|Configuration")
    bool bAutoStartRun = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss Rush|Configuration")
    bool bRespawnPlayerOnDeath = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Boss Rush|Configuration")
    int32 MaxPlayerLives = 3;

    // ========== CURRENT STATE ==========
protected:
    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|State")
    ABossBase* CurrentBoss = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Boss Rush|State")
    int32 CurrentPlayerLives;

    UPROPERTY()
    ABossRushGameState* BossRushGameState = nullptr;

    FTimerHandle BossSpawnTimerHandle;
    FTimerHandle TransitionTimerHandle;

    // ========== EVENTS ==========
public:
    UPROPERTY(BlueprintAssignable, Category = "Boss Rush Events")
    FOnBossSpawned OnBossSpawned;

    UPROPERTY(BlueprintAssignable, Category = "Boss Rush Events")
    FOnBossDefeatedDelegate OnBossDefeatedEvent;

    // ========== PUBLIC FUNCTIONS ==========
public:
    // Run management
    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void StartBossRun();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void EndBossRun();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void RestartBossRun();

    // Boss management
    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void SpawnNextBoss();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void SpawnBoss(TSubclassOf<ABossBase> BossClass, const FTransform& SpawnTransform);

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void HandleBossDefeated();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void StartBossFight();

    // Player management
    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void OnPlayerDeath();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void RespawnPlayer();

    // Arena management
    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void LockArena();

    UFUNCTION(BlueprintCallable, Category = "Boss Rush")
    void UnlockArena();

    // Getters
    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    ABossBase* GetCurrentBoss() const { return CurrentBoss; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    int32 GetCurrentBossIndex() const;

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    int32 GetTotalBosses() const { return BossSequence.Num(); }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    int32 GetPlayerLives() const { return CurrentPlayerLives; }

    UFUNCTION(BlueprintPure, Category = "Boss Rush")
    bool HasMoreBosses() const;

    // ========== PROTECTED FUNCTIONS ==========
protected:
    void InitializeGameState();
    void SetupArena(int32 BossIndex);
    void CleanupBoss(ABossBase* Boss);
    void TransitionToNextBoss();
    void HandleRunCompletion();
    void HandleRunFailure();

    FTransform GetBossSpawnTransform(int32 BossIndex) const;
    FVector GetPlayerSpawnLocation(int32 BossIndex) const;

    // ========== BLUEPRINT EVENTS ==========
protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Boss Run Started"))
    void BP_OnBossRunStarted();

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Boss Spawned"))
    void BP_OnBossSpawned(ABossBase* Boss);

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Boss Defeated"))
    void BP_OnBossDefeated(ABossBase* Boss);

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Boss Run Completed"))
    void BP_OnBossRunCompleted();

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Boss Run Failed"))
    void BP_OnBossRunFailed();

    UFUNCTION(BlueprintImplementableEvent, Category = "Boss Rush Events", meta = (DisplayName = "On Player Respawned"))
    void BP_OnPlayerRespawned();
};
