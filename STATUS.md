# Status

## Now

**Version 2.0.81**: the About window is **CAboutBox, the one every Chrono program shares**, copied unchanged; the
program's own About window and its tests are gone. F1 and Help > About Chrono Viewer open it, with the license read
from the file `LICENSE` of the installation (beside the program on Windows, in the package's documentation folder on
Linux). Check for Update answers beside its button, a copy not installed from a package included. Every scroll bar
has no arrows and rounded ends, as the application requirements say. `REQUIREMENTS.md` 16.5 and 16.8.9.

**Version 2.0.80**: scroll bars as the application requirements style them: no border, the handle 2 pixels from the
sides and none from the ends, and the groove's own colour in both themes.

**Version 2.0.79**: the answer beside Check Now asks for the height it needs at the width it really has, so an answer
no longer makes Settings taller or brings up a scroll bar on General. `REQUIREMENTS.md` 13.1.4.

**Version 2.0.78**: a check for updates never counts as a pending change in Settings: an answered Check Now no longer
makes Cancel ask Unsaved changes, and Discard no longer puts the time of the last check back. **Page Up and Page
Down** open the previous and the next page of Settings, wherever the focus is, except in a number box or a dropdown.
`REQUIREMENTS.md` 13.1.6 and 13.1.7.

**Version 2.0.77**: Qt is given `-nograb` at every start on Linux, so no open dropdown or menu takes the keyboard
and mouse of the whole desktop; the program reads its own arguments without it, so it is never taken for a picture.
An unused function of the Slideshow page is gone, and the build has no warnings.

**Version 2.0.76**: Settings > Keyboard shortcuts is one list that scrolls inside a frame of its own, whole on all
four sides, with the scroll bar inside it, as the example of the application requirements shows; before, the whole
page scrolled and cut its frame off at the bottom. The answer beside Check Now belongs to one opening of Settings: a
new window starts without it, as in Chrono IP Scanner. `REQUIREMENTS.md` 13.3 and 13.5.5.

**Version 2.0.75**: in Settings, the **Unsaved changes** question has Discard alone on the left and Save and Cancel
on the right, as the application requirements say. **Apply lights only when a setting really differs** from what was
saved: a click that changes nothing, such as one on the slider's handle that does not move it, leaves it greyed, and
a value changed and set back greys it again. A setting never stored, written at the value its page shows, no longer
counts as a change. `REQUIREMENTS.md` 13.1.3 and 13.3.

**Version 2.0.74** (`decisions/D-038.md`): **the owner's application requirements win** (`REQUIREMENTS.md` 0.7).
The scaling and theme code is copied whole from Chrono IP Scanner: UI scaling from 50% to 200% with Noto Sans 10
points as 100%, the theme's 51 named colours with `--dark` and `--light`, the program's own icon sets on buttons and
in its own message boxes (none on Windows buttons), every message box the shared one. **Settings** is "Chrono Viewer
- Settings", 760 wide and as high as General needs, in framed groups; General holds Language, Theme, UI scaling,
Check for updates (with Quarterly and Check Now) and Factory reset; the other settings of General moved to the new
page **Pictures**. Every change takes effect at once; OK, Apply (greyed until a change) and Cancel at the right,
Restore Defaults at the left, which asks first; Cancel with changes asks Discard, Save or Cancel; Enter never presses
OK. The theme, scale and language are kept under `appearance/`, moved once from their old keys. **One restart** for
the update and the factory reset, which deletes the settings file and the thumbnail cache. The update window has the
master's texts, titles and buttons, and the Windows setup is `-x64-setup.exe` and writes the machine's language. The
About box is 640 by 480 with a minimize button. File sizes are counted in 1024s and written KB, MB, GB. The tests
run offscreen on a screen of 1920 by 1080, and General is checked at all 31 scales. `REQUIREMENTS.md` 6.7, 6.9, 13,
16.5, 16.7 and 16.8.

**Version 1.2.73**: the icons on buttons and in the program's own windows follow the program's theme, not the
desktop's: on a desktop with the dark Breeze icons and the Light theme, OK, Cancel, Retry, Ignore, Close and the file
pickers' icons are drawn with the light Breeze set, and the other way round; a set without a light and dark version
is left as it is. The application icon is the owner's new drawing in `art/chrono-viewer.svg`. `REQUIREMENTS.md` 6.7.8.

**Version 1.2.72**: the application icon is `art/chrono-viewer.svg`, which every builder reads; the Windows icon is
made from it at every build; every other file in `art/` is the owner's tryout and never goes into git. The licence
file has its hard breaks inside sentences taken out. `REQUIREMENTS.md` 17.0.

**Version 1.2.71**: a copy not installed from a package has no Check for update in the About box; as the box opens it
says that it cannot update itself, starting at the left margin where the button would stand, in a room 526 pixels
wide. Every answer of the check stands centred on the row of buttons and never makes it taller, so the licence field
keeps its 302 pixels. An `.rpm` copy whose package records answer after the box has opened shows the button once they
do. `REQUIREMENTS.md` 16.5.3 and 16.8.9.

**Version 1.2.70**: the About box follows section 6 of the owner's application requirements: an 80-pixel icon, 18
pixels around and between the parts, the licence field of 629 by 302 with the text 12 pixels inside its border and
its own scroll bar beside it, outside the border, always shown, 24 pixels down to buttons of 36 pixels high (150 and
100 wide), the check's answer 16 pixels after its button in a room 360 wide, a content of 689 by 496, 11 points, and
the mandatory colours of both themes. Up, Down, Page Up, Page Down, Home and End scroll the licence. `REQUIREMENTS.md`
16.5.

**Version 1.2.69**: the About box is laid out by what shows, as the owner measured it: the text starts 16 pixels after
the icon, the three lines are together exactly as tall as the icon (the name level with its top, the link's underline
with its bottom), and the licence field starts 16 pixels below it; the field holds only the text of `LICENSE`. The
README's two About screenshots are taken again. `REQUIREMENTS.md` 16.5.

**Version 1.2.68** (`decisions/D-037.md`): **the repository is public** at
`https://github.com/rob-vandenberg/chrono-viewer`, with a README in the style of Chrono IP Scanner's and screenshots
of made-up pictures in both themes. **The About box is the one of Chrono Vault** (F1): the icon with the name and
version, the copyright and the repository link exactly as tall as it, the licence text below, Check for update and
Close. **The program updates itself as Chrono IP Scanner does**: the newest release carrying this install's package
is offered, downloaded into Downloads, checked against GitHub's SHA-256 fingerprint and installed through the system's
installer, or the setup on Windows; a version can be skipped. `REQUIREMENTS.md` 3.5.1, 4.1.0.5, 13.9, 16.5 and 16.8.
Private network addresses are no longer private words, by the owner's word.

**Version 1.2.67**: the minor version goes to 1.2, by the owner's word; the program is otherwise the same as 1.1.66.

**Version 1.1.66**: **UI scaling works like a photocopier**, live, without a restart: every control is sized,
placed, hit-tested and drawn by Fusion at its 100% size into a painter laid exactly over it, so it keeps its shape —
buttons, dropdowns and their arrows, number boxes, sliders and scroll bars; the words in it are drawn in its own
font; tick boxes, round buttons, group boxes, list rows and menus are drawn at their scaled size directly.
`REQUIREMENTS.md` 6.9.2.

**Version 1.1.65**: **the settings window fits at 50%**, checked on the real screen. A row of the page list is no
longer scaled twice; every control is told the style's sizes changed after a change of scale; Qt's 14-pixel least
line height in dropdowns and fields scales; only the height of the room around a control's contents scales; the
window's size is the last one the person gave it; a page wider at the new scale widens the window; Cancel remembers
the size of the scale it goes back to.

**Version 1.1.64**: **UI scaling scales everything, not only the words** — a layer of our own over Fusion
(`src/scaled_style.{h,cpp}`) scales every size of the style, the room around a control's contents and the spacing,
so whatever fits at 100% fits at every scale; the settings window's first size scales its inside alone, the desktop's
title bar staying as it is. `REQUIREMENTS.md` 6.9.2.

**Version 1.1.63**: **the settings window first opens at 730 by 650** for the whole window at 100%, and **650 is
also the least height**, by the owner's word; a taller page scrolls instead of making the window taller. (1.1.62
changed only the number, and the tallest page still made the window about 850 tall.) `REQUIREMENTS.md` 13.1.4.

**Version 1.1.61**: the UI scaling slider on Settings > General goes **in steps of 5%**, shows **a mark every 25%
above it**, and has **half a line of empty space above and below it**, by the owner's word. A saved scale between two
steps is read as the nearer one. `REQUIREMENTS.md` 6.9.1 and the General page table.

**Version 1.1.60** (`decisions/D-036.md`): **a change of UI scaling scales the settings window's own size**, from the
person's size kept at 100%, inside the monitor; it no longer jumps to nearly the monitor's height. **A new language
keeps the size** and only widens where the pages need it. `REQUIREMENTS.md` 13.1.4.3.

**Version 1.1.59**: on the Keyboard shortcuts page, Escape stands on the first line, greyed: "Back, stop slideshow,
close thumbnails, exit full screen", by the owner's word.

**Version 1.1.58**: on the Keyboard shortcuts page the order is Full screen toggle, Thumbnails, Thumbnail strip,
Slideshow start/pause, Slideshow stop, by the owner's word.

**Version 1.1.57** (`decisions/D-035.md`): **Escape is fixed and backs out one level at a time** — the slideshow,
Thumbnails, full screen, and the program only if "Use the Esc key to exit the program" is ticked. "Leave full screen,
or quit" is gone; the actions are Full screen toggle, Slideshow start/pause and the new **Slideshow stop** (S).
`REQUIREMENTS.md` 6.5.2, 10.1.1, 10.7, chapter 11, 13.3 and 13.5.5.2.1.

**Version 1.1.56** (`decisions/D-034.md`): on the Keyboard shortcuts page, **an action with several keys has them
one under the other**, every cross in one column and the [ + ] on the first line. `REQUIREMENTS.md` 13.5.5.1.

**Version 1.1.55** (`decisions/D-033.md` 14): **Escape stops the slideshow again after a menu or the picker has been
used.** The menu bar held the keyboard focus and kept Escape for itself; the picture view now holds the focus.

**Version 1.1.54**: each of the slideshow's three texts and its pause mark has an **opacity**, 100% to begin with;
the fit mode and its four numbers stand inside a border. `REQUIREMENTS.md` 10.7.2, 10.7.8 and 13.4.1.

**Version 1.1.53**: an Intelligent slide that leaves bars above and below stands in the middle, with equal bars, by the
owner's answer to Q109. `REQUIREMENTS.md` 10.7.9.4.

**Version 1.1.52** (`decisions/D-033.md` 12): **the slideshow's background color, and how the picture fills the
screen** — Cover, Contain, Fill and Intelligent, the four modes of the owner's slideshow card, with Intelligent's
four numbers on the page, live only while it is chosen. `REQUIREMENTS.md` 10.7.9 and 13.4.1.

**Version 1.1.51**: the texts of the slideshow go up to **144 points**, by the owner's word (was 96).

**Version 1.1.50** (`decisions/D-033.md` 10): **a paused slideshow shows a pause mark** — a see-through white circle
of 150 points with two black bars, centred across the picture at two thirds of its height — and says nothing in
words when it pauses or resumes. `REQUIREMENTS.md` 10.7.2.

**Version 1.1.49** (`decisions/D-033.md` 9): **Space in Thumbnails with nothing selected starts the slideshow at the
first picture of the folder**, by the owner's word. The slideshow keeps running behind the Settings window, and the
countdown stands below the other texts in a shared place, both as the owner decided. `REQUIREMENTS.md` 10.7.1.

**Version 1.1.48** (`decisions/D-033.md`): **the slideshow.** Space starts it from the picture on the screen and
pauses and resumes it; Escape stops it and does nothing else; in Thumbnails, Space starts it from the selected
picture. A new Slideshow page: time per slide, Loop, twelve transitions and their time, Start in full screen, Keep
the screen awake, and the countdown, the file name and the picture details over the picture, each in one of six
places with its own typeface, color, size, weight, shadow and outline. The details come from a reader of our own
for JPEG, TIFF, PNG, WebP and HEIC. Next picture keeps Right and no longer answers Space. `REQUIREMENTS.md` 2.3
withdrawn; 2.8, 4.7, 9.4.5, 10.1.1, 10.6, 10.7, chapter 11, 13.1.1 and 13.4.1.

**Version 1.1.47** (`decisions/D-032.md`): **Open folder and Open picture never open in the program's own folder.**
With no folder known they open in Windows' Pictures folder, and in the home folder on Linux. Still open: why some runs
on the development machine are slow to show the picker and do not see the remembered folder (the debug versions
1.1.46.1 and 1.1.46.2 showed the time passes inside Qt's own setup of the window).

**Version 1.1.46** (`decisions/D-031.md`): **in Thumbnails, each row is only as tall as its tallest picture needs**,
between a 21:9 picture and the square; each picture stands at the bottom of a borderless block, black on a dark theme
and white on a light one, right on its name; the shapes are read from the headers first, so nothing moves when the
thumbnails arrive. Our own grid; twenty thousand pictures lay out in about 3 milliseconds. `REQUIREMENTS.md` 9.0.4,
9.2.1, 9.2.1.1 and 9.6.

**Version 1.1.45** (`decisions/D-030.md`): **the Windows setup brings Microsoft's C++ runtime** and installs it,
silently, where the machine's is missing or older than the one the program was built with. On a Windows 10 machine
with runtime 14.34 the program crashed as it started, without a word; it is built with 14.50. `REQUIREMENTS.md`
17.2.4.

**Version 1.1.44** (`decisions/D-029.md`): **Plus and Minus step through the four views in Thumbnails**, Plus
towards Large icons and Minus towards Details, no further than either end, as Ctrl+wheel does; a held key steps once,
and Up and Down keep moving the selection. `REQUIREMENTS.md` 9.0.1, 9.4.5 and chapter 11 say so.

**Version 1.1.43** (`decisions/D-028.md`): what 1.1.42 misread put right. **File > Open folder and File > Open
picture open in Details**, and after that each in the view it was last left in; **Thumbnails view starts in Large
icons** on a first run, and Restore defaults puts back Large icons; the row on Settings > Thumbnails says
**Thumbnails**. `REQUIREMENTS.md` 6.5.1.1.1, 9.0.1.1, 9.0.1.4 and 13.4 say so.

**Version 1.1.42** (`decisions/D-028.md`), by the owner's word: **Play video answers to Ctrl+Enter** (both Enter
keys), in the picture and in Thumbnails view alike, and plain Enter plays nothing; **Enter opens the selected picture
in Thumbnails view** and closes it; the View menu entry **Folder view is called Thumbnails**; a first run starts in
**Details**; and the Dimensions box says **(reads every file)**. `REQUIREMENTS.md` 6.5.2, 9.0.1.2, 9.0.1.4, 9.1,
9.4.2, 9.4.5, chapter 11, 12.11 and 13.4 say so; the line of 9.4.2 recorded wrongly on 17 November is gone.

**Version 1.1.41** (`decisions/D-027.md`): **the strip under the picture, part two of chapter 9**. T and View >
Thumbnail strip turn it on and off, and whether it shows is remembered, off to begin with. One row of thumbnails, 64
pixels at 100%, no names, in the order of the whole program; the picture on the screen is marked and kept in sight.
In a window it takes its own room and the picture is fitted again; in full screen it lies half-transparent over the
bottom of the picture, with the line of text and the clickable edges stopping above it. It is hidden while the folder
view is open and comes back when it closes. A click opens a picture, the wheel and dragging scroll it, and nothing of
the mouse goes through it. Nothing is read for it while it is off. **Chapter 9 is complete.**

**Version 1.1.40** (`decisions/D-026.md`): **the folder view, part one of chapter 9**. Shift+T opens it over the
picture in four shapes — Large, Medium and Small icons and Details — chosen in View, stepped through with Ctrl+wheel
and remembered; choosing one from View while a picture is on the screen opens it. The thumbnails are made in the
background, what is on the screen first, and kept in a cache on disk that is trimmed once a run and deletes only its
own files. Details sorts by its headings for the whole program; the Dimensions column, off to begin with, reads the
sizes in the background and is the fifth order. Ctrl+Enter or a double-click opens a picture, Enter plays the
selected picture's video, Escape closes it before it leaves full screen, and only the keys of 9.4.5 act while it is
open. **Settings > Thumbnails** is back. **The strip is part two**, not built yet.

**Version 1.1.39**: **the video beside the sheet plays on Windows**: the player is given the path with backslashes
(`O:\films\a.mpg`), because VLC does not open `O:/films/a.mpg` (the owner proved it by hand; 12.10.5.1.2). **A
network path in a sheet is opened directly**, by the owner's word, web addresses still refused (12.10.5.1); the video
is given **three seconds** to be found (12.10.2). The icon entries of 1.1.38 are removed again: the blank Open with
icon was only Windows' cache, cleared by a restart. One reviewer round of two; nothing real.

**Version 1.1.38**: **a language chosen takes effect at once** (`REQUIREMENTS.md` 13.3, 13.7.2): every open window
says its words again the moment a language is picked, through `src/said_again.h`; Cancel puts the one before back.
**US English is the primary language** (`en_US`), **UK English a translation** (`translations/chrono-viewer_en_GB.po`,
empty for now), and the Language field lists English (United Kingdom), English (United States), Nederlands, sorted
by name (2.12, 16.7.8). Translations are updated only at milestone versions (16.7.9, `AGENTS.md` 5.6). **Open with
shows the program's icon**: every picture kind carries it, from the installer and from Settings > File types
(17.2.1.1). **A video not where the sheet says is looked for beside the sheet**, network paths included (12.8.1).
One reviewer round of two; nothing real.

**Version 1.1.37**: **Dutch is inside the program** (`REQUIREMENTS.md` 2.12, 16.7.7). At build time
`translations/chrono-viewer_nl.po` becomes `chrono-viewer_nl.qm` and is built into the program's resources under
`:/translations`, with Qt's own `qtbase_nl.qm` beside it, so with Dutch chosen Qt's pickers and buttons speak Dutch
too. Nothing ships beside the program for it. "Nederlands" stands in the Language field on the General page; a
choice takes effect at the next start. `test_languages` 9 passed. One reviewer round of two; nothing real. Both
release builds made.

**Version 1.1.36**: **every text of the program is gathered for the translator, and the Dutch translation is written**.
`translations/chrono-viewer.pot` was gathered again and holds all 186 texts; the four of the file pickers (Open
folder, Open picture, Include sub-folders, Choose a player) went through a helper the gatherer could not read
through and are now marked where they are written, and `test_every_string_translatable` holds them to it.
`translations/chrono-viewer_nl.po` is the Dutch translation of all 186, for the owner to check in Poedit. It is not
in the program yet: building it into the program, and Qt's own Dutch texts beside it, is the owner's next step to
decide. One reviewer round of two; nothing real.

**Version 1.1.35**: **the "Include sub-folders" tick applies only to Open folder and the folder it then reads**
(`REQUIREMENTS.md` 8.1.1, the owner's words): every other way a file or folder is opened — a drop, the command line,
Open picture, Recent — reads that folder alone, and a picture opened by hand inside a folder that was opened with its
sub-folders reads its own folder alone. **The Windows installer always puts Chrono Viewer in Open with**; the tick
for it is gone (17.2.1). `test_main_window` 152 and 1 skipped. Two reviewer rounds; the second found nothing real.

**Version 1.1.34**: **the Windows program file carries its own icon** (`packaging/chrono-viewer.rc`,
`REQUIREMENTS.md` 17.0.1), so Open with, Explorer and the taskbar show it instead of Windows' generic one.

**Version 1.1.33**: **video players on Windows are found through .avi, .mp4, .mpg and .mkv, never .ts**
(`REQUIREMENTS.md` 12.7.6), in every place Windows keeps them — the editors registered for TypeScript's `.ts` are no
longer offered, and players such as VLC that stand only as an ending's default or in Explorer's own lists are found.
**The Windows installer puts Chrono Viewer in Open with and Default apps** for its 19 picture types (17.2.2), for all
users or just the person by Inno's own choice page, tells Windows at once, and removes it all on uninstall. Tried on
the development machine: entries present after install, gone after uninstall. `test_players_here` 11.

**Version 1.1.32**: **while a video player starts**, the busy mark (in the status bar, or over the picture in full
screen) and the system's busy pointer show, from the moment the video is handed to the player until our window
loses the focus to the player's window, the start fails or is dropped, or 10 seconds have gone by. By the owner's
word of 17 November 2026. `test_main_window` 150 and 1 skipped. One reviewer round found nothing real.

**Version 1.1.31** (`decisions/D-024.md`): **Open picture and Open folder first open at 880 by 640**, the list of
places **200 wide on Windows and 160 on Linux**, at 100% and growing with the program's size; **Open folder never
shows Size, Open picture does**; and **each keeps its own record** of place, size, list width and columns
(`pickers/open_folder`, `pickers/open_picture`), put back exactly — no longer a title bar lower at every opening —
and held to the monitor. `REQUIREMENTS.md` 6.5.1.1.1 in the owner's words. `test_main_window` 147 and 1 skipped,
`test_places_here` 16, `test_settings` 64. Three reviewer rounds; the third found nothing real.

**Version 1.1.30**: **the list of places in every picker opens as wide as its widest entry**, on Linux and Windows,
never more than a third of the picker (`PlacesHere::showEveryPlaceWhole`). Measured on Linux: 151 pixels for a widest
entry of 130, with and without a remembered size. `test_places_here` 16.

**Version 1.1.29**: **`--reset` causes Chrono Viewer to skip reading the settings file at startup. Nothing more,
nothing less** (`REQUIREMENTS.md` 5.9, now in the owner's own words; 5.9.2 struck). Before, a `--reset` run read
nothing for the whole run, so what it wrote — a picker's size and place among it — was never read back. Now every key
the run writes is read back as in any run, and only what the file held at startup stays unread. `test_settings` 64,
`test_settings_window` 56 and 2 skipped, `test_main_window` 145 and 1 skipped, `test_remembered_window` 11.

**Version 1.1.28**: **every picker has a way to the top of the machine**, first in its list of places. On Windows,
**This PC** first (Qt's entry for the whole machine, named "This PC" by a translation of Qt's one word,
`src/this_pc.{h,cpp}`), then the person's own folders, then **every drive** Windows knows of, asked each time a picker
opens. On Linux, **/** first, then the desktop's own places. And **libjpeg-turbo's `testimages/` and `doc/turbojpeg/`
are left out** of `third-party/`: 53 pictures the build never uses, which the push guard refuses. `test_places_here`
14, `test_every_string_translatable` 4.

**Version 1.1.27**: **the licences folder of 16.4 is in every package**, beside the program: Qt, zlib, the JPEG
library, and on Linux the KDE readers with what they are built with and the libraries carried with the TIFF reader.
Both release builds refuse to make a package when a text is missing. `build-release.sh` **PASSED** in Ubuntu 22.04,
Debian 12, Fedora 43 and openSUSE Leap 16 (the builder image was made again, since it now keeps the KDE texts), and
`build-release.bat` built `chrono-viewer-1.1.27-setup.exe`, the first Windows build with the JPEG library. **No pushed
file names the assistant's files or the home folder any more**: `.gitignore`, `AGENTS.md`, `push-to-development.sh`
and `decisions/D-023.md`. The private-word scan passes except for one libjpeg-turbo test picture, and the guard will
refuse the old commits on a first push: both are the owner's to decide. **Escape not quitting is closed** by the
owner's word.

**Version 1.1.26**: two faults the owner found. **File > Open folder with Include sub-folders** showed only the
first sub-folder holding a picture: the picture shown first lies in a sub-folder, and `MainWindow::onLoaded` took
that sub-folder for "another folder" and listed it alone. A picture the listing already holds now keeps the folder
being browsed, and the watch stays on every folder of the walk. **The play button in the status bar** was a line of
words less 6 pixels, because it sat in the row of words and took 3 pixels off every side; it now stands on the bar
over an empty place the row keeps for it, a pixel under the bar's top to a pixel above its bottom, and the bar is no
taller for it (measured offscreen: bar 22 inside, button 20, was 11). The mark over the picture is unchanged.
`REQUIREMENTS.md` 12.11.2 no longer says the bar is as tall as its words. Tests: `test_main_window` 145 and 1
skipped (two rewritten, three new), `test_folder_lister` 27. One reviewer round, two on Sonnet: nothing real.

**Version 1.1.25** (`decisions/D-023.md`): **File > Save the rotation** (Ctrl+S), with a JPEG turned without loss —
pixel for pixel the same as `jpegtran`, measured in the builder image; **Language**, the first field of the General
page; the test that every visible string is translatable; **Edit > Preferences…**; Open with handing over every
chosen picture; `OWNER-CHECKS.txt`; and `gitpush.sh` with its scanner and guard, which refuses for now because three
tracked files name the assistant's file or a home folder. Tests: `test_jpeg_turn` 7 and 1 skipped here (8 in the
builder image), `test_save_turn` 10, `test_languages` 6, `test_every_string_translatable` 4, `test_main_window` 142
and 1 skipped, `test_settings_window` 56 and 2 skipped, `test_settings` 63, `test_shortcuts` 15. Three reviewer
rounds: round 1 found the PNG written uncompressed and its text lost, round 2 a save that could be made twice, all
fixed with tests; round 3 found nothing real.

**Version 1.1.24: the Linux release build** (`decisions/D-022.md`): `build-release.sh` (private) makes the builder
image of Ubuntu 22.04 with Qt 6.10.2 and the KDE readers, builds the program folder in it, makes
`dist/chrono-viewer_1.1.24_amd64.deb` and `_x86_64.rpm` with nfpm, and tries both in bare Ubuntu 22.04, Debian 12,
Fedora 43 and openSUSE Leap 16: **PASSED on all four.** New: `chrono-viewer --which-can-be-read`, 26 sample pictures
in `tests/formats/`, `packaging/builder/`, `packaging/nfpm.yaml`, the desktop entry, the AppStream file and
`qt.conf`. Not yet: the licences folder (16.4), by the owner's word, and any upload (OR-10).
`test_which_can_be_read` passes; two reviewer rounds, the second found nothing real.

**Version 1.1.23: the settings window first opens at 730 by 760**, the whole window at a scale of 100%, by the
owner's word of 17 November 2026 (`decisions/D-021.md`, `REQUIREMENTS.md` 13.1.4). A first size and never a fixed
one: a page that needs more room gets it, it grows with the program's own size, and a size the person left wins.
Measured on Linux: 730 by 718 inside and a title bar of 42, 730 by 760 in all. **Not yet seen on Windows.**
`test_settings_window` 55 pass, two skip themselves on Linux; one reviewer round, two on Sonnet, found nothing real.

**Version 1.1.22: every radio button on Settings > Videos has its own command line**, by the owner's word of
17 November 2026 — the associated player, each player found by name, and Custom, one line for Custom whatever program
it points at and kept even before a program is named (`decisions/D-020.md`). It replaces what 1.1.21 did for the
associated player, which hung its line on the program the association came to. **Open question 19 below is closed by
it.** The tests are `test_settings` 63, `test_settings_window` 54 with two that skip themselves on Linux,
`test_video_start` 19, `test_main_window` 141 with one skipped, `test_player_line` 15 and `test_video_player` 15;
the build is clean from nothing; one reviewer round, two on Sonnet, found nothing real.

**Version 1.1.21** is the changelist the owner approved after 1.1.20 was pushed, with the three questions in it
answered by him on 17 November 2026 (`decisions/D-019.md`):

1. **The command line field on Settings > Videos is the person's whenever a player is chosen** — the associated
   player, a player found by name and Custom alike — and dead only while no radio button is chosen at all, which
   can happen only before the players have been found. `REQUIREMENTS.md` 12.7.3.6 and 13.5.3.0 were rewritten for
   it, by his word.
2. **A line written while the associated player is chosen belongs to the program that association came to**, by
   its whole path like every other line, and **every line the person wrote travels with the choice** so that the
   program a video is really started in is given the right one.
3. **The pickers show the places the person's own file windows show**, read from the desktop's own
   `user-places.xbel`: folders alone, a cloud drive mounted under the home folder included, nothing the desktop
   names by a protocol of its own, and nothing the person hid. A machine that keeps no such list — Windows — gets
   the usual folders. `src/places_here.{h,cpp}`.
4. **The "Choose a program with Browse…" line stays as 1.1.20 left it**, by his word: it goes the moment a player
   is chosen.
5. **The sentence the coder invented in `REQUIREMENTS.md` 5.9 is struck**, by his word.
6. **A debug version 1.1.20.1 was built to find why Escape stops quitting** (CPP-1.4), and **its code came out
   again before this version**. The built program is kept outside the project's own folders, in `scratchpad/`,
   so that he can run it; what it prints is `decisions/D-019.md` 3. **The cause is not known yet** — it is
   measured, not guessed at (G-3).

**It is a viewer, it has a window around it, the whole of it is under test, it does the thing no other viewer does
— a double-click on a thumbnail of a sheet starts the video at that thumbnail's moment — and as of version 1.0.16
**the person can set it up: the settings window of chapter 13 is built, with the keyboard shortcuts page in it.**
Full screen came in 1.0.13, the double-click in 1.0.14 and 1.0.15, and the settings in 1.0.16, so **all four
things the owner was waiting for are built**. A picture
opens from the command line, from Ctrl+O, by being dropped on the window, or by giving a folder; you go through the
folder with the arrow keys, the space bar, Home, End, Page up and Page down, Ctrl+G, the back and forward buttons
of a mouse, or by clicking the left and right edges of the picture; the two pictures either side are already read
before you ask for them; you zoom, pan and turn the picture with the keys and the wheel of chapter 11; and
everything can be reached without knowing a single key: five menus — **File, Edit, View, Go, Help** — a
right-click menu, a status bar with the path,
the size, the size on disk and the zoom, File > Recent, Copy picture and Copy path, Show in file manager, the order
the folder is sorted in, an About box, the list of keys behind F1, and the theme — Light, Dark or Follow the
system. **Full screen is built** (chapter 10): F11, a double-click, the View entry and the right-click entry, the
monitor covered on black, the menu bar and the status bar hidden with every key still working, the window put back
exactly as it was, and the line of text over the picture that now carries everything the program says whenever the
status bar is not on the screen. **The title bar reads only `Chrono Viewer 1.1.22`**, and the status bar holds the
whole path at the left, `12 of 318` in the middle and the picture's details at the right. The repository is still
local only, with no remote, and nothing has ever been pushed (OR-10).

**Version 1.1.17 is what the owner found when he used 1.0.16 window by window** (`decisions/D-015.md`). Twenty-two
items, all of them his:

1. **Every window that asks for a file or a folder is Qt's own now**, never the desktop's. The desktop's picker is
   the desktop's window — it is drawn to the desktop's measurements, it does not come back where it was left, and
   nothing of ours can be put in it. Ours remember where they were left, open at the folder of the picture on the
   screen or at the last folder picked, and the folder picker carries **Include sub-folders**.
2. **A folder may be opened with everything below it** (8.1.1): the listing walks the tree, every folder it walked
   is watched up to two hundred, and sorting by name sorts by the whole path.
3. **Every window of the program comes back where it was left**, not only the picture window. The tick box of 13.3
   is about the picture window alone.
4. **The settings window no longer opens as tall as the screen.** It was sized to the Keyboard shortcuts page, one
   row per action, which no monitor holds; that page scrolls now.
5. **The scale slider takes effect when it is let go**, and the percentage beside it can no longer be cut off.
6. **The arrows at a dead end are gone**, not faded, and there is no band there either; the fade is a third of a second.
7. **Loop images**, off to begin with, which is 19.3 looked at again as that paragraph said it might be.
8. **File > Recent keeps a number of the person's own**, from none at all to ninety-nine.
9. **Every video player on the machine is offered**, not only the ones we know how to drive, with a small blue `i`
   on the ones that will start the video at its beginning.
10. **F1 opens About**, the window that only listed the keys is gone, and Help > Keyboard shortcuts… opens the
   settings on the page where they are set.
11. **"video" became "video" everywhere**, and seventy-six strings were shortened from prose into labels.

**The settings window itself was built in 1.0.16** (`decisions/D-014.md`), and with it three features that did not
exist and without which its pages would have changed nothing:

1. **How large the program draws itself** (6.9): a slider from 50% to 400%, marks every 50%, any value between,
   taking effect at once on every window with nothing reopened — and the picture never scales, so actual size
   stays true and a double-click still lands where the person clicked.
2. **Which player starts a video, and the line of words it is given** (12.7): the associated player, every player
   found on this machine, or Custom with Browse; the line per player with the variables `%video%`, `%seconds%`,
   `%milliseconds%` and `%clock%`, split into words by us and never by a shell, with Reset to what we know beside
   it. **12.7.1 is met at last**: the player is whatever Settings > Videos names, and VLC is no longer written into
   the program.
3. **The check for a newer version** (16.8): Daily, Weekly, Monthly or Never, the About box's own Check for update
   button, one line where the pictures' messages go with a part that can be clicked, and nothing of the person or
   the machine ever going out. **The repository does not exist yet**, so every check simply fails until it does,
   and its address is the owner's to confirm (open question 16 below).

The pages are **General, Videos and Keyboard shortcuts**, with **File types on Windows**. The Thumbnails page of
13.4 is deliberately not there, by the owner's word: all five of its settings belong to the folder view and the
cache of chapter 9, and a page of settings that changed nothing would be a page that lies to the person. The theme
and the scale do not wait for OK and are put back by Cancel; emptying File > Recent and registering the file types
act the moment they are pressed; everything else waits for OK, which keeps every page and not only the one being
shown. **Every key of chapter 11 is the person's now** — pressed, not typed by name, with [ + ] for a second key,
a way to take each one off, a key already taken said so with OK and Cancel, and an action allowed to answer to
nothing at all. **Escape's two jobs are finally where they belong** (`TODO.md` 12.1).

**The double-click of chapter 12 is built** (version 1.0.14): a double-click that no edge band claimed asks the
block behind the picture, read on a thread of its own and never on the thread that draws, and the answer decides
what the double-click meant. A thumbnail under the point starts the video at that thumbnail's moment; an ordinary
picture, the margin of a sheet, the gap between two thumbnails, a point outside the picture or a picture with no
readable block enters or leaves full screen as before, and nothing is said about a block ever. **The player was
VLC, fixed**, by the owner's word of 17 November 2026, until the settings window arrived; **since version 1.0.16
it is whatever Settings > Videos names** (12.7.1), and **a box asking which player is struck for good**, by the
same word. `decisions/D-013.md` says how
it is all held together, and what nine faults three reviewer rounds found in it.

What exists:

1. **`REQUIREMENTS.md`**, the whole brief: 20 chapters, about 2,540 lines, settled with the owner on
   15 November 2026 and read by fourteen rounds of reviewers.
2. **The program**, version 1.1.20, in `src/`: one executable, C++20, Qt 6.8 or newer, CMake 3.21 or newer, the
   version in the `project(...)` line alone (CPP-2), the AGPL header and a version history in every file (CPP-3).
   Thirty-one pieces of code in fifty-nine files, each piece with one responsibility. **Qt Concurrent** is used
   now, for the one piece of work the settings window must do away from the thread that draws: finding which
   players are on this machine (OR-5). It is a module of Qt, not a fifth dependency (3.2). **zlib** is linked now, the
   fourth dependency of 3.2, because the data behind a sheet is packed (3.2.1): **the machine's own on Linux**,
   where it is on every machine of every age (17.1.2.0), and **built from its own source, kept in the project, on
   Windows**, where a machine has none (3.2.2). `third-party/README.md` says which version went in, where it came
   from and what its checksum was.
2.1. **The Windows setup builds, at version 1.0.12**: `chrono-viewer-1.0.12-setup.exe`, made on the other
   machine by `build-release.bat` after `push-to-development.sh` sent the project there. A build from nothing on
   that machine has **no warnings** either, which is the first time the two carried classes have been through
   Microsoft's compiler. Whether the program **runs** there is still unknown (the owner installs it).
3. **The tests**, under CTest in twenty-six files (`tests/unit/`), none of them needing a screen, and the same
   result when they are run in a shuffled order. Two say out loud that they are skipped, because the screenless
   platform will not report a dark desktop and a green mark for a check that never ran would be a lie.

   **The whole suite was last run in full at version 1.0.10**, where it was 382 tests in twenty files. Since then
   the rule has been to run the tests related to the change and not the suite (G-9), so the count above is
   deliberately not restated: **the next full run is chapter 18's work and the owner's**. What has been run since is
   named with each version below.

   **The tests of version 1.1.21** are `test_main_window` 141 with one saying out loud that it is skipped,
   `test_settings` 63, `test_settings_window` 52 with two that skip themselves on Linux because the File types
   page is Windows' own, **`test_places_here` 12**, `test_video_start` 19, `test_video_player` 15 and
   `test_player_line` 15 — the files this change touched. The build is clean from nothing, with no warnings.
   **One reviewer round, two reviewers on Sonnet, found one thing, and it is the owner's to decide** rather than
   the coder's to mend (open question 19 below).

   **The tests of version 1.1.20** are `test_main_window` 141 with one saying out loud that it is skipped,
   `test_settings` 62, `test_settings_window` 48 with two that skip themselves on Linux because the File types
   page is Windows' own, `test_video_start` 19 and `test_video_player` 15 — the files this change touched.
   **Six reviewer rounds found twelve real faults**, four of them in the fixes the rounds before had asked for,
   and every one that a test could reach came with a test of its own (`decisions/D-018.md` 10).

   **The tests of version 1.1.18** are `test_main_window` 138 with one saying out loud that it is skipped,
   `test_settings_window` 43 with two that skip themselves on Linux because the File types page is Windows' own,
   `test_image_view` 35, `test_shortcuts` 15 and `test_sheet_block` 14 — the files Play video and the mark
   touched. **Every one of the seventeen faults the reviewers found came with a test of its own.**

   **The tests of version 1.1.17** were `test_main_window` 124 with one saying out loud that it is skipped,
   `test_settings` 62, `test_settings_window` 43, `test_image_view` 34, `test_folder_lister` 27,
   `test_remembered_window` 11 and `test_players_here` 10 — the files this change touched — beside
   `test_shortcuts` 15, `test_player_line` 15, `test_program_scale` 7, `test_update_check` 14,
   `test_video_start` 18, `test_video_player` 15 and `test_message_line` 9. **Twenty-eight test files, all
   passing**, and every one of the twelve faults the reviewers found came with a test of its own.

   **The tests of version 1.0.16** were the files the settings window touched, and every one of the thirty-nine
   faults its ten reviewer rounds found came with a test of its own.

   **The suite now covers versions 1.0.6 to 1.0.9**, the work of 16 November that was deliberately left without
   tests. `TODO.md` item 7.1 is struck: **sixty-two tests were written for that work** — forty-one in the first
   pass and twenty-one more that the reviewers asked for — over four reviewer rounds, two reviewers a round on
   Sonnet, the last round finding nothing real.
3.0. **The program's own icon** is built into it and set before any window exists, so it is there however the
   program was started. It is an SVG, drawn by Qt's icon engine plugin, which is found at run time and is not
   linked against — a release that ships Qt beside the program must ship that plugin (`TODO.md` item 16).
3.1. **A package to try it with**: `build-release-fast.sh` writes a `.deb` into `dist/` named with the version. It
   is built against this machine's own Qt and is **not** a release (D-002): it is for trying the program here as a
   person would, never for giving to anybody. It is private and never in git, for that reason; the real release of
   item 16 will be.
4. **The program's words, ready for Poedit**: `translations/chrono-viewer.pot` and the `.ts` beside it, made by
   `cmake --build build --target translations`, which is run by hand and is no part of a build (D-004). None of
   them counts a noun, so none needs a plural form (D-005).
5. **Twelve decisions**, `decisions/D-002.md` to `D-013.md`. **`D-009.md` is the one to read first**: the program
   handles no odd situations at all, the place in the folder is a position rather than a picture, and one step is
   one step. **`D-010.md` is the one to read next**, because it holds what the tests of 16 November found out —
   including that Qt never takes a settings-write error back. **`D-012.md`** says how full screen and the saying
   of things are held together, and what four rounds of reviewers found in them.
6. **The two classes carried over** (12.5), `TODO.md` item 11, done on 16 November 2026: the sheet reader as
   `src/sheet_block.{h,cpp}` and the video player as `src/video_player.{h,cpp}`, renamed, relicensed, the export
   macro and the old namespace gone, and **not one line of logic changed as of 1.0.11** — every line diffed
   against the originals. **One line of logic has changed since**, in 1.0.15: `SheetData::frameAt` no longer rounds
   a click, which is `REQUIREMENTS.md` 12.5.3.4 and `decisions/D-013.md` 4.1. Nothing else in the two files has.
   Their 21 tests are ported to Qt Test, checked string by string and number by number.
   `decisions/D-011.md` says what came across and what stayed behind: the all-in-one "start this video" call does
   **not** come across, because this program starts the player itself (12.5.3.6) and that call hands a video to the
   system where it finds no player, which 12.7.1 forbids. **Both are called now** (1.0.14): `src/sheet_lookup.cpp` asks
   the reader for a sheet and for the thumbnail under a point, and `src/video_start.cpp` asks the player which VLC
   is on this machine and what words it is given for a video and a moment.

### What works now

7. **Opening**: a picture or a folder on the command line (5.1 to 5.4), nothing at all (5.5), Ctrl+O and
   Ctrl+Shift+O, a second start handing its picture over (5.6), and dropping a picture, a folder or a handful of
   files on the window (5.7). A folder always shows its first picture in the order being used (5.2). Every path
   is made whole and absolute at the door, so a path written with `./` in it is the same string the folder listing
   holds and the picture is a member of its own folder.
8. **The folder** (chapter 8): what is listed and what is not, read away from the window's thread; the order by
   name with numbers counted as numbers; next, previous, the two ends, ten at a time, and Go to a number; the
   folder does not wrap round (19.3); the title bar says which picture of how many (6.2); the folder is watched by
   the thread that reads it, so a picture added or removed is seen; and on this system the folder is read in two
   passes, the names first so that a folder of thirty thousand pictures is usable at once.
9. **Reading ahead** (8.6): the next two and the previous two, on a thread of their own, held to 512 MB and
   dropped as the person moves, never taking room the picture on the screen needs (14.3.2.3), and stopping while
   the machine is short of memory.
10. **The view** (chapter 7): what a picture opens at, in five choices with "fit, never enlarging" as the default;
    zoom from 1% to 1600% by Plus and Minus, Up and Down, or the wheel around the pointer, in steps of a half and
    smaller steps while a key is held, snapping once to 100% and to the fit; actual size, fit to window and reset;
    panning by dragging or Ctrl with an arrow; turning the picture a quarter at a time; smooth below and hard
    pixels above 200%; the busy mark while a picture is read; and the zoom in the status bar.
11. **The edges of the picture** (7.11): the pointer over the left or right edge brings up a round button, a click
    anywhere in that edge steps, a band with nowhere to go is faded and says why, and a click waits out the
    machine's double-click time so that a double-click near the edge will still start a video when chapter 12 is
    built.
12. **The window** (chapter 6): the five menus of 6.5 and the small right-click menu of chapter 11, built from one
    table of actions so that a key, a menu entry and the F1 list can never disagree; the status bar of 6.3 with
    Ctrl+I; File > Recent, as many pictures as 13.3 says by whole path, with Clear; Copy picture, which carries the turn, and Copy
    path; Show in file manager; Sort by, which changes the one order the whole program uses; the About box of 16.5;
    the list of keys behind F1, built from the actions themselves (11.1); the theme of 6.7, in Qt's own style with
    a palette of ours; and the version in the title bar, so a person can see at a glance which one they are
    running (6.2.1).
13. **Going with the flow** (`decisions/D-009.md`): the place in the folder is a position; one step is one step and
    ten on is that step ten times; a picture the folder does not list — deleted, or hidden — is shown like any
    other and is no member of the folder; nothing on the screen changes because a listing arrived without it; a
    failed read says the system's own reason after the program's own sentence; and a settings file that cannot be
    written is put to the person with Retry, Ignore and Cancel.

14. **Full screen** (chapter 10) and **the line of text over the picture** (10.3.1): F11, Escape, a double-click
    that no edge band claimed, the View entry and the right-click entry; the monitor the window is on covered
    completely, the picture on black; the menu bar and the status bar hidden, with every key still working
    (6.5.7); the window put back exactly where and how it was, and full screen never remembered (10.5.1); Ctrl+I
    there changing only the setting (10.3.2); the pointer hiding after two seconds and the round button of 7.11.1
    going with it (10.4). **The window follows its own real state**, so a desktop that takes it into or out of
    full screen — or anything that resizes it, which on some systems clears full screen — never leaves a window
    with no menus in it (`decisions/D-012.md`).
15. **Where the program says things**: one place decides it (`MainWindow::say`) — the status bar while it is on
    the screen, the line over the picture whenever it is not, which includes a window whose status bar the person
    turned off with Ctrl+I, where until now messages went nowhere at all. What is being said travels when the
    place it stands in goes away, the busy mark of 7.7 with it.
16. **The title bar and the status bar** as the owner asked for them twice: the title reads only
    `Chrono Viewer <version>`; the status bar holds the whole path at the left, `12 of 318` in the middle, and the
    picture's details at the right, with a message standing in the details' place for its eight seconds.
    `REQUIREMENTS.md` 6.2, 6.2.1 and 6.3 were rewritten to match.

What the program deliberately does **not** have yet: saving a turn into a picture (7.12), the thumbnail strip and
the folder view, the settings dialog, and the update check. Each
is an item of `TODO.md`. **Their menu entries are absent rather than greyed**, and `decisions/D-008.md` says why:
an entry greyed for ever, with no reason a person could discover, is worse than no entry.

**The rule above the others** (`decisions/D-009.md`): **the program handles no odd situations.** It does the
ordinary thing — read next, read previous, show what it is asked for, hand the folder to the file manager — and the
awkward cases come out right because nothing is pretending to manage them. Anything built from here on is held to
that: if a piece of code exists to handle a situation, it is probably wrong.

### What was learnt about Qt, so that nobody finds it again

14. **Qt gives a style's name in small letters** whatever letters it was asked for by, and **Qt hands a changed
    application palette to the windows through the event loop**, not inside the call (`decisions/D-008.md`).
15. **Qt never takes a settings-write error back**: once `QSettings::status()` says `AccessError` it says so for
    ever, even after a later write has really reached the disk — and a damaged settings file says `FormatError`
    although the file was written over. That is why a failed write is judged by a settings object opened again
    (`decisions/D-010.md`).
16. **Two settings objects on one file share what Qt has parsed**, so a value still waiting to be written reads
    back through another object as though it had been written. A test therefore reads the file's own bytes.
17. **A failed settings write never destroys the file**, and a settings folder taken away under the program is made
    again by Qt, so the writing works.

### What the settings window is made of

24. **`src/settings_window.{h,cpp}`**: the window of 13.1 — the pages down the left, the chosen page on the
    right, OK, Cancel and Restore defaults, the General page, the Videos page, the File types page, and the two
    settings that do not wait for OK.
25. **`src/shortcuts.{h,cpp}`**: the table of chapter 11 — which actions there are, in the chapter's own order,
    what each answers to when nobody has changed anything, and the two rules about one physical key. **The one
    place**: the window's actions, the list behind F1, the settings and the shortcuts page all ask it. One key
    never answers two actions, whatever a settings file says.
26. **`src/shortcuts_page.{h,cpp}`**: the Keyboard shortcuts page of 13.5.5, and the box that catches a key.
    **Nothing in that box takes the keyboard**, so every key of the keyboard reaches it — Space and Return
    included.
27. **`src/program_scale.{h,cpp}`**: how large the program draws itself (6.9), as the size of the program's own
    font, with the desktop's own size remembered once so that a scale is never put on top of a scale.
28. **`src/player_line.{h,cpp}`**: the line of words a player is given (12.7.3), split into words by us and never
    by a shell, with the four variables and the rules of 12.7.3.4.
29. **`src/update_check.{h,cpp}`**: the check for a newer version (16.8) — what it asks, what it may be told, how
    often, and the release page built by us.
30. **`src/file_types.{h,cpp}`**: the File types page's work (13.6), on Windows alone.
31. **`src/words_that_fit.h`**: the label that draws what fits, which came out of the window so that the one
    message offering a page to open can be clicked.

## Next

**The owner's order, settled on 16 November 2026** (`HANDOVER.md` section 6):

1. ~~`TODO.md` item 7.1, the tests and the reviewer rounds of the work of 16 November.~~ Done, version 1.0.10.
2. ~~**Item 11, the two classes carried over.**~~ Done, version 1.0.11.
3. ~~**Item 9, full screen** (chapter 10), with the title bar and the status bar he asked for twice.~~ Done,
   version 1.0.13.
4. ~~**Item 12, the double-click that starts the video** (chapter 12).~~ Done, version 1.0.14, after three reviewer
   rounds, with the rounding in `SheetData::frameAt` settled in 1.0.15 (open question 7 below).
5. ~~**Item 13, the settings window** (chapter 13), with the themes, the scaling slider and the keyboard
   shortcuts editor.~~ Done, version 1.0.16, `decisions/D-014.md`. The three things of chapter 12 that waited for
   it are built with it: the line of words a person can write (12.7.3.4), the player being the one Settings >
   Videos names (12.7.1), and the "close the videos already playing" setting (12.9). **The Thumbnails page of 13.4
   is deliberately left out** until chapter 9 exists, by the owner's word (`TODO.md` 13.1).
6. ~~**What the owner found in version 1.0.16**, window by window.~~ Done on 17 November 2026, version 1.1.17,
   `decisions/D-015.md`: twenty-two items, among them the pickers being Qt's own, a folder opened with everything
   below it, every window remembering where it was left, Loop images, every video player on the machine offered,
   F1 opening About, and the old word for a video gone from every text and every name.
7. ~~**What the owner found in 1.1.18**: the fade, the mark's two sizes, and the settings in a file.~~ Done on
   17 November 2026, version 1.1.19, `decisions/D-017.md`: the fade is measured by the clock and not counted in
   steps, the mark over the picture is four times the one in the bar, that one is a button standing on the bar,
   and the settings are a file on both systems and never the registry — which resets everything once.
8. ~~**Play video, and the mark that says there is one.**~~ Done on 17 November 2026, version 1.1.18,
   `decisions/D-016.md`: Enter plays the video a picture carries from its beginning, both Enter keys; the block is
   read as every picture opens so that a mark can say there is one — at the right of the status bar, reversed, and
   over the top right of the picture itself while the status bar is not on the screen; a click on the mark plays
   it; and Settings > File types stands in four columns.
9. ~~**What the owner found in 1.1.19**, and three things he decided while the work ran.~~ Done on 17 November
   2026, version 1.1.20, `decisions/D-018.md`: no line on the Videos page names one kind of video any more, the
   command line is under the players again, the menus read File Edit View Go Help, the number stands in the
   Recent sentence, a kind of video this machine knows nothing about opens the desktop's own Open with dialog
   instead of being refused, **nothing closes anybody else's videos any more**, and `--reset` starts the program
   without reading the settings file.
9.1. ~~**The changelist he approved after 1.1.20**, with its three questions answered.~~ Done on 17 November
   2026, version 1.1.21, `decisions/D-019.md`: the command line field live for every choice of player, a line for
   the associated player kept by its program's whole path and given to it when a video really starts, the pickers
   showing the places of the person's own file windows, the Browse line left as it was, the invented sentence out
   of 5.9, and a debug version 1.1.20.1 built and taken out again for the Escape hunt.
10. ~~**The strip and the folder view** (chapter 9), in two parts.~~ Done: the folder view in version 1.1.40
   (`decisions/D-026.md`), with the Thumbnails page and the fifth way of sorting, and the strip under the picture in
   version 1.1.41 (`decisions/D-027.md`).
11. **What is left after that**: saving a turn into a picture (7.12), the licences folder and the installers
   (item 16), the push script that scans for personal data (item 18), and the twenty-two things of chapter 20 that
   the owner tries himself.

### What the reviewers found, and what that says

**Two reviewers a round on Sonnet**, each asked the two questions of G-9 and nothing else, round after
round until one found nothing real. **They found thirty-nine real faults**, listed one by one in
`decisions/D-014.md` 8 — and **a third of those were in the fixes the earlier rounds asked for**, which is the
plainest argument this project has for repeating the rounds rather than cutting them. Three rounds in a row found
a fault in one timer; the third time it was restructured rather than patched again (G-3). Among them: OK could write a player nobody chose; the Windows open command handed the
program its own name instead of the picture; one key could answer two actions; **Space and Return could never be
given to any action**; the closing of videos already playing could have closed the person's own browser; a video
waiting its turn was given up on before anybody looked for it; and a person who double-clicked twice on a dead
drive was left with no answer at all. Every one came with a test of its own.

## Open questions

0. ~~**A settings file written by version 1.0.16 loses its Videos page.**~~ Settled on 17 November 2026 by
   version 1.1.19, which moves the settings into a file on both systems: the program looks for a file that is not
   there yet, so **everything resets once** and the `films/` keys go with it. What follows is what stood before
   that.

0.1. **A settings file written by version 1.0.16 loses its Videos page.** Everything about videos was kept under
   `videos/` and is kept under `videos/` now, so the player and the line of words fall
   back to what the program starts with. (The third thing it used to name, "Close other videos first", was struck
   by the owner on 17 November 2026 and no longer exists.) No version has ever been released (OR-10), so the owner's own machines
   are the only ones that can meet this, and he knows. Nothing else is lost: the theme, the keys, the window and
   the rest never moved.

1. ~~The program's icon.~~ Given on 15 November 2026, in `packaging/icons/`.
2. ~~**The themes are decided but not built.**~~ Built on 15 November 2026 in version 1.0.5, and **the person
   can choose one as of version 1.0.16**, on the General page of the settings window: Light, Dark or Follow the
   system, taking effect at once and put back by Cancel.
3. ~~**The title bar and the status bar are to change again.**~~ Built in version 1.0.13, and
   `REQUIREMENTS.md` 6.2, 6.2.1 and 6.3 were rewritten with it. Where messages go was the question: **a message
   stands in the picture's details' place** at the right, for its eight seconds, and the details come back when it
   has gone. **The owner may strike that and have it another way.**
3.1. **In full screen, and with the status bar turned off, there is no `12 of 318` anywhere.** It follows from
   what he asked for — the number belongs to the status bar now, and chapter 10 hides the status bar — and only
   messages are moved to the line over the picture (10.3.1). **If he wants the number in full screen too, it is a
   line in that one place.**
4. **One of the two close calls was looked at again, as 19.3 said it might be.** On 17 November 2026 the owner
   made the wrapping the person's own choice: **Loop images** on the General page, off to begin with, so what 19.3
   settled is still what a machine that has never run this program does. **The other still stands**: Up and Down
   zoom rather than move the picture (19.7).
5. **Escape has two jobs, and they are both built** (version 1.0.13): in full screen it leaves full screen
   (10.1.1), and outside it quits, which is the owner's own choice of 16 November. It belongs to no action, since
   one key may never belong to two (11.1.2); the window answers it and decides. When item 13 builds the keyboard
   shortcuts page, both jobs belong there. **`REQUIREMENTS.md` 10.1.1 still says "Escape never quits the
   program"**, which is now untrue of this program: it is the owner's line to change or to leave standing.
6. **One fault of this machine's own is worth remembering**: its window manager sometimes makes a window its new
   size before Qt says the window is maximised, which made the program remember the maximised size as the
   ordinary one. It is fixed (`decisions/D-003.md` 4.1), and a test holds it to that by producing the bad order by
   hand, since the screenless platform never produces it of its own accord.
7. ~~**`SheetData::frameAt` turns the point it is given into whole pixels by rounding.**~~ Settled on
   17 November 2026, version 1.0.15: the click is compared as it stands, fraction and all, so a thumbnail's edge is
   where it looks; a point that is no number is on no thumbnail; and a thumbnail stops at its far edge rather than
   holding it, which matters on a sheet whose thumbnails touch. `REQUIREMENTS.md` 12.5.3.4, which had nothing left
   to do, was replaced by this change so that the six changes of 12.5.3 stay six. `decisions/D-013.md` 4.1.
8. **Two tests of `tests/unit/test_video_player.cpp` skip themselves** when the machine has no video player this
   program knows — and a plain `ctest` run counts a skipped Qt test as passed, so the skip is only seen by running
   the executable itself. On this machine they do run.
9. **The licences folder of 16.4 does not exist yet**, and now that zlib is built into the Windows program its
   notice has to be in it, beside Qt's. It belongs to `TODO.md` item 16, the installers; nothing has been released,
   so nothing is owed yet.
10. **Three tests of `tests/unit/test_start_request.cpp` are written for this system alone** — the ones that were
   there before 16 November, which use paths beginning with `/pictures/`. On the Windows machine a whole path
   begins with a drive letter, so they would fail there. Nothing breaks today, because `build-release.bat`
   configures with testing off. The three tests written on 16 November are built from `QDir::rootPath()` and hold
   on both machines.

16. ~~**The repository address of 16.8.4.6 is a guess and must be confirmed.**~~ Closed by the owner on
   17 November 2026: **the repository does not exist yet, he creates it when the program reaches production
   status, and he will say then how to go about it.** The guessed line stays in `src/update_check.cpp` until he
   does, and every check simply fails meanwhile, which is 16.8.6 and is not a fault.
17. ~~**Four things are remembered that stand in no settings page and on no list.**~~ Settled on 17 November
   2026, version 1.1.20. **The kind of video last played is not remembered at all any more**: the only thing that
   ever read it was the line on the Videos page that the owner had removed. The other three are on the list of
   `REQUIREMENTS.md` 13.9 now, by his word — the last folder picked, the last folder a player was taken from, and
   where every window other than the picture window was left.

18. ~~**At a very large scale on a very small screen, the settings window's own minimum can be wider than the
   monitor allows.**~~ Closed by the owner on 17 November 2026, in his own words: *"That is the user's problem. I
   dont care."* Nothing is built, 13.1 stands as it is, and **this is not to be raised again**. What it was: The three buttons along the bottom — OK, Cancel and Restore defaults — have a width of their
   own at 400%, and on a screen of 1024 pixels or so they can be wider than the nine tenths of it the window is
   held to; a page name too long for the room cannot scroll either. **13.1.4 says the window is kept inside the
   monitor and the page scrolls**, and the complete answer is to put the whole of the window's content in
   something that scrolls — which changes the shape chapter 13.1 settles, so it is the owner's to decide. Nothing
   is wrong at any ordinary scale, and the page itself scrolls as it should at 400%.

19. ~~**A line typed into the command line field is thrown away where there is no player for it to belong to.**~~
    **Closed on 17 November 2026 by version 1.1.22** (`decisions/D-020.md`): every radio button has its own line,
    Custom included, so there is always a button for what is typed to belong to. What follows is what stood before.
    
    Two cases, and both reviewers of version 1.1.21 found them: **Custom ticked with nothing browsed to yet**,
    and **the associated player chosen on a machine that names no program at all for an `.mp4` video**. The field
    is live, because that is the owner's own rule of 17 November 2026; nothing can be kept, because a line is kept
    by a program's whole path (12.7.3.5). A person types a line, sees it stand there, presses OK, and it is gone.
    In the first case the page does say what is wanted — "Choose a program with Browse…" — and in the second it
    says nothing at all.

    **Nothing was built for it, because every way of mending it contradicts one of his own words**: making the
    field dead in those two cases contradicts the rule above, and saying on the page that this machine opens no
    `.mp4` video is the line he struck in 1.1.20 (*"REMOVE IT!"*, `decisions/D-018.md` 1). **It is his to
    decide.**

20. **Why Escape stops quitting is still unknown.** The debug version 1.1.20.1 was built for it and is in
    `scratchpad/`, private and never in git; the code came out of the program again. **It waits on him running
    it** and saying what it printed.

## Closed for good — do not raise any of these again

**The owner closed every one of these himself on 17 November 2026**, some of them more than once. They are not
loose ends. `HANDOVER.md` 6.5 says the same, because a chat may read either file first.

11. **`packaging/icons/chrono-viewer-2.svg`**, a spare of his own icon drawing. `REQUIREMENTS.md` 17.0 names the
    three icons this program ships and says those three and no more; nothing in the build or the packaging refers
    to this one. It is in `.gitignore` now, with the reason beside it, so it cannot reappear as an untracked file
    and start the question off again. His words: *"p29 is closed and this time keep it closed!"*
12. **The four combined EXIF orientations have never been tried against a real file** — a sheet both mirrored and
    turned a quarter. No sheet-making program writes an orientation at all, and three reviewers worked the
    arithmetic through by hand (`decisions/D-013.md` 4 and 4.2).
13. **The whole test suite has not been run in full since version 1.0.10.** G-9 says to run the tests related to
    the change and never the suite. A full run belongs to chapter 18 and to him.
14. **The Windows program has never been started, and the folder reading has never been measured** against a real
    folder of thirty thousand pictures over a share. Both are his to try on his own machines, and they are
    chapter 20's.
15. **A message that moves between the status bar and the line over the picture starts its eight seconds again**
    rather than carrying over what was left (`decisions/D-012.md` 2).
16. **A box asking which player, and the "do not ask which player" setting of 13.5** (12.8.5, 13.5.2). Struck by
    his own word on 17 November 2026: *"There is never, and there will never, be a box asking for a player."*
    They are **not** missing requirements, however it looks to somebody reading chapter 12 or 13. **The Open with
    dialog of 12.8.2.1 is not that box**: it is the desktop's own window, asked for when this machine says
    nothing at all about that kind of video, and it is the owner's own idea of the same day.
17. **The settings window at 400% on a screen of about 1024 pixels**, open question 18 above, closed in his own
    words: *"That is the user's problem. I dont care."*
18. **Closing other programs' videos.** The "Close other videos first" option and every line that closed another
    player went on 17 November 2026, at his word while version 1.1.20 was being built: *"Remove that option"*.
    **This program closes no other program, ever**, and `REQUIREMENTS.md` 12.9 says so.
