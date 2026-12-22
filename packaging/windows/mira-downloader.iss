; Inno Setup script for Mira Downloader (Windows)
; NOTE: Packages Mira Downloader + Qt6 runtime ONLY (never yt-dlp or ffmpeg).
#ifndef MyAppVersion
  #define MyAppVersion "0.1.0"
#endif
#ifndef DistDir
  #define DistDir "..\..\build\windows-dist"
#endif

#define MyAppName "Mira Downloader"
#define MyAppExeName "mira-downloader.exe"

[Setup]
AppId={{C7B2E1A9-4D8F-4A3C-8E2B-1F9A7C5D3E81}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=Mira Downloader Contributors
AppPublisherURL=https://github.com/jimedranddotorg/mira-downloader
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
LicenseFile=..\..\LICENSE
OutputBaseFilename=mira-downloader-{#MyAppVersion}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequiredOverridesAllowed=dialog

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional icons:"; Flags: unchecked

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch {#MyAppName}"; Flags: nowait postinstall skipifsilent
