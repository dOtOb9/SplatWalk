using UnrealBuildTool;

public class SplatWalk : ModuleRules
{
	public SplatWalk(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "HeadMountedDisplay", "XRBase", "LCC4UnrealRuntime", "SplatMeasure" });
	}
}
