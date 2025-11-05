// Fill out your copyright notice in the Description page of Project Settings.


#include "BossRushGameMode.h"
#include "BossRushGameState.h"
#include "BossBase.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "TimerManager.h"

ABossRushGameMode::ABossRushGameMode()
{
    PrimaryActorTick.bCanEverTick = true;

    // Définir notre GameState custom
    GameStateClass = ABossRushGameState::StaticClass();

    CurrentPlayerLives = MaxPlayerLives;
}

void ABossRushGameMode::BeginPlay()
{
    Super::BeginPlay();

    InitializeGameState();

    if (bAutoStartRun)
    {
        // Délai avant de démarrer automatiquement
        FTimerHandle AutoStartTimer;
        GetWorldTimerManager().SetTimer(AutoStartTimer, this, &ABossRushGameMode::StartBossRun, 2.0f, false);
    }
}

void ABossRushGameMode::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

// ========== INITIALIZATION ==========

void ABossRushGameMode::InitializeGameState()
{
    BossRushGameState = Cast<ABossRushGameState>(GameState);

    if (!BossRushGameState)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: GameState is not ABossRushGameState!"));
        return;
    }

    // S'abonner aux événements du GameState
    BossRushGameState->OnAllBossesDefeated.AddDynamic(this, &ABossRushGameMode::HandleRunCompletion);

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Initialized with %d bosses"), BossSequence.Num());
}

// ========== RUN MANAGEMENT ==========

void ABossRushGameMode::StartBossRun()
{
    if (!BossRushGameState)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: Cannot start run without valid GameState"));
        return;
    }

    if (BossSequence.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: No bosses configured in BossSequence"));
        return;
    }

    // Réinitialiser les vies du joueur
    CurrentPlayerLives = MaxPlayerLives;

    // Démarrer le run dans le GameState
    BossRushGameState->StartRun(BossSequence.Num());

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Boss run started with %d bosses"), BossSequence.Num());

    BP_OnBossRunStarted();

    // Spawner le premier boss après un court délai
    GetWorldTimerManager().SetTimer(BossSpawnTimerHandle, this, &ABossRushGameMode::SpawnNextBoss, 1.0f, false);
}

void ABossRushGameMode::EndBossRun()
{
    if (BossRushGameState)
    {
        BossRushGameState->CompleteRun();
    }

    // Nettoyer le boss actuel
    if (CurrentBoss)
    {
        CleanupBoss(CurrentBoss);
    }

    // Annuler tous les timers
    GetWorldTimerManager().ClearTimer(BossSpawnTimerHandle);
    GetWorldTimerManager().ClearTimer(TransitionTimerHandle);

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Boss run ended"));
}

void ABossRushGameMode::RestartBossRun()
{
    EndBossRun();

    if (BossRushGameState)
    {
        BossRushGameState->ResetRun();
    }

    // Délai avant de redémarrer
    FTimerHandle RestartTimer;
    GetWorldTimerManager().SetTimer(RestartTimer, this, &ABossRushGameMode::StartBossRun, 2.0f, false);
}

// ========== BOSS MANAGEMENT ==========

void ABossRushGameMode::SpawnNextBoss()
{
    if (!BossRushGameState)
        return;

    int32 BossIndex = BossRushGameState->GetCurrentBossIndex();

    if (!BossSequence.IsValidIndex(BossIndex))
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: Invalid boss index %d"), BossIndex);
        return;
    }

    TSubclassOf<ABossBase> BossClass = BossSequence[BossIndex];

    if (!BossClass)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: Invalid boss class at index %d"), BossIndex);
        return;
    }

    // Préparer l'arène
    SetupArena(BossIndex);

    // Obtenir la position de spawn
    FTransform SpawnTransform = GetBossSpawnTransform(BossIndex);

    // Spawner le boss
    SpawnBoss(BossClass, SpawnTransform);
}

void ABossRushGameMode::SpawnBoss(TSubclassOf<ABossBase> BossClass, const FTransform& SpawnTransform)
{
    if (!BossClass)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: Cannot spawn null boss class"));
        return;
    }

    // Nettoyer le boss précédent si il existe
    if (CurrentBoss)
    {
        CleanupBoss(CurrentBoss);
    }

    // Spawner le nouveau boss
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    CurrentBoss = GetWorld()->SpawnActor<ABossBase>(BossClass, SpawnTransform, SpawnParams);

    if (!CurrentBoss)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: Failed to spawn boss"));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Boss spawned: %s"), *CurrentBoss->GetName());

    // S'abonner aux événements du boss
    CurrentBoss->OnBossDefeated.AddDynamic(this, &ABossRushGameMode::HandleBossDefeated);

    // Mettre à jour le GameState
    if (BossRushGameState)
    {
        BossRushGameState->SetCurrentBoss(CurrentBoss);
    }

    // Notifier
    OnBossSpawned.Broadcast(CurrentBoss);
    BP_OnBossSpawned(CurrentBoss);

    // Démarrer le combat après un court délai
    FTimerHandle FightStartTimer;
    GetWorldTimerManager().SetTimer(FightStartTimer, this, &ABossRushGameMode::StartBossFight, 1.5f, false);
}

void ABossRushGameMode::HandleBossDefeated()
{
    if (!CurrentBoss || !BossRushGameState)
        return;

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Boss defeated: %s"), *CurrentBoss->GetName());

    // Mettre à jour le GameState
    BossRushGameState->EndBossFight(true);

    // Notifier
    OnBossDefeatedEvent.Broadcast(CurrentBoss);
    BP_OnBossDefeated(CurrentBoss);

    // Déverrouiller l'arène
    UnlockArena();

    // Nettoyer le boss
    CleanupBoss(CurrentBoss);

    // Passer au boss suivant après un délai
    if (HasMoreBosses())
    {
        GetWorldTimerManager().SetTimer(TransitionTimerHandle, this,
            &ABossRushGameMode::TransitionToNextBoss, TimeBetweenBosses, false);
    }
}

void ABossRushGameMode::StartBossFight()
{
    if (!CurrentBoss || !BossRushGameState)
        return;

    // Verrouiller l'arène
    LockArena();

    // Démarrer le combat dans le GameState
    BossRushGameState->StartBossFight(CurrentBoss);

    // Démarrer le combat dans le boss
    CurrentBoss->StartBossFight();

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Boss fight started"));
}

void ABossRushGameMode::CleanupBoss(ABossBase* Boss)
{
    if (!Boss)
        return;

    // Se désabonner des événements
    Boss->OnBossDefeated.RemoveDynamic(this, &ABossRushGameMode::HandleBossDefeated);

    // Détruire le boss
    Boss->Destroy();

    if (CurrentBoss == Boss)
    {
        CurrentBoss = nullptr;
    }
}

void ABossRushGameMode::TransitionToNextBoss()
{
    if (!BossRushGameState)
        return;

    // Incrémenter l'index du boss
    BossRushGameState->IncrementBossIndex();

    // Spawner le prochain boss
    SpawnNextBoss();
}

// ========== PLAYER MANAGEMENT ==========

void ABossRushGameMode::OnPlayerDeath()
{
    if (!BossRushGameState)
        return;

    CurrentPlayerLives--;

    UE_LOG(LogTemp, Warning, TEXT("BossRushGameMode: Player died (Lives remaining: %d)"), CurrentPlayerLives);

    // Enregistrer la mort dans les stats
    BossRushGameState->RecordPlayerDeath();

    if (CurrentPlayerLives <= 0)
    {
        // Game Over
        HandleRunFailure();
    }
    else if (bRespawnPlayerOnDeath)
    {
        // Respawn après un délai
        FTimerHandle RespawnTimer;
        GetWorldTimerManager().SetTimer(RespawnTimer, this, &ABossRushGameMode::RespawnPlayer, 2.0f, false);
    }
}

void ABossRushGameMode::RespawnPlayer()
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

    if (!PlayerPawn)
    {
        UE_LOG(LogTemp, Error, TEXT("BossRushGameMode: Cannot find player pawn to respawn"));
        return;
    }

    // Obtenir la position de respawn
    FVector RespawnLocation = GetPlayerSpawnLocation(BossRushGameState->GetCurrentBossIndex());
    FRotator RespawnRotation = FRotator::ZeroRotator;

    // Téléporter le joueur
    PlayerPawn->SetActorLocation(RespawnLocation);
    PlayerPawn->SetActorRotation(RespawnRotation);

    // TODO: Réinitialiser la vie du joueur
    // Si vous avez un HealthComponent sur le joueur :
    // UHealthComponent* PlayerHealth = PlayerPawn->FindComponentByClass<UHealthComponent>();
    // if (PlayerHealth) PlayerHealth->Heal(PlayerHealth->GetMaxHealth());

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Player respawned"));

    BP_OnPlayerRespawned();
}

// ========== ARENA MANAGEMENT ==========

void ABossRushGameMode::SetupArena(int32 BossIndex)
{
    if (!ArenaData.IsValidIndex(BossIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("BossRushGameMode: No arena data for boss index %d"), BossIndex);
        return;
    }

    const FBossArenaData& Arena = ArenaData[BossIndex];

    // TODO: Configuration spécifique de l'arène
    // - Activer/désactiver des éléments de décor
    // - Configurer l'éclairage
    // - etc.

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Arena setup for boss %d"), BossIndex);
}

void ABossRushGameMode::LockArena()
{
    if (!BossRushGameState)
        return;

    int32 BossIndex = BossRushGameState->GetCurrentBossIndex();

    if (!ArenaData.IsValidIndex(BossIndex))
        return;

    const FBossArenaData& Arena = ArenaData[BossIndex];

    if (Arena.bLockArenaOnFightStart)
    {
        // Activer les barrières de l'arène
        for (AActor* Boundary : Arena.ArenaBoundaries)
        {
            if (Boundary)
            {
                Boundary->SetActorHiddenInGame(false);
                Boundary->SetActorEnableCollision(true);
            }
        }

        UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Arena locked"));
    }
}

void ABossRushGameMode::UnlockArena()
{
    if (!BossRushGameState)
        return;

    int32 BossIndex = BossRushGameState->GetCurrentBossIndex();

    if (!ArenaData.IsValidIndex(BossIndex))
        return;

    const FBossArenaData& Arena = ArenaData[BossIndex];

    // Désactiver les barrières de l'arène
    for (AActor* Boundary : Arena.ArenaBoundaries)
    {
        if (Boundary)
        {
            Boundary->SetActorHiddenInGame(true);
            Boundary->SetActorEnableCollision(false);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: Arena unlocked"));
}

// ========== SPAWN HELPERS ==========

FTransform ABossRushGameMode::GetBossSpawnTransform(int32 BossIndex) const
{
    if (ArenaData.IsValidIndex(BossIndex))
    {
        return ArenaData[BossIndex].SpawnTransform;
    }

    // Position par défaut si pas d'arène configurée
    return FTransform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, 100.0f), FVector::OneVector);
}

FVector ABossRushGameMode::GetPlayerSpawnLocation(int32 BossIndex) const
{
    if (ArenaData.IsValidIndex(BossIndex))
    {
        return ArenaData[BossIndex].PlayerSpawnLocation;
    }

    // Chercher un PlayerStart dans le niveau
    TArray<AActor*> PlayerStarts;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), PlayerStarts);

    if (PlayerStarts.Num() > 0)
    {
        return PlayerStarts[0]->GetActorLocation();
    }

    // Position par défaut
    return FVector(0.0f, 0.0f, 100.0f);
}

// ========== COMPLETION HANDLERS ==========

void ABossRushGameMode::HandleRunCompletion()
{
    UE_LOG(LogTemp, Log, TEXT("BossRushGameMode: All bosses defeated! Run completed!"));

    BP_OnBossRunCompleted();

    // TODO: Afficher l'écran de victoire, les stats finales, etc.
}

void ABossRushGameMode::HandleRunFailure()
{
    UE_LOG(LogTemp, Warning, TEXT("BossRushGameMode: Run failed (no lives remaining)"));

    // Mettre fin au run
    EndBossRun();

    BP_OnBossRunFailed();

    // TODO: Afficher l'écran de Game Over
}

// ========== GETTERS ==========

int32 ABossRushGameMode::GetCurrentBossIndex() const
{
    return BossRushGameState ? BossRushGameState->GetCurrentBossIndex() : 0;
}

bool ABossRushGameMode::HasMoreBosses() const
{
    if (!BossRushGameState)
        return false;

    return BossRushGameState->GetCurrentBossIndex() < BossSequence.Num() - 1;
}
