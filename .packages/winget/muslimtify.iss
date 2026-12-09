; Muslimtify Inno Setup Installer
; Requires Inno Setup 6+

#define MyAppName "Muslimtify"
#ifndef MyAppVersion
  #define MyAppVersion "0.5.1"
#endif
#ifndef Arch
  #define Arch "x64"
#endif
#define MyAppPublisher "rizukirr"
#define MyAppURL "https://github.com/muslimtify-org/muslimtify"
#define MyAppExeName "muslimtify.exe"
; The desktop app, which the Start menu opens.
#define MyGuiExeName "muslimtify-gui.exe"
#define StagingDir "..\..\installer\staging"

[Setup]
AppId={{E8A3B2C1-4D5F-6A7B-8C9D-0E1F2A3B4C5D}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
DefaultDirName={localappdata}\Programs\{#MyAppName}
DefaultGroupName={#MyAppName}
PrivilegesRequired=lowest
OutputDir=..\..\dist
OutputBaseFilename=muslimtify-{#MyAppVersion}-setup-{#Arch}
SetupIconFile=..\..\assets\muslimtify.ico
UninstallDisplayIcon={app}\share\icons\muslimtify.ico
; The Microsoft Store matches this Add or remove programs name against the
; product name, so it must not carry the version Inno Setup appends by default.
UninstallDisplayName={#MyAppName}
Compression=lzma2
SolidCompression=yes
ChangesEnvironment=yes
WizardStyle=modern
MinVersion=10.0
#if Arch == "arm64"
ArchitecturesAllowed=arm64
ArchitecturesInstallIn64BitMode=arm64
#else
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
#endif

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#StagingDir}\bin\muslimtify.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "{#StagingDir}\bin\muslimtify-service.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "{#StagingDir}\bin\{#MyGuiExeName}"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "{#StagingDir}\bin\*.dll"; DestDir: "{app}\bin"; Flags: ignoreversion skipifsourcedoesntexist
Source: "{#StagingDir}\share\icons\muslimtify.ico"; DestDir: "{app}\share\icons"; Flags: ignoreversion
Source: "{#StagingDir}\share\muslimtify\adhan.mp3"; DestDir: "{app}\share\muslimtify"; Flags: ignoreversion
; The app finds these under bin\..\share\muslimtify.
Source: "{#StagingDir}\share\muslimtify\muslimtify.png"; DestDir: "{app}\share\muslimtify"; Flags: ignoreversion
Source: "{#StagingDir}\share\muslimtify\fonts\*"; DestDir: "{app}\share\muslimtify\fonts"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{userstartmenu}\{#MyAppName}"; Filename: "{app}\bin\{#MyGuiExeName}"; \
  IconFilename: "{app}\share\icons\muslimtify.ico"; \
  AppUserModelID: "{#MyAppName}"

[Registry]
Root: HKCU; Subkey: "Environment"; ValueType: expandsz; ValueName: "Path"; \
  ValueData: "{olddata};{app}\bin"; Check: NeedsAddPath(ExpandConstant('{app}\bin'))

[Run]
; nowait: never block setup on the post-install command. Even if the launched
; exe stalls or fails to start, the installer still completes -- a missing
; runtime dependency must never hang unattended installs (winget validation).
Filename: "{app}\bin\{#MyAppExeName}"; Parameters: "daemon install"; \
  StatusMsg: "Registering scheduled task..."; Flags: runhidden nowait
; Offered on the last page of an interactive install, skipped by a silent one.
Filename: "{app}\bin\{#MyGuiExeName}"; Description: "Open {#MyAppName}"; \
  Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{app}\bin\{#MyAppExeName}"; Parameters: "daemon uninstall"; \
  StatusMsg: "Removing scheduled task..."; Flags: runhidden waituntilterminated; \
  RunOnceId: "RemoveScheduledTask"

[UninstallDelete]
Type: filesandordirs; Name: "{localappdata}\muslimtify"

[Code]
function NeedsAddPath(Param: string): Boolean;
var
  OrigPath: string;
  ParamExpanded: string;
begin
  if not RegQueryStringValue(HKCU, 'Environment', 'Path', OrigPath) then
  begin
    Result := True;
    exit;
  end;

  ParamExpanded := Param;
  Result := Pos(';' + Uppercase(ParamExpanded) + ';', ';' + Uppercase(OrigPath) + ';') = 0;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  OrigPath: string;
  AppBinDir: string;
  NewPath: string;
  P: Integer;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    if RegQueryStringValue(HKCU, 'Environment', 'Path', OrigPath) then
    begin
      AppBinDir := ExpandConstant('{app}\bin');
      P := Pos(';' + Uppercase(AppBinDir), ';' + Uppercase(OrigPath));
      if P > 0 then
      begin
        NewPath := Copy(OrigPath, 1, P - 1) + Copy(OrigPath, P + Length(AppBinDir) + 1, MaxInt);
        if (Length(NewPath) > 0) and (NewPath[1] = ';') then
          NewPath := Copy(NewPath, 2, MaxInt);
        while Pos(';;', NewPath) > 0 do
          StringChangeEx(NewPath, ';;', ';', True);
        RegWriteStringValue(HKCU, 'Environment', 'Path', NewPath);
      end;
    end;
  end;
end;
