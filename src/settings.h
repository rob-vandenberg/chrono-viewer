// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Viewer, a picture viewer.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "folder_order.h"
#include "folder_shape.h"
#include "player_line.h"
#include "shortcuts.h"
#include "slideshow_settings.h"
#include "theme.h"
#include "update_check.h"
#include "view_scale.h"

#include <QHash>
#include <QSet>
#include <QVariant>
#include <QDateTime>
#include <QRect>
#include <QString>
#include <QByteArray>
#include <QStringList>

#include <memory>

// --- Version ------------------------------------------------------------
// settings.h 2.0.75

// --- Version history ----------------------------------------------------
// v2.0.75: startListing and whatWasListed: what the setters would write, without writing it
// v2.0.74: appearance/ keys, the theme of the shared code, everySetting, putTheseBack, deleteTheFile, languageIsKept
// v1.2.68: The skipped version of the update; the first start and the newest version told about are gone
// v1.0.17: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.16: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.15: Whether the strip under the picture shows
// v1.0.14: The folder view's shape and columns, and the Thumbnails page
// v1.0.13: Open picture and Open folder each keep their own place and record
// v1.0.12: --reset skips reading the file at startup, and nothing more
// v1.0.11: The language the program speaks
// v1.0.10: Every radio button has its own command line, Custom and the associated player included
// v1.0.9: Every line the person wrote, for the player a video is really started in
// v1.0.8: A run may be started without reading the file, and the kind of video last played is gone
// v1.0.7: How many recent are kept, Loop images, sub-folders, the last folders, and where each window was left
// v1.0.6: Every setting of the settings window: the scale, the update check, the player and the keys
// v1.0.5: File > Recent, one rule for a yes-or-no, and whether a write worked
// v1.0.4: The theme the person chose
// v1.0.3: The view's settings are kept under "view", since "General" is reserved
// v1.0.2: What a picture opens at, and whether the wheel zooms
// v1.0.1: What the folder is sorted on, and the edges that step through it
// v1.0.0: Initial release

class QSettings;

// What the window was last left like. It is remembered, but it is not a
// setting: it stands in no page of the settings dialog (13.9).
struct WindowState
{
    bool remembered = false;
    bool maximised = false;
    QRect normalGeometry;
    QString screenName;
};

// Everything the program remembers, in the machine's own place for a
// program's settings, under the organisation Chrono and the program
// Chrono Viewer (13.2). A test, and the check at release time, may be given
// a settings file of their own by naming it in the environment (13.2.1).
class Settings
{
public:
    // The name of the environment variable of 13.2.1.
    static const char *settingsFileVariable();

    // **`--reset` causes Chrono Viewer to skip reading the settings file at
    // startup** (5.9). Nothing more, nothing less: what this run writes is
    // read back as in any run.
    enum class Reading {
        TheFile,
        SkipTheFileAtStartup,
    };

    explicit Settings(Reading reading = Reading::TheFile);
    ~Settings();

    Settings(const Settings &) = delete;
    Settings &operator=(const Settings &) = delete;

    // False when the file is damaged or comes from a newer version and
    // cannot be read: every value then falls back to its default, and the
    // program still starts (13.8). It says what the **file** is, and not
    // what this run chose to do with it: after `--reset` on a file that is
    // perfectly good, this is still true.
    bool couldBeRead() const;

    // Writes out what has been set, now, and says whether it worked.
    // Everything here is written by itself soon enough, and by the
    // destructor; this is for the deliberate acts whose result the person is
    // waiting to see, and for finding out that the file cannot be written at
    // all (14.7).
    bool writeOutNow();

    // Why it could not be written, in the system's own words — "Permission
    // denied", "No space left on device" — or nothing where the system does
    // not say. Qt itself only says that it failed, so the file is asked.
    QString whyItCouldNotBeWritten() const;

    // **The factory reset** (application-requirements.md 12.2): every value
    // goes and the file itself is deleted. Nothing is written after it.
    void deleteTheFile();

    // **Every setting as it stands**, for the Settings window: what Cancel
    // puts back (application-requirements.md 5.3). What is remembered and
    // is no setting — the places and sizes of windows, the pickers, the
    // Recent list itself — is left out, so Cancel never touches it.
    QHash<QString, QVariant> everySetting() const;
    void putTheseBack(const QHash<QString, QVariant> &settings);

    // **What the setters would write, without writing it**: from
    // startListing on, every setter lists what it writes and erases instead
    // of touching the file; whatWasListed ends that and gives the settings
    // given to it with that listing applied. The Settings window learns
    // from it what its pages write while nothing has changed, so that Apply
    // lights only when a setting really differs (application-requirements.md
    // 5.3 rule 2).
    void startListing();
    QHash<QString, QVariant> whatWasListed(QHash<QString, QVariant> settings);

    WindowState windowState() const;
    void setWindowState(const WindowState &state);

    // What the folder is sorted on, and which way. Remembered, but not a
    // setting of any page: it is what the person last did (13.9). By name,
    // upwards, is what a machine that has never run this program starts
    // with (8.2.0).
    FolderSort folderSort() const;
    SortDirection folderSortDirection() const;
    void setFolderOrder(FolderSort sort, SortDirection direction);

    // Whether the status bar is shown. Remembered always (6.4), and the
    // setting of 13.3.
    bool showTheStatusBar() const;
    void setShowTheStatusBar(bool showing);

    // The theme the person chose: Light, Dark or Follow the system (6.7).
    // A setting of the General page (13.3), and Follow the system is what a
    // machine that has never run this program starts with.
    chrono_viewer::Theme theme() const;
    void setTheme(chrono_viewer::Theme chosen);

    // **How many pictures File > Recent holds** (6.5.9.2), in the one place
    // that says so: the window keeps its own list while the program runs
    // and holds it to this. The person sets it on the General page, from
    // none at all to ninety-nine; ten is what a machine that has never run
    // this program starts with.
    static constexpr int kFewestRecentKept = 0;
    static constexpr int kMostRecentKept = 99;
    static constexpr int kRecentKeptToBeginWith = 10;
    int howManyRecentAreKept() const;
    void setHowManyRecentAreKept(int howMany);

    // The last ten pictures of File > Recent, newest first, by their whole
    // path (6.5.9.2). Remembered, but not a setting of any page (13.9).
    QStringList recentPictures() const;
    void setRecentPictures(const QStringList &paths);

    // Whether they are kept at all. Turned off, nothing is added any more
    // and File > Recent is empty and greyed (13.3).
    bool keepTheRecentPictures() const;
    void setKeepTheRecentPictures(bool keeping);

    // What a picture opens at, and the percentage for the choice that asks
    // for one (7.1). A setting of the General page (13.3).
    HowAPictureOpens howPicturesOpen() const;
    int theirOwnPercentage() const;
    void setHowPicturesOpen(HowAPictureOpens how, int theirPercentage);

    // The wheel zooms; set the other way it goes to the next and previous
    // picture (13.3, 19.5).
    bool theWheelZooms() const;
    void setTheWheelZooms(bool it);

    // Step through the folder by clicking the edges of the picture (7.11).
    // A setting of the General page, on to begin with (13.3).
    bool stepByClickingTheEdges() const;
    void setStepByClickingTheEdges(bool on);


    // **How large the program draws itself**, as a percentage, where 100%
    // means the size the desktop itself uses (6.9.1). A setting of the
    // General page, and one of the two that do not wait for OK (13.7.2).
    int programScale() const;
    void setProgramScale(int percent);

    // **The language the program speaks** (13.3): the code of one of the
    // languages that ship (languages.h). It starts as the system's own when
    // we ship it, and English otherwise, and it takes effect at the next
    // start.
    QString language() const;
    // Whether a language was ever kept: not at a first start.
    bool languageIsKept() const;
    void setLanguage(const QString &code);

    // Whether the window's place and size are remembered at all (13.3).
    // Turned off, the window opens at 6.6.1 every time.
    bool rememberTheWindow() const;
    void setRememberTheWindow(bool remembering);

    // How often the program asks by itself whether there is a newer version
    // (16.8.2). A setting of the General page.
    HowOftenToCheck howOftenToCheck() const;
    void setHowOftenToCheck(HowOftenToCheck how);

    // **When the last check got an answer from GitHub** (16.8.2.1), from
    // which the next one is counted. Remembered, but not a setting of any
    // page (13.9). A time that is missing or unreadable counts as never
    // having checked.
    QDateTime whenTheLastCheckWasAnswered() const;
    void setWhenTheLastCheckWasAnswered(const QDateTime &when);

    // **The version the person chose Skip this update for**, which the
    // automatic check does not offer again (16.8.5.1). Remembered, not a
    // setting of any page (13.9); empty where nothing was skipped.
    QString theSkippedVersion() const;
    void setTheSkippedVersion(const QString &version);

    // **Which player starts a video, and the line of words it is given**
    // (13.5, 12.7). The associated player is what a machine that has never
    // run this program starts with (13.5.1.1).
    PlayerWanted thePlayerWanted() const;
    void setThePlayerWanted(const PlayerWanted &wanted);

    // The line of words the person wrote for **one radio button of the
    // Videos page** (12.7.3.5): a player found by name is named by its own
    // whole path, so two players, or two copies of one player in different
    // places, keep their own lines, and the associated player and Custom
    // are named by `whichLineBelongsTo`. Nothing where they never wrote
    // one.
    QString theLineFor(const QString &program) const;
    void setTheLineFor(const QString &program, const QString &line);

    // **Whether a line was ever written for this player at all**, which is
    // not the same question as whether it is empty: an empty line they
    // wrote on purpose starts the player with the video alone (13.5.3.4).
    bool thereIsALineFor(const QString &program) const;

    // Every line the person has written, for Restore defaults on the Videos
    // page (13.7): they all go, and the fields fill again with what we know.
    void forgetEveryLine();

    // **The keys the person has set** (11.1, 13.9), each action under a
    // name a machine reads. An action that is not in the answer answers to
    // what chapter 11 lists; one that is in it with no keys answers to
    // nothing, which is allowed (11.1.3).
    TheKeysNow theKeysTheyHaveSet() const;
    void setTheKeysTheyHaveSet(const TheKeysNow &keys);

    // Every key the person has set is forgotten, which is what Restore
    // defaults on the Keyboard shortcuts page does (13.5.5.3).
    void forgetEveryKeyTheySet();

    // **Go round at the ends**: at the last picture, next goes to the
    // first, and the other way about. A setting of the General page, off to
    // begin with. With it on there is no dead end, so both arrows always
    // show and the end-of-folder message is never said.
    bool loopImages() const;
    void setLoopImages(bool looping);

    // **"Use the Esc key to exit the program"** (13.3): whether Escape, with
    // nothing left to back out of, exits (10.1.1). On to begin with.
    bool escapeExitsTheProgram() const;
    void setEscapeExitsTheProgram(bool exits);

    // --- The folder view and the Thumbnails page (9.0, 13.4) ---

    // **Which of the four views the folder view shows** (9.0.1). One value
    // with the setting of 13.4: the View menu, Ctrl+wheel and the page all
    // change the same thing, and it is remembered (9.3).
    FolderShape folderShape() const;
    void setFolderShape(FolderShape shape);

    // Whether Details has the Dimensions column, which means opening every
    // file (9.0.4). Off to begin with.
    bool showTheDimensions() const;
    void setShowTheDimensions(bool showing);

    // The file name under each thumbnail, in the three icon views (13.4).
    // On to begin with.
    bool namesUnderTheThumbnails() const;
    void setNamesUnderTheThumbnails(bool showing);

    // **Whether the strip under the picture shows** (9.10.2): remembered,
    // and not showing to begin with (13.9). It stands on no page, so Restore
    // defaults does not touch it.
    bool showTheStrip() const;
    void setShowTheStrip(bool showing);

    // **The Slideshow page** (13.4.1), whole. A value of the wrong kind, or
    // outside what the page offers, falls back to what it starts as (13.8).
    SlideshowSettings slideshow() const;
    void setSlideshow(const SlideshowSettings &slideshow);

    // **How much disk the thumbnail cache may use** (9.7.2, 13.4), in
    // megabytes: 128 to 2048, 512 to begin with.
    static constexpr int kSmallestCacheMegabytes = 128;
    static constexpr int kLargestCacheMegabytes = 2048;
    static constexpr int kCacheMegabytesToBeginWith = 512;
    int thumbnailCacheMegabytes() const;
    void setThumbnailCacheMegabytes(int megabytes);

    // **The widths of the columns of Details** (9.0.3), as the view's own
    // record of them. Remembered, not a setting of any page (13.9).
    QByteArray theColumnsOfDetails() const;
    void setTheColumnsOfDetails(const QByteArray &record);

    // **Whether a folder is opened with everything below it**, which is the
    // checkbox in the folder picker. Remembered between times, so the
    // picker opens with the person's last answer already ticked.
    bool includeSubFolders() const;
    void setIncludeSubFolders(bool including);

    // **The last folder a program was picked from**, so that Browse on the
    // Videos page opens where this person keeps their players rather than
    // at the place the program happens to have been started from.
    QString theLastProgramFolder() const;
    void setTheLastProgramFolder(const QString &folder);

    // **The last folder the person picked**, so that the picker opens there
    // when no picture is open — started from the menu, say, where there is
    // no folder to go on.
    QString theLastFolderPicked() const;
    void setTheLastFolderPicked(const QString &folder);

    // **Where a window of this program was left**, by a name of our own:
    // every window of the program remembers its location and size, not only
    // the picture window. Qt's own `saveGeometry` bytes, which carry the
    // monitor with them, so nothing of this has to be worked out here.
    // Nothing where that window has never been moved.
    QByteArray theGeometryOf(const QString &window) const;
    void setTheGeometryOf(const QString &window, const QByteArray &geometry);

    // **Open picture and Open folder each keep their own record** (6.5.1.1):
    // the place and size of the window inside its frame, and Qt's own record
    // of the picker — the width of the list of places, each column's width
    // and which columns show. The two never share anything; nothing where
    // that picker has never been closed.
    QRect thePlaceOfThePicker(const QString &picker) const;
    void setThePlaceOfThePicker(const QString &picker, const QRect &place);
    QByteArray theRecordOfThePicker(const QString &picker) const;
    void setTheRecordOfThePicker(const QString &picker, const QByteArray &record);

private:
    std::unique_ptr<QSettings> m_settings;
    // **`--reset` skips reading the file at startup** (5.9): false in such
    // a run, and every key this run writes is read back all the same.
    bool m_readsTheFile = true;
    QSet<QString> m_writtenThisRun;
    // While listing (startListing): what would be written, and what erased.
    bool m_listing = false;
    QHash<QString, QVariant> m_listedWrites;
    QStringList m_listedErasures;
    QString theWholeKey(const QString &key) const;
    void moveTheAppearanceOfBefore();
    bool mayRead(const QString &key) const;
    void write(const QString &key, const QVariant &value);
    void erase(const QString &key);

    // What the file itself is, which `--reset` does not change.
    bool m_theFileCouldBeRead = true;
};
