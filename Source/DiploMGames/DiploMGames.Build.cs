// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class DiploMGames : ModuleRules
{
    public DiploMGames(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "AIModule",
            "GameplayTasks",
            "NavigationSystem",
            "Niagara",
            "UMG",
            "Slate",
            "SlateCore",
            "EngineCameras"
        });

        PrivateDependencyModuleNames.AddRange(new string[] { });
    }
}