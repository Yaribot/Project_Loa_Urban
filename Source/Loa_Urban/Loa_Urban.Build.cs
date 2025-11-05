// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Loa_Urban : ModuleRules
{
	public Loa_Urban(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"Niagara",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Loa_Urban",
			"Loa_Urban/Variant_Strategy",
			"Loa_Urban/Variant_Strategy/UI",
			"Loa_Urban/Variant_TwinStick",
			"Loa_Urban/Variant_TwinStick/AI",
			"Loa_Urban/Variant_TwinStick/Gameplay",
			"Loa_Urban/Variant_TwinStick/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
