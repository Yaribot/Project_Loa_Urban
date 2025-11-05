// Fill out your copyright notice in the Description page of Project Settings.


#include "SentinelLaserPattern.h"
#include "BossBase.h"
#include "Boss01_Sentinel.h"
#include "Kismet/GameplayStatics.h"
#include "SentinelLaserPattern.h"
#include "DrawDebugHelpers.h"

USentinelLaserPattern::USentinelLaserPattern()
{
    PatternName = TEXT("Sentinel Multi-Laser");
    Duration = 4.0f; // Charge + Fire
    Cooldown = 5.0f;
    NumberOfLasers = 3;
    AngleBetweenLasers = 45.0f;
}

void USentinelLaserPattern::ExecutePattern_Implementation(ABossBase* Boss)
{
    Super::ExecutePattern_Implementation(Boss);

    if (!Boss)
        return;

    UE_LOG(LogTemp, Log, TEXT("SentinelLaserPattern: Charging lasers"));

    // Phase de charge
    ChargeLaser(Boss);

    // Tirer le laser après le temps de charge
    FTimerHandle FireTimerHandle;
    Boss->GetWorldTimerManager().SetTimer(FireTimerHandle, [this, Boss]()
        {
            if (Boss && Boss->IsValidLowLevel())
            {
                FireLaser(Boss);
            }
        }, LaserChargeTime, false);
}

void USentinelLaserPattern::ChargeLaser(ABossBase* Boss)
{
    // TODO: Effets visuels de charge
    // - Spawner particules de charge
    // - Jouer son de charge
    // - Faire briller les yeux du boss

    UE_LOG(LogTemp, Log, TEXT("SentinelLaserPattern: Laser charging..."));
}

void USentinelLaserPattern::FireLaser(ABossBase* Boss)
{
    if (!Boss)
        return;

    UE_LOG(LogTemp, Warning, TEXT("SentinelLaserPattern: FIRING LASERS!"));

    // Nettoyer les lasers précédents
    ActiveLasers.Empty();

    // Calculer l'angle de départ pour centrer les lasers
    float StartAngle = -(AngleBetweenLasers * (NumberOfLasers - 1)) / 2.0f;

    // Créer et démarrer chaque laser
    for (int32 i = 0; i < NumberOfLasers; i++)
    {
        FLaserInstance NewLaser;
        NewLaser.LaserIndex = i;
        NewLaser.StartLocation = Boss->GetActorLocation() + FVector(0, 0, 100);
        NewLaser.CurrentRotation = 0.0f;

        // Calculer la direction initiale de ce laser
        float LaserAngle = StartAngle + (AngleBetweenLasers * i);
        FRotator AngleRotation = FRotator(0, LaserAngle, 0);
        NewLaser.InitialDirection = AngleRotation.RotateVector(Boss->GetActorForwardVector());

        // Démarrer le timer pour ce laser
        Boss->GetWorldTimerManager().SetTimer(NewLaser.TickTimer, [this, Boss, i]()
        {
            TickLaser(Boss, i);
        }, 0.1f, true);

        ActiveLasers.Add(NewLaser);

        UE_LOG(LogTemp, Log, TEXT("SentinelLaserPattern: Laser %d started at angle %.1f"), i, LaserAngle);
    }

    // Timer pour arrêter tous les lasers
    Boss->GetWorldTimerManager().SetTimer(StopLasersTimerHandle, [this, Boss]()
    {
        if (Boss && Boss->IsValidLowLevel())
        {
            StopAllLasers(Boss);
        }
    }, LaserDuration, false);

    //FVector StartLocation = Boss->GetActorLocation() + FVector(0, 0, 100); // Hauteur de la tête
    ////FVector ForwardVector = Boss->GetActorForwardVector();
    //float CurrentRotation = 0.0f;

    //// Tirer le laser de manière continue pendant LaserDuration
    //FTimerHandle* LaserTickTimer = new FTimerHandle();
    //Boss->GetWorldTimerManager().SetTimer(LaserTickTimerHandle, [this, Boss, StartLocation]()
    //{
    //    if (!Boss || !Boss->IsValidLowLevel())
    //    {
    //        Boss->GetWorldTimerManager().ClearTimer(LaserTickTimerHandle);
    //        return;
    //    }

    //    // Obtenir la direction (avec rotation si activée)
    //    FVector ForwardVector = Boss->GetActorForwardVector();

    //    // Rotation du laser si activé
    //    if (bRotateLaser)
    //    {
    //        CurrentLaserRotation += RotationSpeed * 0.1f; // Timer tick de 0.1s
    //        FRotator Rotation = FRotator(0, CurrentLaserRotation, 0);
    //        ForwardVector = Rotation.RotateVector(Boss->GetActorForwardVector());
    //    }

    //    FVector EndLocation = StartLocation + (ForwardVector * LaserRange);

    //    // Line trace pour détecter les cibles
    //    FHitResult HitResult;
    //    FCollisionQueryParams QueryParams;
    //    QueryParams.AddIgnoredActor(Boss);

    //    bool bHit = Boss->GetWorld()->LineTraceSingleByChannel(
    //        HitResult,
    //        StartLocation,
    //        EndLocation,
    //        ECC_Pawn,
    //        QueryParams
    //    );

    //    if (bHit)
    //    {
    //        EndLocation = HitResult.Location;

    //        // Appliquer les dégâts
    //        if (AActor* HitActor = HitResult.GetActor())
    //        {
    //            UGameplayStatics::ApplyDamage(
    //                HitActor,
    //                LaserDamage * 0.1f, // Dégâts par tick
    //                Boss->GetController(),
    //                Boss,
    //                UDamageType::StaticClass()
    //            );
    //        }
    //    }

    //    // Debug visuel du laser
    //    DrawDebugLine(Boss->GetWorld(), StartLocation, EndLocation, FColor::Red, false, 0.2f, 0, 10.0f);

    //}, 0.1f, true); // Répéter tous les 0.1s

    //// Arrêter le laser après la durée
    ////FTimerHandle StopLaserTimer;
    //Boss->GetWorldTimerManager().SetTimer(StopLaserTimerHandle, [this, Boss]()
    //{
    //    if (Boss && Boss->IsValidLowLevel())
    //    {
    //        Boss->GetWorldTimerManager().ClearTimer(LaserTickTimerHandle);
    //        UE_LOG(LogTemp, Log, TEXT("SentinelLaserPattern: Laser ended"));
    //    }
    //}, LaserDuration, false);
}

void USentinelLaserPattern::TickLaser(ABossBase* Boss, int32 LaserIndex)
{
    if (!Boss || !Boss->IsValidLowLevel() || !ActiveLasers.IsValidIndex(LaserIndex))
        return;

    FLaserInstance& Laser = ActiveLasers[LaserIndex];
    FVector StartLocation = Laser.StartLocation;

    // Calculer la direction du laser
    FVector ForwardVector = Laser.InitialDirection;

    if (bRotateLaser)
    {
        Laser.CurrentRotation += RotationSpeed * 0.1f;
        FRotator Rotation = FRotator(0, Laser.CurrentRotation, 0);
        ForwardVector = Rotation.RotateVector(Laser.InitialDirection);
    }

    FVector EndLocation = StartLocation + (ForwardVector * LaserRange);

    // Line trace pour détecter les cibles
    FHitResult HitResult;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(Boss);

    bool bHit = Boss->GetWorld()->LineTraceSingleByChannel(
        HitResult,
        StartLocation,
        EndLocation,
        ECC_Pawn,
        QueryParams
    );

    if (bHit)
    {
        EndLocation = HitResult.Location;

        // Appliquer les dégâts
        if (AActor* HitActor = HitResult.GetActor())
        {
            UGameplayStatics::ApplyDamage(
                HitActor,
                LaserDamage * 0.1f, // Dégâts par tick
                Boss->GetController(),
                Boss,
                UDamageType::StaticClass()
            );
        }
    }

    // Debug visuel avec couleur différente pour chaque laser
    FColor LaserColor = LaserIndex == 0 ? FColor::Red :
        LaserIndex == 1 ? FColor::Orange : FColor::Yellow;

    DrawDebugLine(Boss->GetWorld(), StartLocation, EndLocation, LaserColor, false, 0.2f, 0, 10.0f);
}

void USentinelLaserPattern::StopAllLasers(ABossBase* Boss)
{
    if (!Boss || !Boss->IsValidLowLevel())
        return;

    UE_LOG(LogTemp, Log, TEXT("SentinelLaserPattern: Stopping all %d lasers"), ActiveLasers.Num());

    // Arrêter tous les timers
    for (FLaserInstance& Laser : ActiveLasers)
    {
        Boss->GetWorldTimerManager().ClearTimer(Laser.TickTimer);
    }

    // Nettoyer
    ActiveLasers.Empty();
}