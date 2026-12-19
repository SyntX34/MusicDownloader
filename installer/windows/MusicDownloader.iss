; Inno Setup Script for MusicDownloader
; Developed by SyntX34 - Copyright (C) 2026 SyntX34

#ifndef MyAppVersion
  #define MyAppVersion "1.5.0"
#endif
#ifndef MyVariant
  #define MyVariant "GUI"
#endif
#ifndef MyArch
  #define MyArch "x64"
#endif
#ifndef MyAppExeName
  #define MyAppExeName "musicdl-gui.exe"
#endif
#ifndef MySourceDir
  #define MySourceDir "..\..\dist\windows-x64"
#endif
#ifndef MyOutputDir
  #define MyOutputDir "..\..\dist\installer"
#endif

#define MyAppName "MusicDownloader"
#define MyAppPublisher "SyntX34"
#define MyAppURL "https://github.com/SyntX34/MusicDownloader"

[Setup]
AppId={{8D6B4A2E-7C51-4F8B-9C1A-3E5D8A9F1034}
AppName={#MyAppName} ({#MyVariant})
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
AppCopyright=Copyright (C) 2026 SyntX34. All rights reserved.
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
OutputDir={#MyOutputDir}
OutputBaseFilename=MusicDownloaderSetup-{#MyVariant}-{#MyAppVersion}-{#MyArch}
SetupIconFile=..\..\resources\icons\app_icon.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "autostart"; Description: "Launch MusicDownloader automatically when Windows starts"; GroupDescription: "System Integration:"; Flags: unchecked
Name: "addpath"; Description: "Add musicdl CLI to user PATH"; GroupDescription: "System Integration:"

[Files]
Source: "{#MySourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "MusicDownloader"; ValueData: """{app}\{#MyAppExeName}"" --minimized"; Flags: uninsdeletevalue; Tasks: autostart

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
