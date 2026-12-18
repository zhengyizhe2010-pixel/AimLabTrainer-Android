using UnrealBuildTool;
using System.Collections.Generic;

public class AimLabUETarget : TargetRules
{
    public AimLabUETarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("AimLabUE");
    }
}
