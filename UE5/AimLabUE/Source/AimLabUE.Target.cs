using UnrealBuildTool;
using System.Collections.Generic;

public class AimLabUETarget : TargetRules
{
    public AimLabUETarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("AimLabUE");
    }
}
