[CmdletBinding()]
param(
    [string]$EngineRoot = "",
    [string]$OutputRoot = "",
    [string]$PythonExe = "",
    [string]$Chrome = "",
    [string]$ISCC = ""
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$Root = Split-Path -Parent $PSScriptRoot
$BuildScript = Join-Path $PSScriptRoot "Build-DemoRelease.ps1"
$CanonicalParent = Join-Path $Root "BuildLocal\Baltyk"
$Canonical = Join-Path $CanonicalParent "Windows"
$ArchiveParent = Join-Path $Root "BuildLocal\Archives"
$ProductName = "Tra" + [char]0x142 + "owiec " + [char]0x15A + "winouj" + [char]0x15B + "cie"

function Get-GitValue([string[]]$Arguments) {
    $value = & git -C $Root @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Git command failed: $($Arguments -join ' ')." }
    return ($value | Out-String).Trim()
}

function Get-TreeIndex([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) {
        throw "Brak katalogu do weryfikacji: $Path"
    }
    $FullPath = [System.IO.Path]::GetFullPath($Path).TrimEnd('\')
    $Index = @{}
    foreach ($File in Get-ChildItem -LiteralPath $FullPath -File -Recurse -Force) {
        $RelativePath = $File.FullName.Substring($FullPath.Length).TrimStart('\')
        $Index[$RelativePath] = [pscustomobject]@{
            bytes = $File.Length
            sha256 = (Get-FileHash -LiteralPath $File.FullName -Algorithm SHA256).Hash
        }
    }
    return ,$Index
}

function Assert-IdenticalTree([string]$Expected, [string]$Actual) {
    $ExpectedIndex = Get-TreeIndex $Expected
    $ActualIndex = Get-TreeIndex $Actual
    if ($ExpectedIndex.Count -ne $ActualIndex.Count) {
        throw "File count differs: $Expected ($($ExpectedIndex.Count)) vs $Actual ($($ActualIndex.Count))."
    }
    foreach ($RelativePath in $ExpectedIndex.Keys) {
        if (-not $ActualIndex.ContainsKey($RelativePath)) {
            throw "W kopii brakuje pliku: $RelativePath"
        }
        if ($ExpectedIndex[$RelativePath].bytes -ne $ActualIndex[$RelativePath].bytes -or
            $ExpectedIndex[$RelativePath].sha256 -ne $ActualIndex[$RelativePath].sha256) {
            throw "SHA-256 or file size differs: $RelativePath"
        }
    }
    $TotalBytes = ($ExpectedIndex.Values | Measure-Object -Property bytes -Sum).Sum
    return [pscustomobject]@{
        files = $ExpectedIndex.Count
        bytes = $TotalBytes
        verified = "SHA-256 per file"
    }
}

function Update-Shortcut([string]$ShortcutPath, [string]$Launcher, [string]$WorkingDirectory) {
    $Shell = New-Object -ComObject WScript.Shell
    if (Test-Path -LiteralPath $ShortcutPath -PathType Leaf) {
        $Shortcut = $Shell.CreateShortcut($ShortcutPath)
        $PreviousTarget = $Shortcut.TargetPath
        if ($PreviousTarget -and
            -not [string]::Equals(
                [System.IO.Path]::GetFullPath($PreviousTarget),
                [System.IO.Path]::GetFullPath($Launcher),
                [System.StringComparison]::OrdinalIgnoreCase
            ) -and $PreviousTarget -notmatch '(?i)\\my-207-type\\BuildLocal\\') {
            throw "Refusing to overwrite an unrelated shortcut: $ShortcutPath -> $PreviousTarget"
        }
    }
    else {
        $Shortcut = $Shell.CreateShortcut($ShortcutPath)
    }
    $Shortcut.TargetPath = $Launcher
    $Shortcut.WorkingDirectory = $WorkingDirectory
    $Shortcut.IconLocation = "$Launcher,0"
    $Shortcut.Description = "Launch the verified canonical Traowiec build"
    $Shortcut.Save()
    $Verified = $Shell.CreateShortcut($ShortcutPath)
    if (-not [string]::Equals(
        [System.IO.Path]::GetFullPath($Verified.TargetPath),
        [System.IO.Path]::GetFullPath($Launcher),
        [System.StringComparison]::OrdinalIgnoreCase
    )) {
        throw "Shortcut verification failed: $ShortcutPath"
    }
}

if (-not (Test-Path -LiteralPath $BuildScript -PathType Leaf)) { throw "Brak skryptu budowania: $BuildScript" }
$Remote = Get-GitValue @("remote", "get-url", "origin")
if ($Remote -notmatch '(?i)github\.com[:/]proextremeflow/my-207-type(?:\.git)?$') {
    throw "origin wskazuje nieoczekiwane repozytorium: $Remote"
}
$Branch = Get-GitValue @("branch", "--show-current")
if (-not $Branch) { throw "HEAD is not on a local branch." }
$Commit = Get-GitValue @("rev-parse", "--verify", "HEAD")
$Dirty = Get-GitValue @("status", "--porcelain", "--untracked-files=all")
if ($Dirty) { throw "Git worktree is not clean; build stopped:`n$Dirty" }

$RemoteRef = & git -C $Root ls-remote origin "refs/heads/$Branch"
if ($LASTEXITCODE -ne 0) { throw "Could not read origin/${Branch}." }
$RemoteCommit = (($RemoteRef | Out-String).Trim() -split '\s+')[0]
if ($RemoteCommit -ne $Commit) {
    throw "Commit is not synchronized with GitHub. Local: $Commit; origin/${Branch}: $RemoteCommit."
}

$Desktop = [Environment]::GetFolderPath("Desktop")
$StartMenu = Join-Path ([Environment]::GetFolderPath("StartMenu")) "Programs\HAURATRONS"
$ShortcutPaths = @(
    (Join-Path $Desktop "$ProductName.lnk"),
    (Join-Path $StartMenu "$ProductName.lnk")
)
$Shell = New-Object -ComObject WScript.Shell
foreach ($ShortcutPath in $ShortcutPaths) {
    if (Test-Path -LiteralPath $ShortcutPath -PathType Leaf) {
        $ExistingShortcut = $Shell.CreateShortcut($ShortcutPath)
        if ($ExistingShortcut.TargetPath -and
            $ExistingShortcut.TargetPath -notmatch '(?i)\\my-207-type\\BuildLocal\\') {
            throw "Shortcut points outside this repository; refusing to overwrite: $ShortcutPath"
        }
    }
}

$VersionConfig = Get-Content -LiteralPath (Join-Path $Root "Config\DefaultGame.ini") -Raw -Encoding UTF8
if ($VersionConfig -notmatch '(?m)^ProjectVersion=(.+)$') { throw "Missing ProjectVersion in Config\DefaultGame.ini." }
$Version = $Matches[1].Trim()
$CommitShort = $Commit.Substring(0, 12)
$Stamp = Get-Date -Format "yyyyMMdd-HHmmss"
if (-not $OutputRoot) {
    $OutputRoot = Join-Path $Root ("BuildLocal\Releases\{0}-{1}-{2}-{3}" -f $ProductName, $Version, $Commit.Substring(0, 7), $Stamp)
}
$OutputRoot = [System.IO.Path]::GetFullPath($OutputRoot)
if (Test-Path -LiteralPath $OutputRoot) { throw "Release directory already exists and will not be overwritten: $OutputRoot" }

$Stage = Join-Path $CanonicalParent "Windows.promote-$CommitShort-$Stamp"
$Archive = Join-Path $ArchiveParent "Baltyk-Windows-$Stamp-$CommitShort"
if (Test-Path -LiteralPath $Stage) { throw "Staging directory already exists: $Stage" }
if (Test-Path -LiteralPath $Archive) { throw "Archive directory already exists: $Archive" }

Write-Host "SAVE/COMMIT/PUSH: clean worktree, origin/$Branch = $Commit"
Write-Host "BUILD/PACKAGE/TEST: $BuildScript"
$PowerShellExe = Join-Path $PSHOME "powershell.exe"
if (-not (Test-Path -LiteralPath $PowerShellExe -PathType Leaf)) {
    $PowerShellExe = (Get-Command powershell.exe -ErrorAction Stop).Source
}
$BuildArguments = @("-NoLogo", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", $BuildScript, "-OutputRoot", $OutputRoot)
if ($EngineRoot) { $BuildArguments += @("-EngineRoot", $EngineRoot) }
if ($PythonExe) { $BuildArguments += @("-PythonExe", $PythonExe) }
if ($Chrome) { $BuildArguments += @("-Chrome", $Chrome) }
if ($ISCC) { $BuildArguments += @("-ISCC", $ISCC) }
& $PowerShellExe @BuildArguments
if ($LASTEXITCODE -ne 0) { throw "Build-DemoRelease.ps1 exited with code $LASTEXITCODE." }

$BuildInfoPath = Join-Path $OutputRoot "BUILD_INFO.json"
if (-not (Test-Path -LiteralPath $BuildInfoPath -PathType Leaf)) { throw "Brak BUILD_INFO.json: $BuildInfoPath" }
$BuildInfo = Get-Content -LiteralPath $BuildInfoPath -Raw -Encoding UTF8 | ConvertFrom-Json
if ($BuildInfo.sourceCommit -ne $Commit -or $BuildInfo.sourceBranch -ne $Branch) {
    throw "BUILD_INFO.json does not exactly match the verified commit and branch."
}
if ($BuildInfo.projectVersion -ne $Version -or $BuildInfo.target -ne "Win64 Shipping") {
    throw "BUILD_INFO.json has an unexpected version or target."
}
$Tests = @($BuildInfo.tests)
if ($Tests.Count -lt 10 -or @($Tests | Where-Object { $_.status -ne "passed" }).Count -gt 0) {
    throw "Release tests are incomplete or not all tests passed."
}
if (-not $BuildInfo.preservedPreviousBuild.unchanged) {
    throw "Reference build Baltyk_HD was not preserved unchanged."
}

$Package = Join-Path $OutputRoot "Package\Windows"
$Launcher = Join-Path $Package "TralowiecSwinojscie.exe"
$Shipping = Join-Path $Package "Tralowiec207\Binaries\Win64\TralowiecSwinojscie-Win64-Shipping.exe"
$Installer = Join-Path (Join-Path $OutputRoot "Installer") $BuildInfo.installer.name
foreach ($RequiredFile in @($Launcher, $Shipping, $Installer)) {
    if (-not (Test-Path -LiteralPath $RequiredFile -PathType Leaf)) { throw "Required release file is missing: $RequiredFile" }
}
foreach ($Entry in @(
    [pscustomobject]@{ path = $Launcher; expected = $BuildInfo.launcher.sha256 },
    [pscustomobject]@{ path = $Shipping; expected = $BuildInfo.executable.sha256 },
    [pscustomobject]@{ path = $Installer; expected = $BuildInfo.installer.sha256 }
)) {
    $ActualHash = (Get-FileHash -LiteralPath $Entry.path -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($ActualHash -ne $Entry.expected.ToLowerInvariant()) { throw "SHA-256 mismatch: $($Entry.path)" }
}

New-Item -ItemType Directory -Path $CanonicalParent, $ArchiveParent -Force | Out-Null
& robocopy.exe $Package $Stage /E /COPY:DAT /DCOPY:DAT /R:2 /W:2 /XJ /NP /NFL /NDL
$CopyExitCode = $LASTEXITCODE
if ($CopyExitCode -ge 8) { throw "Copy to staging failed: robocopy=$CopyExitCode" }
$StagingCheck = Assert-IdenticalTree $Package $Stage

$StageShipping = Join-Path $Stage "Tralowiec207\Binaries\Win64\TralowiecSwinojscie-Win64-Shipping.exe"
$TestUserDir = Join-Path $OutputRoot "Logs\PromotionVerificationUserData"
if (Test-Path -LiteralPath $TestUserDir) { throw "Promotion test directory already exists: $TestUserDir" }
New-Item -ItemType Directory -Path $TestUserDir -Force | Out-Null
$TestArguments = @(
    "-MenuTest", "-windowed", "-ResX=1280", "-ResY=720", "-log", "-unattended",
    "-UserDir=`"$TestUserDir`""
)
$GameProcess = Start-Process -FilePath $StageShipping -ArgumentList $TestArguments -WorkingDirectory $Stage -PassThru
if (-not $GameProcess.WaitForExit(120000)) {
    $null = $GameProcess.CloseMainWindow()
    if (-not $GameProcess.WaitForExit(5000)) { Stop-Process -Id $GameProcess.Id -Force }
    throw "Staging menu test exceeded 2 minutes; logs preserved at $TestUserDir"
}
if ($GameProcess.ExitCode -ne 0) { throw "Staging menu test exited with code $($GameProcess.ExitCode)." }
$ScreenshotDir = Join-Path $TestUserDir "Saved\Screenshots\Windows"
$ExpectedScreenshots = @("Menu_13.png", "Menu_19.png", "Menu_23.png", "Menu_25.png")
$MissingScreenshots = @($ExpectedScreenshots | Where-Object { -not (Test-Path -LiteralPath (Join-Path $ScreenshotDir $_) -PathType Leaf) })
if ($MissingScreenshots.Count -gt 0) { throw "Staging menu test did not save screenshots: $($MissingScreenshots -join ', ')" }
Write-Host "VERIFY: staging has $($StagingCheck.files) files, SHA-256 matches; menu test exited 0."

$ArchivedPrevious = $false
if (Test-Path -LiteralPath $Canonical -PathType Container) {
    if (-not (Test-Path -LiteralPath (Join-Path $Canonical "TralowiecSwinojscie.exe") -PathType Leaf)) {
        throw "Existing canonical directory does not look like a complete build; preserved unchanged: $Canonical"
    }
    Move-Item -LiteralPath $Canonical -Destination $Archive
    $ArchivedPrevious = $true
}
try {
    Move-Item -LiteralPath $Stage -Destination $Canonical
    $PromotionCheck = Assert-IdenticalTree $Package $Canonical
}
catch {
    if (Test-Path -LiteralPath $Canonical -PathType Container) {
        $FailedArchive = Join-Path $ArchiveParent "Baltyk-Windows-failed-$Stamp-$CommitShort"
        if (-not (Test-Path -LiteralPath $FailedArchive)) { Move-Item -LiteralPath $Canonical -Destination $FailedArchive }
    }
    if ($ArchivedPrevious -and -not (Test-Path -LiteralPath $Canonical) -and (Test-Path -LiteralPath $Archive)) {
        Move-Item -LiteralPath $Archive -Destination $Canonical
    }
    throw
}

$CanonicalLauncher = Join-Path $Canonical "TralowiecSwinojscie.exe"
New-Item -ItemType Directory -Path $StartMenu -Force | Out-Null
Update-Shortcut $ShortcutPaths[0] $CanonicalLauncher $Canonical
Update-Shortcut $ShortcutPaths[1] $CanonicalLauncher $Canonical

$PromotionInfoPath = Join-Path $OutputRoot "PROMOTION_INFO.json"
if (Test-Path -LiteralPath $PromotionInfoPath) { throw "Promotion record already exists: $PromotionInfoPath" }
$PromotionInfo = [ordered]@{
    promotedAt = (Get-Date).ToUniversalTime().ToString("o")
    canonicalPath = $Canonical
    sourcePackage = $Package
    branch = $Branch
    sourceCommit = $Commit
    projectVersion = $Version
    archivedPreviousCanonical = if ($ArchivedPrevious) { $Archive } else { $null }
    tests = @(
        [pscustomobject]@{ name = "package-sha256"; status = "passed"; files = $PromotionCheck.files },
        [pscustomobject]@{ name = "staging-menu-test"; status = "passed"; screenshots = $ExpectedScreenshots }
    )
    publicReleaseApproved = $false
}
$PromotionInfo | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $PromotionInfoPath -Encoding UTF8

Write-Host "PROMOTE: $Canonical"
Write-Host "Branch/commit: $Branch / $Commit"
Write-Host "Menu/installer version: $Version / $CommitShort"
Write-Host "Previous build: $(if ($ArchivedPrevious) { $Archive } else { 'none' })"
Write-Host "Shortcuts: $($ShortcutPaths -join '; ')"
Write-Host "Installer remains local; nothing was published."
