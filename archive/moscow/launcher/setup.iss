[Setup]
AppName=DPS SIMULATOR Road Test
AppVersion=0.1.0-dev.1
DefaultDirName={localappdata}\Programs\DPSLauncher
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
OutputDir=..\release
OutputBaseFilename=DPS-Launcher-Setup
Compression=lzma2
SolidCompression=yes
[Files]
Source: "..\portable\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
[Icons]
Name: "{userprograms}\DPS SIMULATOR Road Test"; Filename: "{app}\DPSLauncher.exe"
[Run]
Filename: "{app}\DPSLauncher.exe"; Flags: postinstall nowait skipifsilent
