// Stronkie Soft Unreal Kit
using UnrealBuildTool;

public class StronkieKit : ModuleRules
{
	public StronkieKit(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "UMG",
			"DeveloperSettings", "EngineSettings", "MediaAssets", "AudioMixer", "Json", "JsonUtilities", "ProceduralMeshComponent", "AIModule"
		});
		PrivateDependencyModuleNames.AddRange(new string[] { "ImageWrapper", "ApplicationCore", "RenderCore", "RHI" });

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("winmm.lib"); // classic joysticks (Competition Pro USB, Speedlink ...)
		}
	}
}
