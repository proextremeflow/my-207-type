using UnrealBuildTool;

public class Tralowiec207Target : TargetRules
{
    public Tralowiec207Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Tralowiec207");
    }
}
