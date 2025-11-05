// Copyright Epic Games, Inc. All Rights Reserved.

#include "Loa_UrbanPlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Loa_UrbanCharacter.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Loa_Urban.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
//#include "InputMappingContext.h"

//ALoa_UrbanPlayerController::ALoa_UrbanPlayerController()
//{
//	bIsTouch = false;
//	bMoveToMouseCursor = false;
//
//	// configure the controller
//	bShowMouseCursor = true;
//	DefaultMouseCursor = EMouseCursor::Default;
//	CachedDestination = FVector::ZeroVector;
//	FollowTime = 0.f;
//}

void ALoa_UrbanPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (SVirtualJoystick::ShouldDisplayTouchInterface() && IsLocalPlayerController())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		}
		else
		{

			UE_LOG(LogLoa_Urban, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ALoa_UrbanPlayerController::SetupInputComponent()
{
	// set up gameplay key bindings
	Super::SetupInputComponent();

	// Only set up input on local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			/*Subsystem->AddMappingContext(DefaultMappingContext, 0);*/

			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}
		}

		// Set up action bindings
		//if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		//{
		//	// Setup mouse input events
		//	EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Started, this, &ALoa_UrbanPlayerController::OnInputStarted);
		//	EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Triggered, this, &ALoa_UrbanPlayerController::OnSetDestinationTriggered);
		//	EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Completed, this, &ALoa_UrbanPlayerController::OnSetDestinationReleased);
		//	EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Canceled, this, &ALoa_UrbanPlayerController::OnSetDestinationReleased);

		//	// Setup touch input events
		//	EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Started, this, &ALoa_UrbanPlayerController::OnInputStarted);
		//	EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Triggered, this, &ALoa_UrbanPlayerController::OnTouchTriggered);
		//	EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Completed, this, &ALoa_UrbanPlayerController::OnTouchReleased);
		//	EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Canceled, this, &ALoa_UrbanPlayerController::OnTouchReleased);
		//}
		//else
		//{
		//	UE_LOG(LogLoa_Urban, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
		//}
	}
}

void ALoa_UrbanPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// subscribe to the pawn's OnDestroyed delegate
	InPawn->OnDestroyed.AddDynamic(this, &ALoa_UrbanPlayerController::OnPawnDestroyed);
}

void ALoa_UrbanPlayerController::OnPawnDestroyed(AActor* DestroyedActor)
{
	// find the player start
	TArray<AActor*> ActorList;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), ActorList);

	if (ActorList.Num() > 0)
	{
		// spawn a character at the player start
		const FTransform SpawnTransform = ActorList[0]->GetActorTransform();

		if (ALoa_UrbanCharacter* RespawnedCharacter = GetWorld()->SpawnActor<ALoa_UrbanCharacter>(CharacterClass, SpawnTransform))
		{
			// possess the character
			Possess(RespawnedCharacter);
		}
	}
}
//
//void ALoa_UrbanPlayerController::OnInputStarted()
//{
//	StopMovement();
//}
//
//void ALoa_UrbanPlayerController::OnSetDestinationTriggered()
//{
//	// We flag that the input is being pressed
//	FollowTime += GetWorld()->GetDeltaSeconds();
//	
//	// We look for the location in the world where the player has pressed the input
//	FHitResult Hit;
//	bool bHitSuccessful = false;
//	if (bIsTouch)
//	{
//		bHitSuccessful = GetHitResultUnderFinger(ETouchIndex::Touch1, ECollisionChannel::ECC_Visibility, true, Hit);
//	}
//	else
//	{
//		bHitSuccessful = GetHitResultUnderCursor(ECollisionChannel::ECC_Visibility, true, Hit);
//	}
//
//	// If we hit a surface, cache the location
//	if (bHitSuccessful)
//	{
//		CachedDestination = Hit.Location;
//	}
//	
//	// Move towards mouse pointer or touch
//	APawn* ControlledPawn = GetPawn();
//	if (ControlledPawn != nullptr)
//	{
//		FVector WorldDirection = (CachedDestination - ControlledPawn->GetActorLocation()).GetSafeNormal();
//		ControlledPawn->AddMovementInput(WorldDirection, 1.0, false);
//	}
//}
//
//void ALoa_UrbanPlayerController::OnSetDestinationReleased()
//{
//	// If it was a short press
//	if (FollowTime <= ShortPressThreshold)
//	{
//		// We move there and spawn some particles
//		UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, CachedDestination);
//		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FXCursor, CachedDestination, FRotator::ZeroRotator, FVector(1.f, 1.f, 1.f), true, true, ENCPoolMethod::None, true);
//	}
//
//	FollowTime = 0.f;
//}
//
//// Triggered every frame when the input is held down
//void ALoa_UrbanPlayerController::OnTouchTriggered()
//{
//	bIsTouch = true;
//	OnSetDestinationTriggered();
//}
//
//void ALoa_UrbanPlayerController::OnTouchReleased()
//{
//	bIsTouch = false;
//	OnSetDestinationReleased();
//}
