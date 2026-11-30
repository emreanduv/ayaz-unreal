using UnrealBuildTool;
public class AyazUnrealEditorTarget : TargetRules
{
	public AyazUnrealEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("AyazUnreal");
	}
}
