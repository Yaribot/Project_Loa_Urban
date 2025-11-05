// Fill out your copyright notice in the Description page of Project Settings.


#include "CircularProjectilePattern.h"
#include "BossBase.h"
#include "ProjectileBase.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"


UCircularProjectilePattern::UCircularProjectilePattern()
{
    PatternName = TEXT("Circular Projectile");
    Duration = 2.0f;
    Cooldown = 3.0f;
}

void UCircularProjectilePattern::ExecutePattern_Implementation(ABossBase* Boss)
{
    Super::ExecutePattern_Implementation(Boss);

    if (!Boss)
    {
        UE_LOG(LogTemp, Warning, TEXT("CircularProjectilePattern: Missing Boss"));
        return;
    }

    if (!ProjectileClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("CircularProjectilePattern: No ProjectileClass configured. Please set it in Blueprint."));

        // Debug visuel sans projectiles
        FVector BossLocation = Boss->GetActorLocation();
        DrawDebugSphere(Boss->GetWorld(), BossLocation, Radius, 16, FColor::Yellow, false, Duration);
        return;
    }

    SpawnProjectileCircle(Boss, 0.0f);

    // Si rotation activée, spawner plusieurs vagues avec délai
    if (bRotateOverTime)
    {
        FTimerHandle TimerHandle;
        Boss->GetWorldTimerManager().SetTimer(TimerHandle, [this, Boss]()
            {
                if (Boss && Boss->IsValidLowLevel())
                {
                    SpawnProjectileCircle(Boss, RotationSpeed);
                }
            }, 0.5f, true, 0.5f);
    }
}

void UCircularProjectilePattern::SpawnProjectileCircle(ABossBase* Boss, float AngleOffset)
{
    if (!Boss || !ProjectileClass)
        return;

    FVector BossLocation = Boss->GetActorLocation();
    float AngleStep = 360.0f / NumberOfProjectiles;

    for (int32 i = 0; i < NumberOfProjectiles; i++)
    {
        float Angle = (AngleStep * i) + AngleOffset;
        float AngleRad = FMath::DegreesToRadians(Angle);

        // Calculer la direction
        FVector Direction = FVector(
            FMath::Cos(AngleRad),
            FMath::Sin(AngleRad),
            0.0f
        );

        // Position de spawn
        FVector SpawnLocation = BossLocation + (Direction * Radius);
        SpawnLocation.Z = BossLocation.Z; // Même hauteur que le boss

        // Rotation vers la direction
        FRotator SpawnRotation = Direction.Rotation();

        // Spawner le projectile
        FActorSpawnParameters SpawnParams;
        SpawnParams.Owner = Boss;
        SpawnParams.Instigator = Boss;

        AProjectileBase* Projectile = Boss->GetWorld()->SpawnActor<AProjectileBase>(
            ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);

        if (Projectile)
        {
            // Le projectile gère sa propre vélocité
            Projectile->SetVelocity(Direction * ProjectileSpeed);
        }
    }
}