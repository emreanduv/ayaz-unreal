using System.IO;
using System.Text;
using Microsoft.Extensions.Logging;
using UnrealBuildTool;
public class AyazUnreal : ModuleRules
{
	public AyazUnreal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "AudioExtensions", "AudioMixer", "AssetRegistry", "ProceduralMeshComponent", "RenderCore", "RHI", "SlateCore", "Slate", "MeshDescription", "StaticMeshDescription", "MeshConversion" });   // RenderCore: GWhiteTexture (HUD yarı saydam daire)
		// Content/Gen git'te yok: yaprak malzemesi eskiyse derleme günlüğü söylesin (dosyadaki ad listesinde "Gecir" aranır)
		string Yaprak = Path.Combine(ModuleDirectory, "..", "..", "Content", "Gen", "Doga", "M_DogaYaprak.uasset"); ExternalDependencies.Add(Path.GetFullPath(Yaprak));
		if (!File.Exists(Yaprak) || !Encoding.ASCII.GetString(File.ReadAllBytes(Yaprak)).Contains("Gecir"))
			Target.Logger.LogWarning("AYAZ UYARI: Content/Gen/Doga/M_DogaYaprak yok ya da eski (Gecir ayari yok); golgedeki selvi siyah kalir. Tools/make_chars.py yeniden calistirilmali.");
		if (Target.Platform == UnrealTargetPlatform.IOS) PublicFrameworks.Add("UIKit");   // Titresim.cpp: UIImpactFeedbackGenerator
	}
}
