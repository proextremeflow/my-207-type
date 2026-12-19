@echo off
setlocal
rem Double-click to launch the verified canonical Windows build.
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uruchom.ps1"
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" pause
exit /b %RESULT%
