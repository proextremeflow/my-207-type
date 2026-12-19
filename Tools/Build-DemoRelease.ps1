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
$Project = Join-Path $Root "Tralowiec207.uproject"
$Target = "TralowiecSwinojscie"
$OldBuild = Join-Path $Root "BuildLocal\Baltyk_HD\Windows\TralowiecSwinojscie.exe"
$TestResults = New-Object System.Collections.Generic.List[object]
$OdblRelatives = @(
    "Content\Data\Swina.nav", "Content\Data\Swina.map3", "Content\Data\Swina.city",
    "Art\City\swinoujscie.json", "Tools\city_data.py", "Tools\build_city.py",
    "Tools\region.py", "Tools\build_region.py", "Tools\postcard.py", "Docs\Swina.md"
)
$ReleaseDocuments = @("RELEASE_NOTES.md", "INSTALLATION.md", "SYSTEM_REQUIREMENTS.md", "KNOWN_ISSUES.md")

function Get-GitValue([string[]]$Arguments) {
    $value = & git -C $Root @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Polecenie git $($Arguments -join ' ') nie powiodło się." }
    return ($value | Out-String).Trim()
}

function Invoke-LoggedCommand(
    [string]$FilePath,
    [string[]]$Arguments,
    [string]$WorkingDirectory,
    [string]$LogPath
) {
    Write-Host "Uruchamiam: $FilePath $($Arguments -join ' ')"
    $process = Start-Process -FilePath $FilePath -ArgumentList $Arguments -WorkingDirectory $WorkingDirectory `
        -NoNewWindow -Wait -PassThru -RedirectStandardOutput $LogPath -RedirectStandardError "$LogPath.err"
    if ($process.ExitCode -ne 0) {
        Get-Content -LiteralPath $LogPath -Tail 60 -ErrorAction SilentlyContinue | ForEach-Object { Write-Host $_ }
        Get-Content -LiteralPath "$LogPath.err" -Tail 30 -ErrorAction SilentlyContinue | ForEach-Object { Write-Host $_ }
        throw "Polecenie zakończyło się kodem $($process.ExitCode). Log: $LogPath"
    }
}

function Add-TestResult([string]$Name, [string]$Status, [string]$Details) {
    $TestResults.Add([pscustomobject]@{
        name = $Name
        status = $Status
        details = $Details
    })
}

function Copy-ReleaseFile([string]$Source, [string]$Destination) {
    if (Test-Path -LiteralPath $Destination -PathType Leaf) {
        $sourceHash = (Get-FileHash -LiteralPath $Source -Algorithm SHA256).Hash
        $destinationHash = (Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash
        if ($sourceHash -ne $destinationHash) {
            throw "Nie nadpisuję istniejącego, różnego pliku: $Destination"
        }
        return
    }
    Copy-Item -LiteralPath $Source -Destination $Destination
}

if (-not (Test-Path -LiteralPath $Project -PathType Leaf)) { throw "Brak projektu: $Project" }
if (-not (Test-Path -LiteralPath $OldBuild -PathType Leaf)) { throw "Nie znaleziono zachowywanego buildu: $OldBuild" }

$Config = Get-Content -LiteralPath (Join-Path $Root "Config\DefaultGame.ini") -Raw -Encoding UTF8
if ($Config -notmatch '(?m)^ProjectVersion=(.+)$') { throw "Brak ProjectVersion w Config\DefaultGame.ini" }
$Version = $Matches[1].Trim()
if ($Version -notmatch '^[0-9A-Za-z.-]+$') { throw "Nieprawidłowy identyfikator wersji: $Version" }
if ($Version -notmatch '^(\d+)\.(\d+)\.(\d+)(?:-[0-9A-Za-z.-]+)?$') {
    throw "Nie można odwzorować wersji $Version na liczbową wersję pliku Windows."
}
$FileVersion = "$($Matches[1]).$($Matches[2]).$($Matches[3]).0"

$Remote = Get-GitValue @("remote", "get-url", "origin")
if ($Remote -notmatch '(?i)github\.com[:/]proextremeflow/my-207-type(?:\.git)?$') {
    throw "origin wskazuje nieoczekiwane repozytorium: $Remote"
}
$Branch = Get-GitValue @("branch", "--show-current")
$Commit = Get-GitValue @("rev-parse", "--verify", "HEAD")
$Dirty = Get-GitValue @("status", "--porcelain", "--untracked-files=all")
if ($Dirty) { throw "Drzewo Git nie jest czyste. Zapisz zamierzone zmiany przed budowaniem:`n$Dirty" }
$env:TRALOWIEC_BUILD_VERSION = $Version
$env:TRALOWIEC_GIT_COMMIT = $Commit
$env:TRALOWIEC_GIT_COMMIT_SHORT = $Commit.Substring(0, 12)

if (-not $OutputRoot) {
    $ReleaseStamp = Get-Date -Format "yyyyMMdd-HHmmss"
    $OutputRoot = Join-Path $Root ("BuildLocal\Releases\Trałowiec-{0}-{1}-{2}" -f $Version, $Commit.Substring(0, 7), $ReleaseStamp)
}
$OutputRoot = [System.IO.Path]::GetFullPath($OutputRoot)
if (Test-Path -LiteralPath $OutputRoot) {
    throw "Katalog wydania już istnieje i nie zostanie nadpisany: $OutputRoot"
}

if (-not $EngineRoot) {
    $EngineCandidates = @("E:\UE_5.8", "C:\Program Files\Epic Games\UE_5.8", "D:\Epic Games\UE_5.8")
    $EngineRoot = $EngineCandidates | Where-Object {
        Test-Path -LiteralPath (Join-Path $_ "Engine\Build\BatchFiles\RunUAT.bat")
    } | Select-Object -First 1
}
if (-not $EngineRoot) { throw "Nie znaleziono Unreal Engine 5.8; podaj -EngineRoot." }
$EngineRoot = [System.IO.Path]::GetFullPath($EngineRoot)
$BuildBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
$UatBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\RunUAT.bat"
$UnrealEditor = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"
foreach ($required in @($BuildBat, $UatBat, $UnrealEditor)) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) { throw "Brak wymaganego narzędzia Unreal: $required" }
}
$EngineVersion = Get-Content -LiteralPath (Join-Path $EngineRoot "Engine\Build\Build.version") -Raw | ConvertFrom-Json
if ($EngineVersion.MajorVersion -ne 5 -or $EngineVersion.MinorVersion -ne 8) {
    throw "Projekt wymaga Unreal Engine 5.8.x; wykryto $($EngineVersion.MajorVersion).$($EngineVersion.MinorVersion)."
}

$VsWhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path -LiteralPath $VsWhere)) { throw "Brak vswhere.exe; wymagane Visual Studio 2022 Build Tools." }
$Vs = & $VsWhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $Vs) { throw "Nie znaleziono Visual Studio z MSVC x64." }
$VsDevCmd = Join-Path $Vs "Common7\Tools\VsDevCmd.bat"
if (-not (Test-Path -LiteralPath $VsDevCmd)) { throw "Brak VsDevCmd.bat w $Vs" }

if (-not $PythonExe) {
    $PythonCommand = Get-Command python.exe -ErrorAction SilentlyContinue
    if ($PythonCommand) { $PythonExe = $PythonCommand.Source }
}
if (-not $PythonExe -or -not (Test-Path -LiteralPath $PythonExe -PathType Leaf)) {
    throw "Podaj działający interpreter przez -PythonExe."
}
if (-not $Chrome) {
    $ChromeCandidates = @(
        "C:\Program Files\Google\Chrome\Application\chrome.exe",
        "C:\Program Files (x86)\Google\Chrome\Application\chrome.exe"
    )
    $Chrome = $ChromeCandidates | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
}
if (-not $Chrome -or -not (Test-Path -LiteralPath $Chrome -PathType Leaf)) {
    throw "Podaj Chrome przez -Chrome; testy przeglądarkowe wymagają Playwright i Chromium."
}
if (-not $ISCC) {
    $IsccCandidates = @(
        (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 6\ISCC.exe"),
        (Join-Path $env:ProgramFiles "Inno Setup 6\ISCC.exe")
    )
    $ISCC = $IsccCandidates | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
}
if (-not $ISCC -or -not (Test-Path -LiteralPath $ISCC -PathType Leaf)) {
    throw "Nie znaleziono Inno Setup 6; podaj ścieżkę do ISCC.exe przez -ISCC."
}
$InnoLanguage = Join-Path (Split-Path -Parent $ISCC) "Languages\Polish.isl"
if (-not (Test-Path -LiteralPath $InnoLanguage -PathType Leaf)) {
    throw "Brak polskiego pliku językowego Inno Setup: $InnoLanguage"
}
$Node = Get-Command node.exe -ErrorAction SilentlyContinue
if (-not $Node) { throw "Nie znaleziono Node.js; wymagane przez testy projektu." }
$null = & $PythonExe -c "from playwright.sync_api import sync_playwright; from PIL import Image, ImageStat"
if ($LASTEXITCODE -ne 0) { throw "Interpreter -PythonExe wymaga Playwright i Pillow." }
$ReleaseDocs = Join-Path $Root "Docs\Release"
foreach ($document in $ReleaseDocuments) {
    if (-not (Test-Path -LiteralPath (Join-Path $ReleaseDocs $document) -PathType Leaf)) {
        throw "Brak dokumentu wydania: $document"
    }
}
foreach ($relative in $OdblRelatives) {
    if (-not (Test-Path -LiteralPath (Join-Path $Root $relative) -PathType Leaf)) {
        throw "Brak pliku źródłowego ODbL: $relative"
    }
}
$RedistDir = Join-Path $EngineRoot "Engine\Extras\Redist\en-us"
foreach ($runtime in @("vc_redist.x64.exe", "GameInputRedist.msi")) {
    if (-not (Test-Path -LiteralPath (Join-Path $RedistDir $runtime) -PathType Leaf)) {
        throw "Brak wymaganego runtime Unreal Engine: $(Join-Path $RedistDir $runtime)"
    }
}

$DriveName = [System.IO.Path]::GetPathRoot($OutputRoot).TrimEnd('\').TrimEnd(':')
$Drive = Get-PSDrive -Name $DriveName -ErrorAction Stop
if ($Drive.Free -lt 15GB) { throw "Za mało wolnego miejsca na $($Drive.Name): wymagane co najmniej 15 GB." }

$OldBuildHashBefore = (Get-FileHash -LiteralPath $OldBuild -Algorithm SHA256).Hash.ToLowerInvariant()
$ReleaseRoot = $OutputRoot
$Logs = Join-Path $ReleaseRoot "Logs"
$PackageRoot = Join-Path $ReleaseRoot "Package"
$InstallerRoot = Join-Path $ReleaseRoot "Installer"
New-Item -ItemType Directory -Path $Logs, $PackageRoot, $InstallerRoot -Force | Out-Null

Write-Host "Repozytorium: $Root"
Write-Host "Gałąź/commit: $Branch / $Commit"
Write-Host "Unreal Engine: $($EngineVersion.MajorVersion).$($EngineVersion.MinorVersion).$($EngineVersion.PatchVersion)"
Write-Host "Katalog wydania: $ReleaseRoot"
Write-Host "Zachowywany build: $OldBuild"

$env:PYTHONUTF8 = "1"
$ModelTestLog = Join-Path $Logs "model-tests.log"
$WindowsGpp = Get-Command g++.exe -ErrorAction SilentlyContinue
if ($WindowsGpp) {
    $ModelCmd = Join-Path $Logs "run-model-tests.cmd"
    @(
        '@echo off'
        ('call "{0}" -arch=amd64 -host_arch=amd64 >nul' -f $VsDevCmd)
        'if errorlevel 1 exit /b %errorlevel%'
        ('"{0}" "{1}"' -f $PythonExe, (Join-Path $Root "Tests\check.py"))
        'exit /b %errorlevel%'
    ) | Set-Content -LiteralPath $ModelCmd -Encoding ASCII
    Invoke-LoggedCommand -FilePath $env:ComSpec -Arguments @("/d", "/c", "`"$ModelCmd`"") `
        -WorkingDirectory $Root -LogPath $ModelTestLog
    Add-TestResult "C++/JavaScript/model" "passed" "Tests\check.py uruchomione w Windows."
}
else {
    $Wsl = Get-Command wsl.exe -ErrorAction SilentlyContinue
    if (-not $Wsl) { throw "Tests\check.py wymaga g++ i Node.js w Windows albo Ubuntu WSL." }
    $WslDistros = @(& $Wsl.Source --list --quiet 2>$null | ForEach-Object { ($_ -replace "`0", "").Trim() } | Where-Object { $_ })
    $WslDistro = $WslDistros | Where-Object { $_ -match '^Ubuntu(?:-|$)' } | Select-Object -First 1
    if (-not $WslDistro) { throw "Nie znaleziono dystrybucji Ubuntu WSL wymaganej do Tests\check.py." }
    foreach ($tool in @("python3", "g++", "node")) {
        $null = & $Wsl.Source -d $WslDistro -- $tool --version 2>$null
        if ($LASTEXITCODE -ne 0) { throw "Brak $tool w dystrybucji WSL $WslDistro." }
    }
    $DriveLetter = [System.IO.Path]::GetPathRoot($Root).Substring(0, 1).ToLowerInvariant()
    $RootFromDrive = $Root.Substring(3).Replace("\", "/")
    $WslRoot = "/mnt/$DriveLetter/$RootFromDrive"
    Invoke-LoggedCommand -FilePath $Wsl.Source `
        -Arguments @("-d", $WslDistro, "--cd", $WslRoot, "--", "python3", "Tests/check.py") `
        -WorkingDirectory $Root -LogPath $ModelTestLog
    Add-TestResult "C++/JavaScript/model" "passed" "Tests\check.py uruchomione w Ubuntu WSL."
}

$env:CHROMIUM_PATH = $Chrome
foreach ($testName in @("browser", "release", "bridge_ui", "interior_ui", "postcard")) {
    $testPath = Join-Path $Root "Tests\$testName.py"
    if (-not (Test-Path -LiteralPath $testPath -PathType Leaf)) { throw "Brak testu: $testPath" }
    Invoke-LoggedCommand -FilePath $PythonExe -Arguments @($testPath) -WorkingDirectory $Root `
        -LogPath (Join-Path $Logs "$testName.log")
    Add-TestResult "Przeglądarka/$testName" "passed" "Chrome: $Chrome"
}

$EditorBuildArgs = @(
    "Tralowiec207Editor", "Win64", "Development",
    "-Project=`"$Project`"", "-WaitMutex", "-NoHotReloadFromIDE",
    "-MaxParallelActions=1", "-NoXGE", "-NoUBA"
)
Invoke-LoggedCommand -FilePath $BuildBat -Arguments $EditorBuildArgs -WorkingDirectory $Root `
    -LogPath (Join-Path $Logs "build-editor.log")
Add-TestResult "Kompilacja edytora UE" "passed" "Tralowiec207Editor Win64 Development."

$ShippingBuildArgs = @(
    $Target, "Win64", "Shipping",
    "-Project=`"$Project`"", "-WaitMutex", "-NoHotReloadFromIDE",
    "-MaxParallelActions=1", "-NoXGE", "-NoUBA"
)
Invoke-LoggedCommand -FilePath $BuildBat -Arguments $ShippingBuildArgs -WorkingDirectory $Root `
    -LogPath (Join-Path $Logs "build-shipping.log")
Add-TestResult "Kompilacja gry UE" "passed" "TralowiecSwinojscie Win64 Shipping; compiled separately from the editor."

$UatArgs = @(
    "BuildCookRun", "-project=`"$Project`"", "-target=$Target",
    "-platform=Win64", "-clientconfig=Shipping", "-skipbuild", "-cook", "-stage", "-pak",
    "-prereqs", "-archive", "-archivedirectory=`"$PackageRoot`"",
    "-noP4", "-utf8output", "-unattended",
    "-AdditionalCookerOptions=`"-NoXGEController -NoRemoteShaderCompile`""
)
Invoke-LoggedCommand -FilePath $UatBat -Arguments $UatArgs -WorkingDirectory $Root `
    -LogPath (Join-Path $Logs "package.log")

$GameDir = Join-Path $PackageRoot "Windows"
$GameExe = Join-Path $GameDir "$Target.exe"
if (-not (Test-Path -LiteralPath $GameExe -PathType Leaf)) { throw "W paczce brak $Target.exe: $GameDir" }
$BinariesDir = Join-Path $GameDir "Tralowiec207\Binaries\Win64"
$ShippingBinary = Join-Path $BinariesDir "$Target-Win64-Shipping.exe"
if (-not (Test-Path -LiteralPath $ShippingBinary -PathType Leaf)) {
    throw "Brak natywnego pliku Shipping: $ShippingBinary"
}
$ProjectDlls = @(Get-ChildItem -LiteralPath $BinariesDir -Filter "*.dll" -File -ErrorAction SilentlyContinue)
if ($ProjectDlls.Count -eq 0) { throw "Brak bibliotek DLL gry w $BinariesDir." }
$ThirdPartyDir = Join-Path $GameDir "Engine\Binaries\ThirdParty"
$ThirdPartyDlls = @(Get-ChildItem -LiteralPath $ThirdPartyDir -Filter "*.dll" -File -Recurse -ErrorAction SilentlyContinue)
if ($ThirdPartyDlls.Count -eq 0) { throw "Brak bibliotek Unreal Engine w $ThirdPartyDir." }
$PakFiles = @(Get-ChildItem -LiteralPath $GameDir -Filter "*.pak" -File -Recurse)
if ($PakFiles.Count -eq 0) { throw "Paczka nie zawiera plików .pak." }
$UcasFiles = @(Get-ChildItem -LiteralPath $GameDir -Filter "*.ucas" -File -Recurse)
$UtocFiles = @(Get-ChildItem -LiteralPath $GameDir -Filter "*.utoc" -File -Recurse)
if (($UcasFiles.Count -eq 0) -xor ($UtocFiles.Count -eq 0)) { throw "Niespójne pliki IoStore (.ucas/.utoc)." }

$OdblDir = Join-Path $GameDir "ODbL"
New-Item -ItemType Directory -Path $OdblDir -Force | Out-Null
foreach ($relative in $OdblRelatives) {
    $source = Join-Path $Root $relative
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Brak pliku źródłowego ODbL: $relative" }
    Copy-ReleaseFile -Source $source -Destination (Join-Path $OdblDir (Split-Path -Leaf $source))
}
Copy-ReleaseFile -Source (Join-Path $Root "Docs\SOURCES.md") `
    -Destination (Join-Path $GameDir "THIRD_PARTY_NOTICES.md")

foreach ($document in $ReleaseDocuments) {
    Copy-ReleaseFile -Source (Join-Path $ReleaseDocs $document) -Destination (Join-Path $GameDir $document)
    Copy-ReleaseFile -Source (Join-Path $ReleaseDocs $document) -Destination (Join-Path $ReleaseRoot $document)
}
$RedistDir = Join-Path $EngineRoot "Engine\Extras\Redist\en-us"
$PrereqDir = Join-Path $GameDir "Prerequisites"
New-Item -ItemType Directory -Path $PrereqDir -Force | Out-Null
foreach ($runtime in @("vc_redist.x64.exe", "GameInputRedist.msi")) {
    $runtimePath = Join-Path $RedistDir $runtime
    if (-not (Test-Path -LiteralPath $runtimePath -PathType Leaf)) {
        throw "Nie odnaleziono wymaganego runtime Unreal Engine: $runtimePath"
    }
    Copy-ReleaseFile -Source $runtimePath -Destination (Join-Path $PrereqDir $runtime)
}
Add-TestResult "Cook/staging/packaging" "passed" ("Win64 Shipping; {0} .pak, {1} .ucas, {2} .utoc; {3} DLL gry, {4} DLL UE." -f $PakFiles.Count, $UcasFiles.Count, $UtocFiles.Count, $ProjectDlls.Count, $ThirdPartyDlls.Count)

$MenuLog = Join-Path $Logs "menu-test.log"
$MenuUserDir = Join-Path $Logs "MenuTestUserData"
New-Item -ItemType Directory -Path $MenuUserDir -Force | Out-Null
$MenuArguments = @(
    "-MenuTest", "-windowed", "-ResX=1280", "-ResY=720", "-log", "-unattended",
    "-UserDir=`"$MenuUserDir`""
)
Push-Location $GameDir
try {
    & $ShippingBinary @MenuArguments *> $MenuLog
    $MenuExitCode = $LASTEXITCODE
}
finally {
    Pop-Location
}
if ($MenuExitCode -ne 0) { throw "Test menu zakończył się kodem $MenuExitCode; log: $MenuLog" }
$MenuScreenshotDir = Join-Path $MenuUserDir "Saved\Screenshots\Windows"
$ExpectedMenuScreenshots = @("Menu_13.png", "Menu_19.png", "Menu_23.png", "Menu_25.png")
$MenuDeadline = (Get-Date).AddSeconds(30)
do {
    $MissingMenuScreenshots = @($ExpectedMenuScreenshots | Where-Object {
        -not (Test-Path -LiteralPath (Join-Path $MenuScreenshotDir $_) -PathType Leaf)
    })
    if ($MissingMenuScreenshots.Count -eq 0) { break }
    Start-Sleep -Milliseconds 500
} while ((Get-Date) -lt $MenuDeadline)
if ($MissingMenuScreenshots.Count -gt 0) {
    throw "Test menu nie utworzył wszystkich czterech zrzutów: $($MissingMenuScreenshots -join ', ')."
}
Add-TestResult "Menu/klawiatura/mysz/pad" "passed" "28 kroków potwierdzone kodem wyjścia 0; cztery zrzuty; odizolowany UserDir."

$PerfStarted = Get-Date
$PerfLog = Join-Path $Logs "performance-test.log"
$PerfUserDir = Join-Path $Logs "PerfRunUserData"
New-Item -ItemType Directory -Path $PerfUserDir -Force | Out-Null
$PerfProcess = Start-Process -FilePath $ShippingBinary -ArgumentList @(
    "-PerfRun", "-Level=3", "-windowed", "-ResX=1280", "-ResY=720", "-log", "-unattended",
    "-UserDir=`"$PerfUserDir`""
) -WorkingDirectory $GameDir -PassThru -RedirectStandardOutput $PerfLog -RedirectStandardError "$PerfLog.err"
if (-not $PerfProcess.WaitForExit(15 * 60 * 1000)) {
    Stop-Process -Id $PerfProcess.Id -Force
    throw "PerfRun nie zakończył się w 15 minut."
}
$PerfSavedDir = Join-Path $PerfUserDir "Saved"
$PerfCsv = Get-ChildItem -LiteralPath $PerfSavedDir -Filter "MY207-perf-*.csv" -File -Recurse -ErrorAction SilentlyContinue |
    Where-Object { $_.LastWriteTime -ge $PerfStarted } | Sort-Object LastWriteTime | Select-Object -Last 1
if (-not $PerfCsv) { throw "PerfRun nie utworzył nowego pliku CSV." }
Copy-Item -LiteralPath $PerfCsv.FullName -Destination $Logs
$PerfRows = @(Get-Content -LiteralPath $PerfCsv.FullName | Where-Object { $_ -notmatch '^#' } | ConvertFrom-Csv)
if ($PerfRows.Count -ne 8 -or ($PerfRows | Where-Object { [int]$_.frames -le 0 })) {
    throw "Niekompletny PerfRun: oczekiwano ośmiu niepustych scen."
}
$Screenshots = Get-ChildItem -LiteralPath $PerfSavedDir -Filter "MY207_*.png" -File -Recurse -ErrorAction SilentlyContinue
$Screenshots = @($Screenshots | Where-Object { $_.LastWriteTime -ge $PerfStarted })
if ($Screenshots.Count -lt 8) { throw "PerfRun nie zapisał ośmiu zrzutów PNG." }
foreach ($shot in $Screenshots) { Copy-Item -LiteralPath $shot.FullName -Destination $Logs }
Add-TestResult "Symulacja/performance" "passed" ("8 scen; CSV i {0} zrzutów." -f $Screenshots.Count)

$OldBuildHashBeforeInstall = (Get-FileHash -LiteralPath $OldBuild -Algorithm SHA256).Hash.ToLowerInvariant()
if ($OldBuildHashBeforeInstall -ne $OldBuildHashBefore) { throw "Zachowywany build uległ zmianie przed instalacją." }

$env:TRALOWIEC_STAGE = $GameDir
$env:TRALOWIEC_OUTPUT = $InstallerRoot
$env:TRALOWIEC_VERSION = $Version
$env:TRALOWIEC_FILE_VERSION = $FileVersion
$Iss = Join-Path $PSScriptRoot "TrałowiecDemo.iss"
$InstallerLog = Join-Path $Logs "installer-build.log"
$IsccOutput = & $ISCC $Iss 2>&1
$IsccCode = $LASTEXITCODE
$IsccOutput | Set-Content -LiteralPath $InstallerLog -Encoding UTF8
if ($IsccCode -ne 0) { throw "Inno Setup zakończył się kodem $IsccCode; log: $InstallerLog" }
$Installer = Get-ChildItem -LiteralPath $InstallerRoot -Filter "*.exe" -File | Select-Object -First 1
if (-not $Installer) { throw "Inno Setup nie utworzył instalatora." }
$InstallerHash = (Get-FileHash -LiteralPath $Installer.FullName -Algorithm SHA256).Hash.ToLowerInvariant()

$InstallTestDir = Join-Path $ReleaseRoot "InstallSmokeTest"
if (Test-Path -LiteralPath $InstallTestDir) { throw "Katalog testu instalacji już istnieje: $InstallTestDir" }
$InstallLog = Join-Path $Logs "install-test.log"
Invoke-LoggedCommand -FilePath $Installer.FullName -Arguments @(
    "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART", "/SP-",
    "/DIR=`"$InstallTestDir`"", "/LOG=`"$InstallLog`""
) -WorkingDirectory $ReleaseRoot -LogPath (Join-Path $Logs "install-launch.log")
$InstalledExe = Join-Path $InstallTestDir "$Target.exe"
if (-not (Test-Path -LiteralPath $InstalledExe -PathType Leaf)) { throw "Gra nie została zainstalowana w katalogu testowym." }
$InstalledShippingBinary = Join-Path $InstallTestDir "Tralowiec207\Binaries\Win64\$Target-Win64-Shipping.exe"
if (-not (Test-Path -LiteralPath $InstalledShippingBinary -PathType Leaf)) {
    throw "W instalacji brak natywnego pliku Shipping: $InstalledShippingBinary"
}
$InstalledPak = @(Get-ChildItem -LiteralPath $InstallTestDir -Filter "*.pak" -File -Recurse)
if ($InstalledPak.Count -eq 0) { throw "Zainstalowana gra nie zawiera danych .pak." }
foreach ($runtime in @("vc_redist.x64.exe", "GameInputRedist.msi")) {
    if (-not (Test-Path -LiteralPath (Join-Path $InstallTestDir "Prerequisites\$runtime") -PathType Leaf)) {
        throw "Instalator nie umieścił runtime $runtime w katalogu gry."
    }
}

$InstalledMenuLog = Join-Path $Logs "installed-menu-test.log"
$InstalledMenuUserDir = Join-Path $Logs "InstalledMenuUserData"
New-Item -ItemType Directory -Path $InstalledMenuUserDir -Force | Out-Null
$InstalledMenuArguments = @(
    "-MenuTest", "-windowed", "-ResX=1280", "-ResY=720", "-log", "-unattended",
    "-UserDir=`"$InstalledMenuUserDir`""
)
Push-Location $InstallTestDir
try {
    & $InstalledShippingBinary @InstalledMenuArguments *> $InstalledMenuLog
    $InstalledMenuExitCode = $LASTEXITCODE
}
finally {
    Pop-Location
}
if ($InstalledMenuExitCode -ne 0) {
    throw "Test menu z instalacji zakończył się kodem $InstalledMenuExitCode."
}
$InstalledMenuScreenshotDir = Join-Path $InstalledMenuUserDir "Saved\Screenshots\Windows"
$InstalledMenuDeadline = (Get-Date).AddSeconds(30)
do {
    $MissingInstalledMenuScreenshots = @($ExpectedMenuScreenshots | Where-Object {
        -not (Test-Path -LiteralPath (Join-Path $InstalledMenuScreenshotDir $_) -PathType Leaf)
    })
    if ($MissingInstalledMenuScreenshots.Count -eq 0) { break }
    Start-Sleep -Milliseconds 500
} while ((Get-Date) -lt $InstalledMenuDeadline)
if ($MissingInstalledMenuScreenshots.Count -gt 0) {
    throw "Test menu zainstalowanej gry nie utworzył zrzutów: $($MissingInstalledMenuScreenshots -join ', ')."
}
$InstalledGameProcessDeadline = (Get-Date).AddSeconds(30)
do {
    $RemainingGameProcesses = @(Get-CimInstance Win32_Process | Where-Object {
        $_.ExecutablePath -and [string]::Equals(
            [System.IO.Path]::GetFullPath($_.ExecutablePath),
            [System.IO.Path]::GetFullPath($InstalledShippingBinary),
            [System.StringComparison]::OrdinalIgnoreCase
        )
    })
    if ($RemainingGameProcesses.Count -eq 0) { break }
    Start-Sleep -Milliseconds 500
} while ((Get-Date) -lt $InstalledGameProcessDeadline)
if ($RemainingGameProcesses.Count -gt 0) {
    throw "Proces gry nadal działa po teście menu; przerwano przed deinstalacją: $($RemainingGameProcesses.ProcessId -join ', ')."
}
Add-TestResult "Instalacja/uruchomienie bez edytora" "passed" "28 kroków potwierdzone kodem wyjścia 0; cztery zrzuty; odizolowany UserDir; proces gry zakończony."

$Uninstaller = Join-Path $InstallTestDir "unins000.exe"
if (-not (Test-Path -LiteralPath $Uninstaller -PathType Leaf)) { throw "Brak deinstalatora." }
$UninstallLog = Join-Path $Logs "uninstall-test.log"
Invoke-LoggedCommand -FilePath $Uninstaller -Arguments @(
    "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART", "/SP-", "/LOG=`"$UninstallLog`""
) `
    -WorkingDirectory $InstallTestDir -LogPath (Join-Path $Logs "uninstall-launch.log")
if (Test-Path -LiteralPath $InstalledExe) { throw "Deinstalacja nie usunęła plików gry z katalogu testowego." }
$RemainingInstallFiles = @()
if (Test-Path -LiteralPath $InstallTestDir) {
    $RemainingInstallFiles = @(Get-ChildItem -LiteralPath $InstallTestDir -File -Recurse -Force)
}
if ($RemainingInstallFiles.Count -gt 0) {
    throw "Deinstalacja pozostawiła pliki instalacji: $($RemainingInstallFiles.FullName -join ', ')"
}
Add-TestResult "Deinstalacja" "passed" "Deinstalator usunął wszystkie pliki programu; dane testowe były poza katalogiem instalacji."

$OldBuildHashAfter = (Get-FileHash -LiteralPath $OldBuild -Algorithm SHA256).Hash.ToLowerInvariant()
if ($OldBuildHashAfter -ne $OldBuildHashBefore) { throw "Hash starego buildu zmienił się; sprawdź $OldBuild." }

$SystemInfo = [ordered]@{
    operatingSystem = (Get-CimInstance Win32_OperatingSystem).Caption
    cpu = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name
    gpu = @((Get-CimInstance Win32_VideoController | ForEach-Object { $_.Name } | Where-Object { $_ } | Select-Object -Unique))
    memoryGB = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 1)
}
$BuildInfo = [ordered]@{
    product = "Trałowiec Świnoujście"
    publisher = "HAURATRONS Interactive Studio"
    releaseType = "demo"
    projectVersion = $Version
    windowsFileVersion = $FileVersion
    sourceRepository = "https://github.com/proextremeflow/my-207-type"
    sourceBranch = $Branch
    sourceCommit = $Commit
    buildTimeUtc = (Get-Date).ToUniversalTime().ToString("o")
    unrealEngineVersion = "$($EngineVersion.MajorVersion).$($EngineVersion.MinorVersion).$($EngineVersion.PatchVersion)"
    unrealEngineChangelist = $EngineVersion.Changelist
    target = "Win64 Shipping"
    executable = [ordered]@{
        name = "$Target-Win64-Shipping.exe"
        sizeBytes = (Get-Item -LiteralPath $ShippingBinary).Length
        sha256 = (Get-FileHash -LiteralPath $ShippingBinary -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    launcher = [ordered]@{
        name = "$Target.exe"
        sizeBytes = (Get-Item -LiteralPath $GameExe).Length
        sha256 = (Get-FileHash -LiteralPath $GameExe -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    installer = [ordered]@{
        name = $Installer.Name
        sizeBytes = $Installer.Length
        sha256 = $InstallerHash
        digitallySigned = $false
    }
    packageCounts = [ordered]@{
        pak = $PakFiles.Count
        ucas = $UcasFiles.Count
        utoc = $UtocFiles.Count
        projectDll = $ProjectDlls.Count
        unrealThirdPartyDll = $ThirdPartyDlls.Count
    }
    tests = $TestResults.ToArray()
    buildMachine = $SystemInfo
    preservedPreviousBuild = [ordered]@{
        relativePath = "BuildLocal/Baltyk_HD/Windows/TralowiecSwinojscie.exe"
        sha256Before = $OldBuildHashBefore
        sha256After = $OldBuildHashAfter
        unchanged = ($OldBuildHashAfter -eq $OldBuildHashBefore)
    }
    publicReleaseApproved = $false
}
$BuildInfo | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $ReleaseRoot "BUILD_INFO.json") -Encoding UTF8
$ChecksumLines = @(
    ("{0}  {1}" -f $InstallerHash, (Join-Path "Installer" $Installer.Name))
    ("{0}  {1}" -f $BuildInfo.executable.sha256, "Package\Windows\Tralowiec207\Binaries\Win64\$Target-Win64-Shipping.exe")
    ("{0}  {1}" -f $BuildInfo.launcher.sha256, "Package\Windows\$Target.exe")
)
[System.IO.File]::WriteAllLines(
    (Join-Path $ReleaseRoot "SHA256SUMS.txt"),
    [string[]]$ChecksumLines,
    [System.Text.UTF8Encoding]::new($false)
)

$Handoff = @"
# Przekazanie wydania demo

- Produkt: Trałowiec Świnoujście $Version
- Repozytorium: https://github.com/proextremeflow/my-207-type
- Gałąź/commit: ``$Branch`` / ``$Commit``
- Unreal Engine: $($BuildInfo.unrealEngineVersion)
- Katalog paczki: ``Package\Windows``
- Instalator: ``Installer\$($Installer.Name)``
- SHA-256 instalatora: ``$InstallerHash``
- Testy: wszystkie zapisane w ``BUILD_INFO.json`` i logach ``Logs``
- Poprzedni build: zachowany i potwierdzony niezmienionym SHA-256.

**Nie opublikowano.** Przed publiczną dystrybucją należy zatwierdzić prawa do assetów i danych mapowych oraz uzyskać akceptację właściciela. Wydanie nie jest podpisane cyfrowo. Test na czystym komputerze Windows nie został wykonany.
"@
$Handoff | Set-Content -LiteralPath (Join-Path $ReleaseRoot "SESSION_HANDOFF.md") -Encoding UTF8

Write-Host ""
Write-Host "WYDANIE GOTOWE: $ReleaseRoot"
Write-Host "Commit: $Commit"
Write-Host "Instalator: $($Installer.FullName)"
Write-Host "Rozmiar: $([math]::Round($Installer.Length / 1MB, 1)) MB"
Write-Host "SHA-256: $InstallerHash"
Write-Host "Stary build: zachowany, SHA-256 bez zmian."
Write-Host "Nie wykonano push ani publikacji."
