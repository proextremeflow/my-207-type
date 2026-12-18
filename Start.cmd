@echo off
setlocal
rem Double-click to build and play. Set UE_ROOT for a non-default engine directory.
set "ENGINE=%UE_ROOT%"
if not defined ENGINE for /f "tokens=2,*" %%a in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8" /v InstalledDirectory 2^>nul') do set "ENGINE=%%b"
if not defined ENGINE if exist "E:\UE_5.8\Engine\Build\BatchFiles\Build.bat" set "ENGINE=E:\UE_5.8"
if not defined ENGINE set "ENGINE=%ProgramFiles%\Epic Games\UE_5.8"
set "BUILD=%ENGINE%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%ENGINE%\Engine\Binaries\Win64\UnrealEditor.exe"
set "PROJECT=%~dp0Tralowiec207.uproject"
if not exist "%BUILD%" goto missing
if not exist "%EDITOR%" goto missing
call "%BUILD%" Tralowiec207Editor Win64 Development -Project="%PROJECT%" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4 -NoXGE -NoUBA
if errorlevel 1 goto failed
start "" "%EDITOR%" "%PROJECT%" -game -NoXGEController -NoRemoteShaderCompile -windowed -ResX=1600 -ResY=900
exit /b 0
:missing
echo Nie znaleziono UE 5.8. Ustaw UE_ROOT na folder silnika.
:failed
pause
exit /b 1
