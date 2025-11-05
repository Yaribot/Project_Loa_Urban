// Fill out your copyright notice in the Description page of Project Settings.


#include "ChargeAttackPattern.h"
#include "BossBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"


UChargeAttackPattern::UChargeAttackPattern()
{
    PatternName = TEXT("Charge Attack");
    Duration = 3.0f;
    Cooldown = 5.0f;
}

void UChargeAttackPattern::ExecutePattern_Implementation(ABossBase* Boss)
{
    Super::ExecutePattern_Implementation(Boss);

    if (!Boss)
    {
        UE_LOG(LogTemp, Warning, TEXT("ChargeAttackPattern: Missing Boss"));
        return;
    }

    FVector PlayerLocation = GetPlayerLocation(Boss);

    if (PlayerLocation != FVector::ZeroVector)
    {
        // Phase 1: Telegraph (montrer l'intention)
        StartTelegraph(Boss);

        // Phase 2: Charge après le délai
        FTimerHandle ChargeTimer;
        Boss->GetWorldTimerManager().SetTimer(ChargeTimer, [this, Boss, PlayerLocation]()
            {
                if (Boss && Boss->IsValidLowLevel())
                {
                    ExecuteCharge(Boss, PlayerLocation);
                }
            }, TelegraphDuration, false);
    }
}

void UChargeAttackPattern::StartTelegraph(ABossBase* Boss)
{
    UE_LOG(LogTemp, Log, TEXT("ChargeAttackPattern: Boss preparing to charge!"));

    // Debug visuel
    FVector BossLocation = Boss->GetActorLocation();
    FVector PlayerLocation = GetPlayerLocation(Boss);
    DrawDebugLine(Boss->GetWorld(), BossLocation, PlayerLocation, FColor::Red, false, TelegraphDuration, 0, 5.0f);

    // Bloquer le mouvement pendant le telegraph
    if (UCharacterMovementComponent* Movement = Boss->GetCharacterMovement())
    {
        Movement->StopMovementImmediately();
    }
}

void UChargeAttackPattern::ExecuteCharge(ABossBase* Boss, FVector TargetLocation)
{
    if (!Boss)
        return;

    FVector BossLocation = Boss->GetActorLocation();
    FVector Direction = (TargetLocation - BossLocation).GetSafeNormal();

    // Calculer la distance de charge
    float Distance = FVector::Dist(BossLocation, TargetLocation);
    Distance = FMath::Min(Distance, MaxChargeDistance);

    FVector ChargeDestination = BossLocation + (Direction * Distance);

    UE_LOG(LogTemp, Log, TEXT("ChargeAttackPattern: Boss charging!"));

    // Debug visuel
    DrawDebugLine(Boss->GetWorld(), BossLocation, ChargeDestination, FColor::Orange, false, 2.0f, 0, 10.0f);

    // Appliquer le mouvement avec LaunchCharacter
    if (ACharacter* BossCharacter = Cast<ACharacter>(Boss))
    {
        BossCharacter->LaunchCharacter(Direction * ChargeSpeed, true, true);

        // TODO: Ajouter détection de collision pour infliger des dégâts pendant la charge
    }
}