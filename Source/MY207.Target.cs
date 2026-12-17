using UnrealBuildTool;

// Same game as Tralowiec207Target, packaged under the executable name MY207.exe.
// Build: RunUAT BuildCookRun -project=... -target=MY207 -platform=Win64 -clientconfig=Shipping
public class MY207Target : TargetRules
{
    public MY207Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Tralowiec207");
    }
}
