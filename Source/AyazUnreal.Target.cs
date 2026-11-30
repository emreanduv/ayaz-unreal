using UnrealBuildTool;
public class AyazUnrealTarget : TargetRules
{
	public AyazUnrealTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("AyazUnreal");
	}
}
