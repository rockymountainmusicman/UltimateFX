; UltimateFX by uFx Audio: the Windows installer (Inno Setup 6), made by .github/workflows/build.yml. All uFx Audio installers work alike:
;   VST3 plugin   C:\Program Files\Common Files\VST3\uFx Audio
; Versions from before the uFx Audio folder are removed first, so no plugin is there twice. Presets and settings are kept.
#ifndef MyVersion
  #define MyVersion "0.1.0"
#endif
#define MyApp "UltimateFX"
#define MyVst3 "UltimateFX.vst3"
#define MyExe "UltimateFX.exe"

[Setup]
AppId={{4463B672-04F3-46C7-8114-AA5DA0CD7D45}
AppName={#MyApp}
AppVersion={#MyVersion}
AppPublisher=uFx Audio
DefaultDirName={autopf}\uFx Audio\UltimateFX
DisableDirPage=yes
UsePreviousAppDir=no
DisableProgramGroupPage=yes
SourceDir=..
OutputDir=installer\Output
OutputBaseFilename=UltimateFX-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile=installer\uFx.ico
WizardSmallImageFile=installer\uFx-wizard.bmp,installer\uFx-wizard-2x.bmp
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayName={#MyApp} (uFx Audio)
Uninstallable=yes

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#MyVst3}"

[Files]
Source: "dist\VST3\{#MyVst3}\*"; DestDir: "{commoncf64}\VST3\uFx Audio\{#MyVst3}"; Flags: recursesubdirs createallsubdirs ignoreversion
; one uninstaller for all uFx Audio products: the newest version stays, and it goes with the last product
Source: "installer\uninstaller\windows\Output\uFx Uninstaller.exe"; DestDir: "{commonpf64}\uFx Audio"; Flags: sharedfile uninsnosharedfileprompt

[Icons]
Name: "{commonprograms}\uFx Audio\uFx Uninstaller"; Filename: "{commonpf64}\uFx Audio\uFx Uninstaller.exe"; Comment: "Remove uFx Audio products"; Flags: uninsneveruninstall

[Code]
// An installed version that lives in another folder (from before the uFx Audio folder) is uninstalled first.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Key, OldDir, Uninstaller: String;
  Code: Integer;
begin
  Result := '';
  Key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\' + ExpandConstant('{{4463B672-04F3-46C7-8114-AA5DA0CD7D45}') + '_is1';
  if RegQueryStringValue(HKA, Key, 'Inno Setup: App Path', OldDir)
     and (CompareText(RemoveBackslashUnlessRoot(OldDir), ExpandConstant('{app}')) <> 0)
     and RegQueryStringValue(HKA, Key, 'UninstallString', Uninstaller) then
    if not Exec(RemoveQuotes(Uninstaller), '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '', SW_HIDE, ewWaitUntilTerminated, Code) then
      Log('The earlier version could not be uninstalled: ' + SysErrorMessage(Code));
end;

// uFx Uninstaller is shared by all uFx Audio products. Windows counts them, and takes the program away with the last one; its Start
// menu entry goes here.
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if (CurUninstallStep = usPostUninstall) and not FileExists(ExpandConstant('{commonpf64}\uFx Audio\uFx Uninstaller.exe')) then
  begin
    DeleteFile(ExpandConstant('{commonprograms}\uFx Audio\uFx Uninstaller.lnk'));
    RemoveDir(ExpandConstant('{commonprograms}\uFx Audio'));
    RemoveDir(ExpandConstant('{commonpf64}\uFx Audio'));
  end;
end;
