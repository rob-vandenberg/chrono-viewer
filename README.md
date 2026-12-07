# Chrono Viewer

Chrono Viewer is a picture viewer for Linux and Windows. Open a picture or a folder, zoom and pan, go through the
folder with the arrow keys, watch it full screen or as a slideshow, and see the whole folder as a grid of thumbnails.

**And one thing no other viewer does: open a thumbnail sheet of a video, double-click one of its thumbnails, and the
video starts playing at exactly the moment that thumbnail was taken from.**

It runs in a dark or a light theme, and scales from 50% to 400%.

![The main window with a picture (dark theme)](images/readme/main-window-dark.png)

*The main window, dark theme. All pictures in these screenshots are made up.*

![The main window with a picture (light theme)](images/readme/main-window-light.png)

*The same window in the light theme.*

![Thumbnails (dark theme)](images/readme/thumbnails-dark.png)

*Thumbnails: the whole folder as a grid, dark theme.*

![Thumbnails (light theme)](images/readme/thumbnails-light.png)

*Thumbnails in the light theme.*

## What it does

1. **Opens what people keep pictures in:** JPEG, PNG, BMP, GIF, TIFF, WebP, SVG, ICO, HEIF, AVIF and JPEG XL, and the
   ones other viewers refuse: Photoshop, GIMP, Krita, OpenRaster, EXR, DDS, QOI and more. `chrono-viewer
   --which-can-be-read` lists what your copy opens.
2. **Goes through a folder:** next and previous with the arrow keys, the mouse wheel, the back and forward buttons
   of a mouse, or a click on the left or right edge of the picture; ten at a time, the first and the last, and Go to
   a number. The pictures either side are read before you ask for them. A folder can be opened with all its
   sub-folders, and is sorted by name, date modified, type, size or dimensions.
3. **Zoom, pan and turn:** fit to the window, actual size, zoom around the pointer from 1% to 1600%, pan by dragging,
   and turn a quarter at a time. A turned JPEG is saved without loss.
4. **Full screen** with F11 or a double-click, the picture on black, every key still working.
5. **Thumbnails:** the whole folder as Large, Medium or Small icons, or Details with sortable columns. A strip of
   thumbnails under the picture (T) shows where you are in the folder.
6. **Slideshow:** Space starts and pauses it. Twelve transitions, the time per slide, and four ways to fill the
   screen. The countdown, the file name and the picture's details can stand over the picture, each in a place,
   typeface and color of your own.
7. **Starts the video of a thumbnail sheet:** a sheet made by Chrono Thumbnails, or by another sheet maker that
   stores the same data, carries the video's name and the moment of every thumbnail behind the picture. A
   double-click on a thumbnail starts your video player at that moment; Ctrl+Enter plays the video from its start.
8. **Every key is yours:** a key, or several, for every command, on Settings > Keyboard shortcuts.
9. **Updates itself:** it finds a newer version on GitHub, downloads it, checks it against GitHub's SHA-256
   fingerprint and installs it, after you agree.

## Settings

Edit > Preferences... (Ctrl+Shift+P) has these pages:

1. **General:** language, theme (Light, Dark or Follow the system), UI scaling from 50% to 400%, what a picture
   opens at, how often to check for updates (Daily, Weekly, Monthly or Never), the navigation arrows, looping at the
   end of the folder, what the mouse wheel does, and how many pictures File > Recent keeps.
2. **Thumbnails:** how the thumbnails are shown, and the size of their cache.
3. **Slideshow:** the time per slide, looping, the transitions, the background color and how a picture fills the
   screen, and the texts over the picture.
4. **Videos:** which video player starts a video, and the command line it gets, for each player.
5. **Keyboard shortcuts:** a key, or several, for every command.
6. **File types** (Windows): make Chrono Viewer the program that opens your pictures.

![Settings, General (light theme)](images/readme/settings-light.png)

*Settings > General, light theme.*

![Settings, General (dark theme)](images/readme/settings-dark.png)

*Settings > General, dark theme.*

## Installing

Download the package for your system from the
[releases page](https://github.com/rob-vandenberg/chrono-viewer/releases):

| System | Package |
|---|---|
| Debian, Ubuntu, Linux Mint and others | `chrono-viewer-<version>-amd64.deb` |
| Fedora, openSUSE and others | `chrono-viewer-<version>-x86_64.rpm` |
| Windows 10 and 11, 64-bit | `chrono-viewer-<version>-setup.exe` |

Open the package with your software installer, or install it from a terminal, for example:

```bash
sudo apt install ./chrono-viewer-1.2.68-amd64.deb
```

The package brings everything the program needs, Qt included: Ubuntu 22.04 and newer, Debian 12 and newer, Fedora 43,
openSUSE Leap 16, or anything of that age or later. The Windows setup puts Chrono Viewer in Open with and Default apps
for its picture types.

## Updates

Chrono Viewer looks for a newer version on GitHub by itself, as often as Settings > General says (daily at first), and
whenever you click **Check for update** in the About box (Help > About Chrono Viewer, or F1).

1. **Download** saves the new package in your Downloads folder, shows its progress and can be stopped. The file is
   checked against GitHub's SHA-256 fingerprint; a file that does not match is thrown away.
2. **Install** hands the package to your system's software installer, which asks for your password. On Windows the
   program closes and the setup runs.
3. **Restart** closes the program and starts the new version. **Close** closes only the window; the new version runs
   the next time you start the program.
4. **Skip this update** stops the automatic check from offering this version again.

The requests to GitHub carry only the program's name and version. It is the only thing the program ever sends over
the network, and Never turns the automatic check off. A copy that was not installed from a package cannot update
itself, and says so.

![The About box (dark theme)](images/readme/about-dark.png)

*The About box, dark theme.*

![The About box (light theme)](images/readme/about-light.png)

*The About box, light theme.*

## Building from source

You need a C++20 compiler, CMake 3.21 or newer, Qt 6.8 or newer (Core, Gui, Widgets, Network, Concurrent, DBus on
Linux, and Test for the tests), zlib, the JPEG library (libjpeg-turbo) and, for the extra formats, KDE's image
format plugins (KImageFormats).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
cd build && ctest
```

The program is `build/chrono-viewer`.

## Licence

Copyright © 2026 Rob Vandenberg.

Chrono Viewer is free software under the
[GNU Affero General Public License, version 3](LICENSE).
