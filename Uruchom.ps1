# PowerShell 5.1+ on Windows. The engine is selected from the project or -UE.
param([string]$UE = "", [switch]$Editor, [switch]$BuildOnly)
$ErrorActionPreference = 'Stop'
$Canonical = Join-Path $PSScriptRoot 'BuildLocal\Baltyk\Windows'
$CanonicalLauncher = Join-Path $Canonical 'TralowiecSwinojscie.exe'
if (-not $Editor -and -not $BuildOnly) {
    if (-not (Test-Path -LiteralPath $CanonicalLauncher -PathType Leaf)) {
        throw "Brak kanonicznego buildu: $CanonicalLauncher. Najpierw uruchom Tools\BuildAndPromote.ps1."
    }
    Write-Host "Uruchamiam kanoniczny build: $CanonicalLauncher"
    Start-Process -FilePath $CanonicalLauncher -WorkingDirectory $Canonical
    return
}
$Project = Join-Path $PSScriptRoot 'Tralowiec207.uproject'
$Version = (Get-Content $Project -Raw | ConvertFrom-Json).EngineAssociation
if (-not $UE) {
    $UE = $env:UE_ROOT
    if (-not $UE) {
        $Reg = Get-ItemProperty -Path "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Version" -ErrorAction SilentlyContinue
        $UE = $Reg.InstalledDirectory
    }
    if (-not $UE -and (Test-Path 'E:\UE_5.8\Engine\Build\BatchFiles\Build.bat')) { $UE = 'E:\UE_5.8' }
    if (-not $UE) { $UE = Join-Path $env:ProgramFiles "Epic Games\UE_$Version" }
}
$Build = Join-Path $UE 'Engine\Build\BatchFiles\Build.bat'
$Exe = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor.exe'
if (!(Test-Path $Build) -or !(Test-Path $Exe)) { throw "Nie znaleziono UE $Version. Podaj -UE 'D:\Epic\UE_$Version'." }
if (!(Test-Path (Join-Path $PSScriptRoot 'Content\Data\Gardno.ship'))) { throw 'Brak pliku Gardno.ship' }
& $Build Tralowiec207Editor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4 -NoXGE -NoUBA
if ($LASTEXITCODE -ne 0) { throw "Build.bat returned $LASTEXITCODE" }
if (!$BuildOnly) {
    $Launch = @("`"$Project`"", '-log', '-NoXGEController', '-NoRemoteShaderCompile')
    if (!$Editor) { $Launch += @('-game', '-windowed', '-ResX=1600', '-ResY=900') }
    Start-Process -FilePath $Exe -ArgumentList $Launch -WorkingDirectory $PSScriptRoot
}
