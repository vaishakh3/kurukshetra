using System.IO;
using UnrealBuildTool;
public class Kurukshetra : ModuleRules
{
	public Kurukshetra(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		// The story core is engine-free C++ (std + nlohmann json) and uses exceptions.
		bEnableExceptions = true;
		string Core = Path.Combine(ModuleDirectory, "..", "KurukshetraCore");
		PrivateIncludePaths.Add(Path.Combine(Core, "Public"));
		PrivateIncludePaths.Add(Path.Combine(Core, "ThirdParty"));
		PrivateDependencyModuleNames.Add("AnimationCore");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "AssetRegistry" });
		if (Target.bBuildEditor)
			PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription", "SkeletalMeshDescription" });
	}
}
