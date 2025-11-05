// Copyright Epic Games, Inc. All Rights Reserved.

#include "Loa_UrbanGameMode.h"
#include "TwinStickUI.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

//ALoa_UrbanGameMode::ALoa_UrbanGameMode()
//{
//	// stub
//}

void ALoa_UrbanGameMode::BeginPlay()
{
	// create the UI widget and add it to the viewport
	UIWidget = CreateWidget<UTwinStickUI>(UGameplayStatics::GetPlayerController(GetWorld(), 0), UIWidgetClass);
	UIWidget->AddToViewport(0);
}

void ALoa_UrbanGameMode::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the combo timer
	GetWorld()->GetTimerManager().ClearTimer(ComboTimer);
}

void ALoa_UrbanGameMode::ItemUsed(int32 Value)
{
	// update the UI
	UIWidget->UpdateItems(Value);
}

void ALoa_UrbanGameMode::ScoreUpdate(int32 Value)
{
	// multiply the base score by the combo multiplier and add it to the score
	Score += Value * Combo;

	// update the UI
	UIWidget->UpdateScore(Score);

	// update the combo multiplier
	ComboUpdate();
}

void ALoa_UrbanGameMode::ComboUpdate()
{
	// return
	if (Combo > ComboCap)
	{
		return;
	}

	// update the combo increment
	++ComboIncrement;

	// is it time to increase the multiplier?
	if (ComboIncrement > ComboIncrementMax)
	{
		// reset the combo increment
		ComboIncrement = 0;

		// increase the combo multiplier
		++Combo;

		// update the UI
		UIWidget->UpdateCombo(Combo);

	}

	// reset the cooldown timer
	ResetComboCooldown();
}

void ALoa_UrbanGameMode::ResetComboCooldown()
{
	// reset the combo cooldown timer
	GetWorld()->GetTimerManager().SetTimer(ComboTimer, this, &ALoa_UrbanGameMode::ResetCombo, ComboCooldown, false);
}

void ALoa_UrbanGameMode::ResetCombo()
{
	// is the combo multiplier above min?
	if (Combo > 1)
	{
		// reset the combo increment
		ComboIncrement = 0;

		// tick down the multiplier
		--Combo;

		// update the UI
		UIWidget->UpdateCombo(Combo);

		// reset the cooldown timer
		ResetComboCooldown();
	}
}

bool ALoa_UrbanGameMode::CanSpawnNPCs()
{
	// is the NPC counter under the cap?
	return NPCCount < NPCCap;
}

void ALoa_UrbanGameMode::IncreaseNPCs()
{
	// increase the NPC counter
	++NPCCount;
}

void ALoa_UrbanGameMode::DecreaseNPCs()
{
	// decrease the NPC counter
	--NPCCount;
}