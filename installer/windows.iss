; Aufruf unter Windows: ISCC.exe /DVersion=0.20.0 installer\windows.iss   Ergebnis: bin\Osmia-Windows.exe
#ifndef Version
  #define Version "0.0.0"
#endif
#define Bundle "..\build\Osmia_artefacts\Release\VST3\Osmia.vst3"

[Setup]
AppId={{6E0B6E0C-3B0F-4D0E-9C55-0A51D3A7F1C2}
AppName=Osmia
AppVersion={#Version}
AppVerName=Osmia {#Version}
AppPublisher=Osmia Audio
DisableProgramGroupPage=yes
CreateAppDir=no
Uninstallable=yes
UninstallFilesDir={commonpf64}\Osmia
UninstallDisplayName=Osmia (VST3)
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=..\bin
OutputBaseFilename=Osmia-Windows
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Osmia.vst3"

[Files]
Source: "{#Bundle}\*"; DestDir: "{commoncf64}\VST3\Osmia.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
