using UnrealBuildTool;
using System.Collections.Generic;

public class ProjectIkkiEditorTarget : TargetRules
{
	public ProjectIkkiEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "ProjectIkki", "IkkiEditor" });
	}
}
