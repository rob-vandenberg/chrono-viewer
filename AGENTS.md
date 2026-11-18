# AGENTS.md: guide for AI agents and contributors

Chrono Viewer is a picture viewer in C++ with Qt 6, written from nothing. **It is a picture viewer first**, held to
the standard of the ones people already use: opening pictures, zoom, going through a folder, full screen, a grid of
thumbnails. **On top of that it does what no other viewer does**: a double-click on a thumbnail of a thumbnail sheet
starts the video at the moment that thumbnail was taken from. The data needed for that already stands in the sheet,
behind the picture.

Neither half is an afterthought, and a thin viewer with one trick in it is the wrong program
(`REQUIREMENTS.md` 1.1 to 1.3.1).

**`REQUIREMENTS.md` is the brief. Read it before anything else. It says what the program must do, chapter by
chapter, and a chat can build the whole program from it.**

## 0. The rule above every other

1. **This program is ours, line by line** (OR-2). No file, no function, no class layout and no sequence of steps
   comes from another project. You write from `REQUIREMENTS.md` and from the Qt documentation. You do **not** open
   another viewer's source, not to check a detail, not to see how they did it. A question you cannot answer without
   it is a question for the owner, and he answers it in words.
2. Two classes are carried over, and only two: the sheet reader and the video player, both the owner's own code, with
   their tests (`REQUIREMENTS.md` 12.5). Everything else is written fresh.
3. A picture that carries nothing, or something damaged, is shown as any other picture and never breaks the viewer
   (OR-4).
4. Showing a picture never waits for the data behind it (OR-5).
5. **It is a picture viewer first** (OR-1). The short list of things it deliberately does not do (`REQUIREMENTS.md`
   chapter 2) is about which features exist, never about how well the ones that exist work.

6. **Nothing in these documents overrules the owner** (`REQUIREMENTS.md` 0.6). Say what a thing costs, what it
   breaks and how long it takes — never that it is not allowed. Chapter 2 of the requirements is what the **first
   version** does not have, not a list of things that may never exist.

Every changelist says how it keeps these. What they do not settle is asked, never chosen.

## 1. Orientation

| File | Purpose | When to read |
|---|---|---|
| `REQUIREMENTS.md` | What the program must do: the whole brief, 20 chapters | First, always |
| `HANDOVER.md` | Why the project exists, and what is known about the data behind a sheet; private, not in git | First, with the requirements |
| `AGENTS.md` | The technical rules (this file) | Loaded by itself |
| `OWNER-RULES.md` | Every rule the owner set for this project, numbered (OR-nn); only the owner changes it; private, not in git | Loaded by itself |
| `STATUS.md` | Where we are now, the next task, open questions | Every session, after the requirements |
| `TODO.md` | The short-term to-do list; private, not in git | Every session, after `STATUS.md` |
| `DECISIONS.md` | The entry point to every design decision: `decisions/D-nnn.md` is one short file per decision | Every session, in full |
| `decisions/` | One short file per decision; `D-002.md` is the first | With `DECISIONS.md` |
| `LICENSE` | AGPL-3.0-only, the licence of everything here | When a file header is written |
| `scratchpad/` | Scripts and notes meant for later; private, not in git | When something must be kept for later |

The folders are made and empty, waiting for the first code:

| Folder | What belongs in it |
|---|---|
| `src/` | Our own source: the program, and the two classes carried over once renamed |
| `tests/unit/` | The tests of one class each, Qt Test under CTest |
| `tests/integration/` | The tests that need more than one piece together |
| `packaging/` | The recipe of the builder image, the package configuration, the desktop entry, the AppStream file, the Windows installer script |
| `cmake/` | Anything CMake needs that is not the top-level `CMakeLists.txt` |
| `dist/` | Every release ever built; not in git, and **never emptied by a script** (`REQUIREMENTS.md` 17.4) |

That layout is the ordinary one and is meant to be followed. The chat that writes the skeleton (`TODO.md` item 4) may
change it where the brief gives it reason to, and then says so in `DECISIONS.md`.

Two things live outside the project folder, and `HANDOVER.md` names them exactly:

1. **this project's private folder** (G-17), which holds the full description of the data behind a sheet;
2. **the files to be carried over**, which are still in the project this one replaces — those files and nothing else
   of it may be opened (OR-2).

**A clone from GitHub has four of these documents missing**, because they are never pushed: the assistant's own
file, `OWNER-RULES.md`, `TODO.md` and `HANDOVER.md` (OR-9). That is deliberate. A rule number quoted in a pushed document
(OR-nn, G-nn, CPP-nn) therefore cannot be looked up from a clone alone; the owner has those files, and anyone else
reading the repository has `REQUIREMENTS.md`, which says what the program must do without needing them.

## 2. Naming

| Context | Form |
|---|---|
| Project name, user-facing text | **Chrono Viewer** |
| Project identifier, repository name | `chrono-viewer` |
| Our own source files | `chrono_viewer` where a name must be one word |

The program whose sheets we also read is called "the reference program" everywhere (OR-7). The program that writes
our own sheets is **Chrono Thumbnails**, a separate project of the owner's.

No file and no class in this project carries another project's naming — no two-letter prefix of theirs, nothing
renamed from one of their files (`REQUIREMENTS.md` 12.5.3.2).

## 3. Technology

1. C++20, Qt 6.8 or newer, CMake 3.21 or newer. Qt modules: Core, Gui, Widgets, Concurrent, Svg, Network (for the
   local connection of 5.6.1 and the check of 16.8), DBus on Linux alone (for the desktop's own Open with dialog
   of 12.8.2.1), Qt Test for the tests, and the image format plugins Qt installs. They are all Qt, which is **one**
   of the four dependencies (`REQUIREMENTS.md` 3.2).
2. zlib for the packed data behind a sheet, the KDE set of image readers, and the JPEG library for turning a JPEG
   without loss — four dependencies in all, and no more (`REQUIREMENTS.md` 3.2).
3. One executable. The only programs it ever starts are the five of `REQUIREMENTS.md` 3.5.1.
4. Linux and Windows, as `REQUIREMENTS.md` 3.6 says. A **release** is built inside a container on a deliberately old
   system, with a Qt of our own installed into it, and ships Qt beside the program (D-002, `REQUIREMENTS.md` 17.1.1).
   The Qt on the machine you work on is for working, never for a release.

5. **Two machines, and they share this project.** The work is done on the Linux one: the program, the tests, and the
   `.deb` and `.rpm`. **The Windows setup is built on a Windows machine that holds the same project folder**, with
   the same structure, where the home folder of the Linux one stands for `C:\`. Its name, its address and its paths
   are details about the owner's computers and live only in the project's private folder (G-1, G-17); nothing about
   them is ever written into a file that can be pushed.

6. **The project is pushed to that machine after every change to the code**, with `push-to-development.sh`, so the
   twin is never behind. It goes as one compressed stream over ssh, unpacked by the `tar` Windows already has:
   nothing is installed on either machine. The folders it copies are emptied first, so a file deleted here cannot
   linger there and be built into the Windows program. `build-release.bat` is then run **on that machine** and makes
   the setup with Inno Setup; it finds every tool it needs — the compiler, CMake, Qt, Inno Setup — and holds no
   path of any machine.
5. AGPL-3.0-only, the owner's copyright alone, the same header in every file.

## 4. Golden rules

### 4.1 Never crash on a picture
A picture is hostile input: it may carry nothing behind it, a damaged block, a block of a newer kind, or bytes made
to hurt.
1. Reading never raises; it gives an answer or nothing.
2. A number read from a file is checked before any room is taken for it.
3. Every crash fix comes with a test built from the input that caused it.

### 4.2 Never make the person wait
The picture is shown first. Whatever is read behind it happens after that, or beside it. Nothing that touches a disk
or decodes a picture runs on the thread that draws the window.

### 4.3 Tests are the gate
1. Every change comes with tests.
2. A task is done when the tests related to the change pass and the program builds clean.
3. A test is unambiguous (OR-11): no order, no timing, nothing left behind, under 20 seconds, and no test starts a
   video player.

## 5. Code conventions

1. Versions: CPP-1 to CPP-3. A change of only documents keeps the version.
2. Small files with a single clear responsibility; names spelled out in full.
3. Qt first, the standard library second, own code last.
4. **Every string the person can see goes through Qt's translation call**, with places marked in it for what varies
   rather than sentences glued together (`REQUIREMENTS.md` 16.7). A text that stands for long — a menu entry, a
   button, a label, a window's title — is set through `SaidAgain` (`src/said_again.h`), so it is said again the
   moment another language is chosen (13.3). Strings a machine reads — settings keys, paths, a player's switches —
   are deliberately not translatable.
5. **US English is the primary language** (`REQUIREMENTS.md` 16.7.8): every new text is written in US spelling.
   UK English and Dutch are translations of it, in `translations/`.
6. **The translations are updated only at milestone versions, never after each change to the code**
   (`REQUIREMENTS.md` 16.7.9). Do not touch `translations/*.po` or gather the texts again unless the owner asks for
   it; a new text simply shows in US English until the next milestone.

## 6. Workflow with AI agents

The owner's rules apply in full: the general rules (G-nn), the C++ rules (CPP-nn) and `OWNER-RULES.md` (OR-nn).

**On the OR numbers**: `OWNER-RULES.md` was written by the coder and **approved by the owner on 15 November 2026**,
so OR-1 to OR-14 are in force and the numbers never change. Only the owner changes a rule; you may propose one.
1. The owner decides what is done; the coder decides how, within an approved changelist (G-15).
2. **Scripts meant for later** go in `scratchpad/` (private, never in git).
3. **Never** use `pkill -f`.
4. Nothing is pushed to GitHub before the owner says the first version works (OR-10).

## 7. Before you finish a task

1. The task passes the gate of 4.3.2.
2. `STATUS.md`: rewrite it.
3. `DECISIONS.md`: a new or changed decision file for every design decision made.
4. `TODO.md`: strike what is done.
