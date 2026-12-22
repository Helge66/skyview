#ifndef AppVersion
  #error AppVersion must be passed by build-installer.ps1
#endif

#define AppName "skyview"
#define StageDir AddBackslash(SourcePath) + "..\dist\windows\skyview"

[Setup]
AppId={{4F292E27-C590-456D-B8C8-D55A7B146A47}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=skyview
DefaultDirName={autopf}\skyview
DefaultGroupName=skyview
DisableProgramGroupPage=yes
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\skyview.exe
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
OutputBaseFilename=skyview-setup-{#AppVersion}-x64

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\skyview.exe"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\skyview.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\skyview.exe"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
