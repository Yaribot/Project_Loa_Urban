// Fill out your copyright notice in the Description page of Project Settings.


#include "BossAttackPattern.h"
#include "BossBase.h"
#include <Kismet/GameplayStatics.h>

UBossAttackPattern::UBossAttackPattern()
{
}

void UBossAttackPattern::ExecutePattern(ABossBase* Boss)
{
}

void UBossAttackPattern::ExecutePattern_Implementation(ABossBase* Boss)
{
    // Implémentation par défaut vide
    // Les classes dérivées doivent override cette fonction
}

AActor* UBossAttackPattern::GetPlayerTarget(ABossBase* Boss) const
{
    if (!Boss) return nullptr;

    return UGameplayStatics::GetPlayerPawn(Boss->GetWorld(), 0);
}

FVector UBossAttackPattern::GetPlayerLocation(ABossBase* Boss) const
{
    AActor* Player = GetPlayerTarget(Boss);
    return Player ? Player->GetActorLocation() : FVector::ZeroVector;
}
