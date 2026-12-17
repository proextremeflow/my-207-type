!ifndef EXE
  !define EXE "TralowiecSwinojscie.exe"
!endif
Unicode True
!include "MUI2.nsh"
!include "x64.nsh"
Name "TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA"
OutFile "${OUTPUT}"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\HAURATRONS\MY207"
SetCompressor /SOLID lzma
!define AppKey "Software\Microsoft\Windows\CurrentVersion\Uninstall\HauratronsMY207"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Polish"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Wymagany jest 64-bitowy system Windows."
    Abort
  ${EndIf}
FunctionEnd

Section "Gra"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File /r "${STAGE}\*"
  WriteUninstaller "$INSTDIR\Odinstaluj.exe"
  CreateDirectory "$SMPROGRAMS\HAURATRONS"
  CreateShortcut "$SMPROGRAMS\HAURATRONS\Trałowiec.lnk" "$INSTDIR\${EXE}"
  CreateShortcut "$DESKTOP\Trałowiec Świnoujście.lnk" "$INSTDIR\${EXE}"
  WriteRegStr HKCU "${AppKey}" "DisplayName" "Trałowiec Świnoujście — Nowa Generacja"
  WriteRegStr HKCU "${AppKey}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${AppKey}" "Publisher" "HAURATRONS"
  WriteRegStr HKCU "${AppKey}" "UninstallString" '"$INSTDIR\Odinstaluj.exe"'
  IfFileExists "$INSTDIR\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe" 0 done
  IfSilent done
  MessageBox MB_YESNO "Uruchomić dołączony instalator bibliotek UE? Może wymagać uprawnień administratora." IDNO done
  ExecShell "open" "$INSTDIR\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe"
  done:
SectionEnd

Section "Uninstall"
  SetShellVarContext current
  ; Only files in this build's manifest. No recursive removal of game or user folders.
  !include "${MANIFEST}"
  Delete "$SMPROGRAMS\HAURATRONS\Trałowiec.lnk"
  Delete "$DESKTOP\Trałowiec Świnoujście.lnk"
  RMDir "$SMPROGRAMS\HAURATRONS"
  Delete "$INSTDIR\Odinstaluj.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${AppKey}"
SectionEnd
