// Fill out your copyright notice in the Description page of Project Settings.


#include "HealthComponent.h"
#include "GameFramework/Actor.h"

UHealthComponent::UHealthComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    CurrentHealth = MaxHealth;
}

void UHealthComponent::BeginPlay()
{
    Super::InitializeComponent();
    //Super::BeginPlay();
    CurrentHealth = MaxHealth;
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UHealthComponent::SetPhaseThresholds(const TArray<float>& NewThresholds)
{
    PhaseThresholds = NewThresholds;

    UE_LOG(LogTemp, Log, TEXT("HealthComponent: Phase thresholds set (%d thresholds)"), PhaseThresholds.Num());

    // Log les seuils pour debug
    for (int32 i = 0; i < PhaseThresholds.Num(); i++)
    {
        UE_LOG(LogTemp, Log, TEXT("  Threshold %d: %.2f%%"), i, PhaseThresholds[i] * 100.0f);
    }
}

// Validation des thresholds dans le setter
//void UHealthComponent::SetPhaseThresholds(const TArray<float>& NewThresholds)
//{
//    // Validation : les seuils doivent être entre 0 et 1, et en ordre décroissant
//    TArray<float> ValidatedThresholds;
//
//    for (float Threshold : NewThresholds)
//    {
//        if (Threshold > 0.0f && Threshold < 1.0f)
//        {
//            ValidatedThresholds.Add(FMath::Clamp(Threshold, 0.0f, 1.0f));
//        }
//        else
//        {
//            UE_LOG(LogTemp, Warning, TEXT("HealthComponent: Invalid threshold value %.2f (must be between 0 and 1)"), Threshold);
//        }
//    }
//
//    // Trier en ordre décroissant (pour que les phases se déclenchent dans le bon ordre)
//    ValidatedThresholds.Sort([](const float& A, const float& B) { return A > B; });
//
//    PhaseThresholds = ValidatedThresholds;
//
//    UE_LOG(LogTemp, Log, TEXT("HealthComponent: Phase thresholds set (%d valid thresholds)"), PhaseThresholds.Num());
//}

void UHealthComponent::TakeDamage(float Damage, AActor* DamageInstigator)
{
    if (Damage <= 0.0f || CurrentHealth <= 0.0f)
        return;

    float OldHealthPercent = GetHealthPercent();
    CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0.0f, MaxHealth);
    float NewHealthPercent = GetHealthPercent();

    // Broadcast l'événement - TOUS les abonnés seront notifiés
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

    // Vérifier les seuils de phase (pour les boss)
    CheckPhaseThresholds(OldHealthPercent, NewHealthPercent);

    if (CurrentHealth <= 0.0f)
    {
        // Gérer la mort
        if (AActor* Owner = GetOwner())
        {
            // Logique de mort
        }
    }
}

void UHealthComponent::Heal(float Amount)
{
    if (Amount <= 0.0f)
        return;

    CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

//float UHealthComponent::GetHealthPercent() const
//{
//    return (MaxHealth > 0.0f) ? (CurrentHealth / MaxHealth) : 0.0f;
//}

void UHealthComponent::CheckPhaseThresholds(float OldHealthPercent, float NewHealthPercent)
{
    // Vérifier si on a franchi un seuil de phase
    for (int32 i = 0; i < PhaseThresholds.Num(); i++)
    {
        float Threshold = PhaseThresholds[i];

        // Si on vient de passer en dessous d'un seuil
        if (OldHealthPercent > Threshold && NewHealthPercent <= Threshold)
        {
            OnPhaseThresholdReached.Broadcast(i);
            break; // Un seul seuil à la fois
        }
    }
}
