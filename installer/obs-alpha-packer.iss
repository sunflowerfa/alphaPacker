; OBS Alpha Packer Installer Script
; Author: 葵花fa
; Requires Inno Setup 6.0+

#define MyAppName "OBS Alpha Packer"
#define MyAppVersion "1.4.1"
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
; Install to official recommended path: C:\ProgramData\obs-studio\plugins
DefaultDirName={commonappdata}\obs-studio\plugins\obs-alpha-packer
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
; Hide directory selection - use fixed official path
DisableDirPage=yes
DirExistsWarning=no
OutputDir=output
OutputBaseFilename=OBS-Alpha-Packer-Setup-{#MyAppVersion}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayIcon={app}\bin\64bit\obs-alpha-packer.dll
; SetupIconFile=icon.ico  ; Uncomment if you have a custom icon
UninstallDisplayName={#MyAppName}

; Minimum Windows version
MinVersion=10.0

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "chinesesimplified"; MessagesFile: "ChineseSimplified.isl"

[CustomMessages]
english.OBSNotFound=OBS Studio was not found on this computer.%nPlease install OBS Studio first, then run this installer again.
english.PluginInstalled=OBS Alpha Packer has been installed successfully!%n%nInstall location: %1%n%nPlease restart OBS Studio to load the plugin.
english.InstallingTo=Installing to official plugin directory...
chinesesimplified.OBSNotFound=未在此计算机上找到 OBS Studio。%n请先安装 OBS Studio，然后再运行此安装程序。
chinesesimplified.PluginInstalled=OBS Alpha Packer 安装成功！%n%n安装位置: %1%n%n请重启 OBS Studio 以加载插件。
chinesesimplified.InstallingTo=正在安装到官方插件目录...

[Files]
; Plugin DLL - using official structure: bin/64bit/
Source: "files\obs-alpha-packer.dll"; DestDir: "{app}\bin\64bit"; Flags: ignoreversion

; Effect file - using official structure: data/
Source: "files\data\alpha-packer.effect"; DestDir: "{app}\data"; Flags: ignoreversion

; Locale files
Source: "files\data\locale\*.ini"; DestDir: "{app}\data\locale"; Flags: ignoreversion

[Dirs]
Name: "{app}\bin\64bit"
Name: "{app}\data"
Name: "{app}\data\locale"

[UninstallDelete]
Type: filesandordirs; Name: "{app}"

[Code]
function OBSIsInstalled(): Boolean;
var
  Path: String;
begin
  Result := False;

  // Check common OBS installation paths
  Path := ExpandConstant('{autopf}\obs-studio');
  if FileExists(Path + '\bin\64bit\obs64.exe') then
  begin
    Result := True;
    Exit;
  end;

  Path := 'C:\Program Files\obs-studio';
  if FileExists(Path + '\bin\64bit\obs64.exe') then
  begin
    Result := True;
    Exit;
  end;

  // Check registry for OBS installation
  if RegQueryStringValue(HKLM, 'SOFTWARE\OBS Studio', '', Path) then
  begin
    if FileExists(Path + '\bin\64bit\obs64.exe') then
    begin
      Result := True;
      Exit;
    end;
  end;

  // Check if OBS plugins directory exists (user might have portable OBS)
  Path := ExpandConstant('{commonappdata}\obs-studio');
  if DirExists(Path) then
  begin
    Result := True;
    Exit;
  end;
end;

function InitializeSetup(): Boolean;
begin
  Result := True;

  // Check if OBS is installed
  if not OBSIsInstalled() then
  begin
    MsgBox(CustomMessage('OBSNotFound'), mbError, MB_OK);
    Result := False;
    Exit;
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  InstallPath: String;
begin
  if CurStep = ssPostInstall then
  begin
    InstallPath := ExpandConstant('{app}');
    MsgBox(FmtMessage(CustomMessage('PluginInstalled'), [InstallPath]), mbInformation, MB_OK);
  end;
end;

[Run]
; Optional: Open OBS after installation
; Filename: "{autopf}\obs-studio\bin\64bit\obs64.exe"; Description: "Launch OBS Studio"; Flags: nowait postinstall skipifsilent unchecked
