using UnrealBuildTool;

public class Tralowiec207EditorTarget : TargetRules
{
    public Tralowiec207EditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Tralowiec207");
    }
}
