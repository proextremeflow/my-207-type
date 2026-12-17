using UnrealBuildTool;

// Release executable requested for the playable release: TralowiecSwinojscie.exe.
// Same game module as Tralowiec207Target and MY207Target.
// Build: Tools\Native-Check.ps1 (default target) or
//   RunUAT BuildCookRun -project=... -target=TralowiecSwinojscie -platform=Win64 -clientconfig=Shipping
public class TralowiecSwinojscieTarget : TargetRules
{
    public TralowiecSwinojscieTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Tralowiec207");
    }
}
