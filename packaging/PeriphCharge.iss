#define AppName "PeriphCharge"
#define AppVersion "0.2.0"
#define AppPublisher "PeriphCharge contributors"
#define AppExeName "PeriphCharge.exe"

[Setup]
AppId={{F9B8B8A2-3E87-4EAB-9B9B-4A5E9E31A620}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\PeriphCharge
DefaultGroupName={#AppName}
OutputDir=..\dist
OutputBaseFilename=PeriphCharge-Setup-{#AppVersion}-x64
ArchitecturesInstallIn64BitMode=x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest

[Files]
Source: "..\stage\PeriphCharge.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\PeriphCharge"; Filename: "{app}\{#AppExeName}"

[Run]
Filename: "{app}\{#AppExeName}"; Description: "Launch PeriphCharge"; Flags: nowait postinstall skipifsilent
