using UnrealBuildTool;

public class RumahDiTangan : ModuleRules
{
	public RumahDiTangan(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "RenderCore", "CoreUObject", "Engine", "InputCore", "PhysicsCore", "RHI", "ApplicationCore", "ProceduralMeshComponent", "AnimationCore", "Slate", "SlateCore", "InputDevice", "AudioMixer" });
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// Stik PlayStation dibaca langsung dari Windows, lihat RdtPad.cpp.
			PublicSystemLibraries.AddRange(new string[] { "hid.lib", "setupapi.lib" });
		}
		PublicIncludePaths.Add("RumahDiTangan");
	}
}
