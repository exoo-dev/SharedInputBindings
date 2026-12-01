// Copyright 2026 Nicolas Pauchet. All rights reserved.

using UnrealBuildTool;

public class SharedInputBindings : ModuleRules
{
	public SharedInputBindings(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
				"CoreUObject",
				"DeveloperSettings",
				"EnhancedInput",
				"Engine",
				"GameplayTags",
				"InputCore"
			});
	}
}
