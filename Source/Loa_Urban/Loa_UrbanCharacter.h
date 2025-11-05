// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
//#include "Variant_TwinStick/Gameplay/TwinStickAoEAttack.h"
#include "Loa_UrbanCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
struct FInputActionValue;
class APlayerController;
class UCombatComponent;
class UHealthComponent;
class UInputMappingContext;
class UInputAction;
class ATwinStickAoEAttack;
class ATwinStickProjectile;

/**
 *  A controllable top-down perspective character
 */
UCLASS(abstract)
class ALoa_UrbanCharacter : public ACharacter
{
	GENERATED_BODY()

private:

	/** Top down camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	class UCameraComponent* TopDownCameraComponent;

	/** Camera boom positioning the camera above the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent* CameraBoom;

protected:

	// Composants
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UCombatComponent* CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UHealthComponent* HealthComponent;

	// Enhanced Input (UE5)
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputMappingContext* InputMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputAction* LightAttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputAction* HeavyAttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputAction* DashAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	UInputAction* ParryAction;



	/** Movement input action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	/** Gamepad aim input action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* StickAimAction;

	/** Mouse aim input action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseAimAction;

	/** Shooting input action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ShootAction;

	/** AoE attack input action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* AoEAction;

	/** Trace channel to use for mouse aim */
	UPROPERTY(EditAnywhere, Category = "Input")
	TEnumAsByte<ETraceTypeQuery> MouseAimTraceChannel;

	/** Impulse to apply to the character when dashing */
	UPROPERTY(EditAnywhere, Category = "Dash", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float DashImpulse = 2500.0f;

	/** Type of projectile to spawn when shooting */
	UPROPERTY(EditAnywhere, Category = "Projectile")
	TSubclassOf<ATwinStickProjectile> ProjectileClass;

	/** Distance ahead of the character that the projectile will be spawned at */
	UPROPERTY(EditAnywhere, Category = "Projectile", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float ProjectileOffset = 100.0f;

	/** Type of AoE attack actor to spawn */
	UPROPERTY(EditAnywhere, Category = "AoE")
	TSubclassOf<ATwinStickAoEAttack> AoEAttackClass;

	/** Number of starting AoE attack items */
	UPROPERTY(EditAnywhere, Category = "AoE")
	int32 Items = 1;

	/** Knockback impulse to apply to the character when they're damaged */
	UPROPERTY(EditAnywhere, Category = "Damage", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float KnockbackStrength = 2500.0f;

	/** Time to disallow AoE attacks after one is performed */
	UPROPERTY(EditAnywhere, Category = "AoE", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float AoECooldownTime = 1.0f;

	/** Speed to blend between our current rotation and the target aim rotation when stick aiming */
	UPROPERTY(EditAnywhere, Category = "Aim", meta = (ClampMin = 0, ClampMax = 100, Units = "s"))
	float AimRotationInterpSpeed = 10.0f;

	/** Game time of the last AoE attack */
	float LastAoETime = 0.0f;

	/** Aim Yaw Angle in degrees */
	float AimAngle = 0.0f;

	/** Pointer to the player controller assigned to this character */
	TObjectPtr<APlayerController> PlayerController;

	/** If true, the player is using mouse aim */
	bool bUsingMouse = false;

	/** Last held move input */
	FVector2D LastMoveInput;

	/** If true, the player is auto firing while stick aiming */
	bool bAutoFireActive = false;

	/** Time to wait between autofire attempts */
	UPROPERTY(EditAnywhere, Category = "Aim", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float AutoFireDelay = 0.2f;

	/** Timer to handle stick autofire */
	FTimerHandle AutoFireTimer;

public:

	/** Constructor */
	ALoa_UrbanCharacter();

	/*UFUNCTION(BlueprintCallable, Category = "Spawning")
	void SpawnPlayer();*/

protected:
	/** Initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Possessed by controller initialization */
	virtual void NotifyControllerChanged() override;

public:
	/** Update */
	virtual void Tick(float DeltaSeconds) override;

	/** Adds input bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;


	// Réception des dégâts
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

protected:

	// Input callbacks
	void OnLightAttack();
	void OnHeavyAttack();
	void OnDash();
	void OnParry();

	// Combat callbacks
	UFUNCTION()
	void OnParrySuccessful();

	UFUNCTION()
	void OnCombatDamageReceived(float Damage, AActor* DamageCauser);


	/** Handles movement inputs */
	void Move(const FInputActionValue& Value);

	/** Handles joypad aim */
	void StickAim(const FInputActionValue& Value);

	/** Handles mouse aim */
	void MouseAim(const FInputActionValue& Value);

	/** Performs a dash */
	void Dash(const FInputActionValue& Value);

	/** Shoots projectiles */
	void Shoot(const FInputActionValue& Value);

	/** Performs an AoE Attack */
	void AoEAttack(const FInputActionValue& Value);

public:

	///** Returns the camera component **/
	//FORCEINLINE class UCameraComponent* GetTopDownCameraComponent() const { return TopDownCameraComponent; }

	///** Returns the Camera Boom component **/
	//FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Handles move inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void DoMove(float AxisX, float AxisY);

	/** Handles aim inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void DoAim(float AxisX, float AxisY);

	/** Handles dash inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void DoDash();

	/** Handles shoot inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void DoShoot();

	/** Handles aoe attack inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void DoAoEAttack();

public:

	/** Applies collision impact to the player */
	void HandleDamage(float Damage, const FVector& DamageDirection);

protected:

	/** Allows Blueprint code to react to damage */
	UFUNCTION(BlueprintImplementableEvent, Category = "Damage", meta = (DisplayName = "Damaged"))
	void BP_Damaged();

public:

	/** Gives the player a pickup item */
	void AddPickup();

protected:

	/** Updates the items counter on the Game Mode */
	void UpdateItems();

	/** Resets stick the aim autofire flag after the autofire timer has expired */
	void ResetAutoFire();

	// Death handling
	UFUNCTION()
	void OnPlayerDeath();

	UPROPERTY(EditDefaultsOnly, Category = "Death")
	UAnimMontage* DeathMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Death")
	float RespawnDelay = 3.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Death")
	bool bIsDead = false;

	// Blueprint events
	UFUNCTION(BlueprintImplementableEvent, Category = "Death Events", meta = (DisplayName = "On Player Death"))
	void BP_OnPlayerDeath();


public:
	UFUNCTION(BlueprintCallable, Category = "Death")
	void Respawn();
};

