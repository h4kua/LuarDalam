using UnrealBuildTool;

public class RumahDiTanganEditorTarget : TargetRules
{
	public RumahDiTanganEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("RumahDiTangan");
	}
}
