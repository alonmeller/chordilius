; Inno Setup script for Chordilius (Windows)
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef BuildDir
  #define BuildDir "..\build\Chordilius_artefacts\Release"
#endif
#ifndef OutDir
  #define OutDir "..\dist"
#endif

[Setup]
AppId={{7D2B6C1E-5A3F-4E0B-9C47-3F1A8E6D2B90}
AppName=Chordilius
AppVersion={#AppVersion}
AppPublisher=Alon Meller
AppPublisherURL=https://github.com/alonmeller/chordilius
DefaultDirName={autopf}\Chordilius
DefaultGroupName=Chordilius
DisableProgramGroupPage=yes
OutputDir={#OutDir}
OutputBaseFilename=Chordilius-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayName=Chordilius

[Types]
Name: "full";   Description: "Standalone app + VST3 plugin"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "app";  Description: "Chordilius standalone app"; Types: full custom
Name: "vst3"; Description: "VST3 plugin (for Reaper, Ableton Live, Cubase, FL Studio...)"; Types: full custom

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Components: app

[Files]
Source: "{#BuildDir}\Standalone\Chordilius.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "{#BuildDir}\VST3\Chordilius.vst3\*"; DestDir: "{commoncf64}\VST3\Chordilius.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Chordilius"; Filename: "{app}\Chordilius.exe"; Components: app
Name: "{autodesktop}\Chordilius"; Filename: "{app}\Chordilius.exe"; Components: app; Tasks: desktopicon

[Run]
Filename: "{app}\Chordilius.exe"; Description: "Launch Chordilius"; Flags: nowait postinstall skipifsilent runasoriginaluser; Components: app
