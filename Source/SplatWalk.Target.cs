using UnrealBuildTool;

public class SplatWalkTarget : TargetRules
{
	public SplatWalkTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("SplatWalk");
	}
}
