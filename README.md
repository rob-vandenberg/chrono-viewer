# Chrono Viewer

A picture viewer for Linux and Windows, in C++ with Qt 6. Quick, quiet and small: open a picture, zoom and pan, go
through a folder with the arrow keys, full screen, and the whole folder as a grid of thumbnails.

**And one thing no other viewer does: open a thumbnail sheet of a video, double-click one of the thumbnails, and the
video starts playing at exactly the moment that thumbnail was taken from.**

A thumbnail sheet is one picture holding many frames of a video, with the moment under each frame. Behind the end of
the picture, where no viewer reads, such a sheet can carry a block of data naming the video and, for every thumbnail,
its place in the picture and its moment in the video. Chrono Viewer reads that block when you double-click, works out
which thumbnail you clicked, and starts your video player there.

## What it deliberately does not do

It opens what people actually keep pictures in — JPEG, PNG, BMP, GIF, TIFF, WebP, SVG, ICO, HEIF, AVIF, JPEG XL —
and the ones other viewers refuse: **Photoshop**, GIMP, EXR, DDS, QOI and more. Not Illustrator or PDF, which need a
PDF engine, and not camera RAW.

No editing and no saving. No slideshow, no batch processing, no plugins, no metadata panels. It never writes to,
moves, renames or deletes a picture.

The only thing it ever sends over the network is a question to GitHub, asking whether a newer version of itself has
been released — daily, weekly, monthly or never, as you choose, and never telling it anything about you or your
machine. Set it to never and the program asks nothing of its own accord; the button in the About box still asks when
you press it, because then it is you asking.

## State

**Not released.** The requirements are written and nothing is built yet.

## Running it

It needs no Qt installed and nothing else prepared: the packages carry Qt with them. Ubuntu 22.04 and newer, Debian
12 and newer, Fedora 43, openSUSE Leap 16, or anything of that age or later; Windows 10 and 11, 64-bit.

## Building

The program needs Qt 6.8 or newer, CMake 3.21 or newer, a C++20 compiler and zlib. A **release** is built inside a
container from Ubuntu 22.04, with Qt installed into it, so that one package runs on systems of many ages: that needs
`podman` and nothing else. Build instructions follow with the first version.

## Licence

AGPL-3.0-only. See [LICENSE](LICENSE).

Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
