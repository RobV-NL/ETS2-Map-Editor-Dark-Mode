; Inno Setup 6.3+; build Windows x64 binaries first with build.cmd.
[Setup]
AppId={{62AB03F6-4B5B-4989-9D8F-3C1AB43DDA30}
AppName=ETS2 Map Editor Dark Mode
AppVersion=0.9.1
AppVerName=ETS2 Map Editor Dark Mode 0.9.1 (Beta)
VersionInfoVersion=0.9.1.0
SetupIconFile=..\src\app.ico
InfoBeforeFile=BEFORE-INSTALL.txt
DefaultDirName={localappdata}\Programs\ETS2DarkMode
DefaultGroupName=ETS2 Map Editor Dark Mode
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64os
MinVersion=10.0.22000
AppMutex=Local\ETS2DarkMode.GUI.v1
CloseApplications=no
RestartApplications=no
UsePreviousAppDir=yes
DisableDirPage=no
AlwaysShowDirOnReadyPage=yes
UninstallDisplayIcon={app}\ETS2DarkModeApp.exe
OutputDir=..\dist
OutputBaseFilename=ETS2DarkMode-Setup-v0.9.1
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
[Tasks]
Name: desktopicon; Description: "Create a desktop shortcut"; Flags: checkedonce
[Files]
Source: "..\build\ETS2DarkModeApp.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\ETS2DarkModeLauncher.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\ETS2DarkMode.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\config.ini"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "..\USER-GUIDE.txt"; DestDir: "{app}"; Flags: ignoreversion
[InstallDelete]
; Remove only the two obsolete items from a registered in-place upgrade.
Type: files; Name: "{app}\ADDITIONAL-INFORMATION.txt"; Check: IsInPlaceUpgrade
Type: files; Name: "{group}\Additional information.lnk"; Check: IsInPlaceUpgrade
[Icons]
Name: "{group}\ETS2 Map Editor Dark Mode"; Filename: "{app}\ETS2DarkModeApp.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\ETS2 Map Editor Dark Mode"; Filename: "{app}\ETS2DarkModeApp.exe"; WorkingDir: "{app}"; Tasks: desktopicon
Name: "{group}\User guide"; Filename: "{app}\USER-GUIDE.txt"
[Run]
Filename: "{app}\ETS2DarkModeApp.exe"; Description: "Open Dark Mode launcher"; Flags: nowait postinstall skipifsilent unchecked
[Code]
const
  ProductUninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{62AB03F6-4B5B-4989-9D8F-3C1AB43DDA30}_is1';

function PreviousInstallDir(): String;
var Path: String;
begin
  Result := '';
  if not RegQueryStringValue(HKCU, ProductUninstallKey, 'Inno Setup: App Path', Path) then
    RegQueryStringValue(HKCU, ProductUninstallKey, 'InstallLocation', Path);
  if Trim(Path) <> '' then
    Result := RemoveBackslashUnlessRoot(ExpandFileName(Path));
end;

function IsInPlaceUpgrade(): Boolean;
var Previous: String;
begin
  Previous := PreviousInstallDir();
  Result := (Previous <> '') and
    (CompareText(Previous, RemoveBackslashUnlessRoot(ExpandFileName(WizardDirValue))) = 0);
end;

{ A registered path alone is not proof of an existing installation.
  Keep partial installations protected and do not assume an offline drive
  is an empty installation. Configuration files alone do not block relocation. }
function PreviousInstallStillExists(const Previous: String): Boolean;
var Drive, Uninstaller: String;
begin
  Result := False;
  if Previous = '' then Exit;
  Drive := ExtractFileDrive(Previous);
  if (Drive = '') or not DirExists(AddBackslash(Drive)) then begin
    Result := True;
    Exit;
  end;
  if FileExists(AddBackslash(Previous) + 'ETS2DarkModeApp.exe') or
     FileExists(AddBackslash(Previous) + 'ETS2DarkModeLauncher.exe') or
     FileExists(AddBackslash(Previous) + 'ETS2DarkMode.dll') or
     FileExists(AddBackslash(Previous) + 'unins000.exe') then begin
    Result := True;
    Exit;
  end;
  if RegQueryStringValue(HKCU, ProductUninstallKey, 'UninstallString', Uninstaller) then begin
    { Inno Setup registers a quoted uninstaller executable path. }
    Uninstaller := RemoveQuotes(Trim(Uninstaller));
    if FileExists(Uninstaller) then Result := True;
  end;
end;

function DestinationError(): String;
var Previous: String;
begin
  Result := '';
  Previous := PreviousInstallDir();
  if PreviousInstallStillExists(Previous) and not IsInPlaceUpgrade() then
    Result := 'Dark Mode is already installed in:' + #13#10 + Previous + #13#10#13#10 +
      'To move it, first uninstall the existing copy through Windows Installed apps, then run Setup again and choose your new folder. For a normal update, select the existing folder.';
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var Problem: String;
begin
  Result := True;
  if CurPageID = wpSelectDir then begin
    Problem := DestinationError();
    if Problem <> '' then begin
      if not WizardSilent then MsgBox(Problem, mbInformation, MB_OK);
      Result := False;
    end;
  end;
end;

function SafeToReplace(): Boolean;
var
  Locator, Service, Processes: Variant;
begin
  Result := False;
  try
    Locator := CreateOleObject('WbemScripting.SWbemLocator');
    Service := Locator.ConnectServer('.', 'root\CIMV2');
    Processes := Service.ExecQuery('SELECT ProcessId FROM Win32_Process WHERE Name="eurotrucks2.exe" OR Name="ETS2DarkModeLauncher.exe" OR Name="ETS2DarkModeApp.exe"');
    Result := Processes.Count = 0;
  except
    Log('Could not verify process state. Refusing file replacement.');
  end;
end;
function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := DestinationError();
  if Result <> '' then Exit;
  if not SafeToReplace() then
    Result := 'Save your map and close ETS2 and all Dark Mode launchers (including the tray icon). If already closed, Windows could not verify process state. No files have been replaced.';
end;
function InitializeUninstall(): Boolean;
begin
  Result := SafeToReplace();
  if not Result then
    MsgBox('Save and close ETS2 and all Dark Mode launchers before uninstalling. If already closed, Windows could not verify process state.', mbError, MB_OK);
end;
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var Value: String;
begin
  if CurUninstallStep = usUninstall then begin
    if RegQueryStringValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Run', 'ETS2DarkMode', Value) then
      if CompareText(Value, '"' + ExpandConstant('{app}\ETS2DarkModeApp.exe') + '" --tray') = 0 then
        RegDeleteValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Run', 'ETS2DarkMode');
  end;
end;
