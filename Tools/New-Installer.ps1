[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Stage,
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][ValidatePattern('^[0-9A-Za-z.-]+$')][string]$Version,
    [string]$Compiler = "makensis"
)
$ErrorActionPreference = 'Stop'
$Stage = (Resolve-Path -LiteralPath $Stage).Path
# The playable release uses TralowiecSwinojscie.exe; earlier packages used MY207.exe.
$Exe = @('TralowiecSwinojscie.exe','MY207.exe') | Where-Object { Test-Path -LiteralPath (Join-Path $Stage $_) -PathType Leaf } | Select-Object -First 1
if (!$Exe) { throw 'Brak programu TralowiecSwinojscie.exe ani MY207.exe w katalogu paczki.' }
if (!(Get-ChildItem -LiteralPath $Stage -File -Recurse -Filter '*.pak')) { throw 'Brak danych .pak w paczce UE.' }
if (!(Test-Path -LiteralPath (Join-Path $Stage 'SOURCES.md'))) { throw 'Brak informacji o źródłach w paczce.' }
$Manifest = Join-Path ([System.IO.Path]::GetTempPath()) ("MY207-" + [guid]::NewGuid().ToString("N") + ".nsh")
try {
    $Lines = foreach ($Item in (Get-ChildItem -LiteralPath $Stage -Force -Recurse | Sort-Object FullName -Descending)) {
        $Relative = $Item.FullName.Substring($Stage.Length + 1).Replace('/', '\')
        if ($Relative -match '[$"\r\n]' -or ($Item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Nieobsługiwany wpis w paczce $Relative"
        }
        $Action = if ($Item.PSIsContainer) { 'RMDir' } else { 'Delete' }
        $Action + ' "$INSTDIR\' + $Relative + '"'
    }
    [IO.File]::WriteAllLines($Manifest, [string[]]$Lines, [Text.UTF8Encoding]::new($true))
    $Flag = if ($env:OS -eq 'Windows_NT') { '/D' } else { '-D' }
    & $Compiler ("$Flag" + "STAGE=$Stage") ("$Flag" + "OUTPUT=$Output") ("$Flag" + "MANIFEST=$Manifest") ("$Flag" + "VERSION=$Version") ("$Flag" + "EXE=$Exe") (Join-Path $PSScriptRoot 'MY207.nsi')
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $Output)) { throw 'Błąd kompilatora NSIS' }
    Get-FileHash -LiteralPath $Output -Algorithm SHA256
} finally {
    if (Test-Path -LiteralPath $Manifest) { Remove-Item -LiteralPath $Manifest }
}
