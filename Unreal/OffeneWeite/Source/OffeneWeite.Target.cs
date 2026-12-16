using UnrealBuildTool;
using System.Collections.Generic;

public class OffeneWeiteTarget : TargetRules
{
	public OffeneWeiteTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
		ExtraModuleNames.Add("OffeneWeite");
	}
}
