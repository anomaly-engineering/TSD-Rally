using UnrealBuildTool;

public class TSDRallyTarget : TargetRules
{
	public TSDRallyTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TSDRally");
	}
}