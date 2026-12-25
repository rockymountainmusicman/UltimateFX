; UltimateFX by Umberfield Audio: the Windows installer (Inno Setup 6), made by .github/workflows/build.yml. All Umberfield Audio installers work alike:
;   VST3 plugin   C:\Program Files\Common Files\VST3\Umberfield Audio
; Versions from before the Umberfield Audio folder are removed first, so no plugin is there twice. Presets and settings are kept.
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
AppPublisher=Umberfield Audio
DefaultDirName={autopf}\Umberfield Audio\UltimateFX
DisableDirPage=yes
UsePreviousAppDir=no
DisableProgramGroupPage=yes
SourceDir=..
OutputDir=installer\Output
OutputBaseFilename=UltimateFX-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile=installer\Umberfield.ico
WizardSmallImageFile=installer\Umberfield-wizard.bmp,installer\Umberfield-wizard-2x.bmp
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayName={#MyApp} (Umberfield Audio)
Uninstallable=yes

[InstallDelete]
; copies from when the maker was called uFx Audio
Type: filesandordirs; Name: "{commoncf64}\VST3\uFx Audio\{#MyVst3}"
Type: files; Name: "{commonprograms}\uFx Audio\{#MyApp}.lnk"
Type: dirifempty; Name: "{commoncf64}\VST3\uFx Audio"
Type: dirifempty; Name: "{commonprograms}\uFx Audio"
Type: filesandordirs; Name: "{commoncf64}\VST3\{#MyVst3}"

[Files]
Source: "dist\VST3\{#MyVst3}\*"; DestDir: "{commoncf64}\VST3\Umberfield Audio\{#MyVst3}"; Flags: recursesubdirs createallsubdirs ignoreversion
; one uninstaller for all Umberfield Audio products: the newest version stays, and it goes with the last product
Source: "installer\uninstaller\windows\Output\Umberfield Uninstaller.exe"; DestDir: "{commonpf64}\Umberfield Audio"; Flags: sharedfile uninsnosharedfileprompt

[Icons]
Name: "{commonprograms}\Umberfield Audio\Umberfield Uninstaller"; Filename: "{commonpf64}\Umberfield Audio\Umberfield Uninstaller.exe"; Comment: "Remove Umberfield Audio products"; Flags: uninsneveruninstall

[Code]
// An installed version that lives in another folder (from before the Umberfield Audio folder) is uninstalled first.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Key, OldDir, Uninstaller: String;
  Code, I: Integer;
begin
  Result := '';
  Key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\' + ExpandConstant('{{4463B672-04F3-46C7-8114-AA5DA0CD7D45}') + '_is1';
  if RegQueryStringValue(HKA, Key, 'Inno Setup: App Path', OldDir)
     and (CompareText(RemoveBackslashUnlessRoot(OldDir), ExpandConstant('{app}')) <> 0)
     and RegQueryStringValue(HKA, Key, 'UninstallString', Uninstaller) then
    if not Exec(RemoveQuotes(Uninstaller), '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '', SW_HIDE, ewWaitUntilTerminated, Code) then
      Log('The earlier version could not be uninstalled: ' + SysErrorMessage(Code))
    else
      for I := 1 to 120 do begin          { it finishes in a second process, which must not undo what this installer does }
        if not RegKeyExists(HKA, Key) and not FileExists(RemoveQuotes(Uninstaller)) then Break;
        Sleep(250);
      end;
end;

// Umberfield Uninstaller is shared by all Umberfield Audio products. Windows counts them, and takes the program away with the last one; its Start
// menu entry goes here.
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if (CurUninstallStep = usPostUninstall) and not FileExists(ExpandConstant('{commonpf64}\Umberfield Audio\Umberfield Uninstaller.exe')) then
  begin
    DeleteFile(ExpandConstant('{commonprograms}\Umberfield Audio\Umberfield Uninstaller.lnk'));
    RemoveDir(ExpandConstant('{commonprograms}\Umberfield Audio'));
    RemoveDir(ExpandConstant('{commonpf64}\Umberfield Audio'));
  end;
end;
