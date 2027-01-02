; Per-user installer for Mochi. Built by scripts/package-windows.ps1:
;   iscc /DVersion=0.3.0 /DSource=dist\Mochi /Odist packaging\windows\mochi.iss
; Installs to %LOCALAPPDATA%\Programs\Mochi without admin rights. Models, history and settings
; live in {app}\models, so uninstalling removes everything Mochi wrote.
#ifndef Version
  #define Version "0.3.0"
#endif
#ifndef Source
  #define Source "..\..\dist\Mochi"
#endif

[Setup]
AppId={{6F3B1C2E-5A7D-4E0B-9C61-2D8E4F7A9B13}
AppName=Mochi
AppVersion={#Version}
AppVerName=Mochi {#Version}
AppPublisher=Mochi contributors
AppPublisherURL=https://github.com/hatif03/mochi
AppSupportURL=https://github.com/hatif03/mochi/issues
DefaultDirName={localappdata}\Programs\Mochi
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=no
PrivilegesRequired=lowest
OutputBaseFilename=Mochi-Setup-x64
SetupIconFile=..\..\assets\icons\mochi.ico
UninstallDisplayIcon={app}\Mochi.exe
UninstallDisplayName=Mochi
LicenseFile=..\..\LICENSE
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=yes

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Dirs]
Name: "{app}\models"

[Icons]
Name: "{autoprograms}\Mochi"; Filename: "{app}\Mochi.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\Mochi"; Filename: "{app}\Mochi.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Registry]
; Mochi writes this value itself when "Start Mochi when I sign in" is on; remove it on uninstall.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueName: "Mochi"; ValueType: none; Flags: uninsdeletevalue dontcreatekey

[Run]
Filename: "{app}\Mochi.exe"; Description: "Open Mochi"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent
; Mochi's own "Update to" button runs this installer with /SILENT and quits: open the new Mochi.
Filename: "{app}\Mochi.exe"; WorkingDir: "{app}"; Flags: nowait skipifnotsilent

[UninstallDelete]
Type: filesandordirs; Name: "{app}\models"

[Code]
// A running Mochi polls {app}\models every half second and quits when mochi-quit appears
// (closing its window only hides it). Give it up to 3 s, then carry on.
procedure AskMochiToQuit();
var
  Flag: String;
  I: Integer;
begin
  if not DirExists(ExpandConstant('{app}\models')) then Exit;
  Flag := ExpandConstant('{app}\models\mochi-quit');
  if not SaveStringToFile(Flag, 'quit', False) then Exit;
  for I := 1 to 30 do
  begin
    if not FileExists(Flag) then Break;
    Sleep(100);
  end;
  DeleteFile(Flag);
  Sleep(300);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  AskMochiToQuit();
  Result := '';
end;

function InitializeUninstall(): Boolean;
begin
  AskMochiToQuit();
  Result := True;
end;
