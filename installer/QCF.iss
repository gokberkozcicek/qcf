; QCF setup (Inno Setup 6). Build: run stage.ps1, then ISCC QCF.iss.
; Installs per user (no administrator rights) into %LOCALAPPDATA%\Programs\QCF,
; with a desktop icon, a Start menu entry, an uninstaller and .qcf files
; opening in QCF.

#define AppName "QCF"
#define AppVersion "1.3"
#define AppLongName "QCF - Quick Cold Forging"

[Setup]
AppId={{6B0E4C1A-3F5D-4C8E-9A57-2E1D8F0B7C34}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppLongName} {#AppVersion}
AppPublisher=gokberkozcicek
AppPublisherURL=https://github.com/gokberkozcicek/qcf
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
ChangesAssociations=yes
OutputDir=output
OutputBaseFilename=QCF-{#AppVersion}-setup
SetupIconFile=..\QCF\QCF\icons\qcf.ico
UninstallDisplayIcon={app}\QCF.exe
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"
Name: "associate"; Description: "Open .qcf files with QCF"; GroupDescription: "File types:"

[Files]
Source: "stage\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppLongName}"; Filename: "{app}\QCF.exe"
Name: "{group}\Examples"; Filename: "{app}\examples"
Name: "{group}\Uninstall QCF"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppLongName}"; Filename: "{app}\QCF.exe"; Tasks: desktopicon

[Registry]
; HKA is HKCU for a per-user install.
Root: HKA; Subkey: "Software\Classes\.qcf"; ValueType: string; ValueName: ""; ValueData: "QCF.Project"; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\QCF.Project"; ValueType: string; ValueName: ""; ValueData: "QCF project"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\QCF.Project\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\QCF.exe,0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\QCF.Project\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\QCF.exe"" ""%1"""; Tasks: associate

[Run]
Filename: "{app}\QCF.exe"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
