// World of Stronkie 2 - game build
using UnrealBuildTool;

public class WoS2Target : TargetRules
{
	public WoS2Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("WoS2");
	}
}
