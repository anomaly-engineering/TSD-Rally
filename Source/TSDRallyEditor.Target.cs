using UnrealBuildTool;

public class TSDRallyEditorTarget : TargetRules
{
	public TSDRallyEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TSDRally");
	}
}