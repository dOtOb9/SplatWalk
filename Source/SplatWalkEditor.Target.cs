using UnrealBuildTool;

public class SplatWalkEditorTarget : TargetRules
{
	public SplatWalkEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("SplatWalk");
	}
}
