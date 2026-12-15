// World of Stronkie 2 - editor build
using UnrealBuildTool;

public class WoS2EditorTarget : TargetRules
{
	public WoS2EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("WoS2");
	}
}
