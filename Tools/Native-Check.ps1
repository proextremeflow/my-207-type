<#
.SYNOPSIS
  MY-207 TYPE native check on Windows: environment, editor build, Shipping package, ZIP and PerfRun.

.DESCRIPTION
  Run from the repository root in a normal PowerShell window (no admin rights needed):

    powershell -ExecutionPolicy Bypass -File Tools\Native-Check.ps1
    powershell -ExecutionPolicy Bypass -File Tools\Native-Check.ps1 -EngineRoot "D:\Epic\UE_5.8" -SkipPerf

  Each step writes a log to Saved\NativeCheck and a summary to Saved\NativeCheck\report.md.
  The script never deletes files outside Saved\NativeCheck and Dist, and never pushes to git.
  Exit code 0 means every step that ran succeeded. It does not mean the game was played:
  manual acceptance is the checklist in Docs/NativeBuild.md.
#>
[CmdletBinding()]
param(
    [string]$EngineRoot = "",
    # Executable name of the packaged game. MY207 is kept as the earlier name.
    [ValidateSet("TralowiecSwinojscie","MY207")][string]$Target = "TralowiecSwinojscie",
    [switch]$SkipEditor,
    [switch]$SkipShipping,
    [switch]$SkipPerf,
    [switch]$Installer,
    [string]$Nsis = "makensis",
    [int]$ResX = 2560,
    [int]$ResY = 1440
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root "Tralowiec207.uproject"
$Out = Join-Path $Root "Saved\NativeCheck"
$Dist = Join-Path $Root "Dist"
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$Report = New-Object System.Collections.Generic.List[string]
$Failed = $false
$VersionLine = Get-Content -Encoding UTF8 (Join-Path $Root "Config\DefaultGame.ini") | Where-Object { $_ -match "^ProjectVersion=" } | Select-Object -First 1
$Version = ($VersionLine -split "=",2)[1].Trim()
if ($Version -notmatch '^[0-9A-Za-z.-]+$') { throw 'Nieprawidłowa wersja projektu' }
if ($Installer -and $SkipShipping) { throw 'Instalator wymaga nowej paczki Shipping.' }

function Note([string]$Line) { Write-Host $Line; $Report.Add($Line) }
function Step([string]$Name, [scriptblock]$Body) {
    $t = Get-Date
    Note ""
    Note "## $Name"
    if ($script:Failed) { Note "Pominięto po błędzie wcześniejszego etapu."; return }
    try {
        & $Body
        Note ("Wynik: OK ({0:n0} s)" -f ((Get-Date) - $t).TotalSeconds)
    } catch {
        $script:Failed = $true
        Note ("Wynik: BŁĄD ({0:n0} s): {1}" -f ((Get-Date) - $t).TotalSeconds, $_.Exception.Message)
    }
}
function Run([string]$Exe, [string[]]$ArgList, [string]$Log) {
    Note ("Polecenie: `"$Exe`" " + ($ArgList -join " "))
    Note "Log: $Log"
    $p = Start-Process -FilePath $Exe -ArgumentList $ArgList -NoNewWindow -Wait -PassThru `
        -RedirectStandardOutput $Log -RedirectStandardError "$Log.err"
    if ($p.ExitCode -ne 0) {
        Get-Content $Log -Tail 40 | ForEach-Object { Write-Host $_ }
        throw "kod wyjścia $($p.ExitCode)"
    }
}

Note "# MY-207 TYPE native check"
Note ("Data: {0:yyyy-MM-dd HH:mm:ss zzz}" -f (Get-Date))
Note "Repozytorium: $Root"
try { Note ("Commit: " + (git -C $Root rev-parse --short HEAD) + " na gałęzi " + (git -C $Root rev-parse --abbrev-ref HEAD)) } catch { Note "Commit: git niedostępny" }

Step "Środowisko" {
    $os = Get-CimInstance Win32_OperatingSystem
    $cpu = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name
    $gpu = (Get-CimInstance Win32_VideoController | ForEach-Object { "$($_.Name) (sterownik $($_.DriverVersion))" }) -join "; "
    $ram = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 1)
    Note "System: $($os.Caption) $($os.Version)"
    Note "CPU: $cpu"
    Note "GPU: $gpu"
    Note "RAM: $ram GB"
    $pads = if (Get-Command Get-PnpDevice -ErrorAction SilentlyContinue) {
        Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue |
        Where-Object { $_.FriendlyName -match "game controller|joystick|gamepad|xbox|hotas|thrustmaster|logitech extreme|t\.16000" }
    }
    if ($pads) { $pads | ForEach-Object { Note "Kontroler: $($_.FriendlyName) [$($_.Status)]" } }
    else { Note "Kontroler: nie wykryto (to nie blokuje budowania)" }
}

Step "Unreal Engine 5.8" {
    if (-not $EngineRoot) {
        $candidates = @("E:\UE_5.8", "C:\Program Files\Epic Games\UE_5.8", "D:\Epic Games\UE_5.8", "D:\UE_5.8")
        $key = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.8"
        if (Test-Path $key) { $candidates = @((Get-ItemProperty $key).InstalledDirectory) + $candidates }
        $script:EngineRoot = $candidates | Where-Object { $_ -and (Test-Path (Join-Path $_ "Engine\Build\BatchFiles\RunUAT.bat")) } | Select-Object -First 1
    }
    if (-not $script:EngineRoot) { throw "nie znaleziono UE 5.8. Podaj -EngineRoot ścieżka_do_UE_5.8" }
    foreach ($f in "Engine\Binaries\Win64\UnrealEditor.exe", "Engine\Build\BatchFiles\Build.bat", "Engine\Build\BatchFiles\RunUAT.bat") {
        if (-not (Test-Path (Join-Path $script:EngineRoot $f))) { throw "brak $f w $script:EngineRoot" }
    }
    $ver = Get-Content (Join-Path $script:EngineRoot "Engine\Build\Build.version") | ConvertFrom-Json
    Note ("UE: {0}.{1}.{2} w {3}" -f $ver.MajorVersion, $ver.MinorVersion, $ver.PatchVersion, $script:EngineRoot)
    if ($ver.MajorVersion -ne 5 -or $ver.MinorVersion -ne 8) { throw "projekt wymaga UE 5.8" }
}

Step "Visual Studio, MSVC i Windows SDK" {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { throw "brak Visual Studio Installer (vswhere.exe)" }
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json | ConvertFrom-Json
    if (-not $vs) { throw "brak Visual Studio z narzędziami MSVC x64 (pakiet 'Programowanie gier w C++' lub 'Programowanie aplikacji klasycznych w C++')" }
    Note "Visual Studio: $($vs.displayName) $($vs.installationVersion)"
    $msvc = Get-ChildItem (Join-Path $vs.installationPath "VC\Tools\MSVC") -Directory | Sort-Object Name | Select-Object -Last 1
    Note "MSVC: $($msvc.Name)"
    $kits = (Get-ItemProperty "HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots" -ErrorAction SilentlyContinue).KitsRoot10
    if (-not $kits) { throw "brak Windows 10/11 SDK" }
    $sdk = Get-ChildItem (Join-Path $kits "Include") -Directory | Sort-Object Name | Select-Object -Last 1
    Note "Windows SDK: $($sdk.Name)"
}

if (-not $SkipEditor) {
    Step "Kompilacja edytora (Tralowiec207Editor Win64 Development)" {
        Run (Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat") @(
            "Tralowiec207Editor", "Win64", "Development", "-Project=`"$Project`"", "-WaitMutex", "-NoHotReloadFromIDE", "-MaxParallelActions=4", "-NoXGE", "-NoUBA"
        ) (Join-Path $Out "build-editor.log")
    }
}

$Archive = Join-Path $Out "Package"
if (-not $SkipShipping) {
    $Archive = Join-Path $Out ("Package-" + (Get-Date -Format "yyyyMMdd-HHmmss-fff"))
} elseif (!(Test-Path -LiteralPath $Archive)) {
    $Previous = Get-ChildItem -LiteralPath $Out -Directory -Filter "Package-*" | Sort-Object Name -Descending | Select-Object -First 1
    if ($Previous) { $Archive = $Previous.FullName }
}
if (-not $SkipShipping) {
    Step "Pakiet Shipping $Target.exe (BuildCookRun)" {
        Run (Join-Path $EngineRoot "Engine\Build\BatchFiles\RunUAT.bat") @(
            "BuildCookRun", "-project=`"$Project`"", "-target=$Target", "-platform=Win64", "-clientconfig=Shipping",
            "-build", "-cook", "-stage", "-pak", "-prereqs", "-archive", "-archivedirectory=`"$Archive`"",
            "-noP4", "-utf8output", "-unattended", "-AdditionalCookerOptions=`"-NoXGEController -NoRemoteShaderCompile`"", "-ubtargs=-MaxParallelActions=4"
        ) (Join-Path $Out "package.log")
        $exe = Get-ChildItem $Archive -Recurse -Filter "$Target.exe" | Select-Object -First 1
        if (-not $exe) { throw "w archiwum nie ma $Target.exe" }
        Note "Plik: $($exe.FullName) ($([math]::Round($exe.Length/1MB,1)) MB)"
    }
    Step "ZIP i źródła danych" {
        New-Item -ItemType Directory -Force -Path $Dist | Out-Null
        $game = Get-ChildItem $Archive -Directory | Where-Object { $_.Name -match "^Windows" } | Select-Object -First 1
        if (-not $game) { throw "brak katalogu Windows w archiwum" }
        Copy-Item (Join-Path $Root "Docs\Install-Windows.md") (Join-Path $game.FullName "CZYTAJ-INSTALACJA.md") -Force
        if (!(Test-Path -LiteralPath (Join-Path $game.FullName "$Target.exe") -PathType Leaf)) { throw "Brak startowego $Target.exe" }
        if (!(Get-ChildItem $game.FullName -Recurse -Filter "*.pak")) { throw "Brak plików .pak" }
        Copy-Item (Join-Path $Root "Docs\SOURCES.md") $game.FullName -Force
        $data = Join-Path $game.FullName "ODbL"
        New-Item -ItemType Directory -Force -Path $data | Out-Null
        foreach ($item in "Content\Data\Swina.nav","Content\Data\Swina.map3","Content\Data\Swina.city","Art\City\swinoujscie.json","Tools\city_data.py","Tools\build_city.py","Tools\region.py","Tools\build_region.py","Tools\postcard.py","Docs\Swina.md") {
            Copy-Item -LiteralPath (Join-Path $Root $item) -Destination $data
        }
        $zip = Join-Path $Dist "MY207-$Version-Win64-Shipping.zip"
        if (Test-Path $zip) { Remove-Item $zip }
        Compress-Archive -Path (Join-Path $game.FullName "*") -DestinationPath $zip -CompressionLevel Optimal
        $hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
        Note "ZIP: $zip ($([math]::Round((Get-Item $zip).Length/1MB,1)) MB), SHA-256 $hash"
    }
}

if ($Installer) {
    Step "Instalator użytkownika (NSIS 3)" {
        $game = Get-ChildItem $Archive -Directory | Where-Object { $_.Name -match "^Windows" } | Select-Object -First 1
        $setupFile = Join-Path $Dist "TralowiecSwinoujscie-$Version-Setup.exe"
        & (Join-Path $PSScriptRoot "New-Installer.ps1") -Stage $game.FullName -Output $setupFile -Version $Version -Compiler $Nsis |
            Out-File (Join-Path $Out "installer.log") -Encoding utf8
        Note ("Instalator: $setupFile, SHA-256 " + (Get-FileHash $setupFile -Algorithm SHA256).Hash)
    }
}
if (-not $SkipPerf) {
    Step "Pomiar wydajności (-PerfRun, $ResX x $ResY)" {
        $exe = Get-ChildItem $Archive -Recurse -Filter "$Target.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
        if (-not $exe) { throw "brak $Target.exe. Uruchom bez -SkipShipping" }
        $start = Get-Date
        $p = Start-Process -FilePath $exe.FullName -ArgumentList @("-PerfRun", "-windowed", "-ResX=$ResX", "-ResY=$ResY", "-log") -PassThru
        if (-not $p.WaitForExit(15 * 60 * 1000)) { $p.Kill(); throw "PerfRun nie zakończył się w 15 min" }
        if ($p.ExitCode -ne 0) { throw "PerfRun zakończony kodem $($p.ExitCode)" }
        $csv = @(Get-ChildItem $exe.Directory.FullName -Recurse -Filter "MY207-perf-*.csv" -ErrorAction SilentlyContinue) +
               @(Get-ChildItem (Join-Path $env:LOCALAPPDATA "Tralowiec207") -Recurse -Filter "MY207-perf-*.csv" -ErrorAction SilentlyContinue) |
               Where-Object { $_.LastWriteTime -ge $start } | Sort-Object LastWriteTime | Select-Object -Last 1
        if (-not $csv) { throw "PerfRun nie zapisał pliku CSV" }
        $rows = @(Get-Content $csv.FullName | Where-Object { $_ -notmatch "^#" } | ConvertFrom-Csv)
        if ($rows.Count -ne 6 -or ($rows | Where-Object { [int]$_.frames -le 0 })) { throw "Niepełny pomiar 6 scen" }
        Copy-Item $csv.FullName $Out -Force
        Note "CSV: $(Join-Path $Out $csv.Name)"
        Get-Content $csv.FullName | Where-Object { $_ -notmatch "^# frames" } | ForEach-Object { Note ("    " + $_) }
        $shots = @(Get-ChildItem $exe.Directory.FullName -Recurse -Filter "MY207_*.png" -ErrorAction SilentlyContinue) +
                 @(Get-ChildItem (Join-Path $env:LOCALAPPDATA "Tralowiec207") -Recurse -Filter "MY207_*.png" -ErrorAction SilentlyContinue) |
                 Where-Object { $_.LastWriteTime -ge $start }
        if (@($shots).Count -lt 6) { throw "Niepełny zestaw zrzutów z PerfRun." }
        foreach ($s in $shots) { Copy-Item $s.FullName $Out -Force; Note "Zrzut UE: $($s.Name)" }
    }
}

Note ""
Note ($(if ($Failed) { "PODSUMOWANIE: co najmniej jeden krok nie przeszedł." } else { "PODSUMOWANIE: wszystkie uruchomione kroki przeszły." }))
$Report | Set-Content -Encoding UTF8 (Join-Path $Out "report.md")
Write-Host "Raport: $(Join-Path $Out 'report.md')"
if ($Failed) { exit 1 } else { exit 0 }
