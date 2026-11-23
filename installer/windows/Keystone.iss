; Keystone mastering suite by Humble Bexar Audio - Windows installer (Inno Setup 6)
; After a Release build:   iscc installer\windows\Keystone.iss
; Output:                  dist\Keystone-1.0.0-Windows-Setup.exe

#define AppName "Keystone"
#define AppVersion "1.0.0"
#define Company "Humble Bexar Audio"
#define BuildDir "..\..\build\Keystone_artefacts\Release"

[Setup]
AppId={{8C1F3E52-6B7A-4D29-9E31-4B5A7C2D9F10}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#Company}
AppPublisherURL=https://humblebexaraudio.com
DefaultDirName={autopf}\{#Company}\{#AppName}
DefaultGroupName={#Company}\{#AppName}
DisableProgramGroupPage=yes
OutputDir=..\..\dist
OutputBaseFilename={#AppName}-{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
InfoBeforeFile=before.txt
InfoAfterFile=after.txt
UninstallDisplayName={#AppName} {#AppVersion} ({#Company})
MinVersion=10.0

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in (Ableton Live, Cubase, Reaper, Studio One, FL Studio, Bitwig...)"; Types: full custom; Flags: fixed
Name: "app"; Description: "Standalone app"; Types: full
Name: "guide"; Description: "User Guide (PDF)"; Types: full custom

[Files]
Source: "{#BuildDir}\VST3\Keystone.vst3\*"; DestDir: "{commoncf64}\VST3\Keystone.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\Standalone\Keystone.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion skipifsourcedoesntexist
Source: "..\..\docs\Keystone User Guide.pdf"; DestDir: "{app}"; Components: guide; Flags: ignoreversion

[Icons]
Name: "{group}\Keystone User Guide"; Filename: "{app}\Keystone User Guide.pdf"; Components: guide
Name: "{group}\Keystone (standalone)"; Filename: "{app}\Keystone.exe"; Components: app
Name: "{group}\Uninstall Keystone"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\Keystone User Guide.pdf"; Description: "Open the User Guide"; Flags: postinstall shellexec skipifsilent unchecked; Components: guide

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Keystone.vst3"
