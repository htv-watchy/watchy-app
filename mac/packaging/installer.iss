; Inno Setup script for the Windows installer (built by CI).
;   iscc /DAppVersion=2.0.0 /DSourceDir=..\build\windows\x64\runner\Release packaging\installer.iss
#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build\windows\x64\runner\Release"
#endif

[Setup]
AppId={{6A0C1C1E-5E7B-4C4B-9D7E-57A7C11E2B10}
AppName=Watchy
AppVersion={#AppVersion}
AppPublisher=Watchy
AppPublisherURL=https://github.com/htv-watchy/watchy-app
AppSupportURL=https://github.com/htv-watchy/watchy-app/issues
AppUpdatesURL=https://github.com/htv-watchy/watchy-app/releases/latest
VersionInfoVersion={#AppVersion}
VersionInfoProductName=Watchy
DefaultDirName={autopf}\Watchy
DefaultGroupName=Watchy
DisableProgramGroupPage=yes
; Per-user install: no admin prompt, and the app can update itself silently.
; The dialog also offers all users. The updater passes /CURRENTUSER or /ALLUSERS and /DIR= to match
; the running install (lib/updater.dart windowsInstallerArgs), so an update never installs a second copy.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
UsePreviousAppDir=yes
; Windows 10 1809 or later (the runner's PerMonitorV2 DPI and dark title bar APIs).
MinVersion=10.0.17763
OutputDir=..\dist
OutputBaseFilename=Watchy-{#AppVersion}-windows-x64-setup
SetupIconFile=..\windows\runner\resources\app_icon.ico
UninstallDisplayIcon={app}\Watchy.exe
UninstallDisplayName=Watchy
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Close a running Watchy before replacing its files. The [Run] entry starts it again.
CloseApplications=force
RestartApplications=no

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
; AppUserModelID matches the runner (windows/runner/main.cpp), so pinned and running Watchy share one taskbar button.
Name: "{group}\Watchy"; Filename: "{app}\Watchy.exe"; AppUserModelID: "Watchy.Desktop"
Name: "{autodesktop}\Watchy"; Filename: "{app}\Watchy.exe"; AppUserModelID: "Watchy.Desktop"; Tasks: desktopicon

[InstallDelete]
; Files from an older version that the new one no longer ships.
Type: filesandordirs; Name: "{app}\data\flutter_assets"

[Run]
; Runs after a normal install (checkbox) and after a silent self-update (as the signed-in user, not admin).
Filename: "{app}\Watchy.exe"; Description: "{cm:LaunchProgram,Watchy}"; Flags: nowait postinstall
