#pragma codepage 65001

#define StageDir GetEnv("TRALOWIEC_STAGE")
#define OutputDir GetEnv("TRALOWIEC_OUTPUT")
#define ReleaseVersion GetEnv("TRALOWIEC_VERSION")
#define FileVersion GetEnv("TRALOWIEC_FILE_VERSION")
#define ReleaseCommit GetEnv("TRALOWIEC_GIT_COMMIT")
#define ReleaseCommitShort GetEnv("TRALOWIEC_GIT_COMMIT_SHORT")

#if StageDir == ""
  #error TRALOWIEC_STAGE is required
#endif
#if OutputDir == ""
  #error TRALOWIEC_OUTPUT is required
#endif
#if ReleaseVersion == ""
  #error TRALOWIEC_VERSION is required
#endif
#if FileVersion == ""
  #error TRALOWIEC_FILE_VERSION is required
#endif
#if ReleaseCommit == ""
  #error TRALOWIEC_GIT_COMMIT is required
#endif
#if ReleaseCommitShort == ""
  #error TRALOWIEC_GIT_COMMIT_SHORT is required
#endif

[Setup]
AppId={{9CFB4CC3-4D73-42AE-82F9-A05D61C317AA}
AppName=Trałowiec Świnoujście
AppVersion={#ReleaseVersion}
AppVerName=Trałowiec Świnoujście {#ReleaseVersion} ({#ReleaseCommitShort})
AppPublisher=HAURATRONS Interactive Studio
DefaultDirName={localappdata}\Programs\HAURATRONS\Trałowiec Świnoujście
DefaultGroupName=Trałowiec Świnoujście
UninstallDisplayIcon={app}\TralowiecSwinojscie.exe
OutputDir={#OutputDir}
OutputBaseFilename=Trałowiec-Świnoujście-{#ReleaseVersion}-{#ReleaseCommitShort}-Setup
Compression=lzma2/fast
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
VersionInfoVersion={#FileVersion}
VersionInfoProductVersion={#FileVersion}
VersionInfoProductName=Trałowiec Świnoujście
VersionInfoCompany=HAURATRONS Interactive Studio
VersionInfoDescription=Instalator demo Trałowca Świnoujście ({#ReleaseCommitShort})
VersionInfoCopyright=HAURATRONS Interactive Studio
Uninstallable=yes
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "polish"; MessagesFile: "compiler:Languages\Polish.isl"

[Tasks]
Name: "desktopicon"; Description: "Utwórz skrót na pulpicie"; GroupDescription: "Dodatkowe skróty:"; Flags: unchecked

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{app}\Engine"
Type: filesandordirs; Name: "{app}\Tralowiec207"

[Icons]
Name: "{group}\Trałowiec Świnoujście"; Filename: "{app}\TralowiecSwinojscie.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\Trałowiec Świnoujście"; Filename: "{app}\TralowiecSwinojscie.exe"; WorkingDir: "{app}"; Tasks: desktopicon
Name: "{group}\Instrukcja instalacji"; Filename: "{app}\INSTALLATION.md"
Name: "{group}\Informacje o licencjach"; Filename: "{app}\THIRD_PARTY_NOTICES.md"
Name: "{group}\Odinstaluj Trałowiec Świnoujście"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\Prerequisites\vc_redist.x64.exe"; Parameters: "/install /passive /norestart"; Description: "Zainstaluj biblioteki Microsoft Visual C++ x64"; Flags: postinstall skipifsilent waituntilterminated
Filename: "{sys}\msiexec.exe"; Parameters: "/i ""{app}\Prerequisites\GameInputRedist.msi"" /passive /norestart"; Description: "Zainstaluj runtime GameInput"; Flags: postinstall skipifsilent waituntilterminated
Filename: "{app}\TralowiecSwinojscie.exe"; Description: "Uruchom Trałowiec Świnoujście"; Flags: postinstall nowait skipifsilent
