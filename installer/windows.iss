[Setup]
AppId={{6E1B1F0C-5B0B-4E0E-9A43-3D1C7A0E90B1}
AppName=MORSO
AppVersion=0.9.0 beta 6
AppPublisher=MORSO
DefaultDirName={autopf}\MORSO
DisableDirPage=yes
DisableProgramGroupPage=yes
DefaultGroupName=MORSO
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=MORSO-0.9.0-beta6-Windows
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=MORSO

[Languages]
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "Plugin e app"
Name: "custom"; Description: "Scegli"; Flags: iscustom

[Components]
Name: "vst3"; Description: "Plugin VST3"; Types: full custom
Name: "app"; Description: "App autonoma"; Types: full

[Files]
Source: "..\build\Morso_artefacts\Release\VST3\MORSO.vst3\*"; DestDir: "{commoncf64}\VST3\MORSO.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\build\Morso_artefacts\Release\Standalone\MORSO.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{group}\MORSO"; Filename: "{app}\MORSO.exe"; Components: app

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\MORSO.vst3"
