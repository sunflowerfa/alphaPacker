; OBS Alpha Packer Installer Script
; Author: 葵花fa
; Requires Inno Setup 6.0+

#define MyAppName "OBS Alpha Packer"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "葵花fa"
#define MyAppURL "https://github.com/sunflowerfa/alphaPacker"

[Setup]
AppId={{B8E5F3A2-9D1C-4E7F-A3B2-1C5D8E9F0A2B}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}/releases
DefaultDirName={autopf}\obs-studio
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
DisableDirPage=no
DirExistsWarning=no
OutputDir=output
OutputBaseFilename=OBS-Alpha-Packer-Setup-{#MyAppVersion}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayIcon={app}\bin\64bit\obs64.exe
; SetupIconFile=icon.ico  ; Uncomment if you have a custom icon
UninstallDisplayName={#MyAppName}

; Minimum Windows version
MinVersion=10.0

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "chinesesimplified"; MessagesFile: "compiler:Languages\ChineseSimplified.isl"

[Messages]
english.SelectDirLabel3=Please select the OBS Studio installation folder.
chinesesimplified.SelectDirLabel3=请选择 OBS Studio 的安装目录。

[CustomMessages]
english.OBSNotFound=OBS Studio was not found in the selected folder.%nPlease select the correct OBS installation directory.
english.PluginInstalled=OBS Alpha Packer has been installed successfully!%n%nPlease restart OBS Studio to load the plugin.
chinesesimplified.OBSNotFound=在所选文件夹中未找到 OBS Studio。%n请选择正确的 OBS 安装目录。
chinesesimplified.PluginInstalled=OBS Alpha Packer 安装成功！%n%n请重启 OBS Studio 以加载插件。

[Files]
; Plugin DLL
Source: "files\obs-alpha-packer.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion

; Effect file
Source: "files\data\alpha-packer.effect"; DestDir: "{app}\data\obs-plugins\obs-alpha-packer"; Flags: ignoreversion

; Locale files
Source: "files\data\locale\*.ini"; DestDir: "{app}\data\obs-plugins\obs-alpha-packer\locale"; Flags: ignoreversion

[Dirs]
Name: "{app}\data\obs-plugins\obs-alpha-packer"
Name: "{app}\data\obs-plugins\obs-alpha-packer\locale"

[UninstallDelete]
Type: filesandordirs; Name: "{app}\data\obs-plugins\obs-alpha-packer"

[Code]
function GetDefaultOBSPath(): String;
var
  Path: String;
begin
  // Try common OBS installation paths
  Path := ExpandConstant('{autopf}\obs-studio');
  if FileExists(Path + '\bin\64bit\obs64.exe') then
  begin
    Result := Path;
    Exit;
  end;

  Path := 'C:\Program Files\obs-studio';
  if FileExists(Path + '\bin\64bit\obs64.exe') then
  begin
    Result := Path;
    Exit;
  end;

  // Check registry for OBS installation
  if RegQueryStringValue(HKLM, 'SOFTWARE\OBS Studio', '', Path) then
  begin
    if FileExists(Path + '\bin\64bit\obs64.exe') then
    begin
      Result := Path;
      Exit;
    end;
  end;

  // Default fallback
  Result := ExpandConstant('{autopf}\obs-studio');
end;

function InitializeSetup(): Boolean;
begin
  Result := True;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  OBSExe: String;
begin
  Result := True;

  if CurPageID = wpSelectDir then
  begin
    OBSExe := ExpandConstant('{app}\bin\64bit\obs64.exe');
    if not FileExists(OBSExe) then
    begin
      MsgBox(CustomMessage('OBSNotFound'), mbError, MB_OK);
      Result := False;
    end;
  end;
end;

procedure InitializeWizard();
begin
  WizardForm.DirEdit.Text := GetDefaultOBSPath();
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    MsgBox(CustomMessage('PluginInstalled'), mbInformation, MB_OK);
  end;
end;

[Run]
; Optional: Open OBS after installation
; Filename: "{app}\bin\64bit\obs64.exe"; Description: "Launch OBS Studio"; Flags: nowait postinstall skipifsilent unchecked
