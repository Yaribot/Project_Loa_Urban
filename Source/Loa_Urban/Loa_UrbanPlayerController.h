// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "GameFramework/PlayerController.h"
#include "Loa_UrbanPlayerController.generated.h"

class UNiagaraSystem;
class UInputMappingContext;
class UInputAction;
class ALoa_UrbanCharacter;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  Player controller for a top-down perspective game.
 *  Implements point and click based controls
 */
UCLASS(abstract)
class ALoa_UrbanPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:

	///** Time Threshold to know if it was a short press */
	//UPROPERTY(EditAnywhere, Category="Input")
	//float ShortPressThreshold;

	///** FX Class that we will spawn when clicking */
	//UPROPERTY(EditAnywhere, Category="Input")
	//UNiagaraSystem* FXCursor;

	///** MappingContext */
	//UPROPERTY(EditAnywhere, Category="Input")
	//UInputMappingContext* DefaultMappingContext;
	//
	///** Jump Input Action */
	//UPROPERTY(EditAnywhere, Category="Input")
	//UInputAction* SetDestinationClickAction;

	///** Jump Input Action */
	//UPROPERTY(EditAnywhere, Category="Input")
	//UInputAction* SetDestinationTouchAction;

	///** Mobile controls widget to spawn */
	//UPROPERTY(EditAnywhere, Category = "Input|Touch Controls")
	//TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	///** Character class to respawn when the possessed pawn is destroyed */
	//UPROPERTY(EditAnywhere, Category = "Respawn")
	//TSubclassOf<ALoa_UrbanCharacter> CharacterClass;

	///** Pointer to the mobile controls widget */
	//TObjectPtr<UUserWidget> MobileControlsWidget;

	///** True if the controlled character should navigate to the mouse cursor. */
	//uint32 bMoveToMouseCursor : 1;

	///** Set to true if we're using touch input */
	//uint32 bIsTouch : 1;

	///** Saved location of the character movement destination */
	//FVector CachedDestination;

	///** Time that the click input has been pressed */
	//float FollowTime = 0.0f;


	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category = "Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** Character class to respawn when the possessed pawn is destroyed */
	UPROPERTY(EditAnywhere, Category = "Respawn")
	TSubclassOf<ALoa_UrbanCharacter> CharacterClass;

public:

	/** Constructor */
	//ALoa_UrbanPlayerController();

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Initialize input bindings */
	virtual void SetupInputComponent() override;

	/** Pawn initialization */
	virtual void OnPossess(APawn* InPawn) override;

	/** Called if the possessed pawn is destroyed */
	UFUNCTION()
	void OnPawnDestroyed(AActor* DestroyedActor);
	
	/** Input handlers */
	/*void OnInputStarted();
	void OnSetDestinationTriggered();
	void OnSetDestinationReleased();
	void OnTouchTriggered();
	void OnTouchReleased();*/

};


