// Undermined - game module.

using UnrealBuildTool;

public class Undermined : ModuleRules
{
	public Undermined(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"UMG", "Slate", "SlateCore", "ProceduralMeshComponent", "EngineCameras", "AudioMixer", "DeveloperSettings"
		});

		// Editor-only helpers used by the content script (BlockingVolume brushes, brush material scrub).
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("UnrealEd");
		}

		PublicIncludePaths.Add(ModuleDirectory);
	}
}
