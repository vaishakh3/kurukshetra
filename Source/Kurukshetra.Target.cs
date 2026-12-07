using UnrealBuildTool;
public class KurukshetraTarget : TargetRules
{
	public KurukshetraTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("Kurukshetra");
	}
}
