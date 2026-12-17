using UnrealBuildTool;
public class AyazUnreal : ModuleRules
{
	public AyazUnreal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "AudioExtensions", "AudioMixer", "AssetRegistry", "ProceduralMeshComponent" });
		if (Target.Platform == UnrealTargetPlatform.IOS) PublicFrameworks.Add("UIKit");   // Titresim.cpp: UIImpactFeedbackGenerator
	}
}
