using UnrealBuildTool;
public class KurukshetraEditorTarget : TargetRules
{
	public KurukshetraEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("Kurukshetra");
	}
}
