// Fill out your copyright notice in the Description page of Project Settings.


#include "SentinelShockwavePattern.h"
#include "BossBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"


USentinelShockwavePattern::USentinelShockwavePattern()
{
    PatternName = TEXT("Sentinel Shockwave");
    Duration = 2.0f;
    Cooldown = 6.0f;
}

void USentinelShockwavePattern::ExecutePattern_Implementation(ABossBase* Boss)
{
    Super::ExecutePattern_Implementation(Boss);

    if (!Boss)
        return;

    UE_LOG(LogTemp, Log, TEXT("SentinelShockwavePattern: Executing ground slam"));

    // Animation de saut/slam
    // TODO: Jouer animation

    // Spawner des ondes de choc successives
    for (int32 i = 0; i < NumberOfWaves; i++)
    {
        float Delay = i * TimeBetweenWaves;
        float CurrentRadius = ShockwaveRadius * (i + 1) / NumberOfWaves;

        FTimerHandle WaveTimer;
        Boss->GetWorldTimerManager().SetTimer(WaveTimer, [this, Boss, CurrentRadius]()
            {
                if (Boss && Boss->IsValidLowLevel())
                {
                    SpawnShockwave(Boss, CurrentRadius);
                }
            }, Delay, false);
    }
}

void USentinelShockwavePattern::SpawnShockwave(ABossBase* Boss, float Radius)
{
    if (!Boss)
        return;

    FVector BossLocation = Boss->GetActorLocation();

    UE_LOG(LogTemp, Log, TEXT("SentinelShockwavePattern: Shockwave at radius %.1f"), Radius);

    // Sphere overlap pour détecter les ennemis
    TArray<FOverlapResult> OverlapResults;
    FCollisionShape CollisionSphere = FCollisionShape::MakeSphere(Radius);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(Boss);

    bool bHit = Boss->GetWorld()->OverlapMultiByChannel(
        OverlapResults,
        BossLocation,
        FQuat::Identity,
        ECC_Pawn,
        CollisionSphere,
        QueryParams
    );

    // Debug visuel
    DrawDebugSphere(Boss->GetWorld(), BossLocation, Radius, 32, FColor::Orange, false, 1.0f);

    if (bHit)
    {
        for (const FOverlapResult& Overlap : OverlapResults)
        {
            AActor* HitActor = Overlap.GetActor();

            if (HitActor && HitActor != Boss)
            {
                // Appliquer les dégâts
                UGameplayStatics::ApplyDamage(
                    HitActor,
                    ShockwaveDamage,
                    Boss->GetController(),
                    Boss,
                    UDamageType::StaticClass()
                );

                // Appliquer le knockback
                ACharacter* HitCharacter = Cast<ACharacter>(HitActor);
                if (HitCharacter && HitCharacter->GetCharacterMovement())
                {
                    FVector KnockbackDirection = (HitActor->GetActorLocation() - BossLocation).GetSafeNormal();
                    KnockbackDirection.Z = 0.7f; // Composante verticale importante

                    HitCharacter->LaunchCharacter(KnockbackDirection * ShockwaveKnockback, true, true);
                }

                UE_LOG(LogTemp, Log, TEXT("SentinelShockwavePattern: Hit %s"), *HitActor->GetName());
            }
        }
    }
}