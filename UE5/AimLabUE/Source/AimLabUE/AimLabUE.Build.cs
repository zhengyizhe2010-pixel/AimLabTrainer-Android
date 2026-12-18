using UnrealBuildTool;

public class AimLabUE : ModuleRules
{
    public AimLabUE(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore", "AudioMixer", "ProceduralMeshComponent"
        });
    }
}
