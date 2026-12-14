; SPDX-License-Identifier: AGPL-3.0-only
;
; Chrono Viewer, a picture viewer.
; Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
;
; --- Version ------------------------------------------------------------
; chrono-viewer.iss 2.0.81
;
; --- Version history ----------------------------------------------------
; v2.0.81: LICENSE beside the program, for the About window
; v2.0.74: The setup ends in -x64-setup.exe, and chooses the language of the person who installs
; v1.0.5: Microsoft's C++ runtime is brought along and installed, silently, where the machine's is missing or older
; v1.0.4: The icon entries of 1.0.3 are removed again: the blank icon was only Windows' cache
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
#ifndef RuntimeInstaller
  #error Run this through build-release.bat, which finds the C++ runtime
#endif

; **The C++ runtime the program needs** (17.2.4): the version of the compiler's own runtime library, read here when
; the setup is made, so the setup knows what "older" means on the machine it installs on.
#define RuntimeMajor 0
#define RuntimeMinor 0
#define RuntimeRevision 0
#define RuntimeBuild 0
#define RuntimeVersion ParseVersion(RuntimeLibrary, RuntimeMajor, RuntimeMinor, RuntimeRevision, RuntimeBuild)
#if RuntimeVersion == ""
  #error The version of the C++ runtime library cannot be read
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
OutputBaseFilename=chrono-viewer-{#ChronoVersion}-x64-setup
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
; The licence beside the program, where the About window reads it (application-requirements.md 16.5, 18.2).
Source: "{#ProjectRoot}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
; Microsoft's own installer of the C++ runtime (17.2.4). It is never copied to the program's folder: the code below
; takes it out and runs it only where the machine's runtime is missing or older than the one the program needs.
Source: "{#RuntimeInstaller}"; DestName: "vc_redist.x64.exe"; Flags: dontcopy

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
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.BMP\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.bmp\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.BMP"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".bmp"; ValueData: "ChronoViewer.AssocFile.BMP"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".gif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.GIF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.GIF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.GIF\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.gif\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.GIF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".gif"; ValueData: "ChronoViewer.AssocFile.GIF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".icns"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICNS"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICNS\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICNS\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.icns\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.ICNS"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".icns"; ValueData: "ChronoViewer.AssocFile.ICNS"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".ico"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICO"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICO\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.ICO\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.ico\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.ICO"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".ico"; ValueData: "ChronoViewer.AssocFile.ICO"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".jfif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JFIF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JFIF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JFIF\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.jfif\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.JFIF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jfif"; ValueData: "ChronoViewer.AssocFile.JFIF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".jpeg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPEG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPEG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPEG\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.jpeg\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.JPEG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jpeg"; ValueData: "ChronoViewer.AssocFile.JPEG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".jpg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.JPG\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.jpg\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.JPG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".jpg"; ValueData: "ChronoViewer.AssocFile.JPG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".pbm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PBM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PBM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PBM\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.pbm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PBM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".pbm"; ValueData: "ChronoViewer.AssocFile.PBM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".pgm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PGM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PGM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PGM\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.pgm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PGM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".pgm"; ValueData: "ChronoViewer.AssocFile.PGM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".png"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PNG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PNG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PNG\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.png\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PNG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".png"; ValueData: "ChronoViewer.AssocFile.PNG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".ppm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PPM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PPM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.PPM\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.ppm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.PPM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".ppm"; ValueData: "ChronoViewer.AssocFile.PPM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".svg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.SVG"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.SVG\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.SVG\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.svg\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.SVG"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".svg"; ValueData: "ChronoViewer.AssocFile.SVG"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".tga"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TGA"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TGA\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TGA\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.tga\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.TGA"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tga"; ValueData: "ChronoViewer.AssocFile.TGA"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".tif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIF\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.tif\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.TIF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tif"; ValueData: "ChronoViewer.AssocFile.TIF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".tiff"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIFF"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIFF\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.TIFF\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.tiff\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.TIFF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".tiff"; ValueData: "ChronoViewer.AssocFile.TIFF"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".wbmp"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WBMP"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WBMP\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WBMP\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.wbmp\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.WBMP"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".wbmp"; ValueData: "ChronoViewer.AssocFile.WBMP"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".webp"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WEBP"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WEBP\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.WEBP\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.webp\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.WEBP"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".webp"; ValueData: "ChronoViewer.AssocFile.WEBP"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".xbm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XBM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XBM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XBM\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.xbm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.XBM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".xbm"; ValueData: "ChronoViewer.AssocFile.XBM"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-viewer.exe\SupportedTypes"; ValueType: string; ValueName: ".xpm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XPM"; ValueType: string; ValueName: ""; ValueData: "Chrono Viewer picture"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XPM\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-viewer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoViewer.AssocFile.XPM\DefaultIcon"; ValueType: none; Flags: deletekey
Root: HKA; Subkey: "Software\Classes\.xpm\OpenWithProgids"; ValueType: string; ValueName: "ChronoViewer.AssocFile.XPM"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Chrono Viewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".xpm"; ValueData: "ChronoViewer.AssocFile.XPM"

[INI]
; The language is chosen at the install, before the program is first seen: the computer's language when the program
; has it, else US English (application-requirements.md 8.1 item 8). A language chosen before is never changed.
Filename: "{userappdata}\Chrono\Chrono Viewer.ini"; Section: "appearance"; Key: "language"; String: "{code:TheLanguage}"; Flags: createkeyifdoesntexist

[Icons]
Name: "{group}\Chrono Viewer"; Filename: "{app}\chrono-viewer.exe"; IconFilename: "{app}\chrono-viewer.ico"
Name: "{autodesktop}\Chrono Viewer"; Filename: "{app}\chrono-viewer.exe"; IconFilename: "{app}\chrono-viewer.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\chrono-viewer.exe"; Description: "Start Chrono Viewer"; Flags: nowait postinstall skipifsilent

[Code]
// The program's language for this computer's: UK English, Dutch, else US English.
function TheLanguage(Param: String): String;
var
  Language: Integer;
begin
  Language := GetUILanguage;
  if Language = $0809 then
    Result := 'en_GB'
  else if (Language and $3FF) = $13 then
    Result := 'nl'
  else
    Result := 'en_US';
end;

// **The C++ runtime** (17.2.4). The program needs Microsoft's C++ runtime of the version it was built with, or a
// newer one; against an older one it crashes as it starts, without a word. So the setup looks at the runtime's own
// libraries in the machine's system folder, and where one is missing or older, it runs Microsoft's installer of the
// runtime, silently. A newer runtime is left alone.

var
  ARestartIsNeeded: Boolean;

// **Microsoft's installer finishes with 3010, or 1641, when the runtime is in use**: the new libraries take their
// place only after Windows restarts, so the setup asks for that restart at its end, as any setup does.
function NeedRestart(): Boolean;
begin
  Result := ARestartIsNeeded;
end;

function TheVersionOf(const Name: String; var Major, Minor, Revision, Build: Cardinal): Boolean;
var
  High, Low: Cardinal;
begin
  Result := GetVersionNumbers(ExpandConstant('{sys}\') + Name, High, Low);
  if Result then
  begin
    Major := High shr 16;
    Minor := High and $FFFF;
    Revision := Low shr 16;
    Build := Low and $FFFF;
  end;
end;

function OlderThanNeeded(Major, Minor, Revision, Build: Cardinal): Boolean;
begin
  if Major <> {#RuntimeMajor} then
    Result := Major < {#RuntimeMajor}
  else if Minor <> {#RuntimeMinor} then
    Result := Minor < {#RuntimeMinor}
  else if Revision <> {#RuntimeRevision} then
    Result := Revision < {#RuntimeRevision}
  else
    Result := Build < {#RuntimeBuild};
end;

function MissingOrOlder(const Name: String): Boolean;
var
  Major, Minor, Revision, Build: Cardinal;
begin
  if not TheVersionOf(Name, Major, Minor, Revision, Build) then
    Result := True
  else
    Result := OlderThanNeeded(Major, Minor, Revision, Build);
end;

function TheRuntimeIsMissingOrOlder: Boolean;
begin
  Result := MissingOrOlder('msvcp140.dll') or MissingOrOlder('vcruntime140.dll')
            or MissingOrOlder('vcruntime140_1.dll');
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Installer: String;
  Ran: Boolean;
  ExitCode: Integer;
begin
  if CurStep <> ssPostInstall then
    exit;
  if not TheRuntimeIsMissingOrOlder then
  begin
    Log('The C++ runtime on this machine is {#RuntimeVersion} or newer: nothing to install.');
    exit;
  end;

  Log('The C++ runtime on this machine is missing or older than {#RuntimeVersion}: installing it.');
  WizardForm.StatusLabel.Caption := 'Installing Microsoft''s C++ runtime...';
  ExtractTemporaryFile('vc_redist.x64.exe');
  Installer := ExpandConstant('{tmp}\vc_redist.x64.exe');

  // The runtime belongs to the whole machine, so its installer needs an administrator. A setup for all users
  // already is one; a setup for just this person asks Windows for it, once.
  if IsAdmin then
    Ran := Exec(Installer, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ExitCode)
  else
    Ran := ShellExec('runas', Installer, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ExitCode);
  Log(Format('The C++ runtime installer ran: %d, with %d.', [Ord(Ran), ExitCode]));
  if Ran and ((ExitCode = 3010) or (ExitCode = 1641)) then
  begin
    Log('The C++ runtime is installed and takes its place when Windows restarts.');
    ARestartIsNeeded := True;
    exit;
  end;

  // **What counts is what the machine holds afterwards**, not what the installer answered: the libraries are
  // looked at again, and a person is never left with a program that silently crashes.
  if TheRuntimeIsMissingOrOlder then
  begin
    Log('The C++ runtime is still missing or older after its installer ran.');
    if not WizardSilent then
      MsgBox('Microsoft''s C++ runtime could not be installed, and Chrono Viewer needs it to start.' + #13#10#13#10
             + 'Install the "Microsoft Visual C++ Redistributable" (x64) from Microsoft, then start Chrono Viewer.',
             mbError, MB_OK);
  end;
end;
