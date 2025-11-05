// Copyright Epic Games, Inc. All Rights Reserved.

#include "Loa_UrbanCharacter.h"
#include "BossRushGameMode.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "Loa_UrbanGameMode.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/Material.h"
#include "Engine/World.h"
#include "TwinStickAoEAttack.h"
#include "TwinStickProjectile.h"

#include "CombatComponent.h"
#include "HealthComponent.h"
#include "EnhancedInputSubsystems.h"

ALoa_UrbanCharacter::ALoa_UrbanCharacter()
{
	//// Set size for player capsule
	//GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	//// Don't rotate character to camera direction
	//bUseControllerRotationPitch = false;
	//bUseControllerRotationYaw = false;
	//bUseControllerRotationRoll = false;

	//// Configure character movement
	//GetCharacterMovement()->bOrientRotationToMovement = true;
	//GetCharacterMovement()->RotationRate = FRotator(0.f, 640.f, 0.f);
	//GetCharacterMovement()->bConstrainToPlane = true;
	//GetCharacterMovement()->bSnapToPlaneAtStart = true;

	//// Create the camera boom component
	//CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));

	//CameraBoom->SetupAttachment(RootComponent);
	//CameraBoom->SetUsingAbsoluteRotation(true);
	//CameraBoom->TargetArmLength = 800.f;
	//CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	//CameraBoom->bDoCollisionTest = false;

	//// Create the camera component
	//TopDownCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));

	//TopDownCameraComponent->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	//TopDownCameraComponent->bUsePawnControlRotation = false;

	//// Activate ticking in order to update the cursor every frame.
	//PrimaryActorTick.bCanEverTick = true;
	//PrimaryActorTick.bStartWithTickEnabled = true;

	PrimaryActorTick.bCanEverTick = true;

	// create the spring arm
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Spring Arm"));
	CameraBoom->SetupAttachment(RootComponent);

	CameraBoom->SetRelativeRotation(FRotator(-50.0f, 0.0f, 0.0f));

	CameraBoom->TargetArmLength = 2200.0f;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 0.5f;

	// create the camera
	TopDownCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	TopDownCameraComponent->SetupAttachment(CameraBoom);

	TopDownCameraComponent->SetFieldOfView(75.0f);

	// configure the character movement
	GetCharacterMovement()->GravityScale = 1.5f;
	GetCharacterMovement()->MaxAcceleration = 1000.0f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.0f;
	GetCharacterMovement()->bCanWalkOffLedges = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;


	// Créer les composants
	CombatComponent = CreateDefaultSubobject<UCombatComponent>(TEXT("CombatComponent"));
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
}

//void ALoa_UrbanCharacter::SpawnPlayer()
//{
//}

void ALoa_UrbanCharacter::BeginPlay()
{
	Super::BeginPlay();

	// update the items count
	UpdateItems();


	// S'abonner aux événements du CombatComponent
	if (CombatComponent)
	{
		CombatComponent->OnParrySuccessful.AddDynamic(this, &ALoa_UrbanCharacter::OnParrySuccessful);
	}

	// S'abonner aux événements du HealthComponent
	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddDynamic(this, &ALoa_UrbanCharacter::OnPlayerDeath);
	}

	// Setup Enhanced Input
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(InputMappingContext, 0);
		}
	}
}

void ALoa_UrbanCharacter::OnPlayerDeath()
{
	if (bIsDead)
		return; // Déjà mort

	bIsDead = true;

	UE_LOG(LogTemp, Warning, TEXT("Loa_UrbanCharacter: Player died!"));

	// Désactiver les inputs
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	// Désactiver le mouvement
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->DisableMovement();
		Movement->StopMovementImmediately();
	}

	// Désactiver les collisions avec les ennemis (mais garder les collisions avec le sol)
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}

	// Arrêter toutes les actions de combat
	if (CombatComponent)
	{
		CombatComponent->CancelAttack();
		CombatComponent->CancelDash();
	}

	// Jouer l'animation de mort
	if (DeathMontage && GetMesh())
	{
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		if (AnimInstance)
		{
			AnimInstance->Montage_Play(DeathMontage);
		}
	}

	// Événement Blueprint
	BP_OnPlayerDeath();

	// Notifier le GameMode
	if (UWorld* World = GetWorld())
	{
		if (ABossRushGameMode* GameMode = Cast<ABossRushGameMode>(World->GetAuthGameMode()))
		{
			GameMode->OnPlayerDeath();
		}
	}
}

// Fonction pour ressusciter le joueur (appelée par le GameMode)
void ALoa_UrbanCharacter::Respawn()
{
	if (!bIsDead)
		return;

	bIsDead = false;

	UE_LOG(LogTemp, Log, TEXT("Loa_UrbanCharacter: Player respawned"));

	// Réactiver les inputs
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		EnableInput(PC);
	}

	// Réactiver le mouvement
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
	}

	// Réactiver les collisions
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}

	// Restaurer la vie complète
	if (HealthComponent)
	{
		HealthComponent->Heal(HealthComponent->GetMaxHealth());
	}

	// Réinitialiser les cooldowns du combat
	if (CombatComponent)
	{
		// Vous pouvez ajouter une fonction ResetCooldowns() dans CombatComponent si nécessaire
	}
}

void ALoa_UrbanCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	/** Clear the autofire timer */
	GetWorld()->GetTimerManager().ClearTimer(AutoFireTimer);
}

void ALoa_UrbanCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// set the player controller reference
	PlayerController = Cast<APlayerController>(GetController());
}

void ALoa_UrbanCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

	// get the current rotation
	const FRotator OldRotation = GetActorRotation();

	// are we aiming with the mouse?
	if (bUsingMouse)
	{
		if (PlayerController)
		{
			// get the cursor world location
			FHitResult OutHit;
			PlayerController->GetHitResultUnderCursorByChannel(MouseAimTraceChannel, true, OutHit);

			// find the aim rotation 
			const FRotator AimRot = UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), OutHit.Location);

			// save the aim angle
			AimAngle = AimRot.Yaw;



			// update the yaw, reuse the pitch and roll
			SetActorRotation(FRotator(OldRotation.Pitch, AimAngle, OldRotation.Roll));

		}

	}
	else
	{

		// use quaternion interpolation to blend between our current rotation
		// and the desired aim rotation using the shortest path
		const FRotator TargetRot = FRotator(OldRotation.Pitch, AimAngle, OldRotation.Roll);

		SetActorRotation(TargetRot);
	}
}

void ALoa_UrbanCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// set up the enhanced input action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::Move);
		EnhancedInputComponent->BindAction(StickAimAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::StickAim);
		EnhancedInputComponent->BindAction(MouseAimAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::MouseAim);
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::Dash);
		EnhancedInputComponent->BindAction(ShootAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::Shoot);
		EnhancedInputComponent->BindAction(AoEAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::AoEAttack);

		EnhancedInputComponent->BindAction(LightAttackAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::OnLightAttack);
		EnhancedInputComponent->BindAction(HeavyAttackAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::OnHeavyAttack);
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::OnDash);
		EnhancedInputComponent->BindAction(ParryAction, ETriggerEvent::Triggered, this, &ALoa_UrbanCharacter::OnParry);

	}

}

void ALoa_UrbanCharacter::Move(const FInputActionValue& Value)
{
	// save the input vector
	FVector2D InputVector = Value.Get<FVector2D>();

	// route the input
	DoMove(InputVector.X, InputVector.Y);
}

void ALoa_UrbanCharacter::StickAim(const FInputActionValue& Value)
{
	// get the input vector
	FVector2D InputVector = Value.Get<FVector2D>();

	// route the input
	DoAim(InputVector.X, InputVector.Y);
}

void ALoa_UrbanCharacter::MouseAim(const FInputActionValue& Value)
{
	// raise the mouse controls flag
	bUsingMouse = true;

	// show the mouse cursor
	if (PlayerController)
	{
		PlayerController->SetShowMouseCursor(true);
	}
}

void ALoa_UrbanCharacter::Dash(const FInputActionValue& Value)
{
	// route the input
	DoDash();
}

void ALoa_UrbanCharacter::Shoot(const FInputActionValue& Value)
{
	// route the input
	DoShoot();
}

void ALoa_UrbanCharacter::AoEAttack(const FInputActionValue& Value)
{
	// route the input
	DoAoEAttack();
}

void ALoa_UrbanCharacter::DoMove(float AxisX, float AxisY)
{
	// save the input
	LastMoveInput.X = AxisX;
	LastMoveInput.Y = AxisY;

	// calculate the forward component of the input
	FRotator FlatRot = GetControlRotation();
	FlatRot.Pitch = 0.0f;

	// apply the forward input
	AddMovementInput(FlatRot.RotateVector(FVector::ForwardVector), AxisX);

	// apply the right input
	AddMovementInput(FlatRot.RotateVector(FVector::RightVector), AxisY);
}

void ALoa_UrbanCharacter::DoAim(float AxisX, float AxisY)
{
	// calculate the aim angle from the inputs
	AimAngle = FMath::RadiansToDegrees(FMath::Atan2(AxisY, -AxisX));

	// lower the mouse controls flag
	bUsingMouse = false;

	// hide the mouse cursor
	if (PlayerController)
	{
		PlayerController->SetShowMouseCursor(false);
	}

	// are we on autofire cooldown?
	if (!bAutoFireActive)
	{
		// set ourselves on cooldown
		bAutoFireActive = true;

		// fire a projectile
		DoShoot();

		// schedule autofire cooldown reset
		GetWorld()->GetTimerManager().SetTimer(AutoFireTimer, this, &ALoa_UrbanCharacter::ResetAutoFire, AutoFireDelay, false);
	}
}

void ALoa_UrbanCharacter::DoDash()
{
	// calculate the launch impulse vector based on the last move input
	FVector LaunchDir = FVector::ZeroVector;

	LaunchDir.X = FMath::Clamp(LastMoveInput.X, -1.0f, 1.0f);
	LaunchDir.Y = FMath::Clamp(LastMoveInput.Y, -1.0f, 1.0f);

	// launch the character in the chosen direction
	LaunchCharacter(LaunchDir * DashImpulse, true, true);
}

void ALoa_UrbanCharacter::DoShoot()
{
	// get the actor transform
	FTransform ProjectileTransform = GetActorTransform();

	// apply the projectile spawn offset
	FVector ProjectileLocation = ProjectileTransform.GetLocation() + ProjectileTransform.GetRotation().RotateVector(FVector::ForwardVector * ProjectileOffset);
	ProjectileTransform.SetLocation(ProjectileLocation);

	ATwinStickProjectile* Projectile = GetWorld()->SpawnActor<ATwinStickProjectile>(ProjectileClass, ProjectileTransform);
}

void ALoa_UrbanCharacter::DoAoEAttack()
{
	// do we have enough items to do an AoE attack?
	if (Items > 0)
	{
		// get the game time
		const float GameTime = GetWorld()->GetTimeSeconds();

		// are we off AoE cooldown?
		if (GameTime - LastAoETime > AoECooldownTime)
		{
			// save the new AoE time
			LastAoETime = GameTime;

			// spawn the AoE
			ATwinStickAoEAttack* AoE = GetWorld()->SpawnActor<ATwinStickAoEAttack>(AoEAttackClass, GetActorTransform());
			
			// decrease the number of items
			--Items;

			// update the items count
			UpdateItems();
		}
	}
}

void ALoa_UrbanCharacter::HandleDamage(float Damage, const FVector& DamageDirection)
{
	// calculate the knockback vector
	FVector LaunchVector = DamageDirection;
	LaunchVector.Z = 0.0f;

	// apply knockback to the character
	LaunchCharacter(LaunchVector * KnockbackStrength, true, true);

	// pass control to BP
	BP_Damaged();
}

void ALoa_UrbanCharacter::AddPickup()
{
	// increase the item count
	++Items;

	// update the items counter
	UpdateItems();
}

void ALoa_UrbanCharacter::UpdateItems()
{
	// update the game mode
	if (ALoa_UrbanGameMode* GM = Cast<ALoa_UrbanGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->ItemUsed(Items);
	}
}

void ALoa_UrbanCharacter::ResetAutoFire()
{
	// reset the autofire flag
	bAutoFireActive = false;
}



void ALoa_UrbanCharacter::OnLightAttack()
{
	if (CombatComponent)
	{
		CombatComponent->PerformLightAttack();
	}
}

void ALoa_UrbanCharacter::OnHeavyAttack()
{
	if (CombatComponent)
	{
		CombatComponent->PerformHeavyAttack();
	}
}

void ALoa_UrbanCharacter::OnDash()
{
	if (!CombatComponent)
		return;

	// Obtenir la direction du mouvement
	FVector MovementInput = GetLastMovementInputVector();

	if (MovementInput.IsNearlyZero())
	{
		// Dash vers l'avant si pas d'input
		MovementInput = GetActorForwardVector();
	}

	CombatComponent->PerformDash(MovementInput);
}

void ALoa_UrbanCharacter::OnParry()
{
	if (CombatComponent)
	{
		CombatComponent->AttemptParry();
	}
}

float ALoa_UrbanCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	// Vérifier si on est en train de parer
	if (CombatComponent && CombatComponent->IsParrying())
	{
		// Parade réussie !
		if (CombatComponent->CheckParrySuccess(DamageCauser))
		{
			UE_LOG(LogTemp, Log, TEXT("PlayerCharacter: Damage parried!"));
			return 0.0f; // Pas de dégâts
		}
	}

	// Vérifier si on est invulnérable pendant le dash
	if (CombatComponent && CombatComponent->IsDashing())
	{
		UE_LOG(LogTemp, Log, TEXT("PlayerCharacter: Damage avoided (dashing)"));
		return 0.0f;
	}

	// Appliquer les dégâts normalement
	if (HealthComponent)
	{
		HealthComponent->TakeDamage(DamageAmount, DamageCauser);
	}

	OnCombatDamageReceived(DamageAmount, DamageCauser);

	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

void ALoa_UrbanCharacter::OnParrySuccessful()
{
	UE_LOG(LogTemp, Log, TEXT("PlayerCharacter: Parry successful!"));

	// TODO: Effets visuels, ralentissement du temps, etc.
}

void ALoa_UrbanCharacter::OnCombatDamageReceived(float Damage, AActor* DamageCauser)
{
	UE_LOG(LogTemp, Warning, TEXT("PlayerCharacter: Received %.1f damage from %s"),
		Damage, DamageCauser ? *DamageCauser->GetName() : TEXT("Unknown"));
}

