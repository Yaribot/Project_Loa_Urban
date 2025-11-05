// Fill out your copyright notice in the Description page of Project Settings.


#include "AreaDenialPattern.h"
#include "BossBase.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include <Kismet/GameplayStatics.h>


UAreaDenialPattern::UAreaDenialPattern()
{
    PatternName = TEXT("Area Denial");
    Duration = 6.0f;
    Cooldown = 8.0f;
}

void UAreaDenialPattern::ExecutePattern_Implementation(ABossBase* Boss)
{
    Super::ExecutePattern_Implementation(Boss);

    if (!Boss)
    {
        UE_LOG(LogTemp, Warning, TEXT("AreaDenialPattern: Missing Boss"));
        return;
    }

    FVector BossLocation = Boss->GetActorLocation();

    // Spawner plusieurs zones de danger
    for (int32 i = 0; i < NumberOfZones; i++)
    {
        // Position aléatoire autour du boss
        float Angle = FMath::FRandRange(0.0f, 360.0f);
        float Distance = FMath::FRandRange(ZoneRadius, SpawnRadius);

        FVector Offset = FVector(
            FMath::Cos(FMath::DegreesToRadians(Angle)) * Distance,
            FMath::Sin(FMath::DegreesToRadians(Angle)) * Distance,
            0.0f
        );

        FVector ZoneLocation = BossLocation + Offset;

        // Délai progressif entre chaque zone
        float SpawnDelay = i * 0.3f;

        FTimerHandle SpawnTimer;
        Boss->GetWorldTimerManager().SetTimer(SpawnTimer, [this, Boss, ZoneLocation]()
        {
            if (Boss && Boss->IsValidLowLevel())
            {
                SpawnDangerZone(Boss, ZoneLocation);
            }
        }, SpawnDelay, false);
    }
}

void UAreaDenialPattern::SpawnDangerZone(ABossBase* Boss, FVector Location)
{
    if (!Boss)
        return;

    UE_LOG(LogTemp, Log, TEXT("AreaDenialPattern: Danger zone spawned at: %s"), *Location.ToString());

    // Debug visuel
    DrawDebugSphere(
        Boss->GetWorld(),
        Location,
        ZoneRadius,
        16,
        FColor::Red,
        false,
        ZoneLifetime,
        0,
        5.0f
    );

    // TODO: Spawner un Actor de zone de danger avec particules
    // Pour l'instant, on fait juste des dégâts avec un timer

    //FTimerHandle DamageTimer;
    FTimerHandle* DamageTimer = new FTimerHandle;
    Boss->GetWorldTimerManager().SetTimer(*DamageTimer, [this, Boss, Location]()
    {
        if (!Boss || !Boss->IsValidLowLevel())
            return;

        // Détecter les acteurs dans la zone
        TArray<FOverlapResult> OverlapResults;
        FCollisionShape CollisionSphere = FCollisionShape::MakeSphere(ZoneRadius);

        FCollisionQueryParams QueryParams;
        QueryParams.AddIgnoredActor(Boss);

        bool bHit = Boss->GetWorld()->OverlapMultiByChannel(
            OverlapResults,
            Location,
            FQuat::Identity,
            ECC_Pawn,
            CollisionSphere,
            QueryParams
        );

        if (bHit)
        {
            for (const FOverlapResult& Overlap : OverlapResults)
            {
                if (AActor* HitActor = Overlap.GetActor())
                {
                    // Appliquer des dégâts
                    UGameplayStatics::ApplyDamage(
                        HitActor,
                        DamagePerSecond * 0.5f, // Demi-seconde de dégâts
                        Boss->GetController(),
                        Boss,
                        UDamageType::StaticClass()
                    );
                }
            }
        }

    }, 0.5f, true, 0.0f); // Répéter tous les 0.5s

    // Arrêter les dégâts après le lifetime
    FTimerHandle StopTimer;
    Boss->GetWorldTimerManager().SetTimer(StopTimer, [Boss, DamageTimer]()
    {
        if (Boss && Boss->IsValidLowLevel())
        {
            Boss->GetWorldTimerManager().ClearTimer(*DamageTimer);
        }
    }, ZoneLifetime, false);
}