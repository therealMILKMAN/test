using UnrealBuildTool;
using System.Collections.Generic;

public class OffeneWeiteEditorTarget : TargetRules
{
	public OffeneWeiteEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("OffeneWeite");
	}
}
