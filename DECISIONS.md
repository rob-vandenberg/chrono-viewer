# Decisions

Every design decision of Chrono Viewer, one short file each in `decisions/`. A decision is written down only after
the owner approved it with a Proceed (OR-13).

Thirty-four decisions have been taken: how the Linux release is built, before any code; how the skeleton is put
together; how the program's words reach a translator; how the program speaks to the person; how the folder is held
and pictures read ahead; how the view holds what it is showing; how the window's actions, menus and theme are held;
that the program handles no odd situations at all; how the program knows a settings write worked; what came
across with the two carried classes; how full screen and the saying of things are held together; how the
double-click that starts the video is put together; how the settings window and the three features behind it are
put together; what the owner found in that window; how Play video and the mark that says there is one are held
together; a fade measured by the clock; the Videos page put right with the desktop's own Open with and `--reset`;
the command line being the person's for every player with the pickers showing the desktop's own places; and
every radio button of the Videos page having its own command line; the size the settings window first opens
at; how the Linux release is built; Save the rotation, the languages, Preferences and the push script; Open
picture and Open folder each with its own first size and record; a sheet storing the full network path; the folder
view with its cache and Thumbnails page; the strip under the picture; Play video on Ctrl+Enter with Enter
opening a picture in Thumbnails view; Plus and Minus stepping through the four views there; the Windows setup bringing Microsoft's C++
runtime; Thumbnails rows as tall as their pictures; and a picker never opening in the program's own folder. The numbering starts at D-002 because D-001 is the private
description of the data behind a sheet, named below.

| Decision | What it settles |
|---|---|
| [D-002](decisions/D-002.md) | How the Linux release is built: in a container on a deliberately old system, with a Qt of our own |
| [D-003](decisions/D-003.md) | How the skeleton is put together: the lock that decides which start wins, one executable, nothing touching a disk on the window's thread, and what is remembered of the window |
| [D-004](decisions/D-004.md) | How the program's words reach a translator: gathered by hand into a Qt file and a Poedit one, kept in the project, no part of a build |
| [D-005](decisions/D-005.md) | How the program speaks to the person: plain words, and a number at the end after a colon so no sentence ever counts a noun |
| [D-006](decisions/D-006.md) | How the folder is held and how pictures are read ahead: three pieces with one disk between them, and reading ahead that always gives way |
| [D-007](decisions/D-007.md) | How the view holds what it is showing: the zoom, the pan, the turns, and what the picture is standing at |
| [D-008](decisions/D-008.md) | How the window's actions, menus and theme are held: one table of actions, entries left out rather than greyed for ever, and two things measured about Qt's style and palette |
| [D-009](decisions/D-009.md) | **The program goes with the flow**: it handles no odd situations, the place in the folder is a position, and one step is one step — and what that deleted |
| [D-010](decisions/D-010.md) | How the program knows a settings write worked, since Qt never takes an access error back; and the two faults the tests of D-009 found |
| [D-011](decisions/D-011.md) | What came across with the two carried classes and what did not: the all-in-one call stays behind, because this program starts the player itself |
| [D-012](decisions/D-012.md) | Full screen, and where the program says things: one place decides where a message goes, what is being said follows it, and the window itself is the authority on whether it is full screen |
| [D-013](decisions/D-013.md) | **The double-click that starts the video**: the player is VLC until the settings window exists, the block is read on a thread of its own, and one atomic step decides whether a video starts or the person is told it was not found |
| [D-014](decisions/D-014.md) | **The settings window, and the three features behind it**: the pages of this version, the two settings that do not wait for OK, the program's own size as the size of its font, every key of chapter 11 in one table, the line of words split by us and never by a shell, and the check for a newer version that asks, compares and tells |
| [D-015](decisions/D-015.md) | **What the owner found in the settings window**: the pickers are Qt's own and never the desktop's, every window remembers where it was left, the settings window no longer follows the Keyboard shortcuts page for height, the scale takes effect when the slider is let go, a dead end has no arrow and no band, Loop images is one tick box and not two, every video player on the machine is offered with the ones we cannot drive marked, a folder may be opened with everything below it, F1 opens About, and video became video |
| [D-016](decisions/D-016.md) | **Play video, and the mark that says there is one**: the block is read as the picture opens rather than only on a double-click, one reading serves the mark and both ways of starting a video, the mark is one widget drawn by the program and shown in whichever place the person can see, and a video is started in one place and no longer in two |
| [D-017](decisions/D-017.md) | **A fade measured by the clock, a mark you can see, and settings in a file**: a fade of a fixed number of steps is not a fade of a fixed length, the mark over the picture is four times the one in the bar, that one is a button standing on the bar and not the bar's end, and the settings are a file on both systems and never the registry |
| [D-018](decisions/D-018.md) | **The Videos page put right, the desktop's own Open with, and `--reset`**: no line on the page names one kind of video, the command line is moved under the players in the moment the players arrive, the number stands in the Recent sentence, a kind of video this machine knows nothing about opens the desktop's own chooser instead of being refused, nothing closes anybody else's videos any more, and a run can be started without reading the settings file |
| [D-019](decisions/D-019.md) | **The command line is the person's for every player, and the pickers show the desktop's own places**: a line written while the associated player is chosen belongs to the program that association came to, every line the person wrote travels with the choice because that program is known only when a video is started, and the places down a picker's left side are read from the desktop's own list, folders alone |
| [D-020](decisions/D-020.md) | **Every radio button on the Videos page has its own command line**: the associated player, each player found by name, and Custom — one line for Custom whatever program it points at, kept even before one is named; one place says which line belongs to a choice, and Custom is remembered as Custom |
| [D-021](decisions/D-021.md) | **The settings window first opens at 730 by 760**, the whole window at 100%: a first size and never a fixed one, grown with the program's own size, with the frame on Linux taken from the window it was opened from |
| [D-022](decisions/D-022.md) | **The Linux release build**: the builder image with Qt 6.10.2 and the KDE readers built from source, the program folder with its libraries and plugins beside it, the packages made with nfpm from a dependency list written by hand, and both tried in four bare systems; `--which-can-be-read` and 26 sample pictures for that |
| [D-023](decisions/D-023.md) | **Save the rotation, the languages, Preferences and the push script**: a JPEG turned without loss by our own code on the library's blocks, the same as the standard tool; every other format written again with what it carries; Language the first field of the General page; a test that every visible string is translatable; Edit > Preferences…; and gitpush.sh with its private guard |
| [D-024](decisions/D-024.md) | **Open picture and Open folder, each with its own first size and record**: 880 by 640, the list of places 200 wide on Windows and 160 on Linux, Size only in Open picture, and place, size, list width and columns kept per picker, put back exactly |
| [D-025](decisions/D-025.md) | **A sheet stores the full network path, never a mapped drive letter**: Chrono Thumbnails resolves a mapped letter into the network path behind it and keeps doing so, because a letter means something only where it was mapped, while the network path finds the video for anyone who can reach the server; Chrono Viewer plays from every form |
| [D-026](decisions/D-026.md) | **The folder view, the thumbnail cache and the Thumbnails page**: one model for the grid and Details with one selection, lying over the picture; the cache named by a hash, written beside and renamed, ours only with its mark file, trimmed one second after the window shows; what is on the screen asked for first; Dimensions read in the background and waited for before sorting; only the actions of 9.4.5 live while it is open |
| [D-027](decisions/D-027.md) | **The strip under the picture**: its own maker over the same cache, asking only while it is shown; the picture and the strip sharing the central place, the strip's own room in a window and over the picture in full screen with the bands and the line above it; a click opens, the wheel and dragging scroll, and nothing of the mouse goes through |
| [D-028](decisions/D-028.md) | **Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first**: Ctrl+Enter plays the video in the picture and in Thumbnails view alike, Enter opens the selected picture there, the View menu says Thumbnails, a first run starts in Details, and the Dimensions box says it reads every file |
| [D-029](decisions/D-029.md) | **Plus and Minus step through the four views in Thumbnails**: the keys of Zoom in and Zoom out, Plus towards Large icons and Minus towards Details, no further than either end, a held key once; Up and Down keep moving the selection |
| [D-030](decisions/D-030.md) | **The Windows setup brings Microsoft's C++ runtime**: the compiler's own runtime installer goes into the setup, which installs it silently where the machine's runtime is missing or older than the one the program was built with, and says so if it is still missing afterwards |
| [D-031](decisions/D-031.md) | **Thumbnails rows as tall as their pictures, on black or white blocks**: our own grid with each row as tall as its tallest picture, between 21:9 and the square; the thumbnail at the bottom of a borderless block right on its name; the shapes read from the headers first so nothing moves |
| [D-032](decisions/D-032.md) | **A picker never opens in the program's own folder**: with no folder known, Windows' Pictures folder, and the home folder on Linux, always named by the program |
| [D-033](decisions/D-033.md) | **The slideshow**: Space starts, pauses and resumes it, Escape stops it; its own page with twelve transitions and three texts over the picture, and the picture details read by a reader of our own |
| [D-034](decisions/D-034.md) | **Several keys of one action, one under the other**, every cross in one column and the [ + ] on the first line |
| [D-035](decisions/D-035.md) | **Escape is fixed**: it backs out one level at a time and exits only if the person ticks it; Full screen toggle, Slideshow start/pause and Slideshow stop are actions of their own |
| [D-036](decisions/D-036.md) | **A change of UI scaling scales the settings window's own size**, from the person's size kept at 100%; a new language keeps it and only widens |
| [D-037](decisions/D-037.md) | **The public repository, the About box of Chrono Vault and the updater of Chrono IP Scanner**; private network addresses are no private data |
| [D-038](decisions/D-038.md) | **The owner's application requirements win**; the scaling and theme code copied whole from Chrono IP Scanner; General as the master says, the rest on Pictures; every change at once |

One description stands outside this table, in the project's private folder: **D-001**, the complete shape of the data
a thumbnail sheet carries behind its picture. It is **private and never in this repository** (OR-7), because it names
markers that belong to the reference program. It is a description of a data format in words, not anybody's code.
`HANDOVER.md` says where it is and what the block is for, without those names.

**The twenty choices already settled about what the program does are not decisions of this file**: they are in chapter 19 of
`REQUIREMENTS.md`, with the reason for each. This file is for decisions about how the program is built — the shape
of the code, the build, the packaging — which begin once there is code.
