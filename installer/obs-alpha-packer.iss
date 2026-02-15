; OBS Alpha Packer Installer Script
; Author: 葵花fa
; Requires Inno Setup 6.0+

#define MyAppName "OBS Alpha Packer"
#define MyAppVersion "1.5.2"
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

; Use Windows Restart Manager to detect and close apps using our files during install
CloseApplications=yes
CloseApplicationsFilter=*.dll
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "chinesesimplified"; MessagesFile: "ChineseSimplified.isl"

[CustomMessages]
english.OBSNotFound=OBS Studio was not found on this computer.%nPlease install OBS Studio first, then run this installer again.
english.PluginInstalled=OBS Alpha Packer has been installed successfully!%n%nInstall location: %1%n%nPlease restart OBS Studio to load the plugin.
english.InstallingTo=Installing to official plugin directory...
english.OBSRunningUninstall=OBS Studio is currently running.%nThe plugin DLL is locked and cannot be deleted.%n%nClose OBS Studio and try again?
english.OBSStillRunning=OBS Studio is still running.%nPlease close it manually and try uninstalling again.
english.OBSCloseFailed=Failed to close OBS Studio automatically.%nPlease close it manually and try uninstalling again.
chinesesimplified.OBSNotFound=未在此计算机上找到 OBS Studio。%n请先安装 OBS Studio，然后再运行此安装程序。
chinesesimplified.PluginInstalled=OBS Alpha Packer 安装成功！%n%n安装位置: %1%n%n请重启 OBS Studio 以加载插件。
chinesesimplified.InstallingTo=正在安装到官方插件目录...
chinesesimplified.OBSRunningUninstall=OBS Studio 正在运行中。%n插件 DLL 文件被占用，无法删除。%n%n是否关闭 OBS Studio 后继续？
chinesesimplified.OBSStillRunning=OBS Studio 仍在运行。%n请手动关闭后重新卸载。
chinesesimplified.OBSCloseFailed=无法自动关闭 OBS Studio。%n请手动关闭后重新卸载。

[Files]
; Plugin DLL - using official structure: bin/64bit/
; restartreplace: if file is locked, schedule replacement on reboot
; uninsrestartdelete: if file is locked during uninstall, schedule deletion on reboot
Source: "files\obs-alpha-packer.dll"; DestDir: "{app}\bin\64bit"; Flags: ignoreversion restartreplace uninsrestartdelete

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
// Check if obs64.exe process is running
function IsOBSRunning(): Boolean;
var
  ResultCode: Integer;
begin
  Exec(ExpandConstant('{cmd}'), '/c tasklist /FI "IMAGENAME eq obs64.exe" /NH 2>nul | find /i "obs64.exe" >nul 2>nul', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Result := (ResultCode = 0);
end;

// Attempt to gracefully close OBS, then force kill if needed
function TryCloseOBS(): Boolean;
var
  ResultCode: Integer;
begin
  // First try graceful close via WM_CLOSE
  Exec(ExpandConstant('{cmd}'), '/c taskkill /IM obs64.exe 2>nul', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Sleep(3000);

  if not IsOBSRunning() then
  begin
    Result := True;
    Exit;
  end;

  // Force kill if still running
  Exec(ExpandConstant('{cmd}'), '/c taskkill /F /IM obs64.exe 2>nul', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Sleep(2000);

  Result := not IsOBSRunning();
end;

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

  // Check if OBS is running (important for upgrades - DLL would be locked)
  if IsOBSRunning() then
  begin
    if MsgBox(CustomMessage('OBSRunningUninstall'), mbConfirmation, MB_YESNO) = IDYES then
    begin
      if not TryCloseOBS() then
      begin
        MsgBox(CustomMessage('OBSCloseFailed'), mbError, MB_OK);
        Result := False;
        Exit;
      end;
    end
    else
    begin
      Result := False;
      Exit;
    end;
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

// Check for OBS running before uninstall and offer to close it
function InitializeUninstall(): Boolean;
begin
  Result := True;

  if IsOBSRunning() then
  begin
    if MsgBox(CustomMessage('OBSRunningUninstall'), mbConfirmation, MB_YESNO) = IDYES then
    begin
      if not TryCloseOBS() then
      begin
        MsgBox(CustomMessage('OBSCloseFailed'), mbError, MB_OK);
        Result := False;
        Exit;
      end;
    end
    else
    begin
      // User chose not to close OBS, abort uninstall
      Result := False;
      Exit;
    end;
  end;
end;

[Run]
; Optional: Open OBS after installation
; Filename: "{autopf}\obs-studio\bin\64bit\obs64.exe"; Description: "Launch OBS Studio"; Flags: nowait postinstall skipifsilent unchecked
