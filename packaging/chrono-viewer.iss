; SPDX-License-Identifier: AGPL-3.0-only
;
; Chrono Viewer, a picture viewer.
; Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
;
; --- Version ------------------------------------------------------------
; chrono-viewer.iss 1.0.0
;
; --- Version history ----------------------------------------------------
; v1.0.0: Initial release
;
; What the Windows setup holds. Everything it needs is handed to it by
; build-release.bat, so no path of any machine is written down here.

#ifndef ChronoVersion
  #error Run this through build-release.bat, which works out the version
#endif

[Setup]
AppId={{9F2C7A54-3E7B-4C21-9A6E-CHRONOVIEWER01}
AppName=Chrono Viewer
AppVersion={#ChronoVersion}
AppVerName=Chrono Viewer {#ChronoVersion}
AppPublisher=Rob Vandenberg
VersionInfoVersion={#ChronoVersion}
DefaultDirName={autopf}\Chrono Viewer
DefaultGroupName=Chrono Viewer
DisableProgramGroupPage=yes
LicenseFile={#ProjectRoot}\LICENSE
OutputDir={#OutDir}
OutputBaseFilename=chrono-viewer-{#ChronoVersion}-setup
SetupIconFile={#ProjectRoot}\packaging\icons\chrono-viewer.ico
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayIcon={app}\chrono-viewer.exe

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Put a shortcut on the desktop"; GroupDescription: "Shortcuts:"; Flags: unchecked

[Files]
; The program and everything windeployqt put beside it, the icon engine
; plugin among it — without that one the program has no icon at all.
Source: "{#Staging}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ProjectRoot}\packaging\icons\chrono-viewer.ico"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Chrono Viewer"; Filename: "{app}\chrono-viewer.exe"; IconFilename: "{app}\chrono-viewer.ico"
Name: "{autodesktop}\Chrono Viewer"; Filename: "{app}\chrono-viewer.exe"; IconFilename: "{app}\chrono-viewer.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\chrono-viewer.exe"; Description: "Start Chrono Viewer"; Flags: nowait postinstall skipifsilent
