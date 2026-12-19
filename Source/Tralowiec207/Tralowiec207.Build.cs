using System;
using System.Text.RegularExpressions;
using UnrealBuildTool;

public class Tralowiec207 : ModuleRules
{
    public Tralowiec207(ReadOnlyTargetRules Target) : base(Target)
    {
        string buildVersion = Environment.GetEnvironmentVariable("TRALOWIEC_BUILD_VERSION") ?? "dev";
        string gitCommit = Environment.GetEnvironmentVariable("TRALOWIEC_GIT_COMMIT") ?? "unknown";
        if (!Regex.IsMatch(buildVersion, @"^[0-9A-Za-z.+-]+$"))
        {
            throw new BuildException("TRALOWIEC_BUILD_VERSION contains invalid characters.");
        }
        if (!Regex.IsMatch(gitCommit, @"^(?:[0-9a-f]{40}|dev|unknown)$"))
        {
            throw new BuildException("TRALOWIEC_GIT_COMMIT must be a full lowercase Git SHA or a development marker.");
        }

        PublicDefinitions.Add("TRALOWIEC_BUILD_VERSION=\"" + buildVersion + "\"");
        PublicDefinitions.Add("TRALOWIEC_GIT_COMMIT=\"" + gitCommit + "\"");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "Slate" });
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "ProceduralMeshComponent"
        });
    }
}
