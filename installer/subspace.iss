; The installer, for Inno Setup 6.7. Package64 and Package32 are the directories that .github/package.ps1 made:
;
;   iscc /DPackage64=C:\path\package64 /DPackage32=C:\path\package32 /OC:\output installer\subspace.iss
;
; Subspace updates itself with /SILENT /UPDATE=1 /DIR=its own directory

#if !defined(Package64) || !defined(Package32)
  #error Package64 and Package32 have to be defined
#endif

#define Major
#define Minor
#define Patch
#define Build
#expr GetVersionComponents(Package64 + "\subspace.exe", Major, Minor, Patch, Build)
#define Version Str(Major) + "." + Str(Minor) + "." + Str(Patch)
#define Site "https://kesslercascade.github.io/Subspace/"

[Setup]
; Never changes, or a new version wouldn't find the old one
AppId={{6E0B1C0A-6D0F-4C2B-9C53-2B6E3D1F7A48}
AppName=Subspace
AppVersion={#Version}
AppVerName=Subspace
AppPublisher=The Cascade Arcade
AppPublisherURL={#Site}
VersionInfoVersion={#Version}
SetupIconFile=..\subspace\win32\subspace.ico
UninstallDisplayIcon={app}\subspace.exe
UninstallDisplayName=Subspace
Uninstallable=IsInstallation
WizardStyle=modern dynamic
OutputBaseFilename=Subspace-Setup
Compression=lzma2/max
SolidCompression=yes

; Everything is saved beside the program, so it needs a directory that the user can write to
PrivilegesRequired=lowest
DefaultDirName={autopf}\Subspace
ArchitecturesInstallIn64BitMode=x64compatible

; The code below looks at the directory instead
AppendDefaultDirName=no
DirExistsWarning=no
; It would end a game without asking
CloseApplications=no
; Subspace inherits it when started from the last page, and FTL from Subspace. Junctions, as to a Steam library,
; would not work for them. Setup has no more rights than the user, so there is nothing to protect
RedirectionGuard=no

DisableProgramGroupPage=yes
DisableReadyPage=yes

[Messages]
SelectDirBrowseLabel=To continue, click Next. To update an existing copy of Subspace, click Browse and select its folder.
SelectTasksLabel2=Select what Setup should do besides installing Subspace, then click Install.

[CustomMessages]
Running=Subspace or FTL is running. Please close both and try again.
NotEmpty=There are other files in this folder. Subspace will be installed in a subfolder.
NotEmptySilent=The folder has other files in it: %1
NotWritable=The selected folder is not writable. Please choose another one, such as C:\Games\Subspace. Subspace can't be installed under Program Files.
Synced=This folder is synchronized by OneDrive. That can damage your run history, and lead to problems when Subspace runs on more than one computer.%n%nTo share your runs between computers, install Subspace outside of OneDrive on each, and turn on syncing in the settings.%n%nDo you want to install it here anyway?
DeleteData=Do you also want to delete your settings and run history?%n%nThis can't be undone. Choose No if you might install Subspace again.%n%nYour backups, mods, screenshots, and save files are always kept.

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
; ignoreversion, so that going back to an older version replaces every file
Source: "{#Package64}\subspace.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: Is64Bit
Source: "{#Package32}\subspace.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: not Is64Bit
; The rest is the same in both
Source: "{#Package64}\*"; Excludes: "\subspace.exe"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\Subspace"; Filename: "{app}\subspace.exe"; Check: IsInstallation
Name: "{autodesktop}\Subspace"; Filename: "{app}\subspace.exe"; Tasks: desktopicon; Check: IsInstallation

[Run]
Filename: "{app}\subspace.exe"; Description: "{cm:LaunchProgram,Subspace}"; Flags: nowait postinstall skipifsilent
Filename: "{app}\subspace.exe"; Flags: nowait; Check: IsUpdate

[UninstallDelete]
Type: filesandordirs; Name: "{app}\cache"

[Code]
var
  DeleteData: Boolean;

// ---- 32 or 64-bit ----

function GetBinaryType(Path: String; var BinaryType: Cardinal): Boolean;
external 'GetBinaryTypeW@kernel32.dll stdcall';

// Which subspace.exe to install: the one for this Windows, but a 32-bit copy stays one
function Is64Bit: Boolean;
var
  BinaryType: Cardinal;
begin
  Result := IsX64Compatible;
  if Result and GetBinaryType(AddBackslash(WizardDirValue) + 'subspace.exe', BinaryType) then
    Result := BinaryType <> 0;    // SCS_32BIT_BINARY
end;

// ---- Updates ----

// Started by Subspace, which is about to exit and wants to be started again
function IsUpdate: Boolean;
begin
  Result := ExpandConstant('{param:update|0}') = '1';
end;

// A copy that was only unpacked stays without shortcuts and an entry in the list of programs
function IsInstallation: Boolean;
begin
  Result := not IsUpdate or FileExists(ExpandConstant('{app}\unins000.exe'));
end;

// ---- Files in use ----

function InUse(Path: String): Boolean;
var
  Stream: TFileStream;
begin
  Result := False;
  if FileExists(Path) then
  try
    // Windows doesn't let anyone write to a running program
    Stream := TFileStream.Create(Path, fmOpenReadWrite or fmShareDenyNone);
    Stream.Free;
  except
    Result := True;
  end;
end;

// Returns False if it's still running and the user gave up
function WaitForExit(Dir: String): Boolean;
var
  Left: Integer;
begin
  Result := True;
  if IsUpdate then begin
    Left := 100;
    while (Left > 0) and InUse(Dir + '\subspace.exe') do begin
      Sleep(200);
      Left := Left - 1;
    end;
  end;
  while Result and (InUse(Dir + '\subspace.exe') or InUse(Dir + '\subspacegame.exe')) do
    Result := SuppressibleMsgBox(CustomMessage('Running'), mbError, MB_RETRYCANCEL, IDCANCEL) = IDRETRY;
end;

// ---- The directory ----

function HasSubspace(Dir: String): Boolean;
begin
  Result := FileExists(Dir + '\subspace.exe') or FileExists(Dir + '\subspace.json') or
    FileExists(Dir + '\db\subspace.db');
end;

function IsEmpty(Dir: String): Boolean;
var
  Rec: TFindRec;
begin
  Result := True;
  if FindFirst(Dir + '\*', Rec) then
  try
    repeat
      if (Rec.Name <> '.') and (Rec.Name <> '..') then
        Result := False;
    until not Result or not FindNext(Rec);
  finally
    FindClose(Rec);
  end;
end;

// An installation that lost everything but the user's own files still has its name
function HasOtherFiles(Dir: String): Boolean;
begin
  Result := not HasSubspace(Dir) and not IsEmpty(Dir) and
    (CompareText(ExtractFileName(Dir), 'Subspace') <> 0);
end;

function IsUnder(Dir, Parent: String): Boolean;
begin
  Result := Pos(AddBackslash(Lowercase(Parent)), AddBackslash(Lowercase(Dir))) = 1;
end;

function CanWrite(Dir: String): Boolean;
var
  Test: String;
begin
  // An administrator could, but Subspace couldn't later
  Result := not IsUnder(Dir, ExpandConstant('{commonpf32}')) and not IsUnder(Dir, ExpandConstant('{win}'));
  if Result and IsWin64 then
    Result := not IsUnder(Dir, ExpandConstant('{commonpf64}'));

  if Result then begin
    while not DirExists(Dir) and (ExtractFileDir(Dir) <> Dir) do
      Dir := ExtractFileDir(Dir);
    Test := AddBackslash(Dir) + 'subspace-setup.tmp';
    Result := SaveStringToFile(Test, '', False);
    DeleteFile(Test);
  end;
end;

// ---- Setup ----

procedure CurPageChanged(Page: Integer);
begin
  // There is no page after it that says so
  if Page = wpSelectTasks then
    WizardForm.NextButton.Caption := SetupMessage(msgButtonInstall);
end;

function IsIn(Dir, Parent: String): Boolean;
begin
  Result := (Parent <> '') and
    (Pos(Lowercase(AddBackslash(Parent)), Lowercase(AddBackslash(Dir))) = 1);
end;

function IsSynced(Dir: String): Boolean;
begin
  Result := IsIn(Dir, GetEnv('OneDrive')) or IsIn(Dir, GetEnv('OneDriveConsumer')) or
    IsIn(Dir, GetEnv('OneDriveCommercial'));
end;

function NextButtonClick(Page: Integer): Boolean;
var
  Dir: String;
begin
  Result := True;
  if Page <> wpSelectDir then
    Exit;

  Dir := RemoveBackslashUnlessRoot(WizardDirValue);
  if not CanWrite(Dir) then begin
    SuppressibleMsgBox(CustomMessage('NotWritable'), mbError, MB_OK, IDOK);
    Result := False;
  end else if HasOtherFiles(Dir) and not WizardSilent then begin
    MsgBox(CustomMessage('NotEmpty'), mbInformation, MB_OK);
    WizardForm.DirEdit.Text := AddBackslash(Dir) + 'Subspace';
    Result := False;
  end else if IsSynced(Dir) and not HasSubspace(Dir) and not WizardSilent then
    Result := MsgBox(CustomMessage('Synced'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES;
end;

// Also reached without the page for the directory, when there is an installation or in a silent one
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Dir: String;
begin
  Dir := RemoveBackslashUnlessRoot(WizardDirValue);
  if not CanWrite(Dir) then
    Result := CustomMessage('NotWritable')
  else if HasOtherFiles(Dir) then
    Result := FmtMessage(CustomMessage('NotEmptySilent'), [Dir])
  else if not WaitForExit(Dir) then
    Result := CustomMessage('Running');
end;

// ---- Uninstall ----

function InitializeUninstall: Boolean;
begin
  Result := WaitForExit(ExpandConstant('{app}'));
end;

procedure CurUninstallStepChanged(Step: TUninstallStep);
var
  App: String;
begin
  App := ExpandConstant('{app}');
  if (Step = usUninstall) and HasSubspace(App) then
    DeleteData := SuppressibleMsgBox(CustomMessage('DeleteData'), mbConfirmation,
                                     MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES;

  // Never the user's own files: backups, mods, screenshots, and save files, which are in runs
  if (Step = usPostUninstall) and DeleteData then begin
    DeleteFile(App + '\subspace.json');
    DelTree(App + '\db', True, True, True);
    DelTree(App + '\log', True, True, True);
    RemoveDir(App);
  end;
end;
