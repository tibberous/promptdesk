; prompt_cpp_installer.iss — Inno Setup script for the C++/Qt6 PromptGen build.
; Adapted from the original PromptInstaller.iss (Python/PyInstaller build) to
; preserve the app name, AppId GUID family, icon, and shortcut scheme while
; packaging the native Qt6 executable + deployed runtime DLLs + starter content.
;
; Compile:  "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" prompt_cpp_installer.iss
; Output:   dist\Prompt-Setup.exe  (per-user install, no UAC)

#define MyAppName "Prompt"
#define MyAppVersion "1.0.0.0"
#define MyAppPublisher "AcquisitionInvest LLC"
#define MyAppExeName "PromptGen.exe"
#define BuildDir "build\Release"

[Setup]
; Same AppId GUID as the original PromptInstaller.iss so the C++ build upgrades
; in place rather than installing side-by-side.
AppId={{7F665C92-4278-4014-9E36-9EAA2F5F4C10}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={localappdata}\Programs\PromptGen
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=dist
OutputBaseFilename=Prompt-Setup
Compression=lzma
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName={#MyAppName}
UninstallDisplayIcon={app}\{#MyAppExeName}
VersionInfoCompany=AcquisitionInvest LLC
VersionInfoDescription=PromptGen 1.0.0 - No-Code Prompt Generator (C++/Qt6)
VersionInfoProductName=PromptGen
VersionInfoProductVersion=1.0.0.0
VersionInfoVersion=1.0.0.0
SetupIconFile=icon.ico

[Files]
; Main executable.
Source: "{#BuildDir}\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
; Application icon (loaded at runtime by QApplication::setWindowIcon).
Source: "icon.ico"; DestDir: "{app}"; Flags: ignoreversion
; Deployed Qt6 runtime: all DLLs windeployqt placed beside the exe.
Source: "{#BuildDir}\*.dll"; DestDir: "{app}"; Flags: ignoreversion
; Qt plugin folders (platforms/styles/tls/imageformats/...).
Source: "{#BuildDir}\platforms\*"; DestDir: "{app}\platforms"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#BuildDir}\styles\*"; DestDir: "{app}\styles"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#BuildDir}\tls\*"; DestDir: "{app}\tls"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#BuildDir}\imageformats\*"; DestDir: "{app}\imageformats"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#BuildDir}\iconengines\*"; DestDir: "{app}\iconengines"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#BuildDir}\generic\*"; DestDir: "{app}\generic"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "{#BuildDir}\networkinformation\*"; DestDir: "{app}\networkinformation"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
; Starter content (prompts / workflows / doctypes / help / assets/sounds).
; assets\sounds\*.wav lands at {app}\assets\sounds so SoundManager finds them.
Source: "content\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\icon.ico"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\icon.ico"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"; Flags: unchecked

[Run]
; Taskkill any prior running instance before launching the freshly installed
; build (app convention — every Prompt app kills its old version at startup).
; The exe itself also taskkills prior instances on launch (see main.cpp).
Filename: "{cmd}"; Parameters: "/C taskkill /F /IM {#MyAppExeName} /T"; Flags: runhidden skipifsilent runascurrentuser; StatusMsg: "Closing any running PromptGen..."
Filename: "{app}\{#MyAppExeName}"; Description: "Launch PromptGen"; Flags: nowait postinstall skipifsilent

[UninstallRun]
; Ensure the app is closed before uninstall.
Filename: "{cmd}"; Parameters: "/C taskkill /F /IM {#MyAppExeName} /T"; Flags: runhidden; RunOnceId: "KillPromptGen"

[Code]
{ Remove/replace any prior install before laying down the new one (app rule:
  delete the old version first, never silently over-write). Inno's same-AppId
  upgrade already replaces files, but we run the recorded uninstaller explicitly
  so a stale prior layout is fully cleared first. }
function GetUninstallString(): String;
var
  key, val: String;
begin
  Result := '';
  key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{#emit SetupSetting("AppId")}_is1';
  if RegQueryStringValue(HKCU, key, 'UninstallString', val) then
    Result := RemoveQuotes(val)
  else if RegQueryStringValue(HKLM, key, 'UninstallString', val) then
    Result := RemoveQuotes(val);
end;

function InitializeSetup(): Boolean;
var
  uninst: String;
  code: Integer;
begin
  uninst := GetUninstallString();
  if uninst <> '' then
    Exec(uninst, '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '', SW_HIDE,
         ewWaitUntilTerminated, code);
  Result := True;
end;
