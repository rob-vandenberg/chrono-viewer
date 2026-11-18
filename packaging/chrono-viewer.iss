; SPDX-License-Identifier: AGPL-3.0-only
;
; Chrono Viewer, a picture viewer.
; Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
;
; --- Version ------------------------------------------------------------
; chrono-viewer.iss 1.0.3
;
; --- Version history ----------------------------------------------------
; v1.0.3: Each kind of picture carries the program's own icon, so Open with shows it
; v1.0.2: Always in Open with: no tick for it any more
; v1.0.1: Chrono Viewer in Open with and Default apps for its picture types, removed again on uninstall, and the
;         choice of all users or just me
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
; Windows is told that the kinds of file it offers programs for have changed, so Chrono Viewer stands in
; Open with and Default apps the moment it is installed, and is gone the moment it is uninstalled (17.2.2).
ChangesAssociations=yes
; **All users or just me** (17.2.2): Inno's own page asks, and where the program and its registry entries go
; follows the answer — the machine's part for all users, which needs an administrator; the person's own for just
; them.
PrivilegesRequiredOverridesAllowed=dialog

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
; One tick (17.2.1): a desktop icon, off. Chrono Viewer is a picture viewer, so it is always put in Open with.
Name: "desktopicon"; Description: "Put a shortcut on the desktop"; GroupDescription: "Shortcuts:"; Flags: unchecked

[Files]
; The program and everything windeployqt put beside it, the icon engine
; plugin among it — without that one the program has no icon at all.
Source: "{#Staging}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ProjectRoot}\packaging\icons\chrono-viewer.ico"; DestDir: "{app}"; Flags: ignoreversion

[Registry]
; **Chrono Viewer in Windows' own Open with and Default apps** (17.2.2), for the picture types the
; Windows program reads: Qt's own and the readers windeployqt puts beside it. HKA is the machine's part of
; the registry for an install for all users and the person's own for one for just them, and everything here
; goes again when the program is uninstalled. The names are the ones Settings > File types writes (13.6).
; Always: Chrono Viewer is a picture viewer (17.2.1).
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "Chrono Viewer"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "Chrono Viewer"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "A picture viewer"
Root: HKA; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "Chrono Viewer"; ValueData: "Software\Chrono Viewer\Capabilities"; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".bmp"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.BMP"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.BMP\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.BMP\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.bmp\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.BMP"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".bmp"; ValueData: "ChronoViewer.AssocFile.BMP"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".gif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.GIF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.GIF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.GIF\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.gif\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.GIF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".gif"; ValueData: "ChronoViewer.AssocFile.GIF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".icns"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICNS"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICNS\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICNS\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.icns\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.ICNS"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".icns"; ValueData: "ChronoViewer.AssocFile.ICNS"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".ico"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICO"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICO\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICO\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.ico\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.ICO"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".ico"; ValueData: "ChronoViewer.AssocFile.ICO"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".jfif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JFIF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JFIF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JFIF\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.jfif\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.JFIF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jfif"; ValueData: "ChronoViewer.AssocFile.JFIF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".jpeg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPEG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPEG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPEG\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.jpeg\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.JPEG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jpeg"; ValueData: "ChronoViewer.AssocFile.JPEG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".jpg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPG\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.jpg\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.JPG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jpg"; ValueData: "ChronoViewer.AssocFile.JPG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".pbm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PBM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PBM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PBM\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.pbm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PBM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".pbm"; ValueData: "ChronoViewer.AssocFile.PBM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".pgm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PGM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PGM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PGM\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.pgm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PGM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".pgm"; ValueData: "ChronoViewer.AssocFile.PGM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".png"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PNG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PNG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PNG\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.png\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PNG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".png"; ValueData: "ChronoViewer.AssocFile.PNG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".ppm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PPM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PPM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PPM\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.ppm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PPM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".ppm"; ValueData: "ChronoViewer.AssocFile.PPM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".svg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.SVG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.SVG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.SVG\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.svg\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.SVG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".svg"; ValueData: "ChronoViewer.AssocFile.SVG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".tga"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TGA"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TGA\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TGA\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.tga\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.TGA"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tga"; ValueData: "ChronoViewer.AssocFile.TGA"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".tif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIF\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.tif\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.TIF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tif"; ValueData: "ChronoViewer.AssocFile.TIF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".tiff"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIFF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIFF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIFF\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.tiff\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.TIFF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tiff"; ValueData: "ChronoViewer.AssocFile.TIFF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".wbmp"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WBMP"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WBMP\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WBMP\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.wbmp\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.WBMP"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".wbmp"; ValueData: "ChronoViewer.AssocFile.WBMP"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".webp"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WEBP"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WEBP\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WEBP\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.webp\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.WEBP"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".webp"; ValueData: "ChronoViewer.AssocFile.WEBP"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".xbm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XBM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XBM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XBM\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.xbm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.XBM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".xbm"; ValueData: "ChronoViewer.AssocFile.XBM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".xpm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XPM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XPM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XPM\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\.xpm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.XPM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".xpm"; ValueData: "ChronoViewer.AssocFile.XPM"

[Icons]
Name: "{group}\Chrono Viewer"; Filename: "{app}\chrono-viewer.exe"; IconFilename: "{app}\chrono-viewer.ico"
Name: "{autodesktop}\Chrono Viewer"; Filename: "{app}\chrono-viewer.exe"; IconFilename: "{app}\chrono-viewer.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\chrono-viewer.exe"; Description: "Start Chrono Viewer"; Flags: nowait postinstall skipifsilent
