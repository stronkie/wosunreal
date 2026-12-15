// World of Stronkie 2
using UnrealBuildTool;

public class WoS2 : ModuleRules
{
	public WoS2(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "Json", "StronkieKit"
		});
	}
}
