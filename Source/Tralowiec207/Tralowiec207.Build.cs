using UnrealBuildTool;

public class Tralowiec207 : ModuleRules
{
    public Tralowiec207(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "Slate" });
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "ProceduralMeshComponent"
        });
    }
}
