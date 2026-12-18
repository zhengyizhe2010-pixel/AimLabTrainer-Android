using UnrealBuildTool;
using System.Collections.Generic;

public class AimLabUEEditorTarget : TargetRules
{
    public AimLabUEEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("AimLabUE");
    }
}
