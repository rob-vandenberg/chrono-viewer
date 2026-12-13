# Chrono Viewer: what the program must do

Version of this document: 1, 15 November 2026. Written by the coder, approved by the owner, Rob Vandenberg.

This document is the whole brief. A chat that builds Chrono Viewer is given three things and needs nothing else: this
document, the four source files and their tests that chapter 12.5 describes — the owner hands them over — and his
private document D-001, which
describes a data format in words and is not anybody's code. Beyond those, the Qt documentation. This document says
**what the program does**, never how it is built inside. How it is built is the builder's to choose — with one
exception, chapter 17: **how a release is packaged is settled here**, because it decides which machines the program
will run on at all, and that is not a detail of the code.

---

## 0. Read this first: the clean room

Chrono Viewer replaces a working program that was made by copying an existing open-source viewer and renaming it.
That copy carries another project's copyright in every file. **Chrono Viewer is to be the owner's own code**, under
his own licence, with nobody else's copyright in it.

0.1 **No file of another project is copied into this one**, not a file, not a function, not a class layout, not a
sequence of steps translated line by line. Ideas, behaviour and user conventions are free; expression is not.

0.2 The builder writes from this document and from the Qt documentation, and **does not open another project's
source at all** — another project meaning anybody else's. **The owner's own programs are not that**: his other
chrono programs may be read and copied from, and the release scripts of 17.1.1 are meant to be. `HANDOVER.md` says
where they are. What is forbidden is the code of the viewer this project replaces, and of any program not his. Where this document leaves something unclear, the builder asks the owner, who answers in words.
Reading their code to settle a question is not allowed, however innocent the question.

0.3 Two classes are carried over, and only two: four source files and their tests. They are the owner's own code,
written for the previous project from the owner's own Python program, and he owns them outright (chapter 12.5).

0.4 The program the old project was built from gets its credit on the website, in the owner's own words. **Not in
the source, not in the About box, not in this document.** That is a courtesy, not an obligation, and it is the
owner's to write.

0.5 **This document is a brief, not a contract.** Once there is code, some of it will turn out to be wrong, or
impossible, or worse for the person using the program than it looked on paper. When that happens the builder
**comes back to the owner and says so**, and does not quietly build something else instead. A requirement the owner
has not changed stands, however awkward it is to build.

0.6 **Nothing in these documents overrules the owner.** He decides what is built and when. A coder may say what a
thing would cost, what it would break and how long it would take — and should, plainly — but never that it is **not
allowed**. Every "not in this version" in chapter 2 is a note about today, not a bar; so is every decision in
chapter 19. If the owner asks for a thing this document says the program does not have, the answer is what it takes,
and then the document changes.

0.7 **The owner's application requirements** (`application-requirements.md`, the requirements of every Chrono
program) **win over this document and over the code** where they differ, by the owner's word of 13 December 2026.
Since version 2.0.74 the theme, the UI scaling, the fonts, the icons on buttons, the message boxes, the Settings
window, the language, the updates, the restart, the factory reset, the About box and the writing of file sizes follow
them, and the sections below say so. **His other chrono programs' scaling and theme code is copied as a whole**
(the owner, 13 December 2026, D-038): the files that do it are copied from Chrono IP Scanner, as that document asks
every program to do, and are not written again here.

---

## 1. What the program is

1.1 **Chrono Viewer is a picture viewer for Linux and Windows, and it is judged as one.** Opening a picture, looking
at it, zooming, going to the next one, full screen, seeing a folder as thumbnails: that is what the person does with
it all day, and it is held to the standard of the viewers they already use.

1.2 **On top of that it does what no other viewer does**: a thumbnail sheet of a video is shown, you double-click one
of the thumbnails, and the video starts playing at exactly the moment that thumbnail was taken from.

1.3 **Neither half is an afterthought.** The everyday viewing is not a frame built around the double-click, and the
double-click is not a feature bolted to a toy viewer. A program that does the trick beautifully and is tiresome to
look at pictures with has failed, and so has one that views pictures nicely and fumbles the video.

1.3.1 Chapter 2 says what this viewer deliberately does **not** have, and it is a short viewer by choice: no editing
beyond saving a turn (7.12),
no batch work, no panels of metadata. That is about **which features exist**. It says nothing about how
well the ones that do exist must work, and it is never a reason to build the viewing part thinly. Every requirement
in chapters 4 to 11 is there because an ordinary picture viewer is expected to get that right.

1.4 Three rules stand above every other line in this document:

1.4.1 **Never break on a picture.** A picture is input from anywhere: it may be truncated, damaged, enormous, or
built on purpose to hurt a program that reads it. Any such picture fails by itself and is reported; the program
stays up and keeps working.

1.4.2 **Never make the person wait.** Showing a picture never waits for anything that is not the picture: not for
the folder to be read, not for thumbnails, not for the data behind a sheet. The one case where something must come
first is a **folder** given instead of a picture, since until it is read there is no picture to show (5.2); even
then the window is up while it happens.

1.4.3 **An action does what it says and nothing more.** The person judges the program by what the screen does at the
moment they act. **One action, and only one, changes a picture**: saving a turn, which the person asks for every
time (2.2.1, 7.12). Everything else leaves every picture exactly as it found it. The program's own files — its
settings, its thumbnail cache, and the one temporary file a save makes and puts in place — are its own business and
are not pictures.

1.5 Name: **Chrono Viewer**. Identifier and folder: `chrono-viewer`. One word where a name must be one word:
`chrono_viewer`. It belongs to the owner's family of chrono programs, which means two things and no more: the
installer has their flow (17.2), and the icon is theirs to give (17.0). Everything else about how it looks is what
Qt gives it on that machine (chapter 6.7).

1.6 Copyright Rob Vandenberg <RobVandenberg64@gmail.com>. Licence **AGPL-3.0-only**, the same header in every source
file, the full licence text in `LICENSE`.

---

## 2. What the first version does not have

**This chapter is scope, not law.** The program is narrow on purpose, so that what it does have is finished and
good rather than broad and thin; none of these is a thing that may never exist. **The owner adds any of them
whenever he wants, and a later version may have several.** What this chapter forbids is the builder adding one
unasked, because it seems natural or because other viewers have it.

2.0 Three of the lines below are of a different kind, and they say so where they stand: they are there to protect
the person using the program or the owner's own work, and they hold whatever else is added — nothing is fetched to
draw with (2.1), nothing is asked at the first start (2.13), and no version writes to a picture file except where
the person asks it to (2.2).

2.1 No synchronising between machines, no telemetry, no bug reports, nothing fetched to draw or show with, nothing
listening for anybody else. **The program makes exactly two connections, both named in this document, and no
others:**

2.1.1 the **named local connection** of 5.6.1, which hands a picture to a copy of itself that is already running. No
other machine can reach it and it carries nothing but "here is a picture, come to the front";

2.1.2 the **check for a newer version** (16.8), which the person can turn off altogether and which never sends
anything about them or their machine.

2.1.3 With the check set to Never, **the program by itself never leaves the machine**, and one with no network
behaves exactly like one with. The one exception is the person pressing Check for Update in the About box
(16.8.3), which is them asking, not the program deciding.

2.2 **No editing in this version** — no crop, no resize, no colour adjustment, no "save as", no converting — and
**no deleting, moving or renaming of a picture**, which the owner may ask for later and has not.

2.2.1 There is **one** thing this program writes to a picture, and the person asks for it every time: **saving a
turn** (7.12). Nothing else writes to a picture file, nothing writes one the person did not ask about, and nothing
is ever written behind their back. That line holds for every version there will ever be: **this program never
changes a picture unless the person said so, about that picture, that moment.**

2.3 ~~No slideshow, no automatic advancing, no timer in this version.~~ **Withdrawn by the owner on 19 November
2026**: there is a slideshow (10.7).

2.4 No batch processing in this version.

2.5 No plugins. None has been thought of, and new features are expected to go into the program's own code; if one
is ever wanted, that is the owner's to ask for like anything else.

2.6 No tabs and no two pictures in one window in this version.

2.7 No frameless or always-on-top window in this version, no transparency, no opacity keys.

2.8 No metadata panel in this version: no EXIF table, no histogram, no comment editor, no star rating, no colour
picker. **The owner expects to want the EXIF table soon**, probably once the first version is in use, so nothing in
the program should be built in a way that makes it awkward to add. **The slideshow shows a line of camera details
over the picture** (10.7.8), by the owner's word of 19 November 2026; that is a line of text and not the table.

2.9 No printing in this version.

2.10 No archives in this version: a picture inside a `.zip` is not opened.

2.11 **No `.ai` and no PDF** (4.1.3): reading those means a PDF engine, which is a different kind of program
altogether. **No camera RAW** either, until a reader for it comes with Qt or with the KDE set, because it needs a
library of its own and the kind of handling — white balance, curves — that belongs in a photo editor. Everything
else the readers we ship can open, opens: Photoshop files included (4.1.0.4).

2.12 **US English, UK English and Dutch, and a language setting**, by the owner's word of 17 November 2026 and,
for the rest, of 18 November 2026: **Language** is the very first field of the General page (13.3), and lists every
language built into the program — English (United Kingdom), English (United States) and Nederlands, for now. **US
English is the primary language**: the program is written and developed in it, and every other language, UK English
among them, is a translation of it (16.7.8). **Every string the person can see is written so that translating it later needs no
change to the code** (16.7). The owner intends to translate it one day; what that costs now is a habit, and what it
would cost later is a sweep through every file.

2.13 No welcome dialog and no first-start questions of any kind. The first start of a freshly installed program shows
a picture, or an empty window, and nothing else (chapter 5.5).

---

## 3. What it is built with

3.1 **C++20**, **Qt 6.8 or newer**, **CMake 3.21 or newer**. Why 6.8 and not less: 19.9.

3.1.1 **The Qt a release is built against is one we install ourselves, never the machine's own** (17.1.1). So the Qt
version is ours to choose and does not depend on what any distribution carries, and the compiler is ours too: the
Linux builder image carries **g++ 12 or newer**, installed into it, because the g++ its own system brings is older
than the whole of C++20.

3.2 **Four dependencies, and no more: Qt, zlib, the KDE set of image readers** (4.1.0.4) **and the JPEG library**
(3.2.1.1). No OpenCV, no
exiv2, no libraw, no QuaZip, no single-application helper, no third-party widget library. If something seems to need
another library, that is a question for the owner, not a decision for the builder.

3.2.0 The KDE set is there to open the files other viewers refuse — Photoshop, GIMP, and the rest of 4.1.0.4. It is
built into the Linux builder image and against the same Qt on Windows, it ships beside the program like Qt's own
readers, and its notice goes in the licences folder (16.4). Nothing else in the program may use it: it is readers
and nothing more.

3.2.1 zlib is there because the data behind a sheet is packed, and the carried-over reader (12.5) unpacks it. Its
licence asks for nothing but its notice, and Qt's own packed-data call cannot read this packing. Nothing else in the
program may use it.

3.2.1.1 **The JPEG library is there for one thing: turning a JPEG without loss** (7.12.6). Qt's own reader can
decode a JPEG and encode one, but not move its blocks about, which is what an exact turn is. It is the same library
Qt itself uses underneath, taken directly; on Linux it comes from the builder image, on Windows it is built with the
rest. Nothing else in the program may use it either: reading and drawing pictures is Qt's work.

3.2.1.2 **What the KDE readers themselves need counts as part of them** (4.1.0.4.1), and nothing of it may be used
by this program for anything else. What is fetched for the Windows build is kept in the project with its version
written down, exactly as zlib's source is (3.2.2.1), so that a release can be built again years later.

3.2.2 **zlib** on Linux is the one the builder image has, old and everywhere, so the packages may simply say they
need it. On Windows there is no such thing, so it is **built from its own source into the program** by the build
script. Its notice ships in the licences folder either way (16.4).

3.2.2.0 **The same holds for the JPEG library and for the KDE readers on Windows**: their source is fetched once by
hand, kept in the project in a folder of its own with the version written down, and built with the program, exactly
as 3.2.2.1 describes for zlib. On Linux all three come from the builder image.

3.2.2.1 **The builder fetches that source once, by hand, before the first Windows build**, from zlib's own home, and
puts it in a folder of its own in the project together with a note of the exact version taken and the day it was
taken. **A Windows build never downloads zlib**: it works on a machine with no network, and that part of a
release can be built again years later from what is in the project. The builder tells the owner which version went
in.

3.2.2.2 The Linux builder image is the other way round and cannot be otherwise: making it fetches Ubuntu's packages
and Qt once, from the network (17.1.1). What it fetched is then kept, so later builds need nothing, and the versions
it fetched are written in its recipe rather than left to chance. If one of those downloads ever goes away, the image
can still be remade from a copy that was kept — and the builder says so to the owner rather than quietly taking a
newer Qt.

3.3 Qt is linked **dynamically**, so that Qt's own LGPL terms are met by shipping its notices and leaving its
libraries replaceable. **Every package carries Qt's libraries beside the program**, found there and not on the
machine, and Qt's licence texts and notices ship with every package (chapter 16.4). That is what lets one package
run on systems of many ages (17.1.1).

3.4 Qt modules used: Core, Gui, Widgets, Concurrent, Svg (for 4.2.2), **Network** — for the named local connection of 5.6.1, which is where Qt keeps that class,
and for the check of 16.8, and nothing else (2.1) — and the image format plugins Qt itself installs. The tests also use Qt Test, which ships with Qt and goes
nowhere near a release. Nothing else.

3.4.1 A release carries more than those modules, and leaving any of it out means a program that will not start or
one that cannot open what it promised: **every image reader of 4.1.0**, Qt's own and the KDE set alike;
**Qt's platform plugins** (the one for X11 and the one for Wayland, since 3.6.1 names both), **its platform-theme
plugins**, without which it cannot ask the machine whether it is set to dark or light, which Follow the system needs
(6.7.3), **its image format plugins** for
every format of 4.2, **the plugin a secure connection needs** for the check of 16.8, and whatever those themselves
need. What is actually shipped is checked, not assumed (17.1.3).

3.5 The whole program is one executable. No separate library of its own, and no helper program of our own making.

3.5.1 It starts another program in exactly seven cases, all of them in this document: the browser, to open the page
of the release notes or of the repository when the person clicks the link (16.5, 16.8.5); the update, on Windows the
setup and on Linux the new version after Restart (16.8.7); on Linux, `rpm`, asked whether this copy came from the
`.rpm` (16.8.4); the video player (12.7); the
machine's own small command that answers which program opens a video (12.7.2); the desktop's own Open with dialog,
for a kind of video this machine says nothing about at all (12.8.2.1) — Explorer's own on Windows, and on Linux no
program at all but a question asked of the desktop itself; and the file manager, to show a picture in its folder
(6.5.9.1). **A video is never handed to the system to open** (12.7.1), with the single exception of 12.7.1.1, where
there is no program for us to start and the desktop opens that one video itself. Nothing else is ever started.

3.5.1.1 Something from outside reaches three of them — the video's path to the player, the picture's path to the file
manager, and to the browser an address of this program's own repository (16.8.4.3) — and each is given **as one whole word,
to the program itself**, never written into a line that a shell or anything else takes apart (12.7.3.4,
12.10). That is the rule those paragraphs exist to keep.

3.6 It builds and runs on:

3.6.1 Linux, X11 and Wayland. Because the release is built on an old system and carries its own Qt (17.1.1), what a
machine needs is old too: **Ubuntu 22.04 and newer, Debian 12 and newer, Fedora 43, openSUSE Leap 16, and anything
of that age or later** — and each of those four is actually tried, in a bare container, before a release counts
(17.1.3). The machine's own Qt is never used; what the packages do ask of it is in 17.1.2.
What the machine the program is **built** on carries does not matter either, since the build happens inside the
image of 17.1.1.

3.6.2 Windows 10 and 11, 64-bit, built with Microsoft's own compiler, against a Qt installed on that machine.

3.7 It builds with no warnings at the compiler's normal warning level on both machines, and on Linux it is clean
under the address sanitiser on the tests of chapter 18. That check runs against the same Qt the release is built
against, inside the builder image, which therefore also carries what the sanitiser needs.

---

## 4. Which files it opens

4.1 **The program opens whatever the readers it ships with can read.** It asks Qt at start-up which formats those
are, and that is the list — so it is always what is really there, on that machine, in that version. We decide what
ships (17.1.1.5), so it is the same everywhere: a picture that opens on the owner's Linux machine opens on his
Windows one.

4.1.0 **What ships**, and therefore what opens:

4.1.0.1 what Qt itself brings: **JPEG, PNG, BMP, GIF, ICO, PBM, PGM, PPM, XBM, XPM**;

4.1.0.2 Qt's extra set, which is shipped with it: **TIFF, WebP, TGA, ICNS, WBMP**, and **HEIF, AVIF and JPEG XL**
where the Qt we install has them;

4.1.0.3 Qt's drawing module: **SVG** (4.2.2);

4.1.0.4 the KDE set of readers, built into the builder image and shipped beside the others: **PSD** (Photoshop),
**XCF** (GIMP), **DDS**, **QOI**, **PCX**, **RAS**, and — where what they themselves need can be built — **EXR**,
**KRA** and **ORA**. It is what makes this viewer open the files other viewers refuse.

4.1.0.4.1 **What that set needs in order to exist counts as part of it** (3.2.1.2): its own build helpers, and the
libraries behind the few readers that have one. They are built in the builder image on Linux and with the program on
Windows, and they are nobody's business but those readers'.

4.1.0.4.2 **A reader whose own needs cannot be met on a machine is simply not shipped there**, and the program then
does not offer that format at all (4.1): it never offers what it cannot open. The formats of 4.2 are the ones that
must be there on both systems whatever happens — PSD among them, which needs nothing of its own. If one of the
three that do cannot be built on Windows, **the builder says so to the owner** rather than quietly shipping a
Windows version that opens less than the Linux one.

4.1.0.5 **What actually shipped is listed by `chrono-viewer --which-can-be-read`**, because the list depends on
how that release was built. The About box no longer shows it (16.5, the owner's word of 7 December 2026).

4.1.1 **Capitals in an ending never matter**, anywhere in this document: `IMG_0001.JPG` straight off a camera is a
picture like any other, and a folder of them is not an empty folder.

4.1.2 Only a **plain file** is ever listed or opened. Anything else that happens to carry a picture's ending — a
folder, a pipe, a device, a link to one of those — is not listed and not opened, because reading one of those can
hold a thread for ever (14.9).

4.1.3 **What is never opened**, whatever anybody installs: `.ai` and `.pdf`, because an Illustrator file is a PDF
inside and reading one means a PDF engine, which is a different kind of program altogether; and camera RAW, unless
a reader for it ever comes with Qt or with the KDE set, since it needs a library of its own and a kind of handling
(white balance, curves) that belongs to a photo editor.

4.2 **These must open on any machine**, because they are what people keep pictures in and what thumbnail sheets are
made of: `.jpg`, `.jpeg`, `.jpe`, `.jfif`, `.png`, `.bmp`, `.gif`, `.tif`, `.tiff`, `.webp`, `.ico`, `.pbm`,
`.pgm`, `.ppm`, `.svg`, `.psd`. A release where one of those does not open is a release with something missing
(17.1.3.2.3). Thumbnail sheets are `.jpg`, `.png`, `.bmp` or `.tiff`.

4.2.0 **The safety does not come from the list.** A wide list costs nothing, because every picture of every format
goes through the same gate: **a reader that cannot say how large the picture is before decoding it has its picture
refused** (14.3.1.2), and what it may take is capped whatever it says (14.3.1). So adding a reader never widens what
this program will swallow: it can only add pictures that answer that first question honestly.

4.2.0.1 Which readers those are is a thing to find out, not to assume: the first build tries one picture of every
format that shipped (18.4.1), and a format whose reader cannot answer is listed in the About box as one this copy
does not open (4.1.0.5), and the owner is told. The oldest and simplest formats are the likely ones.

4.2.1 A file that holds more than one picture shows one of them and says nothing about the others: an `.ico` shows
its largest, a multi-page `.tif` shows its first page.

4.2.2 An `.svg` is drawn at the size it names for itself, and that size counts as its size in pixels everywhere in
this document: in the title bar, in the status bar, and for 100%. It is drawn again at each new zoom, so that it
stays sharp instead of being blown up as a picture would be, and it is never animated.

4.2.2.1 A drawing that names no size for itself, or a size in hundredths, or a size of nothing at all, is taken to
be **1000 × 1000**, and that is then its size everywhere.

4.2.2.2 An `.svg` is hostile input like any other, and four rules hold:

4.2.2.2.1 the file itself is not read at all beyond **16 MB**: a drawing is text, and a drawing larger than that is
not a drawing anybody made to be looked at;

4.2.2.2.2 the room the picture would take **at the zoom being asked for** is checked against 14.3.1 before anything
is drawn, and a zoom beyond that is refused with the message of 14.3;

4.2.2.2.3 **nothing a drawing points at is ever fetched**: a drawing that names a picture, a font or a style
somewhere else is drawn without it. A file on this machine is not read for it and the network is never touched
(2.1);

4.2.2.2.4 drawing happens away from the window's thread, and when the person zooms faster than it can draw, only
the last zoom is drawn: the ones passed over are dropped before they start.

4.3 Thumbnail sheets are ordinary `.jpg`, `.png`, `.bmp` or `.tiff` files. Nothing about opening them differs from
any other picture (chapter 12).

4.4 A file whose name ends in one of those endings but whose content is not a picture is a damaged picture
(chapter 14.2), never a crash.

4.5 A file whose name says nothing useful but whose **content is a format the shipped readers can read** (4.1) is
opened anyway when the person opens it by name — a JPEG called `holiday.dat`. A content that is not one of them is not opened, whatever
it is (4.1). Such a file is it is **not** listed when a folder is read (chapter 8.3), because reading every file in a folder to find out
would break rule 1.4.2.

4.5.1 Such a picture stands in the folder exactly as a deleted one does (8.7.1): the program keeps **the place it
would have in the order being used** (8.2), so next and previous go to the pictures either side of it, and the
status bar shows no number for it (6.3.2). Nothing about it is a dead end.

4.6 Animated `.gif` and animated `.webp` play by themselves, looping, from the moment they are shown. There are no
play or pause controls. Navigating away stops them. (Settled, and why: 19.4.)

4.6.1 The frames are decoded **away from the window's thread**, like every other picture, and the check of 14.3.1 is
made for a frame as it is for a picture.

4.6.2 A frame that says it should be shown for less than **20 milliseconds** is shown for a tenth of a second
instead. Without that, a picture of thousands of frames each claiming no delay would hold the window for ever. This
is what every browser does, and for the same reason.

4.7 A picture with an EXIF orientation is shown the right way up. **While browsing, that orientation is the only
piece of metadata the program reads**, through Qt's own reader and not by picking the file apart. **The slideshow
is the exception**: while it shows the picture details (10.7.8), it reads them with a reader of its own, away from
the window's thread, and only then. Saving a turn is
the one place the program goes into the file itself, for two things and no others: setting that orientation upright
and dropping the small copy of the picture the file may carry (7.12.6.3).

---

## 5. Starting the program

5.1 Started with the full path of a picture: that picture is shown, and its folder becomes the folder being browsed
(chapter 8).

5.2 Started with the path of a folder: the first picture of that folder, in the order of chapter 8.2, is shown. Here
alone the folder must be read before any picture can be, since nothing else says which picture is meant; the window
is up while that happens, with the line of 8.4.

5.2.1 A folder holding no picture at all: the window is empty and the status bar says `No pictures in that folder`,
naming it. The same for a folder chosen with Open folder…, or dropped on the window.

5.3 Started with several paths: the first one is shown, **and the status bar says how many others were left**
("Opened the first picture. Files not opened: 4"). A program that silently drops four of five files would be
lying about what it did (1.4.3).

5.4 Started with a path that does not exist, or that is not a picture: the window opens empty and the status bar says
which path it was and what was wrong with it.

5.5 Started with nothing: an empty window with the program's name, and one line in the middle saying how to open a
picture ("Open a picture with Ctrl+O, or drop one here"). No dialog opens by itself, ever.

5.6 **One running program, one window.** A second start looks for a copy of itself already running for this person;
finding one, it **hands over whatever it was asked to open, brings that window to the front, and ends itself**.
Opening five pictures one after another from the file manager therefore leaves one window showing the last of them,
not five windows. (Settled, and why: 19.1.)

5.6.1 It does this with Qt's own means — a named local connection — and no other library (3.2). Nothing goes over a
network, and nothing of it is visible to any other person on the machine.

5.6.2 **A copy that cannot be reached is not a copy.** If something is left behind by a program that died — a
connection nobody answers — the new start takes it over and becomes the running one, rather than waiting or refusing
to start.

5.6.2.1 **What the running program does with what it is handed:**

5.6.2.1.1 a picture, or a folder: it opens it, exactly as 5.1 and 5.2 say, and the folder view closes if it was
open, because the person asked to see a picture. Full screen stays as it was. A dialog that is open stays open, and
the picture is there behind it;

5.6.2.1.2 nothing at all, which is someone starting the program again from its icon: it opens nothing and changes
nothing; it only brings the window forward;

5.6.2.1.3 a path that is not there, or not a picture: the window comes forward and the status bar says so, as 5.4
says, and what was being shown stays;

5.6.2.1.4 several paths: the first picture, and the status bar says how many were left (5.3). The running program
says it, since it is the one with a status bar.

5.6.2.2 **Bringing the window forward** means: un-minimised if it was minimised, raised, and given the keyboard.
Some systems do not let a program raise its own window — Wayland is one — and there it does what it can and the
window is marked as wanting attention instead. That is the system's choice, not a fault of ours (6.6.2).

5.6.2.3 **Two starts at the same instant** may each find no running copy; one of them wins the connection and the
other then finds it and hands over. Neither may fail, and the person must not see an error from it.

5.6.2.4 **The tests do not get in each other's way**: a test that starts the program gives it a connection name of its
own, so two tests never find each other and no test can be disturbed by the program the owner happens to have open
(18.12).

5.6.3 The start that becomes the running program brings its window up in the state it was last closed in (6.6). A
start that hands over makes no window at all.

5.7 A picture dropped on the window is opened, and its folder becomes the folder being browsed. A folder dropped on
the window behaves as 5.2. Several files dropped: the first picture among them is opened, and the status bar says
how many were left, exactly as in 5.3.

5.8 The program never asks at start-up whether it should be the default viewer, and **never registers itself
unasked**. The installer does it once (chapter 17), and afterwards only the person can, with the button of 13.6.
What it writes it writes for this person alone, never for the whole machine, so it never needs the rights of an
administrator.

5.9 **`--reset` causes Chrono Viewer to skip reading the settings file at startup.** Nothing more, nothing less.

5.9.1 The word is taken off the command line before anything else looks at what the program was given, so it is
never mistaken for the path of a picture. Everything else on the line is opened exactly as 5.1 to 5.4 say.

5.9.3 A start that hands over to a copy already running (5.6) resets nothing: that copy has its settings already,
and the word reaches no further than the program it was given to.

---

## 6. The window

6.1 The window holds, from top to bottom: a menu bar, the picture, the strip of thumbnails when it is showing
(9.10), and a status bar. Nothing else: no toolbar, no side panels, no docks. The folder view (9.1), when it is
open, stands in the place of the picture.

6.2 **The title bar reads `Chrono Viewer <version>` and nothing else**, for example `Chrono Viewer 1.0.13`, with a
picture open and without one alike. What picture it is and which of how many stand in the status bar (6.3), where
the picture's own things belong.

6.2.1 **The version is in the title so that a person can see at a glance which one they are running**, without
opening the About box. It is the version the program was built with and comes from the one place it is written
(CPP-2).

6.3 The status bar shows:

6.3.1 at the left, the full path of the picture,

6.3.2 in the middle, which picture of how many, as `12 of 318`. While the folder has not been read yet (8.4) there
is nothing there, and nothing either for a picture the folder does not list (8.7.1),

6.3.3 at the right, the picture's details, in this order: its size in pixels as `3840 × 2160`, its size on disk as
`2.4 MB`, and the zoom as a whole percentage,

6.3.4 the busy mark of 7.7 beside those details,

6.3.5 **a message stands in the details' place** (chapter 14.1), for its eight seconds, and the details come back
when it has gone. The right of the status bar is therefore never two things at once,

6.3.6 **at the far right, the mark of 12.11.2**, on a picture that carries a video and on no other. It is after
everything else, so nothing moves sideways when it appears.

6.4 The status bar is hidden and shown with **Ctrl+I**. Whether it is shown is remembered always, and is the
setting of 13.3; the setting about remembering the window (13.3) is about the window's place and size only.

6.5 The menus of this version hold this. Menus change with what the owner wants, and a later version may hold more;
what is forbidden is the builder adding an entry unasked (chapter 2's opening).

**The menu bar reads File, Edit, View, Go, Help, in that order**, whatever order the paragraphs below stand in —
the numbers below are only names, and they never change, because code and documents refer to them.

6.5.1 **File**: Open picture… (Ctrl+O), Open folder… (Ctrl+Shift+O), **Save the rotation (Ctrl+S)** (7.12),
Show in file manager (Ctrl+Shift+E), Recent
(a sub-menu of the recent pictures, as many as 13.3 says, with Clear at its end), Quit (Ctrl+Q).

6.5.1.1 **Every window that asks for a file or a folder is Qt's own**, on both systems, and never the one the
desktop would draw. A desktop's own picker is that desktop's window: it is drawn to the desktop's measurements
rather than this program's, nothing of ours can be put in it — the tick box of 8.1.1, for one — and it does not
come back where it was left. Ours do: they are in this program's theme, at this program's size, and each remembers
where it was left (6.6.1.1). They open at the folder of the picture on the screen, and with no picture open, at the
last folder the person picked — which is what a program started from the menu has to go on. **With no folder known
at all, they never open in the program's own folder** (the owner's words of 19 November 2026): on Windows they open in
the person's own Pictures folder, as Windows names it, and elsewhere in the home folder.

6.5.1.1.1 **Open folder and Open picture** (the owner's words of 17 November 2026):
1. Both get a default width of 880 pixels and a default height of 640 pixels.
2. The initial width of the left sidebar is 200 pixels on Windows and 160 pixels on Linux.
3. The Open folder dialog does not show the Size column. The Open file dialog does show the Size column.
4. All widths, heights, location, sidebar width, column widths and column visibilities are saved separately for
   the Open file and the Open folder dialogs. They are identical only after the first install or after a `--reset`,
   and only because both start from the same initial values; internally they are stored separately.
5. Both open with their file list in **Details** (the list with columns) by default, and after that each remembers
   the view it was last left in (the owner's words of 19 November 2026).

6.5.2 **View**: Zoom in (Plus), Zoom out (Minus), Actual size (Ctrl+1), Fit to window (Ctrl+2), Reset (Ctrl+0),
Turn right (R), Turn left (Shift+R), Full screen toggle (F11), Slideshow start/pause (Space), Slideshow stop (S), Thumbnail strip (T), Thumbnails (Shift+T), then the four
views — Large icons, Medium icons, Small icons, Details (9.0.1) — then Sort by: Name, Date modified, Type, Size,
Dimensions when that column is on (9.0.4), and Ascending or Descending (8.2); and Status bar (Ctrl+I).

6.5.3 **Go**: Next picture (Right), Previous picture (Left), First (Home), Last (End), Go to… (Ctrl+G).

6.5.4 **Edit**: Copy picture (Ctrl+C), Copy path (Ctrl+Shift+C), Preferences… (Ctrl+Shift+P); the window it opens is titled Settings.

6.5.5 **Help**: About Chrono Viewer (F1), and Keyboard shortcuts…, which opens the settings on the page where the
keys are set (13.5.5). Nothing else, and no address of any kind. There is no window that only shows the keys: the
page shows them and lets them be changed in the same place.

6.5.6 A menu entry shows the **first** key that action answers to; the others work but are not shown. The keys are
the person's to change (11.1), so a menu entry shows the key **as it is now**, and an action left with no keys
shows none (11.1.3).

6.5.7 **Every key of chapter 11 works in full screen, where the menu bar is hidden.** The menu bar is a way to
reach the actions, never the thing that owns them.

6.5.8 Nothing in a menu is ever greyed out without a reason the person can see: an action that cannot be done now is
greyed, and the status bar says why if they try the key instead.

6.5.9 What four of those entries mean exactly:

6.5.9.1 **Show in file manager** opens the picture's folder in the machine's own file manager, with the picture
picked out in it where the machine can do that — on Windows it can — and otherwise simply the folder, which is what
Linux gets without bringing in anything else. The path is given whole and absolute. **A file name is somebody else's
writing** (14.10): a name holding a space, a comma or a quote must open that same file's folder and nothing else, so
the builder checks by hand that such a name works, since the usual way of passing words to another program does not
get Windows' file manager right.

6.5.9.2 **Recent** lists the last pictures, as many of them as 13.3 says — ten to begin with — newest first, by
their whole path. A picture that is no longer there
is still listed; choosing it says so in the status bar and takes it off the list. Clear empties the list at once,
with no question.

6.5.9.3 **Copy picture** puts the picture on the clipboard as it stands: the right way up (4.7), **turned as the
person turned it** (7.10), at its own size, not as it is zoomed. What they see upright is what they paste. For an animated picture it is the frame on the screen; for an `.svg` it is the picture drawn at
its own size (4.2.2).

6.5.9.4 **Copy path** puts the whole path on the clipboard, written as this machine writes a path.

6.6 **The window comes back as it was left**: maximised or an ordinary window, and when ordinary, the same size and
the same place on the same monitor. A window whose remembered monitor is no longer there opens on the primary one,
at the same size, pulled inside its edges if it would hang off. A window that was left maximised comes back
maximised, and the size it had before being maximised is remembered too, so that un-maximising gives it back.

6.6.1 With nothing remembered — the first start ever, or the setting of 13.3 turned off — the window opens at
1200 × 800 **of the desktop's own pixels at a scale of 100%**, which is 2400 × 1600 at 200%, or at four fifths of
the monitor if that is smaller, in the middle of the monitor the mouse is on.

6.6.1.1 **What is remembered is in the desktop's own pixels, not ours**, so that changing the scale (6.9) does not
make the window come back the wrong size, and a window is always pulled inside the monitor's edges before it is
shown.

6.6.2 **Some systems do not let a program place its own windows**, and Wayland is one. There, the size and the
maximised state are remembered as above and the position is left to the system, which is right on such a machine and
is not a fault. The same holds for putting the window back after full screen (10.5).

6.7 **The person chooses the theme, and the program never chooses for them.** Three choices, in Settings > General
(13.3):

6.7.1 **Light**, always light, whatever the machine is set to.

6.7.2 **Dark**, always dark, whatever the machine is set to.

6.7.3 **Follow the system**, which is what a machine that has never run this program starts with: the program is
what the machine says it is set to, and **changes with it while running** — the machine goes dark in the evening and
so does this. On a machine that does not say which it is set to, this means light, and that is not a fault.

6.7.4 The choice is remembered (13.2).

6.7.4.1 The three choices are stored as `light`, `dark` and `system`, and **`--dark` or `--light` on the command
line** shows that theme for the run without changing the stored one. The colours are the table of 51 named colours
of the application requirements, the same in every Chrono program.

6.7.5 **A change takes effect at once**, like every setting (13.7.2): the main window, the settings window the person is standing in, and anything else of the program that is
on the screen change as the setting is changed. Nothing is restarted and nothing is reopened.

6.7.6 With **Follow the system** chosen, a machine that begins to say which it is set to, or that changes, is
followed from that moment, with no restart.

6.7.7 Underneath, it is **Qt's own style that can be coloured, on both systems** — not the one the system itself
draws with, which on Windows ignores colours given to it. The colours are built for light and for dark from Qt's
own, and the picture area (7.6) and the line of text over the picture (10.3.1) take their colours from the same
place as everything else. There are no stylesheets of our own to maintain and no further themes: three choices, no
more.

6.7.8 **The icons on buttons, in the message boxes and in the program's own windows are the program's own**, one set
drawn for the dark theme and one for the light (`art/icons-dark/`, `art/icons-light/`), and follow the program's
theme, never the desktop's. Windows draws no icons on buttons. **Every message box is the program's own**, laid out as
the application requirements say, in the theme and at the scale in use.

6.8 It is correct on a high-DPI screen and on a machine with two monitors of different scaling: no blurred icons, no
half-size window.

### 6.9 The size of the program's own words and controls

6.9.1 **The person sets how large the program draws itself**, with a slider on the General page (13.3): from **50%
to 200%**, **in steps of 5%, with a mark every 25% shown above the slider**, the percentage to its right; a value
between two steps goes to the nearer one. **100% is the program's own font, Noto Sans at 10 points**, carried inside
the program, the same on Linux and on Windows; the screen's own scaling comes on top of it and is never doubled.

6.9.2 **What scales**: the menus, the status bar, the line of text over the picture, the settings window, every
message box, the About box, every button and every word of the program, the names under
thumbnails, **the thumbnails in the strip and in the folder view**, and the rows and columns of Details. The
dialogs the system itself draws — Open picture, Open folder, Browse — are the system's and are drawn at its size,
not ours. **Everything scales, not only the words**, by the owner's word of 22 November 2026: the circles and boxes
of radio buttons and tick boxes, the padding of buttons, dropdowns and number boxes, the slider, the scroll bars,
and the spacing and margins between controls, so that **whatever fits at 100% fits at every scale**. **It scales
like a photocopier set to that percentage**, by the owner's word of 22 November 2026: every control keeps its shape,
as wide as it is tall in the same measure, the arrow of a dropdown and the buttons of a number box included, and it
takes effect at once, without a restart. The title bar
and border of a window are the desktop's and do not scale; the first size of the settings window (13.1.4) scales
the inside of the window alone.

6.9.3 **What never scales: the picture.** Nor what 100% zoom means (7.2.1), nor where a thumbnail of a sheet
stands (12.4.1). If the picture scaled, "actual size" would stop being true and a double-click would land somewhere
other than where the person clicked.

6.9.3.1 A larger scale does make the menus, the status bar and the strip taller, so **the room left for the picture
is smaller**, and a picture standing at a fit is fitted again for the new room, exactly as when the window is
resized (7.9). That is the room changing, not the picture scaling: a picture at 100% is still at 100%, and the
number in the status bar does not move.

6.9.4 **It takes effect at once**, on every window, like every setting (13.7.2); Cancel puts it back. A window's
size is kept as at 100% and given again at every scale, so a window made larger at 150% is smaller again at 100%.

6.9.5 A thumbnail made at one scale is not shown enlarged at another: what the cache keeps is kept by the size it
was really made at (9.7.1).

---

## 7. The picture and the view

7.1 **How a picture is shown when it is opened is the person's to choose**, in Settings > General (13.3). Five
choices:

7.1.0.1 **Fit to window, never enlarging** — a picture larger than the window is shrunk to fit; a smaller one is
shown at its own size. This is what a machine that has never run this program starts with (settled, and why: 19.2).

7.1.0.2 **Fit to window** — as large as the window allows, a small picture enlarged to fill it.

7.1.0.3 **Actual size** — 100% (7.2.1), whatever that means for the window.

7.1.0.4 **A percentage of your own**, any whole number within 7.2.

7.1.0.5 **Keep what the last picture was at** — the zoom and nothing else carries from one picture to the next, so
that two pictures can be compared at the same magnification. The first picture of a session uses 7.1.0.1, and a
picture that could not be read (14.2) changes nothing that is carried.

7.1.1 Two ways of fitting are also commands of their own, and they are different from each other:

7.1.1.1 **Reset (Ctrl+0)** puts the picture back to **what the setting of 7.1 says a picture opens at**, and undoes
any rotation (7.10).

7.1.1.2 **Fit to window (Ctrl+2)** makes the picture as large as the window allows, **enlarging a small picture** to
fill it, up to the limit of 7.2.

7.1.1.3 **"The fitting scale"**, wherever this document says it, means the scale at which the picture just fits the
window: shrunk if it is larger, its own size if it is smaller. It does not change with the setting of 7.1, and it is
what 7.3.5 and 7.3.6 snap to.

7.1.1.4 **Reset (Ctrl+0) under each setting**: with "a percentage of your own" it goes to that percentage, with
"actual size" to 100%, with either fit to that fit — and with "keep what the last picture was at" (7.1.0.5) it goes
to **the fitting scale**, because there is nothing else it could sensibly mean. It always undoes a turn (7.10).

7.2 Zoom runs from **1%** to **1600%**. Beyond either end nothing happens.

7.2.1 **100% means one pixel of the picture on one pixel of the screen**, the real pixels of the screen, not the
larger pixels a high-DPI screen pretends to have. That is what a person looking closely at a picture wants to see,
and it is the number the status bar shows. On a screen that doubles everything, a thousand-pixel picture at 100%
therefore takes up half the width it would take in a program that counts the pretend pixels — and it shows exactly
what is in the file, which is the point. The thresholds of 7.5 are in these same terms.

7.3 Zoom steps:

7.3.1 Zoom in multiplies by 1.5, zoom out divides by 1.5, by key or menu. The keys are Plus and Up for in, Minus and
Down for out, each of them on the main keyboard and on the number pad alike, and the key that gives a plus with Shift
on this keyboard counts as Plus.

7.3.2 **The first press** of such a key is that step of 1.5. While the key stays down, the machine repeats it, and
**every repeat is a smaller step** (×1.1 and ÷1.1), so that holding the key zooms smoothly instead of jumping.

7.3.3 The wheel zooms around the mouse pointer: the point of the picture under the pointer stays under the pointer.
(This is the setting "the wheel zooms" of chapter 13.3; set the other way, the wheel goes to the next and previous
picture and Ctrl+wheel zooms.)

7.3.3.1 One notch of the wheel is a step of **×1.1** or **÷1.1**, the same small step as a held key, so that zooming
by wheel is smooth. A wheel or a touchpad that reports less than a whole notch is added up until a notch's worth has
come in, and then one step is taken: a touchpad must not zoom in jumps.

7.3.4 Passing 100% on the way in or out **snaps to exactly 100%** once, so that actual size is easy to land on.

7.3.5 Passing the fit-to-window scale on the way out snaps to it once, for the same reason.

7.3.6 When 100% and the fitting scale are the same, which is every picture smaller than the window, it is **one**
snap and one stop, never two.

7.4 Panning:

7.4.1 Dragging with the left button held moves the picture, when it is larger than the window.

7.4.2 Ctrl with an arrow key pans by a tenth of the window.

7.4.3 A picture smaller than the window is always centred and cannot be moved.

7.4.4 There are no scroll bars.

7.5 When the picture is shown smaller than its own size, it is scaled smoothly. When it is shown larger than 200% of
its own size, it is drawn with hard pixel edges, so that looking closely at a picture shows the pixels rather than a
blur. Between 100% and 200% it is scaled smoothly.

7.6 The area around the picture is the window's own background colour, following 6.7.

7.7 While a large picture is still being decoded, the window keeps showing the previous picture, with a small busy
mark in the status bar. **The window is never blank or white between two pictures.** If decoding takes longer than
half a second the status bar says which file is being read.

7.7.1 Until the new picture is on the screen, the status bar still describes the **old** one, which is what the
person is looking at. It changes at the moment the picture does.

7.7.2 **The last thing asked for wins.** Someone holding the arrow key down through ten pictures gets the tenth: the
nine on the way are dropped as soon as the next is asked for. A dropped decode gives its answer to nobody, and it is
cut short where the format allows that; where it cannot be cut short it is left to finish and its answer is thrown
away. Either way the person waits for the tenth picture and for nothing else.

7.8 **Pan is never carried over** from one picture to the next, and neither is rotation (7.10): every picture starts
unrotated and centred. **Zoom** is carried over only when the setting of 7.1 says so (7.1.0.5); otherwise every
picture opens as 7.1 says.

7.9 The picture is redrawn correctly when the window is resized. If the picture stood at a fit — either of 7.1.1 —
**that same fit** is worked out again for the new size; a picture standing at 100%, at a percentage of its own, or
at a zoom the person chose, keeps that zoom and is re-centred. The same holds when the strip appears or goes
(9.10.2), which changes the room the picture has.

### 7.10 Turning the picture

7.10.1 **The picture on screen can be turned a quarter at a time**, left or right, with the keys of chapter 11 or
from the View menu. This is for the pictures that arrive on their side: frames out of videos, and pictures taken on a
telephone that nothing has set upright.

7.10.2 **Turning changes no file by itself.** It turns what is on the screen and nothing else. The file is written
only if the person then asks for it, with Save the rotation (7.12), which is a separate thing they do on purpose.

7.10.3 The turn belongs to the picture being shown and is forgotten when another is opened (7.8). Reset (7.1.1.1)
undoes it at once.

7.10.4 After turning, a picture that stood at a fit is fitted again, so that a tall picture turned sideways does not
hang off the window. One that stood at a zoom of its own keeps that zoom and is re-centred: a person looking closely
at something does not want the magnification changed under them.

7.10.5 A turned **sheet** still works: a double-click lands on the thumbnail that is under the pointer, because the
point is turned back before it is looked up (12.4.1).

### 7.11 The edges of the picture

7.11.1 **The pointer over the left or right edge brings up a round, half-transparent button** in the middle of that
edge, with a triangle pointing out of the picture. It fades in as the pointer enters the edge and out as it leaves.
In full screen, where the pointer hides itself after two seconds (10.4), the button goes with it and comes back with
it.

7.11.2 **A click anywhere in that edge goes to the previous or the next picture** — the whole edge, not only the
button, which is there to say what the edge does rather than to be aimed at.

7.11.3 **What "the edge" means, exactly**: a band down the **left or right side of the picture area** — the window
without its menu bar, its status bar and its strip — **the full height of that area**, and **one eighth of its width
wide**, never less than 60 and never more than 160 of the desktop's own pixels at a scale of 100%, growing with the
scale (6.9).

7.11.3.1 It is the area's edge, not the picture's: a picture smaller than the window is centred with background
either side (7.4.3), and the band lies over both; a picture zoomed in has its own edges off the screen entirely.
**Where the two bands would meet or overlap — a picture area no wider than twice a band — there are no bands at
all**, and the window is simply too small for them.

7.11.3.2 In full screen the strip lies over the bottom (9.10.2.2); **the bands stop above it**. The line of text of
10.3.1 is text and the bands pass under it.

7.11.4 **Not drawn at all where there is nowhere to go**: at the last picture for the right band and the first
picture for the left — unless Loop images is on (8.5.4), where neither is ever a dead end — and in a folder of one
picture, both. **There is no band there either**, so that part of the window is ordinary picture: a click does what
a click anywhere else on a picture does, which is nothing, and a double-click enters or leaves full screen or starts
a video as it does anywhere else.

7.11.4.1 With no picture open, and while the folder is still being read (8.4), both are gone for the same reason.

7.11.4.2 **The fade takes a third of a second** either way, so that it is seen rather than merely over. **It is a
length of time, not a number of steps**: how far along it is comes from how much time has really passed, so it is
the same on a fast machine and a slow one, and a large picture redrawing slowly cannot drag it out.

7.11.5 **Dragging still pans** (7.4.1). A press that moves further than the machine's own small figure for the start
of a drag is a pan and never a step; one that moves less is a click. On a picture that cannot be panned at all
(7.4.3), a press that moves that far is simply nothing.

7.11.6 **A click in a band acts on its release, once the machine's own double-click time has passed with no second
click.** That is how a single click is told from a double one — there is no other way, since the second press is
what makes it a double-click — and it is what lets a **double-click near the edge of a sheet still start the video**
(12.2). The wait is the machine's figure, typically between a third and half a second; it applies to the bands
alone, never to the keys, the wheel, the strip or the folder view. (Settled, and why: 19.17.)

7.11.6.1 **The waiting click is dropped, and nothing steps**, if before the time is up: the picture changes by any
other means, a key or the wheel is used, the window is resized, full screen is entered or left, a dialog opens, or
the program is handed another picture (5.6.2.1). The last thing asked for wins, as everywhere else (7.7.2).

7.11.6.2 A second click that the machine does **not** call a double-click — too late, or too far away, or in the
other band — leaves the first click to act as it was going to, and is then itself an ordinary click.

7.11.6.3 A click that only closes a menu or a message box is used up by that and does not step.

7.11.7 **Where the bands are live**: on the picture, in a window and in full screen alike. **Not** in the folder
view, **not** on the strip, and not while any window of ours stands in front — the settings window included.

7.11.8 **After a step, the band under the pointer stays as it is** and only its faded state is worked out again for
the new picture: somebody stepping through a folder by clicking does not want the button flickering under their
hand.

7.11.9 All of this is turned off in one place (13.3), and then the edges are ordinary picture: no button, and a
click there does what a click anywhere else on the picture does.

7.11.10 **What it costs on a sheet**: a single click on a thumbnail near the edge steps to another picture, where
before it did nothing. The double-click that starts a video is unharmed. **The owner weighed this on 15 November 2026
and kept it as it stands**, so it is not a fault to be fixed and not a thing to design around; anyone whose sheets
reach the edges and who clicks to look rather than to step turns the bands off (7.11.9).

### 7.12 Saving a turn

7.12.1 A picture turned on screen (7.10) can be **saved turned**: **File > Save the rotation**, and a key. The
command is there only while the picture on screen is turned, and greyed otherwise.

7.12.2 **This is the only thing in the program that writes to a picture** (2.2.1), and it writes only the one file
being shown, only when the person asks, every time.

7.12.3 **The original is never put at risk.** The turned picture is written to a new file beside it, and only when
that has been written whole is it put in the original's place, in one move. A failure, a full disk, a power cut:
the original is still there, untouched, and the status bar says what happened.

7.12.4 **What is refused, with the reason in the status bar and nothing changed**: a file that is not ours to write;
a folder that is not ours to write in; a file that is a link, which is never followed; and a picture carrying more
than one picture inside it (4.2.1), since we would be able to save only one of them.

7.12.4.1 **A thumbnail sheet is never saved over.** Before writing anything, the program looks for a block behind
the picture (12.3); finding one, it refuses and says so: *This is a thumbnail sheet. Saving it turned would throw
away what makes the double-click work.* Both ways of writing a picture lose everything behind its end marker, and
the rectangles in the block would be wrong afterwards anyway. The turn stays on the screen, and the sheet on disk is
untouched. This program reads sheets; it never writes one (18.2).

7.12.4.2 That look costs one read of the end of the file, once, when the person asks to save — never while browsing
(1.4.2).

7.12.5 After saving, the picture on the screen stands unturned, since the file now holds what the screen shows; the
thumbnail of it is made again (9.7.1); and the folder sees the change as it sees any other (8.7).

7.12.6 **A JPEG is turned without loss.** Not encoded again — a JPEG encoded again loses a little every time, and a
person turning a photograph upright should not pay for it. Its blocks are moved about instead, which is exact: the
same picture, the same quality, turned. This needs the library of 3.2.1.1 and is why that library is there.

7.12.6.0 **What a save keeps**: everything the format carries that we can carry over — the colour profile, the
EXIF but for the orientation (7.12.6.3), the text a PNG holds. A turn is not an excuse to strip a picture.

7.12.6.1 **Where it cannot be exact, it is not done quietly.** A lossless turn needs the picture's width and height
to be whole multiples of the block the format works in, usually 8 or 16; a picture that is not would lose up to
fifteen pixels off an edge. The program then says so and offers the two honest ways out — **encode it again**, at the
highest quality that format has, so the loss is as small as encoding again can be, or **leave it as it is** — and remembers the answer for that run only. It never trims silently.

7.12.6.2 **Every other format we can write is simply written again, turned**, which costs nothing: PNG, TIFF, BMP
and the rest of what the shipped readers can also write. A format we can read but not write (4.1) has no Save the
rotation at all: the command is greyed there as it is on a picture that is not turned (7.12.1).

7.12.6.3 **The orientation is made upright at the same time.** A picture carrying an EXIF orientation (4.7) would
otherwise be turned twice — once by us in the file, once by whatever reads the flag next. So after the turn, that
one value is set to "upright": two bytes in the block the program already reads for 4.7, written exactly as
carefully as everything else in 7.12.3. If a picture carries a small copy of itself inside (a thumbnail in its
EXIF), **that copy is dropped**, because it would otherwise show other programs the old direction, and a wrong
picture is worse than none.

---

## 8. The folder, and going through it

8.1 The folder being browsed is the folder of the picture that is open. Opening a picture in another folder changes
it. The program never browses more than one folder at a time.

8.1.1 **It goes into sub-folders when the person asks it to.** The folder picker carries a tick box, **Include
sub-folders**; ticked, the folder and everything below it are shown as one list, and every folder walked through is
watched for changes as the folder itself is. **The tick applies only to Open folder and the folder it then reads**
(the owner's words of 18 November 2026: *"It ONLY applies for the Open folder dialog and the directory it will then
read when i click ok"*): every other way a file or folder is opened — a drop, the command line, Open picture,
Recent — reads that folder alone. Open folder shows the tick as it was last left. Sorting by name then sorts by the whole path, since two pictures in different folders may share a
name.

8.2 **The order is the person's to choose**: by **name**, by **date modified**, by **type**, by **size**, or — when
that column is turned on (9.0.4) — by the **size in pixels**, each of them **up or down**. It is chosen by clicking a heading in the Details view (9.0.2) or from the View menu in any
view, and it is remembered.

8.2.0 **There is one order, and everything follows it**: next and previous, first and last, the four views of
chapter 9, the strip, and Go to. Change it anywhere and all of them change together. By name, upwards, is what a
machine that has never run this program starts with.

8.2.0.1 **Changing the order while a picture is on the screen changes nothing but the order.** That picture stays,
turned as it was (7.10) and zoomed as it was; only its number and what comes next and before are worked out again,
as in 8.7. Changing it while the folder is still being read (8.4) is remembered and used the moment the folder is
there. A picture the folder does not list keeps no place of its own through a change of order (8.7.1): the position
in the folder's list is what moving goes by.

8.2.0.2 Sorting by the first four is never made to wait: they come from the folder listing itself, so a folder of
twenty thousand pictures is reordered at once and nothing is opened to do it. The fifth, the size in pixels, has to
open every file, which is why it is off to begin with and why 9.0.4.1 makes it wait until it knows them all rather
than shuffling as they arrive.

8.2.0.3 Where two pictures are equal by what is being sorted on — the same date, the same size — their names decide,
by 8.2.1, so the order never wobbles between one listing and the next.

8.2.1 **By name** means: compared so that numbers in them count as numbers and capitals do not matter:
`picture2.jpg` comes before `picture10.jpg`, and `Album.jpg` next to `album.jpg`.

8.2.1.1 Exactly: compared as **English** — the program's only language (2.12) — not as whatever language the machine
is set to, so that the same folder is in the same order on every machine. Numbers count as numbers, capitals are
ignored, and a letter with an accent sorts beside the plain letter.

8.2.1.2 **Two names that compare equal are still put in a fixed order**, by comparing the names letter by letter as
they are written. On Linux `Album.jpg` and `album.jpg` can both exist in one folder, and the order of the list may
never depend on which was found first: the same folder always gives the same list.

8.2.2 **By date modified** is the moment the file was last changed, as the machine holds it. **By type** is the
ending of the name, and within one type the names decide. **By size** is the size on disk.

8.3 Which files are listed: the **plain files** of that folder (4.1.2) whose name ends in one of the endings of
chapter 4.1, capitals not mattering (4.1.1). Hidden files are not listed. Sub-folders are walked through only when
the person asked for it (8.1.1); otherwise they are not listed.

8.4 **Reading the folder never delays the picture.** The picture the person asked for is decoded and shown first;
the folder is read after that or beside it. Until it is read, the status bar shows no number (6.3.2) and
**nothing that moves through the folder does anything**: next, previous, ten on, ten back, first, last and Go to. A
key pressed in that moment is not remembered and not acted on later; the status bar says `The folder is still being
read` so that the person is not left wondering (6.5.8). The
folder of an ordinary picture is read so fast that this is only ever seen on a very large folder or a slow drive.

8.5 Going through:

8.5.1 Next and previous move one picture.

8.5.2 First and last jump to the ends.

8.5.3 Page down and page up move ten pictures. **Ten on is one step taken ten times**, exactly as pressing the key
ten times would be: four before the end, four of those steps move and the other six do nothing. Ten back from there
is ten steps back, and it does not land where it started — that is simply where ten forward and ten back puts a
person, and nothing is done to make the two cancel out.

8.5.4 **At the last picture, next does nothing** and the status bar says "Last picture of this folder". The same at
the first.

8.5.4.1 **Unless Loop images is on** (13.3), where next at the last picture goes to the first and previous at the
first goes to the last. There is then no end: both arrows always have somewhere to go (7.11.4) and neither message
is ever said. It is off to begin with, which is what 19.3 settled. A folder of one picture is the exception: going
round it arrives where it started, so nothing moves and nothing is drawn.

8.5.5 Go to… asks for a number and jumps to that picture of the folder.

8.6 **Reading ahead.** The next two and the previous two pictures are decoded in the background and kept, so that
going through a folder is instant. The kept pictures are dropped when they are more than two away, and the whole
store never holds more than 512 MB; above that the furthest is dropped first. A picture being decoded ahead is
dropped at once if the person moves somewhere else.

8.6.1 That 512 MB belongs to the running program, and counts the pictures kept against a later need, not the one on
the screen, which is always kept however large it is (within 14.3.1). There is one running program (5.6), so there
is one such store.

8.6.2 Reading ahead gives way to everything else: it never takes a thread or memory that showing the picture asked
for first (14.3.2.3), and it stops altogether while the machine is short of memory.

8.7 **The folder is watched.** A picture added to the folder appears in the list in its right place; one removed
disappears from it. Neither changes which picture is shown, and neither loses the person's place: the picture being
shown keeps being shown, and its number and the count in the status bar are worked out again, so a picture
inserted before it moves its number up.

8.7.0 **Nothing on the screen changes because of a listing that no longer holds the picture being shown.** The
picture stays, the status bar keeps its number and its count, and not a word is said about it. The
person finds out by moving, and the move lands them on a picture that is really there, with its own number and the
new count. The program does not announce what became of a file; it simply shows what it is asked for and moves
when it is told to.

8.7.1 **A picture the folder does not list is shown like any other, and is no member of the folder.** That covers
the picture that has just been deleted under the person, and equally a hidden file or one the folder leaves out
(8.3, 4.5): it is on the screen because it could be opened, the count of the folder does not include it, and the
place in the folder is a position in the folder's own list rather than that picture.

8.7.1.1 Moving on from such a picture is the ordinary step and nothing else: forward gives whatever now stands in
the place it held, and backward the one before that place. So going forward and then back does not return to it —
it returns to the picture before the one that was on the screen — and that is right, because for this program the
picture is not in the folder at all.

8.7.1.2 Nothing is remembered about it: not its date, not its size, not where it stood. There is nothing to
reconcile and nothing to announce, and a folder that has become empty simply shows the empty-folder line of 5.2.1
when the person moves.

8.7.2 Watching a folder tells the program only that something in it changed, so the folder is read again. That
reading happens away from the window, as in 8.4, and a folder that changes often never makes the window stutter.

8.8 If the folder itself vanishes, for example because a drive is pulled out, the picture stays on the screen, the
status bar says the folder is gone, and nothing crashes.

8.9 A folder with twenty thousand pictures is read without the window ever becoming unresponsive.

---

## 9. Seeing the folder: the four views, and the strip

Two different things show a folder: **the folder view**, which fills the window in place of the picture and has four
shapes, and **the strip**, a row of thumbnails under the picture you are looking at (9.10). They share their
thumbnails, their cache and their order.
### 9.0 The four views

9.0.1 The folder view is one of four, chosen in **View**, stepped through with **Ctrl+wheel** or with **Plus** and
**Minus** (the keys of Zoom in and Zoom out, by the owner's word of 19 November 2026), and remembered:

9.0.1.1 **Large icons** — a grid of thumbnails 256 pixels across, and what a machine that has never run this program
starts with, by the owner's word of 19 November 2026;

9.0.1.2 **Medium icons** — 128 pixels;

9.0.1.3 **Small icons** — 64 pixels;

9.0.1.3.1 Those three sizes, and the strip's (9.10.4), are **the sizes at a scale of 100%** (6.9), measured in the
pixels the desktop itself counts in, not in the real pixels of a high-DPI screen. At 200% they are twice as large on
the screen, and what is made and kept is 9.7.1's business.

9.0.1.4 **Details** — not a grid but a list, one picture to a row: a small thumbnail, then the columns **Name**,
**Date modified**, **Type** and **Size**, and **Dimensions** when it is turned on (9.0.4).

9.0.2 In Details, **clicking a heading sorts by it; clicking the same heading again turns the order round**, and the
heading shows which way it is sorted. That is the same order the whole program uses (8.2), so it is not a sort of
this view alone: it changes next and previous, the other three views and the strip with it.

9.0.3 The widths of the columns are remembered, and so is which view was last used.

9.0.3.1 **Choosing one of the four from the View menu while a picture is on the screen opens the folder view in that
shape.** Somebody choosing "Details" is asking to see the folder, not setting a preference for later.

9.0.4 **Dimensions are a column you can turn on, and it is off to begin with.** The other four come from the folder
itself, so twenty thousand pictures sort in an instant; the size in pixels means opening every file, which is slow
by nature. So it is the person's choice to make: turned on, the sizes are read **in the background**, the rows fill in as they
come, and the window never waits. Turned off, not a single file is opened for the column. (The three icon views read
every picture's header for its shape, 9.2.1, as they already open every file to make its thumbnail.)

9.0.4.1 **Sorting by it waits until every size is known.** The column can be clicked like any other, and the view
then says `Reading the sizes…` and sorts the moment they are all in — rather than shuffling under the person's hands
as answers arrive, which 8.2.0.2 warns of. On a folder read before, they are already known and it is instant.

9.0.4.2 It is a **fifth order** for the whole program, like the other four (8.2), and it sorts on the number of
pixels: a wide picture and a tall one of the same size stand together, and their names decide between them (8.2.0.3).
A picture whose size could not be read at all sorts last.

9.0.4.3 **Turning the column off while the folder is sorted by it** puts the order back to by name, upwards, and
says so in the status bar, since an order nobody can see is not an order. The same holds at the start of a run: a
remembered order of "by dimensions" with the column off becomes by name, upwards.

9.1 **Shift+T** opens the folder view, and Shift+T, Escape, or opening a picture closes it again. Its entry in the View menu is called **Thumbnails** (6.5.2), by the owner's word of 19 November 2026. It fills the
window in place of the picture.

9.1.1 It may be opened in full screen as well, where it fills the monitor on the same black background. Closing it
leaves full screen as it was: the two are not tied to each other.

9.1.2 With no folder open at all, Shift+T opens it empty, with the line of 5.5 in the middle. While the folder is
still being read (8.4) it opens empty and fills in as the folder comes in, in the order of 8.2 — it never waits for
the folder.

9.2 It shows the pictures of the folder being browsed, in the order of 8.2. In the three icon views that is a grid
of cells filling the width, with the file name under each one unless that is turned off (13.4); in Details it is
the list of 9.0.1.4.

9.2.1 **Each row of the grid is only as tall as its tallest picture needs** (the owner's words of 19 November 2026).
Every cell keeps the same width, so how many stand in a row depends on the window's width alone; only a row's height
follows its pictures. **It is never lower than a 21:9 picture filling the cell's width** (110 pixels for Large icons,
55 for Medium, 28 for Small, at 100%), so a row of thin lines is still a row, **and never taller than the square.**
Each cell's picture part is **a block, black on a dark theme and white on a light one, with no border**; the
thumbnail stands **at the bottom of its block**, centred from side to side, and the name stands right under the block,
so it is never in doubt which name belongs to which picture.

9.2.1.1 **The shapes come first.** Each picture's width and height is read from its header, what is on the screen
first and then outwards, before its thumbnail is made, so that a row has its height before its thumbnails arrive and
nothing moves when they do. Where the header says nothing, the thumbnail gives the shape once it is made. A picture
whose shape is not known yet counts as square. When rows above the screen change height, the row at the top of the
screen stays where it is.

9.3 Which view it is, is one value with the setting of 13.4: changing it here changes that setting, and it is
remembered.

9.4 Choosing:

9.4.1 The arrow keys, Home, End, Page up and Page down move the selection, and the view scrolls to keep it visible.
Page up and Page down move it by one screenful of rows; Home and End go to the first and the last picture. In
Details, Left and Right do nothing, since a row is the whole width.

9.4.2 **Enter**, or a **double-click**, opens that picture and closes the folder view. Both Enter keys count,
the one above the right Shift and the one on the number pad. **Ctrl+Enter plays the video the selected picture
carries** (12.11), as it plays the video of the picture on the screen everywhere else: that is the owner's word of
19 November 2026, and it is why opening a picture here answers to Enter.

9.4.3 A single click only selects.

9.4.4 The picture that was open is the selected one when the view opens, and it is scrolled into sight.

9.4.5 **While the folder view is open, only these keys act**: the arrows, Home, End, Page up and Page down to
move the selection; **Enter to open** (9.4.2), and **Ctrl+Enter, which plays the video the selected picture
carries**, as it does everywhere else in the program; **Space, which opens the selected picture and starts the
slideshow from it** (10.7.1); Shift+T and Escape to close; Ctrl+wheel, and **Plus and Minus**, to step through the four views — Plus towards Large
icons and Minus towards Details, no further than either end, and a held key steps once; Ctrl+O,
Ctrl+Shift+O, Ctrl+Shift+P, F1, F11 and Ctrl+Q as everywhere; and Ctrl+I, which shows and hides the status bar here
too. Up and Down move the selection, though they also zoom a picture. The turning keys, Go to, Copy, Show in file manager and the keys that move through the folder do
**nothing** while it is open: they belong to the picture, and the picture is not what is on the screen. **T** does
nothing here either — the strip belongs to the picture (9.10).

9.4.6 The plain wheel scrolls the view. The back and forward buttons of a mouse do nothing here. The right-click
menu is not shown in this view.

9.4.7 A double-click on an empty part of the view does nothing at all: a double-click does not toggle full screen
here. F11 still does (9.4.5). A click on a heading in Details sorts (9.0.2) and selects nothing.

9.5 **Making the thumbnails never blocks the window.** They are made in the background, on as many threads as the
machine has cores less one, and never fewer than one, and each appears as it is ready. The grid scrolls smoothly while they are still being
made. Thumbnails for what is on the screen are made first.

9.6 A thumbnail that is not ready yet shows a plain grey square of the right size — in the three icon views, of the
picture's own shape where that is known (9.2.1.1). A file that cannot be read shows
a grey square with a small mark, and the name under it; it is never skipped and never blanks the view.

9.7 **The cache.** Thumbnails are kept on disk in the machine's own cache place for this program, so that the second
visit to a folder is immediate.

9.7.1 A cached thumbnail belongs to a path together with that file's size, its moment of last change **and the size
in real pixels it was made for** — the size of its view (9.0.1, 9.10.4), multiplied by the scale of 6.9 and by what
the machine itself scales by (6.8), rounded up to the next multiple of 32 so that a slider dragged across its range
leaves a handful of sizes in the cache and not three hundred. A file that changed gets a new thumbnail, and one made
small is never shown large.

9.7.1.1 **Thumbnails are made again when the scale settles, not while the slider moves.** Dragging it redraws what
is on the screen at the size already made; when the person lets go, what is visible is made again at the new size
and the rest follows as it is needed (9.5). The old entries stay in the cache and are trimmed as 9.7.2 says.

9.7.2 The cache is held to the size the person set (13.4). It is measured **once, just after the window is on the
screen**, never while the person is browsing and never before the window appears (15.1), and when it is over that
size the least recently used entries are dropped until it is under **four fifths** of it. A long day's browsing may
therefore carry it past the size; the next start puts it back.

9.7.2.1 Which entry is least recently used is the program's own record, written when it uses an entry, not the time
the machine happens to keep on the file: many machines do not keep that time truthfully.

9.7.3 A damaged or unreadable cache entry is thrown away and made again. A cache that cannot be read at all is
emptied and built again. It never stops the program from starting.

9.7.4 Several threads write the cache at once, and two starts at the same instant may briefly both be running
(5.6.2.3), so every write to it is made whole somewhere else and then put in place in one move: nothing ever reads an
entry that is half written.

9.7.5 **Settings > Thumbnails** has a button that empties the cache, which says how much it holds.

9.7.6 **Emptying or trimming the cache deletes only this program's own thumbnail files**, by their own shape of
name, inside this program's own cache folder, and it never follows a link out of that folder. If the folder is not
there, or is not ours, nothing is deleted and the status bar says so. This is written out because a script of the
previous project once emptied a folder it had not made, and destroyed work that could not be rebuilt.

9.8 A thumbnail of a **JPEG** is made by asking the reader for the picture already scaled down, which is several
times faster and never holds the whole picture. Every other format is decoded whole, within the limits of 14.3.1,
14.3.2.1 and 14.3.3, and reduced at once. The program does not go looking for a small copy inside the
file itself (4.7).

9.9 A double-click in the folder view opens the picture, and so does a single click on the strip (9.10.3). Neither
ever starts a video: the video belongs to a double-click **on a sheet being shown** (chapter 12).

### 9.10 The strip under the picture

9.10.1 The strip is a single row of thumbnails along the bottom of the window, under the picture being shown, as
most picture viewers have. The picture being shown is marked in it, and the strip scrolls so that it stays in sight
as the person goes through the folder.

9.10.2 It is turned on and off in **View > Thumbnail strip** and with **T**, and whether it is showing is
remembered.

9.10.2.1 **In a window it takes its own room** along the bottom: the picture has that much less, and is fitted
again as 7.9 says when the strip appears or goes. It never lies over the picture there.

9.10.2.2 **In full screen it lies over the bottom of the picture**, half-transparent, and the same key turns it off.
The line of text of 10.3.1 then sits **above** the strip, never under it, so a message is never hidden by it.

9.10.2.3 **While the folder view is open the strip is not shown**, because the folder view is already the folder;
nothing is read for it then, and the menu entry and **T** do nothing there (9.4.5). Closing the folder view brings
the strip back if it was on.

9.10.2.4 With no folder open, or a folder with no pictures, the strip is empty and says nothing.

9.10.3 A single click on a thumbnail opens that picture; the strip stays as it is. The wheel over the strip scrolls
it. Dragging it scrolls it.

9.10.4 Its thumbnails are **64 pixels**, the Small icons size (9.0.1.3), with no names under them, and in the order
of 8.2, so it is the same order as everything else. The small thumbnail in the Details view (9.0.1.4) is the same 64
pixels, so the two share what the cache holds (9.7.1).

9.10.5 **Nothing is read for the strip while it is off.** No thumbnail is made, no file is opened, nothing is
queued. Turning it on starts the work; turning it off stops it, and whatever was already made stays in the cache for
next time. A person who never turns it on never pays a byte for it (1.4.2).

9.10.6 While it is on, its thumbnails are made exactly as 9.5 to 9.8 say — in the background, what is on the screen
first, from the same cache as the folder view — and the picture is never made to wait for them.

---

## 10. Full screen

10.1 **F11** enters and leaves full screen. **Escape** leaves it. A double-click on a picture that is not a sheet, or
on a part of a sheet that is not a thumbnail, also enters and leaves it (chapter 12.2.2).

10.1.1 **Escape does one thing at a time, in this order**: a dialog that is open closes; otherwise a slideshow
stops (10.7.3); otherwise the folder view closes; otherwise full screen is left; otherwise, **if "Use the Esc key to
exit the program" is ticked** (13.3), the program exits. **Escape is fixed and nobody's to set**, by the owner's word
of 20 November 2026: one key belongs to one action only (11.1.2), and Escape is the one key that backs out of
everything, even where another key does the same (F11, Shift+T). It is on no action of the Keyboard shortcuts page;
the page shows it on a line of its own, and the box that waits for a new key is cancelled by it (13.5.5).

10.2 Full screen uses the monitor the window is on, covers it completely, and shows the picture on a black
background.

10.3 The menu bar and the status bar are hidden. Every key and every mouse action still works (6.5.7).

10.3.1 Because the status bar is hidden, everything that would have been said there (14.1) is shown instead as a
line of text over the picture, at the bottom, for the same eight seconds, and then fades. **A person is never left
without the message.** This holds whenever the status bar is not on the screen, in full screen and equally in an
ordinary window whose status bar the person turned off with Ctrl+I; the busy mark of 7.7 appears there too, and so
does the mark of 12.11.2 on a picture that carries a video — in the top right corner, see-through, and a click on it
plays that video.

10.3.2 **Ctrl+I in full screen** changes the setting of 13.3 and nothing else: the status bar is not brought over
the picture, and the change is seen when full screen is left. Nothing is ever lost by it, because messages reach the
person by 10.3.1 either way.

10.4 The mouse pointer is hidden after two seconds without movement, and comes back at the first movement.

10.5 Leaving full screen puts the window back exactly where and how it was.

10.5.1 **A program closed while in full screen comes back as an ordinary window**, in the state it had before full
screen (6.6). Nobody wants a program that starts full screen because of how they left it last week.

10.6 The machine's screen saver and its automatic sleep are **not** touched. The program never keeps the machine
awake — **except during a slideshow** whose setting asks for it (10.7.6), and only for as long as it runs.

10.7 **The slideshow**, by the owner's word of 19 November 2026. Its settings are the Slideshow page (13.4.1).

10.7.1 **Space starts it** (the key is the person's to change, 11.1), and so does View > Slideshow start/pause and
the entry in the right-click menu. It starts from the picture on the screen and goes through the folder in the order being used
(8.2), sub-folders included where the folder was opened with them (8.1.1). With no picture open it says so (6.5.8).
**In Thumbnails view the same key opens the picture selected there** and starts from it (9.4.5); with nothing
selected it starts at the first picture of the folder, in the order being used.

10.7.2 **The same key pauses it, and again resumes it.** A paused slideshow keeps its texts and its countdown, which
stands still. **While it is paused, a pause mark stands over the picture**, by the owner's word of 19 November 2026:
a see-through white circle 150 points across — 150 pixels at a desktop scale of 100%, growing with the scale — with
two black vertical bars, centred across the picture area at two thirds of its height. It goes the moment the
slideshow resumes or stops. **Its opacity** is a setting of its own, 100% to begin with: at 100% it is as described
here, and lower it is the whole mark that grows fainter, bars and all. Nothing is said in words when it pauses or resumes.

10.7.3 **Escape stops it**, and does nothing else: it never leaves full screen by itself and never quits at the same
press. **Slideshow stop**, on S to begin with and the person's to change, stops it too. The window goes back to how
it was before the slideshow started (10.5), and a second Escape then does what 10.1.1 says. Opening Thumbnails, Open
picture or Open folder also stops it.

10.7.4 **Each picture stands for the time per slide**, counted from the moment it is on the screen. The next one is
read ahead (8.6), so the change comes on time; where it is not ready yet, the picture on the screen stays until it
is (4.2). Next and Previous still work while it runs, and the time starts again at the picture they reach. A
picture that cannot be read shows its message (14.1) for its turn, and the slideshow goes on (OR-4). It never starts
a video.

10.7.5 **At the last picture**, with Loop on, it goes on at the first; with Loop off it stops there and says
"Slideshow ended".

10.7.6 **Start in full screen**: on, it goes full screen as it starts, and leaves it again as it stops when it was
the slideshow that went there. **Keep the screen awake**: on, the screen saver and the machine's sleep are held off
while it runs or is paused, and let go the moment it stops (10.6).

10.7.7 **The change from one picture to the next** is the transition the page names, taking the transition time:
None, Random (one of the ten others, chosen afresh for each picture), Fade, Fade through black, Push, Slide over,
Wipe, Zoom in, Zoom out, Dissolve, Circle and Blinds. A transition only blends two pictures already on hand; it never
reads or decodes anything (4.2). Next and Previous pressed by hand change at once.

10.7.8 **Three texts may stand over the picture**, each shown or not, in one of six places (top left, top center,
top right, bottom left, bottom center, bottom right), each with its own typeface, colour, size, weight, shadow,
outline and **opacity** (100% to begin with), which covers the text with its shadow and outline as one. They keep their size at any zoom. The shadow and the outline are black.

10.7.8.1 **The countdown**: the whole seconds left on this picture.

10.7.8.2 **The file name** of the picture on the screen.

10.7.8.3 **The picture details**, on one line, separated by " · ", leaving out what the picture does not carry:
camera, lens, focal length, f-number, shutter speed, ISO, the date it was taken, and **the place it was taken as
coordinates** (for example 52.3702° N, 4.8952° E) — never looked up as a place name, which would need a service on
the internet. They are read from JPEG, TIFF, PNG, WebP and HEIC pictures, by the program's own reader, away from the
window's thread; **every number in them is hostile input** (chapter 14): a damaged block shows nothing and never
harms the viewer.

10.7.8.4 **Texts that share a place stand one under the other**: the file name above the picture details, and the
countdown below them both.

10.7.9 **How the picture fills the screen, and the color around it**, by the owner's word of 19 November 2026: the
four fit modes of his own slideshow card, one for one, on a background color of their own (black to begin with),
in a window and in full screen alike. Each picture opens in the mode chosen; a zoom, a pan or a turn by hand leaves
it, and Reset and the next picture return to it.

10.7.9.1 **Cover**: the whole screen, the picture enlarged until nothing is left uncovered, centred, the overflow cut
off.

10.7.9.2 **Contain**: the whole picture, as large as the screen allows, centred, with bars of the background color.

10.7.9.3 **Fill**: the whole screen, the picture pulled to it in both directions.

10.7.9.4 **Intelligent**: Contain, with the bars closed by a little zoom and a little stretch. How far apart the
picture's shape and the screen's are is one number of at least 1; where it rounds to 1 the picture is contained.
Otherwise the zoom and the stretch are the square root of it each, which distorts least, as long as that stays
within the largest stretch; where it does not, the stretch is the largest stretch and the zoom makes up only what is
still missing, never past the largest zoom. If the bar still left is more than the largest gap, the picture is
contained after all. The stretch widens only the picture's short side. The result stands centred across; down, a
picture taller than the screen is anchored — the point that far down the picture stands that far down the screen —
and a picture that leaves bars above and below stands in the middle, with equal bars, by the owner's word. The
two decisions are made to the nearest tenth of a percent.

---

## 11. Every key and every mouse action

This is what the keys and the mouse do in this version, for the picture. A key that is not here does nothing. Keys
change with what the owner wants, like the menus (6.5); the builder adds none unasked. The folder view answers a
few keys of its own while it is open, and only those (9.4.5); the strip answers none.

| Key | What it does |
|---|---|
| Right | Next picture |
| Space | The slideshow: start it, and while it runs pause and resume it (10.7) |
| S | Stop the slideshow (10.7.3) |
| Left, Backspace | Previous picture |
| Page down | Ten pictures on |
| Page up | Ten pictures back |
| Home | First picture of the folder |
| End | Last picture of the folder |
| Ctrl+G | Go to a number |
| Plus, Up | Zoom in |
| Minus, Down | Zoom out |
| Plus, Minus in the folder view | Step through the four views, as Ctrl+wheel does there (9.0.1, 9.4.5) |
| Ctrl+0 | Reset the view (fit as on opening) |
| Ctrl+1 | Actual size, 100% |
| Ctrl+2 | Fit to window |
| Ctrl+Left, Ctrl+Right, Ctrl+Up, Ctrl+Down | Pan |
| R | Turn the picture a quarter to the right (7.10) |
| Ctrl+S | Save the rotation into the picture (7.12), only while it is turned |
| Shift+R | Turn it a quarter to the left |
| T | The thumbnail strip on and off (9.10.2) |
| F11 | Full screen on and off |
| Escape | Fixed, not to be set: one thing at a time, in the order of 10.1.1; first of all it stops a slideshow (10.7.3) |
| Shift+T | Thumbnails, the folder view, on and off (9.1) |
| Ctrl+I | The status bar on and off |
| Ctrl+O | Open a picture |
| Ctrl+Shift+O | Open a folder |
| Ctrl+Shift+E | Show this picture in the file manager |
| Ctrl+C | Copy the picture to the clipboard |
| Ctrl+Shift+C | Copy the path to the clipboard |
| Ctrl+Shift+P | Settings |
| Ctrl+Enter | Play the video this picture carries, from its beginning (12.11) |
| F1 | About Chrono Viewer |
| Ctrl+Q | Quit |

**Keyboard shortcuts answers to no key** to begin with. Its entry stands in the Help menu and opens the settings on
the page where the keys are set; a person who wants a key for it gives it one there. F1 opens the About box until
there is a Help for it to open.

| Mouse | What it does |
|---|---|
| Double-click on a thumbnail of a sheet | Starts the video at that moment (chapter 12) |
| Double-click anywhere else on a picture | Full screen on and off |
| Drag with the left button | Pans a picture larger than the window |
| Click the left or right edge of the picture | The previous or the next picture (7.11) |
| A second click within the machine's own double-click time | A double-click, and the picture does not move a hair from it |
| Wheel | Zooms around the pointer, or goes to the next and previous picture: the setting of 13.3 |
| Ctrl+wheel | Whichever of those two the wheel is not doing |
| Ctrl+wheel in the folder view | Steps through the four views (9.0.1) |
| The back and forward buttons of a mouse that has them | Previous and next picture |
| Right-click | A small menu: Open picture…, Copy picture, Copy path, Show in file manager, Full screen toggle, Slideshow start/pause, Preferences… |

11.1 **Every key in this table can be changed by the person.** The table above is what the program starts with, not
what it is stuck with. F1 shows the keys **as they are now**, built from the program's own actions, so it can never
disagree with them; the changing itself is done on the Keyboard shortcuts page of the settings window (13.5.5).

11.1.1 **One key belongs to one action; one action may answer to several.** Next picture answering to both Right and
Space is the ordinary case, not a special one, and the person may add a key to any action or take one away.

11.1.2 **A key that is already taken is said so.** Giving an action a key that another one answers to shows
`This key has already been assigned`, with OK and Cancel. OK gives the key to the new action and **takes that one
key from the old one**, which keeps its other keys and is left with none only if every one of them is taken. Cancel
changes nothing. The program never ends up with one key on two actions, because then neither would work and nothing
on the screen would say why.

11.1.3 **An action with no keys at all is allowed**, and is how a person switches a key off deliberately. Its menu
entry then shows no key, and F1 lists it as having none. It can still be reached from its menu.

11.1.4 **The four keys the window answers itself are no exception**: Plus, Minus, Up and Down are changed like any
others, and the window's own key handler reads what the person set rather than keys written into the program. They
are answered there, and not by an action, because only the key event itself says whether a held key is repeating
(7.3.2), and that does not change because the keys do.

11.1.5 The keys a person has set are remembered (13.9), and **Restore defaults on that page puts the whole table
back** to what this chapter lists.

11.2 **A double-click never leaves the picture moved.** The first click of it may begin a pan, so a pan that turns
out to have been the start of a double-click is undone: the picture stands exactly where it stood. A person who
double-clicks a thumbnail must not see the sheet twitch.

11.3 In the folder view, only the keys of 9.4.5 act.

---

## 12. The sheet and the video

This is the chapter nobody else's viewer has (1.2). Everything in it rests on the viewer of chapters 4 to 11 being
there and being good: a person only ever double-clicks a thumbnail because they were looking at the sheet first.

### 12.1 What a sheet is

A thumbnail sheet is an ordinary picture file holding many frames of a video laid out in a grid, with the moment of
the video under each frame. **Behind the end of the picture itself**, where no picture viewer ever reads, such a sheet
carries a block of data naming the video and, for every thumbnail, the rectangle it occupies in the picture and the
moment of the video it was taken from.

Other programs make sheets with the same block, and this one reads them exactly as it reads its own: by what the
block holds, never by whose name is in it. That is what 20.8 checks.

**The exact shape of that block is not in this document.** It is in the owner's private decision document D-001,
which the builder is given, and it is already implemented in the code carried over by 12.5. The builder does not
need to understand the format to build this program.

### 12.2 What a double-click does

12.2.1 A double-click with the **left** button on a picture: if the picture carries a block, and the point clicked
lies inside one of the thumbnail rectangles the block names, the video is started at that thumbnail's moment.

12.2.2 Otherwise the double-click enters or leaves full screen, exactly as on any other picture: an ordinary picture,
the margin of a sheet, or the gap between two thumbnails.

12.2.3 Nothing else about the viewer changes because a picture happens to be a sheet. It is shown, zoomed, panned
and navigated like any other picture, and nothing on the screen announces that it is a sheet — until somebody tries
to save a turn into one, which is refused with the reason (7.12.4.1).

### 12.3 When the block is read

12.3.1 **As the picture opens** (12.11.1), on a double-click, and once more when the person asks to save a turn
(7.12.4.1) — never in the folder view or the strip. Showing a picture may not wait for it (1.4.2).

12.3.1.0 This used to say "never on opening", so that a person who never double-clicked never paid for it. **The
mark of 12.11.2 cannot wait for a double-click**: it has to be there the moment the picture is. Nothing else of
this paragraph changed — the reading is still away from the window's thread, the picture is still shown first and
never waits, and the answer is still kept per picture, which is what makes the double-click after it read nothing
at all.

12.3.1.1 Reading it touches a disk, so it happens **away from the window's own thread** (15.6). The double-click
therefore does nothing at the instant it is made, and does the video, or the full-screen toggle, the moment the answer
is there — within the 200 milliseconds of 15.7. A second double-click while the first is still being answered is
ignored.

12.3.1.2 **An answer that arrives too late is thrown away.** If the person has moved to another picture, left full
screen, or opened the folder view meanwhile, the answer is dropped and nothing happens: no video starts, no screen
changes. The answer belongs to the picture that was double-clicked and to no other.

12.3.2 The answer is kept for that one picture, so a second double-click does not read the file again. The kept
answer belongs to the path together with the file's size and its moment of last change, so a file that changed is
read again.

12.3.3 Reading the block reads only the end of the file. The picture itself is never read again.

### 12.4 Which thumbnail was clicked

12.4.1 The point clicked in the window is turned into a point in **the picture's own stored pixels**: the grid of
pixels as the file holds them, before any turning the program does for an EXIF orientation (4.7), with the top left
pixel of the file as (0, 0). That is the grid the rectangles in the block are written in, because the program that
made the sheet laid them out in it. Zoom, pan, full screen and EXIF orientation therefore make no difference to
which thumbnail is hit.

12.4.1.1 So, in order: the point in the window is undone through the zoom and the pan, then through any turning the
person did (7.10), and then through the turning of the orientation, and only then is it a point to look up. A sheet carrying an orientation is unusual — the programs
that make sheets write none — but a sheet that carries one must still work.

12.4.2 The rectangles come from the block. The first rectangle containing the point wins.

12.4.3 A point outside the picture is no hit, and the double-click falls through to 12.2.2.

### 12.5 The code that is carried over

Two classes, and only two, come from the previous project: four source files and their tests. They are the owner's
own work, written there from his own Python program, and he holds their copyright entirely. They were checked, file
by file, for anything of the project they sat in: they use Qt, zlib and the standard library, and nothing else of
theirs. They are brought over with the changes of 12.5.3 and no others:

12.5.1 The sheet reader, 878 lines in its two files: reading the block, giving back the video's path, and for each
thumbnail its rectangle and its moment. Its tests come with it, including the input that once ran a reader out of
memory.

12.5.2 The player, 734 lines in its two files: working out which player to start and telling it the moment in the
shape that player wants (12.7). Its tests come with it.

12.5.3 Six changes are made to the two classes, and no others. **Their tests are a separate matter**: those are
ported to Qt Test (18.2.1), which changes how they say things but not one byte of what they test.

12.5.3.1 the licence header becomes AGPL-3.0-only with the owner's copyright alone;

12.5.3.2 **they are renamed into this project's own naming**, files and classes both. The old project's naming — its
two-letter prefix on every file and class — appears nowhere in this program;

12.5.3.3 the export macro they include, which existed because the old program was split into a library and a
program, is dropped: this program is one executable (3.5);

12.5.3.4 **the reader compares a click as it stands, fraction and all**, when it says which thumbnail is under a
point. A click arrives with a fraction whenever the picture is zoomed, and rounding it to a whole pixel first moves
every thumbnail's edge by half a pixel: a click just inside a thumbnail misses it and one just outside hits it. A
point that is no number at all is on no thumbnail.

12.5.3.4.1 This replaced the change that first stood here, which asked the player to read its settings from this
program's own rather than the old one's. **It had nothing left to do**: the only part of the carried code that read
any settings was the all-in-one "start this video" call, which stayed behind (`decisions/D-011.md`). The number is
kept so that everything that refers to these six changes still refers to the same ones.

12.5.3.5 **One thing inside the player is opened up: whether a path names a video**, by the list of video endings that
file carries (12.10.1). It sits inside the file as a helper; it is made reachable and nothing of what it does
changes, and the list comes across exactly as it is.

12.5.3.5.1 **Two other things that live inside that file are written fresh here instead, because what this document
asks for is not what they do**: looking for the video (12.10.2) must give up after three seconds, on one thread kept for
it, and count a give-up as "not on this machine" — where the carried one waits a shorter time, makes a thread each
time, and treats a slow answer as "let the player try". It is small, it is described here in full, and writing it
here leaves the carried file alone (12.5.3).

12.5.3.6 **The line of words (12.7.3) is this program's own work, not the class's.** The class knows which players
are on this machine, which program this machine associates with a kind of video, and how to write a moment in each
of its three shapes — and those are the parts this program uses. It also knows how to recognise a player that is
running, which **nothing uses any more**, since this program closes no other program (12.9.1).
Holding the line, putting the variables into it, splitting it into words and starting the program is written fresh
here, because the line is a thing of the settings and the class knows nothing of our settings. The class's own
all-in-one "start this video" call (12.5.5.3) is therefore **not used**; its pieces are, together with the two
checks of 12.5.3.5.

12.5.4 Everything else in this program is written fresh.

12.5.5 **What they give the rest of the program.** The builder has the files themselves, so this is a map, not a
specification; the files are what they are.

12.5.5.1 The reader offers two calls: *what the sheet in this file says*, given a path, and the same given bytes
already in hand, which is what its tests use. Both always answer: a picture that carries nothing, or something
damaged, gives an **empty** answer and never an error (12.6.3).

12.5.5.2 The answer holds the video's path as the machine that made the sheet wrote it, and a list of thumbnails,
each with its rectangle in the sheet's own pixels and its moment in seconds from the start of the video. It also
answers *which thumbnail stands under this point of the picture*, or none.

12.5.5.3 The player offers, and these are what this program uses: *every player on this machine we know how to
drive*, *the player this machine itself
opens this video with*, *the player of this program on the disk*, and **start this video at these seconds**, which does
the whole of 12.7 and gives back either nothing, meaning the video was started, or a sentence for the person saying
what was wrong (12.8).

12.5.5.4 The rest of the program therefore needs to know nothing about the format, nor about desktop entries and the
registry — those stay the class's work. What this program holds itself is the line of words (12.5.3.6), the two
checks of 12.5.3.5.1, and the starting of the program. Chapter 12 is what those two classes already do; it is written out here so that the builder can see what
must still be true when they have been renamed and the settings behind them are this program's own.

### 12.6 Reading a block is reading hostile input

A picture may come from anywhere, and the numbers inside the block decide how much room a reader would take.

12.6.1 The reader bounds everything a hostile block could make it take: the room it uses, how deep it goes, how many
things it makes, and how long it takes. **The caps are the ones already in the carried-over reader**, which are
written down in D-001; they are not repeated here, and they are not to be changed, loosened or "improved".

12.6.2 Only two things in this program read the block — the double-click (12.3.1) and the look before a save
(7.12.4.1) — and both go through the same reader with the same caps.

12.6.3 **Any failure of any kind means "no block".** Reading says nothing on the screen; the one thing ever said
about a block is the refusal of 7.12.4.1, which the person brought on by asking to save. The picture is then an
ordinary picture and the double-click toggles full screen (12.2.2). Reading never raises, never warns, and never says anything on the screen.

### 12.7 Which player starts, and how it is told the moment

12.7.1 **The player is whatever Settings > Videos names** (13.5), and **this program starts it itself**. The video is
**never** handed to the system to open: a file handler is given a file and nothing else, so the moment would be
lost, which is the one thing this program exists to get right.

12.7.1.1 **One case, and only one, is different**: this machine has no program at all for that kind of video, so
there is nothing for us to start. The desktop's own Open with dialog is then opened (12.8.2) and the person picks a
program there, which the desktop remembers for that kind from then on. **The desktop opens that one video itself,
from its beginning**, and the moment is lost for it alone; every later video of that kind comes back to this
program and starts at the moment that was asked for.

12.7.2 **"The associated player"**, the first choice on that page, means the program this machine opens that kind of
video with — **worked out by us and started by us**, not handed over. The carried-over player (12.5) already does it,
by asking the machine the same question the machine asks itself:

12.7.2.1 On Windows: what the person last chose for that kind of file, and only if there is no such choice, what the
kind of file itself says. Then the program out of that open command, without its quotes and without the standard's
own `%`-words.

12.7.2.2 On Linux: the desktop's own answer for which application opens that kind of video, and then that desktop
entry's run line, read the same way. Words the machine puts between the program and the video are kept.

12.7.2.3 **Some commands cannot be unpicked safely**: one that runs a shell, one that needs settings put around it
first, one that runs the program through something else, as a packaged application does. We do not guess at those,
and we do not hand them to the system either. **Nothing is started**, and the person is told plainly which kind of
video it was and that they can choose a player themselves (12.8.2). The Custom choice of 13.5 can then start anything
at all, so nobody is stuck.

12.7.3 **How a player is told the moment is a line of words, and the person can see and change it** (13.5.3). We
know a line for each player we have heard of, and that is what the field is filled with:

| Player | The line we know |
|---|---|
| VLC media player | `--start-time=%seconds% %video%` |
| mpv | `--start=%seconds% %video%` |
| Celluloid | `--mpv-start=%seconds% %video%` |
| SMPlayer | `-start %seconds% %video%` |
| MPlayer | `-ss %seconds% %video%` |
| Videos (GNOME), the program `totem` | `--seek %seconds% %video%` |
| Media Player Classic, and its Black Edition (Windows) | `/start %milliseconds% %video%` |
| PotPlayer (Windows) | `%video% /seek=%clock%` |

12.7.3.1 **The variables**: `%video%` the video's whole path; `%seconds%` the moment in seconds with its fraction, as
`62.250`; `%milliseconds%` the whole number `62250`; `%clock%` as `00:01:02`, whole seconds. A variable that appears
twice is put in twice; one that appears not at all is simply not used.

12.7.3.2 **Where `%video%` stands is where the video goes.** That is why PotPlayer's line has it first: it reads the
video before its own words and refuses it otherwise. There is no rule about order anywhere else in this document,
because the line says it.

12.7.3.3 **A line with no `%video%` in it still gets the video**, added at the end, so that an empty field or a
half-written one never silently starts a player with nothing to play.

12.7.3.4 **The line is split into words by us, never by a shell** (12.10.3), by these rules and no others:

12.7.3.4.1 words are separated by spaces; **double quotes hold a word together**, so `"C:\Program Files\x.exe"` is
one word, and `%%` is a single `%`;

12.7.3.4.2 **the variables are put in after the splitting**, never before, and what is put in is never looked at
again. A video whose own name contains `%seconds%` is therefore just a name;

12.7.3.4.3 `%video%` becomes exactly one word whatever the path holds, even where it stands inside a longer word
such as `--file=%video%`;

12.7.3.4.4 a `%name%` we do not know is left exactly as it stands, since it may be something the player wants;

12.7.3.4.5 **the line never names the program**: which program starts is the radio button, not the line;

12.7.3.4.6 a line with an unbalanced quote, or longer than 2000 characters, **cannot be used**: nothing is started
and 12.8.6 says so.

12.7.3.5 The table above is what the carried-over player knows (12.5) and is where the field is filled from.
**Every radio button of the Videos page has its own line**: the associated player, each player found by name, and
Custom — **one line for Custom**, whatever program it points at. That is the owner's word of 17 November 2026. A
player found by name is a program, so its line is kept by that program's whole path, and two players, or two copies
of one player in different places, keep their own lines. "Reset to what we know" beside the field puts ours back
for the program behind the chosen button, and where we never heard of that program, or there is none, it empties
the field.

12.7.3.6 **The field is the person's to change whichever player is chosen, the associated one included.** That is
the owner's word of 17 November 2026, given knowing that this paragraph used to say the opposite.

12.7.3.6.1 A line written while the associated player is chosen **is that button's own line** (12.7.3.5), not the
line of the program the association happens to come to: that program's own button, where it has one, keeps a line
of its own.

12.7.3.6.2 The field shows the line of the program this machine would use for an **`.mp4`** video, that being the
one kind every machine has an answer for. **The page never says which program that is**: a line naming one kind of
video says nothing about every other kind, and reads as a fact about that kind itself. Nothing in the program
remembers which kind of video was played last.

12.7.3.6.3 **The program the association comes to is worked out when a video is started**, for that video's own
kind, and it is given the associated player's line where the person wrote one, and the line we know for that
program where they did not (12.7.3.3). The words the machine itself puts between the program and the video
(12.7.2.2) are kept either way, before the line's own words.

12.7.3.7 **Custom is recognised by what it is.** The program it points at is matched by its own file name against
the players we know: browse to VLC and the field is filled with VLC's line, and a program we do not know leaves it
empty — **but only while the person has never written a Custom line of their own.** Once they have, Browse leaves
their line alone: a person may write the line first, install the player it is for, and come back to point at it.

12.7.4 **A player we have never heard of is started with the line the person wrote**, or with the video alone if they
wrote none (12.7.3.3). Nobody has to wait for a new version of this program to use their own player.

12.7.5 **The player the settings name is the player that starts.** One that understands no moment starts the video at
its beginning, and that is that. It is never quietly swapped for another that would seek better.

12.7.6 **The video players on Windows are found through .avi, .mp4, .mpg and .mkv, and not through .ts** (the
owner's words of 18 November 2026: *"Make that .avi .mp4, .mpg and .mkv (those are the most common)"*, and *"do not
use ts"*). `.ts` is also the ending of TypeScript files, and the editors registered for it were offered as players.
For each of the four, every place Windows keeps the programs for a kind of file is read: the program the ending
itself names, the lists under the ending, the person's own lists Explorer keeps, and the programs that say in
`RegisteredApplications` which kinds they open.

### 12.8 When it cannot be done

Every one of these is said plainly, and none of them is a double-click that silently does nothing:

12.8.1 **The video is not on this machine.** A sheet carries the path of the machine that made it; a sheet made on
Windows names a Windows path. **When the video is not at the path the sheet gives, it is first looked for in the
same folder as the sheet**, by the same name, by the owner's word of 18 November 2026: a wrong path is the most
likely reason it is not found, above all for sheets made of videos over a network path. Only when the
video is not there either does the status bar say that the video was not found on this machine, naming the path the
sheet gave.

12.8.2 **No player could be started.** Either the one the settings name is not there any more, or "the associated
player" is chosen and this machine says something we cannot unpick safely (12.7.2.3). A message says which of those
it was, names the kind of video, and points at **Settings > Videos**, where any player at all can now be chosen by
hand (13.5.1.3). **Nothing is started and the video is never handed to the system**: starting it at the beginning in
some other program would be answering a different question than the one the person asked.

12.8.2.1 **This machine says nothing at all about that kind of video** — it is not that we cannot unpick its
answer; there is no answer. Telling the person no, and sending them to a settings page to name a program by hand,
is the worst of both: they know what they want to open it with, and the machine has a window for exactly that
question. **So the desktop's own Open with dialog is opened** — Explorer's on Windows, the desktop's own chooser on
Linux — and the kind is associated from then on. The status bar says, in one line, that this video starts at its
beginning (12.7.1.1). Where that dialog cannot be opened at all, the person is told as 12.8.2 says and nothing is
started.

12.8.3 **The player would not start.** A message box says so, with what the system reported.

12.8.4 **The picture carries no block, or a damaged one.** Nothing is said; the double-click toggles full screen
(12.2.2, 12.6.3).

12.8.5 **No box of this program's ever asks which player to use**, and there is no setting about asking: the
player is what Settings > Videos names, and a double-click starts it. That is the owner's word of 17 November 2026,
and it replaced a box with a Start and a Cancel button that this paragraph used to ask for. The one window that can
appear is **the desktop's own Open with dialog** of 12.8.2.1, which is the desktop's and not this program's.

12.8.6 **The line of words could not be used** (12.7.3.4.6): a quote that is not closed, or a line longer than
anybody writes. A message box says which it is and points at Settings > Videos, and **nothing is started**. The line
is the person's own writing, so they can see what is wrong and mend it.

### 12.9 Videos already playing

12.9.1 **Videos already playing are left alone, and there is no setting about them.** This program closes no other
program, ever. That is the owner's word of 17 November 2026; it struck a setting that asked whether to close the
players already playing, and the closing with it. A person who wants a player closed closes it, in the program
they are looking at.

### 12.10 The video's path is untrusted too

The caps of 12.6 guard the reading of the block. The **path that comes out of it** is just as much a stranger's
writing, and it is about to be handed to a program. Most of this the carried-over player already does, and it stays
done:

12.10.1 The path must name a **video**: its ending must be one of the video endings this program knows — the list
that comes across with the carried-over player (12.5.3.5), which belongs to the program and not to any player, so it
is the same whichever player is chosen. Anything else is refused
with the message of 12.8.1, and nothing is started. A sheet cannot make this program open a document, a
script or a program.

12.10.1.1 **The order is: these checks, then the player.** The path is checked and the video looked for before
anything about a player happens, so that nothing is ever asked of the desktop (12.8.2.1), and nothing said about a
player, for a video that is not there.

12.10.2 The video must **be there**, and be a plain file (14.9). That is looked for away from the window and given up
on after **three seconds** (the owner's word of 18 November 2026; it was one), because a path on a machine that is
not answering can hold a filesystem for a long time, and a server whose disks have gone to sleep needs a moment. The
looking is done on a thread kept for this alone, never on the threads that decode pictures, and only one such look
happens at a time: a thread lost to a dead drive must never be a thread the pictures needed. A look given up on
counts as "the video is not on this machine" (12.8.1).

12.10.3 The video is always **a word of its own**, never pasted into a line that something else will take apart, and
a command that would run a shell is never run by this program (12.7.2.3).

12.10.4 The moment is a number, nothing before the start of a video and nothing beyond a hundred hours; anything else
is the start of the video.

12.10.5 Two more rules, which this program adds. **They are made by the program's own code, before the carried-over
player is asked to do anything**; that class is not edited for them (12.5.3):

12.10.5.1 **The path must be a path**: a drive letter or a network path on Windows, a slash on Linux, judged on the
path exactly as the sheet wrote it and before anything tidies it up. **A network path such as
`\\server\share\video.mpg` is opened like any other**, by the owner's word of 18 November 2026: *"remove any such
restrictions"* — a sheet of videos on the person's own server names them by that server, and the sheet itself came
from there. The risk is the owner's to accept: on Windows, opening a network path makes the machine contact that
server and offer it the person's login, so a sheet from a stranger can make it contact a stranger's server. **A web
address — anything with `://` in it — is refused** with the message of 12.8.1: a sheet never makes a player stream
something from the internet.

12.10.5.1.1 A drive letter, or a folder under a slash, can itself be somewhere on the network, mounted there by the
person, and a network path names a server directly. Either way the video is looked for as in 12.10.2, which gives up
after three seconds and says the video was not found.

12.10.5.1.2 **On Windows the player is given the path with backslashes** — `O:\films\a.mpg`, never `O:/films/a.mpg` —
because a player such as VLC does not open the second (found by the owner on 18 November 2026).

12.10.5.2 **A path that begins with a dash is refused** the same way. A player reads such a word as an instruction
to itself, and no sheet is going to instruct a player on this machine. This rule is about the path alone; a line of
words the person wrote themselves is their own business (12.7.3.4).

12.10.5.3 **A path holding a character that does not belong in one is refused**: a line break, a tab, anything
below a space, and above all a zero byte. A zero byte is the dangerous one — the check would be made on the whole
path and the player given only the part before it, so a different file would start than the one we looked at.

12.11 **Play video**, an action of chapter 11 answering to **Ctrl+Enter** to begin with — with both Enter keys, the one above the
right Shift and the one on the number pad, because a keyboard has two and a program has to answer them apart. It
starts the video the picture carries **at its beginning**, with the player and the line of words Settings > Videos
names, by everything chapter 12 already says. It has no menu entry of its own; 6.5 fixes what the menus hold.

12.11.1 **The block is read as the picture opens**, on the thread that reads it for a double-click and never on the
thread that draws (OR-5, 12.3.1.1). The picture is shown first and nothing waits on the reading (4.2). The answer is
kept with the picture, so a double-click or a Play video after it reads nothing at all. It is a second read of a
file the machine has just read, so it comes out of the machine's own cache and is not felt.

12.11.2 **A picture that carries a video says so.** A mark stands at the right of the status bar, after the
picture's details, drawn by the program itself so that it is the same on both systems and needs no icon theme.
**In the status bar it is a button standing on the bar**: the face a button has in the theme in use, an edge drawn
round it, and room on every side, so that it never reads as the bar's own end. It is as tall as the bar, so it
grows with the program's own size (6.9).

12.11.2.0 Whenever the status bar is not on the screen — in full screen, and in a window whose status bar the
person turned off — **the same mark stands in the top right corner of the picture itself**, see-through, by the
same rule the line of 10.3.1 follows. **There it is four times the size it is in the status bar**: a mark the size
of a line of words is lost on a picture that fills a monitor.

12.11.2.1 **A click on the mark plays the video**, exactly as the key does. Over the picture the click is the
mark's own and reaches neither the picture under it nor an edge band (7.11).

12.11.3 **On a picture that carries nothing, Play video does nothing and says nothing.** The mark is the answer to
"is there a video here", and it is not there.

12.11.4 **While the video player loads, the program shows that something is happening** (the owner's words of
17 November 2026: *"Sometimes it takes a few seconds before the player shows and there is no visual feedback that
anything is happening."*). From the moment a video is handed to its player, the busy mark of 7.7 shows — in the
status bar, or over the picture in full screen — and the pointer is the system's busy pointer. Both go as soon as
this program's window loses the focus to the player's window, when the start fails or the video is dropped, or after
10 seconds at most.

---

## 13. The settings

13.1 Settings open with **Ctrl+Shift+P** or from Edit > Preferences…, in **a window of their own**, not in a panel of
the main window and not as a page of it. Its shape is the shape of the owner's other chrono programs, and it is
settled:

13.1.1 the **pages stand as a plain list down the left** — General, Pictures, Thumbnails, Slideshow, Videos,
Keyboard shortcuts, and File types on Windows — one of them always chosen and marked as chosen. Not tabs, not icons,
not a tree. The window's title is **Chrono Viewer - Settings**;

13.1.2 the **settings of the chosen page fill the area on the right**, in framed groups, each under its heading,
with the spacing of the application requirements; nothing of another page shows;

13.1.3 **Restore Defaults** sits at the bottom left, under the page; **OK, Apply and Cancel** at the bottom right.
Every change takes effect at once (13.7.2). OK saves and closes; Apply saves and stays, and is greyed until something
changes, and greyed again when every change is set back: only a setting that really differs from what was saved
lights it, never a click that changes nothing; Cancel, Esc and the close button undo every unsaved change, and when
there is one they first ask **Unsaved changes** with **Discard alone on the left, Save and Cancel on the right**.
**Enter never presses OK.** Restore Defaults is 13.7;

13.1.4 the window is in the theme the person chose, like every other window of the program (6.7), and changes with
it the moment they change it on the General page. **It first opens 760 pixels wide for its content at 100%, and as
high as General needs to show without a scroll bar; that is also its least size**, and both grow with the program's
own size. A taller page scrolls. Where it would not fit — a small screen or a large scale — **it is kept to 90% of
the monitor and the page scrolls** rather than growing off the edge.

13.1.4.1 **The Keyboard shortcuts page is the one that does not fit.** It is one row for every action of chapter 11,
which no ordinary monitor holds, so the window is sized to the other pages and that page scrolls. A window sized to
it opened as tall as the screen, with every other page sitting in empty space.

13.1.4.2 **It comes back where it was left**, at the size it was left, like every window of this program; a
remembered size larger than the monitor in front of the person now is held to that monitor, and a window that would
hang off the edge is pulled inside it (6.6.1.1).

13.1.4.3 **A change of UI scaling scales the window's own size**: the size is kept as at 100%, so from 100% to 150%
the window becomes one and a half times as large, and back at 100% it is that size again. It is never worked out
again from the pages or from the first size, and it stays inside the monitor (13.1.4). **A new
language keeps the window's size**, and makes it only wider where the words no longer fit, never taller.

13.1.5 This chapter fixes which settings exist, what they mean and what they start as. **How they are arranged
within a page** — the order, the grouping, the wording beside each — is the builder's to lay out sensibly, in that
shape.

13.1.6 **Page Up and Page Down open the previous and the next page** of the list on the left, wherever the focus is
in the window (the owner, 13 December 2026, as in Chrono IP Scanner). A number box and a dropdown keep these keys
for their own use, and so do a dropdown's open list and the box that catches a new key. At the first and the last
page nothing happens.

13.1.7 **A check for updates never counts as a pending change**: the time the last check was answered and the version
the person chose to skip are the check's own records, not settings. They never light Apply, never make Cancel ask
Unsaved changes, and Discard never puts them back.

13.2 Everything is kept in **a file**, under the organisation `Chrono` and the program `Chrono Viewer`: on Linux
`~/.config/Chrono/Chrono Viewer.ini`, and on Windows `%APPDATA%\Chrono\Chrono Viewer.ini`. **Never the registry**,
which is where Windows would otherwise put them: settings nobody can see, copy, carry to the other machine or
delete without a registry tool. Nothing is written beside the program itself. Nothing is written into a picture's folder
either, with one exception that lasts a moment: the file a save writes beside the original before putting it in
place (7.12.3).

13.2.1 **A test, and the check at release time, may be given a settings file of their own** by naming it in the
environment the program is started in. Nothing else uses it, and a person never needs to know it exists.

13.3 **Page: General**, exactly the five groups of the application requirements, in this order:

| Group | Setting | Starts as |
|---|---|---|
| **Language** | Every language built into the program, each by its own name; the one in use when Settings opens at the top, the others in the order of their names; at most 20 rows shown. **A choice takes effect at once**, in every open window | The computer's language when the program has it, US English otherwise |
| **Theme** | Light, Dark, or Follow the system (6.7) | Follow the system |
| **UI scaling** | A slider from 50% to 200% (6.9), applied when it is let go; the arrow keys apply each step at once | 100% |
| **Check for updates** | Daily, Weekly, Monthly, Quarterly or Never, 30% wider than its longest choice, with **Check Now** to its right and its answer beside it (16.8); the answer belongs to one opening of the window, and a new window starts without it, except the note of a copy that cannot update itself | Daily |
| **Factory reset** | The application requirements' own words, and **Delete All Settings**, which asks first, with **Reset** in its question, and then deletes the settings file and the thumbnail cache and starts the program again, as the application requirements say (12.2) | — |

13.3.1 **Page: Pictures**, the program's own settings that stood on General before 2.0.74, under their old keys:

| Group | Setting | Starts as |
|---|---|---|
| **Open pictures at** | Fit to window never enlarging; fit to window; actual size; a percentage you type; or what the last picture was at (7.1) | fit to window, never enlarging |
| **Browsing** | Show the navigation arrows (7.11); Loop images (8.5.4.1); Mouse wheel zooms (off = navigates) | on; off; on |
| **Window** | Remember the window's location and size (the picture window alone); Show the status bar, with its key in brackets; Use the Esc key to exit the program (10.1.1) | on; on; on |
| **Recent pictures** | **Keep the last [ 10 ] pictures in File > Recent**, the number standing in the sentence, from none to ninety-nine, and under it **Clear list**. Turned off, File > Recent is empty and greyed. A lower number shows in the menu at once; the list itself is cut when it is written, so a number tried and cancelled loses nothing | on, ten |

13.4 **Page: Thumbnails**

| Setting | Starts as |
|---|---|
| Thumbnails: Large icons, Medium icons, Small icons or Details (9.0.1) | Large icons |
| Show the size in pixels as a column in Details, which means reading every file (9.0.4); the box says "Show the Dimensions column in Details (reads every file)" | off |
| Show the file name under each thumbnail, in the three icon views | on |
| How much disk the cache may use: 128 MB to 2 GB | 512 MB |
| A button that empties the cache, saying how much it holds now | — |

13.4.1 **Page: Slideshow** (10.7), by the owner's word of 19 November 2026.

| Setting | Starts as |
|---|---|
| Time per slide: 1 to 600 seconds | 5 seconds |
| Loop: after the last picture, go on at the first | on |
| Transition: None, Random, Fade, Fade through black, Push, Slide over, Wipe, Zoom in, Zoom out, Dissolve, Circle, Blinds | Fade |
| Transition time: 0.1 to 3 seconds | 0.5 seconds |
| Start in full screen | on |
| Keep the screen awake | on |
| Background color (10.7.9) | black |
| Fit mode: Cover, Contain, Fill, Intelligent (10.7.9) | Contain |
| Largest zoom, 0 to 100%, live only while Intelligent is chosen | 40% |
| Largest stretch, 0 to 100%, live only while Intelligent is chosen | 20% |
| Largest gap left, 0 to 50%, live only while Intelligent is chosen | 0% |
| Crop anchor from the top, 0 to 100%, live only while Intelligent is chosen | 33% |
| Pause mark opacity, 0 to 100% (10.7.2) | 100% |
| Show the countdown, its place, typeface, colour, size, weight, shadow, outline and opacity | off; top right |
| Show the file name, the same eight | off; bottom left |
| Show the picture details, the same eight | off; bottom right |

Each text starts in the program's own typeface, white, 16 points, regular, with a shadow, no outline and an opacity
of 100%. The fit mode and its four numbers stand together inside a border with no title, and so does the pause
mark's opacity.

13.5 **Page: Videos**

| Setting | Starts as |
|---|---|
| **Which player**, as a list of radio buttons (13.5.1) | The associated player |
| **The line of words that player is given** (13.5.3), which stands **under** the whole list of players and never between them | what we know for the chosen player |

13.5.1 **The list of players** is, in this order:

13.5.1.1 **The associated player** — the program this machine opens that kind of video with, worked out and started
by this program itself, never handed to the system (12.7.2). A different kind of video may open in a different
player, each told its moment.

13.5.1.2 **Every program on this machine that opens a video**, by the name a person knows it by, one radio button
each — the same ones the file manager offers under Open with, and not only the players whose switch for starting at
a moment we know. Only programs actually present are offered.

13.5.1.2.1 **A player we cannot tell a moment to is marked**: a small blue circle holding an `i` after its name,
drawn by the program itself so that it is the same on both systems, and on hover it says *"Note: this video player
will start playing from the start of the video."* Such a player still starts the video; it starts it at the
beginning, unless the person writes a line of words for it themselves (13.5.3).

13.5.1.3 **Custom**, with a **Browse** button that opens the disk, and the path of the chosen program beside it. A
machine may keep a player anywhere, and this also takes a player we have never heard of. It opens where this
machine keeps its programs: `/usr/bin` on Linux, which is the nearest thing it has to Program Files, and Program
Files itself on Windows.

13.5.1.3.1 **What Browse accepts**: a plain file this machine can run. A folder, a document, a thing that cannot be
run, or a **shell** (12.7.2.3) is refused the moment it is picked, with one line saying why, and the old choice
stays. A shell is refused because it would take the line apart a second time, which 12.7.3.4 exists to prevent.

13.5.2 **There is no "do not ask" setting and no box asking which player** (12.8.5), by the owner's word of
17 November 2026. This paragraph used to ask for both.

13.5.3 **The line of words**, under the whole list of players and never between them, for whichever player is
chosen — not for Custom alone:

13.5.3.0 **The field and its Reset button are live whenever a player is chosen**: the associated player, a player
found by name, and Custom alike (12.7.3.6). **There is one case where they are dead, and only one** — while no
radio button is chosen at all, which can happen only before the looking for the players (13.5.1) has come back,
since until then there is nothing to tick. There is no player for a line to belong to in that moment, and what
somebody typed into it could only be thrown away. **With Custom ticked and nothing browsed to yet, what is typed
is Custom's line** and is kept like any other (12.7.3.5, 12.7.3.7); the page asks for Browse (13.5.1.3).

13.5.3.1 a text field holding the words that player is given, with the variables of 12.7.3.1 in it;

13.5.3.2 **directly under it, a line that explains them**, in these words or better: *`%video%` is the video, and
where you put it is where it goes. `%seconds%` is the moment, as `62.250`. `%milliseconds%` is `62250`. `%clock%`
is `00:01:02`. Example: `--start-time=%seconds% %video%`*;

13.5.3.3 choosing a player fills the field with the line we know for it (12.7.3); what the person then writes is
remembered for that player, and **Reset to what we know** beside the field puts ours back;

13.5.3.4 the field may be left empty: the player is then started with the video alone (12.7.3.3).

13.5.5 **Page: Keyboard shortcuts.** Every action of chapter 11 on its own row, with the keys it answers to and the
words it is known by — the same words as its menu entry, so the two can never drift apart. **The list scrolls
inside one frame of its own**, whole on all four sides, with its scroll bar inside that frame at the right, as the
example of the application requirements (19.2) shows; the page itself never scrolls and has no heading.

13.5.5.1 A key is changed by pressing the new one, not by typing its name. A **[ + ]** at the end of a row adds
another key to that action, and each key has a way to take it off again. **An action with several keys has them one
under the other**, each with its cross after it, every cross on the page in one column, and the [ + ] once, on the
action's first line, by the owner's word of 19 November 2026.

13.5.5.2 A key already taken is answered as 11.1.2 says, and an action may be left with no keys at all (11.1.3).

13.5.5.2.1 **Escape stands on the first line, greyed**, before every action: "Back, stop slideshow, close
thumbnails, exit full screen" and the key, with no cross and no [ + ]. It cannot be set (10.1.1); pressed in the box that waits for a new key, it cancels the box.

13.5.5.3 **Restore defaults on this page puts every key back** to what chapter 11 lists, and says that it did
(13.7).

13.6 **Page: File types** (Windows only). The picture types **in four columns, read downwards**, with a button,
**Register the selected file types**, that registers Chrono Viewer for the ticked ones, so that it stands in
Windows' own Open with and Default apps lists. Windows itself guards which
program actually opens a type, and no program may take that over (17.2.2 says the same about the installer's tick): the page says so in one line, and names where in Windows the person chooses it. On Linux the
page is not there: the desktop settles that itself.

13.7 **Restore Defaults asks first** ("Restore the default values on this page?", Cancel the default), then puts
every setting of **the page being shown** back, and says nothing afterwards. On the Videos page that includes the
lines of words: every one goes back to what we know, and the ones for players we never heard of are emptied. Like
every other change, it shows at once and Cancel undoes it.

13.7.1 **The three buttons are not settings and are not undone by Cancel**: emptying the thumbnail cache (9.7.5),
emptying the list of recent pictures (13.3), and registering the program for the ticked file types (13.6) all happen
the moment they are pressed, and Cancel does not undo them. Each button says so in its own words, and each says what
it did afterwards. A button that acted and then appeared not to have would be worse than either.

13.7.2 **Every change takes effect at once**, as the application requirements say: the person sees what they choose
as they choose it, the theme, the scale and the language included. **Cancel puts everything back** to what it was
when the window opened or Apply was last pressed.

13.7.3 The theme, the scale and the language are kept under `appearance/theme`, `appearance/scale` and
`appearance/language`; a settings file of before 2.0.74 has them moved there once, and nobody loses a choice.

13.8 A settings file that is damaged, or from a newer version, is used as far as it can be read; anything else falls
back to the defaults above. It never stops the program from starting.

### 13.9 Remembered, but not settings

These are kept with the settings (13.2) and come back as they were, but they stand in **no page of this dialog**:
they are what the person last did, not what they chose. **Restore defaults does not touch them**, since it works on
the page being shown and they are on none. Everything that *is* on a page — the theme, the scale, what a picture
opens at, the status bar, the folder view, the cache size, the player and its line of words — is a setting, and
Restore defaults does put those back (13.7).

| What | Starts as |
|---|---|
| The window's state, size and place (6.6) | an ordinary window, 6.6.1 |
| Whether the strip shows (9.10.2) | not showing |
| The widths of the columns in Details (9.0.3) | what fits the headings |
| What the folder is sorted on, and which way (8.2) | by name, upwards |
| The pictures in File > Recent, as many of them as 13.3 says (6.5.9.2) | empty |
| The keys the person has set (11.1), each action under a name a machine reads | nothing: every action answers to what chapter 11 lists |
| When the last check for a newer version got an answer (16.8.2) | never |
| The version the person chose Skip this update for (16.8.5.1) | none |
| The last folder the person picked, which is where a picker opens with no picture on the screen (6.5.1.1) | the Pictures folder on Windows, the home folder elsewhere |
| The last folder a player was taken from, kept apart from the one above so that looking for a program never moves where the pictures are (13.5.1.3) | where this machine keeps its programs |
| Where every window of the program other than the picture window was left (6.6.1.1) | each window as its own page says |

---

## 14. When things go wrong

14.1 **Where things are said.** The rule is about who is interrupted, and it is this:

14.1.1 Anything about the pictures themselves — one that cannot be read, one that is gone, the end of the folder,
the video that is not on this machine — is said in the **status bar**, on the right, for eight seconds, and in full
screen as the line of 10.3.1. The person is browsing; they are not stopped. Two other kinds go there too, for the
same reason — they are worth seeing and worth nothing at all compared with the picture: the program's own housekeeping when it goes wrong, such as
settings or a cache that cannot be written (14.7, 9.7.6); and what a save did or refused to do (7.12).

14.1.2 Only something the person must do something about is a **message box**: a player that could not be found or
would not start (12.8.2, 12.8.3), a line of words that could not be used (12.8.6), a folder that could not be opened
from the Open dialog, and the one question of 7.12.6.1 — whether to encode a JPEG again when it cannot be turned
without loss. These five are the whole list, and they are rare by design.

14.1.3 **A new message replaces the one before it**; they never pile up. Someone holding the arrow key through a
folder of damaged files sees one line changing, not a stack.

14.1.4 Nothing is ever only written to a log, and the program keeps no log file.

14.2 **A picture that cannot be decoded** — truncated, damaged, empty, or not a picture at all — leaves the previous
picture on the screen and says in the status bar: `That picture could not be read: <file name>`. Going on to the next
picture works normally. A folder full of damaged files can be walked through from end to end.

14.3 **A picture too large to hold in memory** says `That picture is too large for this machine: <file name>` and
leaves the previous one on the screen. The program does not die, and it does not freeze while trying.

14.3.1 "Too large" is a number, not a guess. **The program works it out itself**, from the width and height the file
declares, before anything at all is made for that picture; it does not rely on the reader to refuse. Qt's own reader
has a smaller limit of its own, which this program raises to its own limit by whatever means the Qt it is built
against offers.

14.3.1.1 The room a picture would take is **four bytes for every pixel**, or eight where the file says it holds more
than eight bits a colour. A picture is refused when that is more than **2 GB**, and also when it is more than
**half of the memory the machine has free at that moment**, because showing a picture also costs a copy of it while
it is being drawn, and a machine with a gigabyte free must not be pushed into swapping for a picture. A
100-megapixel scan is about 400 MB and opens on any ordinary machine.

14.3.1.2 This whole chapter rests on the size being knowable first. **A reader that cannot say how large the
picture is before decoding has its picture refused** — whichever format it is, whichever set it came from — and the
person sees `That picture could not be read` (14.2). That is the gate (4.2.0), and it is why a wide list of readers
costs nothing. **A file whose reader cannot say how large it is, is refused** before anything is
made for it, and the person sees `That picture could not be read` (14.2). There is no case in which this program
decodes a picture whose size it does not already know, and therefore no need to make Qt's own limit mean different
things at different moments — which could not be done anyway, since that limit belongs to the whole program and
several pictures are decoded at once (14.3.3).

14.3.1.3 This check comes first for **every** kind of picture, an animated one (4.6.1) and an `.svg` (4.2.2.2.2)
included: nothing is created for a picture whose declared size is already too large.

14.3.2 Making a thumbnail of such a picture is refused the same way, and the grid shows the mark of 9.6 — **unless it
is a JPEG**, which is read already scaled down without ever holding the whole picture, and is therefore allowed
however large it is. A folder of enormous scans, which are almost always JPEGs, still shows its thumbnails.

14.3.2.1 **A JPEG as the reader itself names it from the file's contents, never by the ending of its name**: a PNG
called `holiday.jpg` is a PNG, and it is decoded whole like any other PNG.

14.3.2.2 **And never by asking the reader whether it can scale.** Readers of other formats answer yes to that
question and then decode the whole picture and shrink it afterwards, which is exactly what the limit is for: a PNG
declaring sixty thousand pixels each way would be let through by such a question and would run the machine out of
memory on every visit to that folder. Another format joins this exemption only by **a change to this document**,
after somebody has checked with that Qt that it really does decode at the smaller size.

14.3.2.3 **The picture the person is looking at comes first.** Whatever room and whatever threads it needs, it
gets before anything read ahead (8.6) and before any thumbnail (9.5); those wait, and are dropped if they must be.
Nothing the person did not ask for is ever in front of what they did.

14.3.3 **What is being decoded is counted too.** Several pictures may be decoded at once — the ones read ahead
(8.6) and the thumbnails (9.5) — and a folder of 100-megapixel scans would otherwise ask for several gigabytes at
the same moment and put the machine into swap. The decodes in progress together may ask for no more than **1 GB**,
counted from the declared sizes before they start; a decode that does not fit waits for its turn, and one that is
too large for the budget on its own runs alone.

14.4 **A file that cannot be opened says why, where the system says why.** The program's own sentence is always the
same — `The picture could not be read: holiday.jpg.` — and the system's own words for the reason follow it, as a
sentence of their own: `Permission denied.`, `No space left on device.`, whatever it happens to say. Where the
system gives no reason, the first sentence stands alone. The two are deliberately **two** strings and not one with
a place marked in it (16.7), so that the program's sentence is translated once however many reasons there turn out
to be, and the reason itself is somebody else's writing and is shown as plain text (14.10).

14.5 **A file that disappears** between being listed and being shown says so in the status bar, and what was on the
screen stays there (14.2). The program never walks on by itself: moving through the folder is the person's doing
(1.4.3).

14.6 **A drive pulled out** while browsing: 8.8.

14.7 **The cache or the settings cannot be written** (a full disk, a read-only home): **the person is asked what to
do about it.** They are never left in the dark, and the program never pretends the writing worked.

14.7.1 The question says what happened and, where the system gives one, why — `The settings could not be written.`
and `No space left on device.` — and it offers the choices that make sense for what was being done, from Abort,
Retry, Ignore, Cancel and Exit. Retry writes again. Ignore goes on as though the writing had worked.

14.7.2 **The settings are written while the window is still there**, before it closes, so that there is somewhere
to put the question. A write that fails as the person is closing the program therefore offers three: Retry; Ignore,
which closes it and loses the settings; and Cancel, which means the close never happened at all and leaves them
where they were.

14.8 **No crash, ever, on any input.** Every fault that is ever found in reading a file comes with a test built from
the file that caused it (chapter 18.4).

14.9 **Everything that is not a plain file is left alone** (4.1.2). A pipe, a device, or a link to one, named as
though it were a picture, is never opened: reading one can hold a thread until the machine is restarted, and a
folder of them would take every thread the program has and leave the person looking at nothing. This is checked
before a file is opened, for the picture being shown, for every thumbnail, and for the video of a sheet (12.10.2).

14.10 **Words that came from outside are shown as words, never as instructions.** A file's name, a path out of a
sheet, whatever a player says when it fails, and whatever comes back from the check of 16.8 are all written by
somebody else (16.8.4.3). Wherever this program shows such a
thing — the status bar, the line over the picture, a message box, the title bar — it is shown as
**plain text**: never as text that may hold links or pictures or styling of its own, so that nothing in a name can
make this program fetch anything or show a person something to click. Anything longer than 300 characters is cut
with an ellipsis, and characters that would move the text about are dropped.

---

## 15. How fast it must be

Measured on an ordinary machine of 2026 with a solid-state disk. These are requirements, not wishes.

15.1 The window is on the screen within **one second** of the program being started.

15.2 A 24-megapixel JPEG is shown within **400 milliseconds** of being asked for.

15.3 Moving to a picture that was read ahead (8.6) shows it within **50 milliseconds**.

15.4 The folder view opens **at once**, with grey squares that fill in; it never waits for a single thumbnail. The
strip appears at once in the same way when it is turned on (9.10).

15.5 A folder of twenty thousand pictures is listed within **two seconds**, and the picture shows before the folder
is listed at all (8.4).

15.6 The window answers every key and every click within **100 milliseconds**, whatever is going on in the
background. The one exception is a click in the bands of 7.11, which waits out the machine's double-click time on
purpose and says so. Nothing that reads a disk or decodes a picture ever runs on the thread that draws the window.

15.7 The double-click that starts a video: the block is read, the player is worked out and the player is told to
start, all within **200 milliseconds** for a sheet of up to a thousand thumbnails. Five things are not counted in it,
because they are not the program's own work: how long the player itself takes to open; how long the machine takes to
answer which program it opens that kind of video with (12.7.2), which on some machines is a small program of its own,
and which is asked for once and kept for as long as the program runs; the time the desktop's own Open with dialog
stands on the screen waiting for the person (12.8.2.1); and the looking for the video itself
(12.10.2), which on a drive that has gone away takes its whole second before giving up, while a video that is simply
there is found in no time at all.

---

## 16. Version, licence and credit

16.1 The version is one number in one place, the `project(chrono-viewer VERSION x.y.z)` line of the top-level
`CMakeLists.txt`, and everything else takes it from there: the About box, the packages, the Windows installer.

16.2 It starts at **1.0.0**. The last part goes up with every release; the middle with a new feature; the first when
the owner says so.

16.3 Every source file carries the same AGPL-3.0-only header with the owner's copyright. `LICENSE` holds the full
text. **No other copyright notice appears in any file this project wrote.** The folders that are not ours — the
source of zlib, of the JPEG library and of the KDE readers, kept for the Windows build (3.2.2.0) — each keep their
own notices as their licences require, and are not touched.

16.4 The licence notices and texts of **everything that ships** — Qt's, zlib's, the KDE readers' and the JPEG
library's — go in a folder named `licences` beside the program, in every package. That is their requirement and it
is met honestly, and it is the only place a person can read those terms, so it is never left out. Because the packages carry Qt's libraries themselves
(3.3), that folder is the only place a person can read those terms, so it is never left out.

16.5 The About box follows **section 6 of the owner's application requirements** for every chrono program (the
owner, 7 December 2026), and F1 opens it. It is a window: it can be resized and is remembered where it was left.
16.5.1 It shows the program's icon, 80 by 80 pixels at 100%, in the top-left corner; beside it the name and version in
bold at 1.4 times 11 points, the copyright notice, and the link to `https://github.com/rob-vandenberg/chrono-viewer`,
the three lines together exactly as tall as the icon, measured by what shows.
16.5.2 Below them the licence field: **only the text of the `LICENSE` file**, its hard breaks taken out, in a text
box of 580 by 286 pixels including its 1-pixel border, the text 12 pixels inside the border, and beside it, 6 pixels
away and outside the border, a scroll bar 18 pixels wide, as tall as the box, always shown, with arrows at both ends.
16.5.3 **Check for Update** (16.8.3), 150 by 36, at the bottom left, its answer 16 pixels after it in a room 320
pixels wide that wraps; **Close**, 100 by 36 and the default button, at the bottom right. The answer stands centred on
the row of buttons and never makes the row taller. **A copy not installed from a package has no Check for Update**
(the owner, 7 December 2026): as the box opens it says that it cannot update itself, starting at the left margin where
the button would stand, in a room as wide as the button, the gap and the answer together (486 pixels at 100%).
16.5.4 The room: 18 pixels around the content and between the icon and the lines, 18 between the icon and the licence
field, 24 between the licence field and the buttons. The content first opens at 640 by 480 pixels, which is also its
least size; made larger, the licence field takes all the extra room. Every size is at 100% and grows with UI scaling.
16.5.5 Every word is 11 points, grown with UI scaling. The colours are the named colours of the program's theme, as
the application requirements give them for the About window: the window, the text, the field, the borders, the scroll
bar's groove and handle, the buttons, the link and selected text. It has a minimize button, like every window.
16.5.6 The licence text has the keyboard when the box opens: Up and Down scroll a line, Page Up and Page Down a page,
Home and End go to the start and the end, and Escape closes the window.

16.6 Credit to the project that inspired this one goes on the owner's website, in his own words. It is not in the
source and not in the About box (0.4).

### 16.7 Written so that it can be translated, and translated into Dutch

16.7.0 The language works as the application requirements say: the translations live inside the program, a new
language shows at once in every open window, and the Windows setup writes the language of the machine it installs
on as the first choice. The build step that gathers the texts is `update_translations`.

16.7.1 **Every string the person can see goes through Qt's own translation call**: window titles, menus, buttons,
the status bar, every message of chapter 14, the About box, the settings pages.

16.7.2 **No sentence is built by gluing pieces together.** Languages put their words in different orders, so a
message is one whole string with places marked in it for what varies — `That picture could not be read: %1`, never
`"That picture could not be read: " + name`.

16.7.3 **Anything counted is written so that a language with other plural forms can be translated**, using Qt's own
way of saying that, rather than `1 picture(s)`.

16.7.4 **What is not for the person is deliberately not translatable**: the keys the settings are stored under
(13.2), file names and paths, the words given to a video player (12.7), and anything else a machine reads.
Translating one of those breaks the program in that language, which is the usual way this goes wrong.

16.7.5 **The translator's tool will be Poedit**, which the owner already uses. Qt's own translation files convert to
Poedit's and back with `lconvert`, which comes with Qt, so no decision about file formats is needed now and nothing
in the code changes when that day comes.

16.7.6 A test holds this to it (18.10), because a rule nobody checks lasts until the first hurry.

16.7.7 **The Dutch translation is inside the program**, by the owner's word of 18 November 2026: not a file beside
it, but built into the program itself when it is built, so it is there however the program was started. **Qt's own
words in Dutch are built in with it**, so that with Dutch chosen Qt's own windows and buttons — the file pickers
among them — speak Dutch too, and a person never sees half the program in one language and half in the other. Every
text of the program is in the translation; `translations/chrono-viewer_nl.po` is the file Poedit edits.

16.7.8 **US English is the primary language**, by the owner's word of 18 November 2026: the source of every text,
the language the program is developed in, and every new text is written in US spelling. **UK English is a
translation** of it, `translations/chrono-viewer_en_GB.po`, built in like Dutch; it holds only the texts that are
spelled differently, and a text it does not hold shows in US English. A machine whose own language is UK English
starts in UK English, any other English in US English.

16.7.9 **The translations are updated only at milestone versions**, by the owner's word of 18 November 2026, never
after each change to the code. Between milestones a text added since the last update shows in US English whatever
language is chosen, until the next milestone translates it.

### 16.8 Updates

16.8.1 The program finds a newer version of itself on GitHub, downloads it, checks it and installs it, after the
person agrees, exactly as the owner's Chrono IP Scanner does (by the owner's word of 7 December 2026, version 1.2.68).

#### The automatic check

16.8.2 **How often is the person's**, in Settings > General (13.3): **Daily, Weekly, Monthly, Quarterly or Never**.

16.8.2.0 The texts, titles and buttons of the update window are those of the application requirements: Update, Skip
This Update alone at the left, and Close; Stop alone while it downloads, asking first; Cancel while it installs,
asking first; Restart and Later at the end. The Windows setup is named `chrono-viewer-<version>-x64-setup.exe`.

16.8.2.1 The automatic check runs shortly after the start when that time has passed since the last check that GitHub
answered, and then every hour while the program runs. **Never** means no automatic check.

16.8.2.2 A failed automatic check stays silent and is tried again later.

16.8.2.3 A check never delays the window coming up (15.1) and never runs on the thread that draws it (15.6).

#### The check by hand

16.8.3 The **Check for Update** button in the About box (16.5) always checks, even when the setting is Never.

#### How an update is found

16.8.4 The program knows how it was installed: from the `.deb`, from the `.rpm`, or by the Windows setup.

16.8.4.1 It reads the releases of `https://github.com/rob-vandenberg/chrono-viewer` and offers the newest release
above its own version, compared number by number, that carries the file for that install:

| Installed from | File in the release |
|---|---|
| Debian package | `-amd64.deb` |
| Red Hat package | `-x86_64.rpm` |
| Windows setup | `-setup.exe` |

16.8.4.2 A copy that was not installed by an installer is never updated this way, and says so.

16.8.4.3 The answer is a stranger's writing (14.10): only the version, the file's name, address, size and SHA-256
fingerprint, and the release page are taken from it, and a release page outside this program's own releases is
never offered.

#### The offer

16.8.5 An **Update available** window says which version is available and which version the person has. It has a
link to the release notes on GitHub, and the buttons **Download** (the default), **Skip this update** and **Cancel**.

16.8.5.1 A skipped version is not offered again by the automatic check.

16.8.5.2 When the automatic check finds an update, the window waits until the main window is on the screen, and it
never takes the keyboard from someone who is typing. When Check for Update finds one, the About box closes and the
window comes forward.

#### The download

16.8.6 The download goes to the Downloads folder, shows its progress and can be stopped.

16.8.6.1 It is checked against GitHub's SHA-256 fingerprint of the file. A file that does not match is never kept or
installed.

#### Installing

16.8.7 **Linux:** the update is installed through the system's own software installer, which asks for the password
itself. The program then offers **Restart** and **Close**:

16.8.7.1 **Restart** closes the program and starts the new version.

16.8.7.2 **Close** closes only that window. The program keeps running the old version until it is started again;
Check for Update in the About box brings the window back with Restart.

16.8.7.3 **Windows:** the program closes, then the setup runs and starts the new version.

#### Privacy

16.8.8 The requests to GitHub carry only the program's name and version. This is the one thing in the program that
reaches the network, and the person turns the automatic check off in one place (16.8.2).

#### Answers in the About box

16.8.9 The About box shows the other answers itself: checking, already up to date, GitHub could not be reached, and
not installed with an installer. The last is said as the box opens, in place of the Check for Update button, which
such a copy does not have (16.5.3).

---

## 17. Installing

17.0 **The application icon is `art/chrono-viewer.svg`, and every builder takes it from there and from nowhere
else** (the owner's rule of 8 December 2026: the icon is the SVG in `art/` named after the project). The Windows
`chrono-viewer.ico` is made from it at every build (`src/tools/icon_maker.cpp`, sizes 16 to 256) and never kept in
git. Every other file in `art/` is the owner's tryout and never goes into git. The background version stays in
`packaging/icons/`. It is the owner's own, the blue square of the chrono family; Linux and Windows are what this
program is for (3.6). It is the
icon of the program this project replaces, which is his drawing and not anybody else's, carried over on 15 November
2026 with only its name changed. It goes into the installer, the desktop entry, the AppStream file, the packages,
the window and the About box. **Nothing in this document waits on the owner any more.**

17.0.1 **The Windows program file carries its own icon** (the owner's words of 18 November 2026: *"why does it not
show the proper icon? Even the old app chrono thumbnails viewer has its icon, but not chrono viewer"*). Open with,
Explorer and the taskbar take a program's icon from its file, so `chrono-viewer.exe` holds `chrono-viewer.ico`
itself, not only the window it draws once it runs.

17.1 Linux: a `.deb` and an `.rpm`, built by a script in the project. They install the program, its own Qt libraries
and **every image reader of 4.1.0, Qt's own and the KDE set alike**, its desktop entry, its icon in the usual sizes, its AppStream file and its licences folder.

17.1.1 **The Linux release is built inside a container, on a deliberately old system**, as the owner's other chrono
programs are built. A program built on an old system runs on newer ones; the other way round it does not. So:

17.1.1.1 the builder image is **Ubuntu 22.04**, made once from a recipe in the project and kept, and made again only
when that recipe changes;

17.1.1.2 into it go the things a build needs and the system does not have: a g++ new enough for C++20, CMake, the
packaging tool, `patchelf`, **the KDE set of image readers, built there from its own source against our Qt**
(3.2.0), **the JPEG library** (3.2.1.1), **the standard tool that turns a JPEG**, which the test of 18.4.3 compares ours
against and which never ships, and **Qt, installed by `aqtinstall`** — the same way the Windows build gets its Qt. The
version of Qt is written in the recipe. The system's own Qt is never used and never looked at;

17.1.1.3 the project goes in **read only**, and only the files a build needs are copied inside it, never the whole
folder, because the folder holds files that are not for anybody else's eyes;

17.1.1.4 what is fetched once — Qt, the packages, the compiler's cache — is kept between builds, so a second build
is minutes rather than an hour, and a build never needs the network twice;

17.1.1.5 the program folder that comes out carries **Qt's libraries and plugins beside the program** (3.4.1), found
there and not on the machine: the program is told to look beside itself for its libraries, and Qt is told where its
plugins are, so that neither depends on anything the machine happens to have set. Both packages are made from that
one folder.

17.1.1.6 **The program folder is installed whole, in one place** — `/opt/chrono-viewer` — with a link to the program
in the usual place for programs, so that typing its name works. The desktop entry, the icon, the AppStream file and
the licences folder go where each system expects them.

### 17.1.2 What the packages ask of the machine

17.1.2.0 **What the package carries**: the program, its own Qt, every image reader of 4.1.0 — Qt's own and the KDE
set — and the JPEG library of 3.2.1.1, all beside the program and found there. **zlib is the one thing taken from
the machine**, because it is on every machine of every age; the package says it needs it, in that system's own name.

17.1.2.1 The program carries its own Qt, but Qt needs system libraries that a fresh machine does not always have:
the X11 and Wayland pieces, the keyboard-handling ones, fonts, the system bus, OpenGL, and **what a secure
connection needs** for the check of 16.8: the system's secure-connection library, which Qt's own plugin loads while
running and which therefore no check of shipped files can catch (17.1.3.2.1), and the machine's store of trusted
certificates. Without those the check fails on a fresh machine and nobody can see why. On Windows the system's own
is used and nothing is needed. **Each package therefore
names exactly what it needs, in that system's own names**, so that installing it brings those in. The owner's other
chrono programs already carry such a list for the same Qt, and it is the place to start.

17.1.2.2 The packaging tool writes **only the dependencies we list**. Nothing is worked out from the shipped files:
a tool that did that would see Qt's own libraries inside the package, decide the machine must provide them, and the
package would refuse to install anywhere.

### 17.1.3 A release that has not been seen to run is not a release

17.1.3.1 Every package is **installed and tried in a bare container**, through that system's own package manager, as
an ordinary person and not as the machine's owner: the `.deb` in a bare **Ubuntu 22.04** and a bare **Debian 12**,
the `.rpm` in a bare **Fedora 43** and a bare **openSUSE Leap 16** — the four systems 3.6.1 promises. A release that
fails any of them is not a release.

17.1.3.2 Three things are checked in each, because starting alone proves little:

17.1.3.2.1 **nothing is missing**: every library and every plugin the package shipped is asked what it needs, and
not one answer may be "not found". This is what catches a system library left out of 17.1.2.1, which is the
commonest way a package like this fails;

17.1.3.2.2 **the program runs**: started with no screen to draw on, it is still running after eight seconds rather
than having died. It is given a settings file with the check of 16.8 set to **Never**, so that building a release
never reaches the network;

17.1.3.2.3 **it can open a picture of every format that shipped** (4.1.0), one file each — `.psd` among them — so
that a reader left out of the package is found here and not by the owner.

17.1.3.3 **Two ways in, used by nothing but these checks and the tests**, because a bare container has no screen and
no person: the program can be started so that it **says which of a list of files it could read, and stops**; and it
takes the settings file it is given in its environment (13.2.1), which is how the check of 17.1.3.2.2 sets the
update check to Never. Neither appears in a menu, neither is in chapter 11, and a person never needs to know they
exist.

17.2 Windows: `chrono-viewer_<version>_x64_setup.exe`, built by a script on the Windows machine with **Inno Setup**,
which is what the owner's other chrono programs use, with the same flow as those: welcome, licence, all users or just
me, folder, one tick, ready, installing, finish with "Launch Chrono Viewer".

17.2.1 One tick: **A desktop icon**, off. **The installer always puts Chrono Viewer in Open with and Default apps**;
there is no tick for it (the owner's words of 18 November 2026: *"no need to make that an option. chrono viewer IS a
picture viewer."*).

17.2.2 The installer writes the registry entries that let Windows offer the program in Open with and in Default apps,
and removes them again when the program is uninstalled. **Where it writes them follows the choice the person made on
the installer's own "all users or just me" page**: for all users, the machine's own part of the registry, which is
why that choice asks for an administrator; for just me, this person's part alone. The button of 13.6, pressed later
in the running program, always writes this person's part only (5.8).

17.2.3 The flow named in 17.2 is the whole of it: those **eight** steps, one tick on the ticks page (17.2.1), the
licence page showing `LICENSE`, and Rob Vandenberg as the publisher. Where the installer's own way of asking "all
users or just me" is a dialog of its own before the welcome page, that is accepted — it is how that tool asks, and
the other chrono programs ask the same way. The builder needs nothing from the owner's other installers beyond
this.

17.2.4 **The installer brings Microsoft's C++ runtime with it** (the owner's words of 19 November 2026): the program
needs the runtime of the compiler it was built with, or a newer one, and against an older one it crashes as it starts
without a word. The installer looks at the runtime's libraries in the machine's system folder, and **where one is
missing or older than the one the program was built with, it installs the runtime automatically and silently**, with
Microsoft's own installer of it; a newer runtime is left alone. The runtime belongs to the whole machine, so it needs
an administrator: an install for all users already is one, and an install for just me asks Windows for it once. If
the runtime is still missing or older afterwards, the installer says so, rather than leave a program that does not
start.

17.3 The desktop entry and the registry say which picture types the program opens: **every format that shipped in
that package** (4.1.0), not only the few of 4.2, so that `.psd` and `.xcf` can be opened from the file manager like
anything else.

17.4 **No release built before is ever deleted, by any script, ever** — a rule, not scope, like the three of 2.0. A
script deletes only what that same script made in that same run. A release of a version that is already there replaces that one file and touches nothing else
in the folder; everything else that was there stays. **This one is a rule, not scope** (2.0): breaking it once
destroyed every release of the previous project, and those versions cannot be rebuilt.

17.5 No script holds the name of a machine or of a user folder. Tools are looked up, or named by an environment
variable given on the command line.

17.6 Nothing is signed; the scripts say so where it matters.

---

## 18. Tests the program must pass

18.1 Tests run under CTest, built with the project. Every one of them is unambiguous: its result never depends on
what ran before it, nor on timing; it answers every window it opens; it leaves nothing behind; none takes longer than
twenty seconds.

18.2 **Reading a sheet**: the carried-over tests come across — a real sheet of three thumbnails read back, and the
same sheet damaged in five ways, including the input that once ran a reader out of memory.

18.2.1 **They are ported to Qt Test**, because they were written for another framework and this project uses Qt's
own (3.4). The port is mechanical — each test becomes a slot, each comparison becomes Qt's — and **what the tests
feed in and what they expect does not change by one byte**: the sheets they build, the five ways they damage one,
the numbers they check. That is the part that matters, and the port is checked against the old test file line by
line before the old one is left behind.

18.2.2 The same holds for the player's tests, which come across the same way (12.5.1, 12.5.2). **Those tests build their own
sheets**, so the builder can make a sheet for any further test without knowing anything about the
format: that is the only way a block is ever made in this project, and the program itself never writes one.

18.3 **Which thumbnail was clicked**: points inside each rectangle, in the margin, in the gap between two, outside
the picture, and on the exact edge — each of them also on a sheet the person has turned a quarter, a half and three
quarters (7.10.5, 12.4.1.1), and on a sheet carrying an EXIF orientation.

18.4 **Hostile pictures**: a truncated JPEG, a zero-byte file, a text file named `.png`, a picture whose header
claims a size it does not have, and a sheet whose block claims counts far beyond the caps of 12.6. Each one must fail
by itself and leave the program working.

18.4.1 **One picture of every format of 4.1.0 opens**, and a reader that is missing is told apart from a picture
that is broken (14.2).

18.4.2 **Saving a turn** (7.12): the original untouched when the writing fails half way; a link never followed; a
file that cannot be written refused with nothing changed; a folder that cannot be written in refused; a picture
holding more than one picture refused; **a thumbnail sheet refused, with its block still there afterwards**
(7.12.4.1); the command dead on a picture that is not turned and on a format we cannot write (7.12.1, 7.12.6.2); a
PNG and a TIFF written again, turned, with what they carried still in them (7.12.6.0); and after any save, the file
on disk holding what the screen showed, with every other file in the folder unchanged to the byte.

18.4.3 **Turning a JPEG without loss** (7.12.6): a picture whose sides are multiples of the block, saved and read
back **pixel for pixel the same as the standard tool turns it, with its EXIF and colour profile still there**; one whose sides are not, where the program
asks rather than trimming; a picture carrying an EXIF orientation, which afterwards reads as upright and is not
turned twice; and one carrying a small copy of itself, which afterwards carries none.

18.5 **The order of a folder** (8.2): by name including numbers, capitals and accents; by date, by type and by
size; each of them turned round; the tie-break of 8.2.0.3; and that changing the order leaves the picture being
shown where it is (8.2.0.1).

18.6 **The settings**: defaults, round trip, a damaged file, a file from a newer version — including the ones added
late: the chosen player, the Custom path, the line of words per player, the theme, the scale, how often to check for
a newer version, and everything 13.9 lists.

18.7 **The player**: the words are made by this program's own code (12.5.3.6), and the tests check them there, not
in the carried class. For each line of 12.7.3, that the words come out as that player wants them; that every
variable is filled in, including one used twice and one not used at all; that `%video%` stays one word when the path
holds spaces and quotes; that a line without `%video%` still gets the video at the end; and that a player we have
never heard of is started with what the person wrote. These ask the carried-over class for the words it would use,
and **no test ever starts a real player** (18.1: a test leaves nothing behind). The carried class is asked only
what it knows: which players are here, and what this machine opens a video with. Also: a line with an unbalanced
quote and one of 3000 characters, both refused (12.8.6); a Custom path that is a folder, a document and a shell, all
refused (13.5.1.3.1); a video whose own name holds `%seconds%`, which must come out unchanged (12.7.3.4.2); and that
with no player to be found, **nothing is started and nothing is handed to the system** (12.8.2).

18.8 **The cache**: an entry found again, an entry rejected because the file changed, an entry rejected because the
scale changed (9.7.1), the rounding to a multiple of 32, a cache over its limit trimmed, a damaged cache thrown
away.

18.9 **Updates** (16.8): how this copy was installed; the newest release above this version that carries this
install's file, compared number by number; a release without that file, a version that is not three numbers, and a
release page outside this program's own, each passed over; a skipped version not offered by the automatic check but
offered by Check for Update; the fingerprint checked, a file that does not match thrown away; and the answers in the
About box. **No test ever reaches the network, downloads or installs anything**: the answer is given to it.

18.10 **Every string the person can see is translatable** (16.7): a test walks the program's own strings and fails
on one that was written straight into the code, and on a message built by gluing pieces together.

18.11 **What is remembered** (13.9): each of those values written, the program started again, and the same value
read back — including the window's state, the folder view, the sort order and the strip.

18.12 **One running program** (5.6): a second start hands over and ends; a connection left behind by a program that
died is taken over; two starts at the same instant both end well. Each of these gives the program a connection name
of its own (5.6.2.4), so no test ever meets another test or the owner's own running copy.

18.13 **What a picture opens at** (7.1): each of the five choices, including that "keep what the last picture was
at" carries the zoom and that a picture which could not be read changes nothing.

18.14 **The edge bands** (7.11): where a band lies for a picture smaller than the window, for one zoomed in, and
for a picture area too narrow to hold two; that a press which moves is a pan and not a step; that a waiting click is
dropped when a key is pressed, the picture changes or a dialog opens; that a second click the machine does not call
a double-click leaves the first to act; and that the bands are dead in the folder view and on the strip.

18.15 **The video's path is untrusted** (12.10.5): a path on the network, one beginning with a dash, one holding a
line break, a tab or a zero byte — each refused, and nothing started.

18.16 **The limits** (14.3): a picture whose declared size passes 2 GB, one that passes half of what is free, and
several decodes at once against the 1 GB budget, with the picture being shown going first (14.3.2.3).

18.17 **Emptying the cache touches nothing else** (9.7.6): a folder that is not ours, a link pointing out of it, and
a file in it that is not one of our thumbnails — none of them touched.

18.18 **Words from outside are shown as words** (14.10): a file name holding mark-up, one holding a link, one 5000
characters long — each shown as plain text and cut.

18.19 **The rest of chapter 12**: a late answer dropped (12.3.1.2), and a video whose kind this machine says
nothing about asking the desktop rather than refusing (12.8.2.1) — as far as that can be tested without opening the
desktop's own window, which no test of ours ever does.

18.20 **The folder being watched** (8.7): a picture added, one removed, and the one being shown deleted.

18.21 **Hostile pictures of the other kinds**: a frame of an animated picture claiming no delay (4.6.2), a drawing
claiming an enormous size or holding a link to somewhere else (4.2.2.2), and a pipe, a device and a folder named
like pictures (4.1.2).

18.22 **No picture file is written except by the one action that writes one** (2.2.1): after a run through every
action the program has **but Save the rotation** — turning, copying, the strip, the folder view, a video started,
the folder watched, a double-click on a sheet — every file in the folder is as it was, to the byte and to the moment
of last change.

18.23 **The zoom** (7.2, 7.3): the steps, the snap to 100% and to the fitting scale, the one snap where they meet,
the smaller steps of a held key, the limits at either end, and what each of the five opening choices gives.

18.24 **Starting the program** (5.1 to 5.4, 5.7): with a picture, with a folder, with several paths, with a path
that is not there, with nothing, and with a folder holding no picture.

18.25 **The small things that are easy to leave untested**: the recent pictures, as many as 13.3 says, and what happens when one is gone
(6.5.9.2); Copy picture, which must carry the turn (6.5.9.3); Show in file manager with a name holding a space, a
comma and a quote (6.5.9.1); a file whose name says nothing and whose content is a picture (4.5); and the Dimensions
column, read in the background, sorted only when it is all in (9.0.4).

18.26 What is **not** tested automatically, because it needs eyes: that the picture looks right, that full screen is on
the right monitor, that each of the three themes looks right. Chapter 20 lists those for the owner to try
by hand.



---

## 19. The choices made, and why

Twenty places where more than one answer was reasonable. **The owner settled them all on 15 November 2026**; they are
written here with their reason, because a builder who knows why a thing was chosen builds it right, and because
anyone asking later deserves the answer. None of them is open.

19.0 Two of them are marked below as close calls. That says only how the decision felt, not that it is still being
made: **every one of them is built exactly as this document says, and only the owner may reopen one.** The
builder does not build the other way, does not offer both, and does not add a setting to choose between them, since
chapter 13 fixes what settings there are.

19.1 **One running program: a second start hands over its picture, raises that window and ends itself** (5.6).

19.1.1 The brief first said the opposite — every start its own window and its own process — on the reasoning that
it removes a class of faults and a dependency. **The owner reversed it on 15 November 2026**, and he was right: that
reasoning is a convenience for whoever writes the code, not for the person using the program. Five pictures opened
from the file manager became five windows or four silently ignored files; a setting changed in one window did not
reach the others; and each window kept its own 512 MB of pictures read ahead. It is also not how the owner's other
programs behave.

19.1.2 It needs no library: Qt can do it (5.6.1). The previous project used one only because it had inherited it.

19.2 **What a picture opens at is a setting, and it starts at "fit to window, never enlarging"** (7.1).

19.2.1 The reason for that default stands: a small picture blown up to fill a large screen is a blur that tells a
lie about the picture.

19.2.2 But the brief first made it the only behaviour, and threw the zoom away at every picture. **The owner
changed that on 15 November 2026**: the person says what a picture opens at, including keeping the zoom of the
previous one, which is the only way to compare two pictures at the same magnification.

19.3 **The folder does not wrap round to begin with** (8.5.4): next at the last picture does nothing and says so.
Stopping tells the person where they are; wrapping takes them silently back to the first picture and that sense is
lost. **This was one of the two close calls**, and it was looked at again on 17 November 2026, as this paragraph
said it would be: the owner made it the person's own choice — **Loop images** on the General page (13.3), off to
begin with, so what this paragraph settled is still what a machine that has never run this program does.

19.4 **Animated GIF and WebP play by themselves** (4.6). A viewer showing a frozen animation looks broken to anybody
who opens one.

19.5 **The wheel zooms, and Ctrl+wheel goes to the next picture** (13.3). Most photo viewers do it the other way
round; this is what the owner's hands already know, and he is the person using it.

19.6 **The name Chrono Viewer** (1.5). It says what the program is, it sits in the chrono family, and it does not
claim to be about thumbnails: a thumbnail sheet is one thing it opens, not what it is.

19.7 **Up and Down zoom, and Ctrl with an arrow pans** (11). It is what the owner's present viewer does, and there
are no scroll bars for Up and Down to work on. **This was the other close call**: Up and Down are the keys many
people reach for to move inside a tall picture, and muscle memory already held was judged worth more than other
people's convention. It too may be looked at again once the program is in use.

19.8 **The icon and the settings dialog came from the owner** (17.0, 13.1), and both arrived on 15 November 2026:
the icon is his own from the program this project replaces, carried over with only its name changed, and the dialog
has the shape of his other chrono programs. They were the last two things in this document that waited on him, and
nothing waits on him now.

19.9 **Qt 6.8 is the minimum, and no machine's own Qt is ever used** (3.1.1, 17.1.1). One thing from chapter 6.7
decides that number: **asking the machine whether it is set to dark or light**, which Follow the system needs
(6.7.3) and which arrived in Qt 6.5. The minimum is set two versions above that because it costs nothing — the Qt
is ours to install (17.1.1), both of the owner's machines already have 6.10, and a newer Qt is a better Qt for
everything else in this program.

19.9.0 **This paragraph used to give a second reason, and that reason was wrong.** It said that telling Qt to be
light or dark whatever the machine says arrived in 6.8, and that Light and Dark (6.7.1, 6.7.2) would rest on it.
The coder was told to check it before relying on it, did so on 15 November 2026, and found that **the call exists
and does nothing**: measured with Qt 6.10.2 on the owner's own machine, on X11 under KDE, with Qt's own style and
with the system's, with the event loop running and a window on the screen, `QStyleHints::setColorScheme()` changed
neither the colour scheme it reports back nor one colour of the palette. The old paragraph also called the
alternative "hand-colouring that goes wrong on one system and not another", and that was wrong twice over: it is
exactly what the owner's other chrono programs do, successfully, and 6.7.7 of this document already asks for it —
Qt's own style that can be coloured, with the colours built for light and for dark from Qt's own. So **Light, Dark
and Follow the system are built as 6.7.7 says**, the one call this program asks of Qt is the one that works, and
the minimum of 6.8 stands on its own merits rather than on a call that does not do what it says.

19.9.1 That minimum used to be a problem, and is not one any more. Building against a distribution's Qt would have
meant choosing between the newest features and the oldest machines; Ubuntu 24.04, a long-term release many people
still run, carries Qt 6.4. The owner's other chrono programs had already solved this: **build inside a container on
a deliberately old system, with a Qt installed into that container, and ship Qt with the program.** Chrono Viewer
does the same (17.1.1). The age of the machine and the version of Qt stop being one question, so the brief can ask
for both: a package that runs on Ubuntu 22.04 and a Qt as new as we like.

19.9.2 The cost is a package of perhaps sixty to ninety megabytes instead of five, and a first build of an hour. The
owner judged both worth it, and the second is paid once because the container keeps what it fetched.

19.10 **The folder can be sorted by name, date, type or size, up or down** (8.2), and the folder view has four
shapes — large, medium and small icons, and a list with columns (9.0.1). The brief first allowed one order only, by
name, and one grid. The owner changed it on 15 November 2026: a person looking at photographs wants them in the
order they were taken at least half the time, and a list with columns is how everyone sorts anything.

19.11 **The picture can be turned on screen, a quarter at a time** (7.10), and nothing is written unless the person
then saves it (7.12, added later the same day). The
brief first had no rotation at all, because rotating belongs to editing. That was wrong: turning the view is the
same kind of thing as zooming. Frames out of videos and pictures from telephones arrive on their side constantly.

19.12 **A strip of thumbnails can be shown under the picture, and nothing is read for it while it is off** (9.10).
The brief first had only the full-window grid, which means leaving the picture to see the folder. Most viewers have
the strip because it is how a person picks through a folder.

19.13 **The person chooses the theme: Light, Dark, or Follow the system** (6.7). The brief first said the program
always follows the machine and has no theme setting, reasoning that a viewer should not disagree with the desktop
around it. The owner struck that out: **software does not choose a person's theme.** Following the system is the
right default and nothing more than that; somebody who wants a dark viewer on a light desktop, to look at pictures
against something quiet, is entitled to have it and does not have to explain why.

19.14 **English only, but written so it can be translated** (2.12, 16.7). The brief first said simply "no
translations". The owner means to translate it one day, with Poedit, as he does his other programs. Putting every
string through the translation call from the first line costs a habit; doing it afterwards means going through every
file in the program and missing some. So: English ships first, and **the Language field stands on the General page
from the start** (the owner's word of 17 November 2026), so that the day the first translation arrives no code has
to change.

19.15 **The Videos page is an editor, not a fixed list** (13.5, 12.7.3). The brief first had a list of players we
knew and a table of switches written into the program, so a player we had wrong, or had never heard of, needed a new
version of the program to fix. Now the person sees the line of words their player is given, with the variables in
it, and can change it. The table we know becomes what the field is filled with, not a law.

19.16 **A video is never handed to the operating system** (12.7.1). The brief kept a last resort where, if we could
not work out which program opens that kind of video, the video was given to the system to open. The owner struck that
out on 15 November 2026, and he is right: the system opens the video at its beginning, which answers a different
question than the one the person asked by double-clicking a thumbnail. Now nothing is started, the person is told
why, and the Custom field means any player at all can be set up by hand.

19.17 **A click in the edge bands waits out the double-click time** (7.11.6). That is simply how a single click is
told from a double one, and it is what lets a double-click near the edge of a sheet still start the video while a
single click there steps through the folder. It applies to the bands alone. What it costs is in 7.11.10, and the
bands can be turned off (13.3).

19.18 **The program may ask whether a newer version exists** (16.8). The brief first said the program never
touches the network at all — no update check, nothing — which came from the viewer this project replaces, where the
update check was one of the things taken out. The owner reversed it on 15 November 2026: he wants to know when he
has released a newer version of his own program, which is a different thing from a program phoning home. So it asks
GitHub, nothing else, for one number; it sends nothing about anybody; it is set to Daily, Weekly, Monthly or Never;
and at Never the program touches the network not at all.

19.19 **As many formats as the readers we ship can open, and the KDE set is shipped** (4.1, 3.2.0). The brief first
fixed a short closed list, reasoning that a format nobody asked for is a reader nobody has tested. The owner struck
that out on 15 November 2026: he wants his Photoshop and GIMP files to open like anything else. He is right, and the
reason the first rule gave was wrong twice over — the safety never came from the list but from refusing any picture
whose size cannot be known before decoding (14.3.1.2), and a viewer that will not open a `.psd` sends the person
looking for another viewer.

19.20 **Chapter 2 is scope, not law, and a turn can be saved** (2.0, 7.12). The brief wrote every narrow decision
as a prohibition — no editing, no slideshow, no metadata, no printing, the menus and keys as closed lists. The owner
struck that tone out on 15 November 2026: what he has not asked for does not get built, which is a different thing
from a rule that it may never exist, and **no document of this project overrules him** (0.6). Three lines stay
rules, because they protect the person or his own work: nothing fetched to draw with, nothing asked at the first
start, and no picture written except where the person asks. In the same breath he asked for a turn to be saveable,
which is the first of those later versions arriving early.

19.20.1 **A turned JPEG is saved without loss** (7.12.6), which the owner settled the same day. Encoding it again
would have cost a little quality at every save, for a thing people do to holiday photographs all the time. So the
JPEG library joins Qt, zlib and the KDE readers (3.2.1.1), used for that one thing and nothing else. Where a
picture's sides make an exact turn impossible, the program says so and asks rather than trimming a few pixels
quietly.

---

## 20. What the owner must see working, before it is a version

20.1 A picture opens from the file manager, and from the command line, and by dropping it on the window.

20.2 Zoom in, zoom out, actual size, fit, pan with the mouse; the zoom in the status bar agrees with what the eye
sees.

20.3 Through a folder of several hundred pictures with the arrow keys, fast, without a blank window between two
pictures.

20.4 Full screen on the second monitor, and out of it again, with the window back where it was.

20.5 The folder view on a folder of a few thousand pictures, in all four of its shapes: it opens at once, fills in while scrolling, and
opens the picture that was double-clicked.

20.6 The same folder a second time: the thumbnails are there immediately.

20.7 **A sheet made by Chrono Thumbnails: a double-click on a thumbnail starts the video at that moment**, with the
machine's own player, and with a player chosen by hand.

20.8 **A sheet made by the other program** (42 thumbnails, a path from another machine): read correctly, and the
missing video reported plainly.

20.9 A double-click on an ordinary picture: full screen, nothing else.

20.10 A folder with a damaged picture in it: walked through from end to end without a crash and with the damaged one
reported.

20.11 All three themes (6.7): **Light** chosen on a machine set to dark and staying light; **Dark** chosen on a
machine set to light and staying dark; and **Follow the system**, where changing the machine's own setting while the
program is running changes the program with it. Each one changes the moment it is chosen, the settings window
included.

20.12 **One running program**: with the program open, double-clicking another picture in the file manager brings
*this* window to the front with that picture in it, and no second window appears.

20.13 **The window comes back as it was left**: maximised, then closed and started again; and an ordinary window
moved and resized, then closed and started again.

20.14 **Sorting**: a folder sorted by date in the Details view, the heading clicked again to turn it round, and then
next and previous walking the folder in that order with the folder view closed.

20.15 **Turning**: a frame out of a video, lying on its side, turned upright with one key; the next picture starting
straight; and a **sheet** turned a quarter, where a double-click still starts the video at the right thumbnail.

20.16 **The strip**: turned on with its key, the current picture marked in it, a click on another thumbnail opening
that picture; turned off, and nothing read for it afterwards.

20.17 **A player of your own**: a player we have never heard of, set up by hand on the Videos page with its own line
of words, starting a video at the right moment; and the line of a player we do know, changed and then put back with
"Reset to what we know".

20.18 **How large the program draws itself**: the slider at 50%, at 200% and back to 100%, every window following at
once, the thumbnails in the strip and the folder view growing with it, and **the picture, its zoom percentage and a
double-click on a sheet unchanged by any of it** (6.9.3).

20.19 **The edges of the picture**: the pointer at the left edge bringing up the button, a click anywhere in that
edge going back one, the same at the right, the faded button at the last picture — and **a double-click near the
edge of a sheet still starting the video** (7.11.6).

20.20 **What a picture opens at**: each of the five choices of 7.1 tried, "keep what the last picture was at"
included, by stepping through a folder at 300%.

20.21 **The check for a newer version**: the About box's button, with the machine on the network and with it
off; the setting at Never and nothing going out at all; and the release page opening in the browser when there is
one to see.

20.21.1 **Saving a turn**: a photograph from a telephone lying on its side, turned upright and saved, opening
upright afterwards in another program; and the same on a read-only file, refused with the reason.

20.21.1.1 **A sheet is never saved over**: a thumbnail sheet turned on screen, Save the rotation refused with the
reason, and the double-click still starting the video afterwards.

20.21.2 **The formats**: a `.psd` from Photoshop and a `.xcf` from GIMP opening like any other picture; an animated
`.gif` playing; an `.svg` sharp at 400%; and the About box listing what this copy can open.

20.21.3 **Saving a turn on a JPEG**: a photograph whose sides are a multiple of the block, turned and saved, with
the file no larger and no softer than it was; and one whose sides are not, where the program asks rather than
trimming.

20.22 The `.deb`, the `.rpm` and the `setup.exe` installed, the program started from the menu, and uninstalled again
cleanly. The bare-container tests of 17.1.3 run as part of building the release, so by the time the owner sees a
package it has already started on four systems that have nothing of ours on them.
