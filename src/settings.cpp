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

#include "settings.h"

#include "appearance.h"

#include "program_scale.h"

#include <QLocale>

#include <QFile>
#include <QFileInfo>
#include <QKeySequence>
#include <QSettings>
#include <QTemporaryFile>

// --- Version ------------------------------------------------------------
// settings.cpp 2.0.78

// --- Version history ----------------------------------------------------
// v2.0.78: The update check's own records are no settings: a check never counts as a pending change
// v2.0.75: startListing and whatWasListed: what the setters would write, without writing it
// v2.0.74: appearance/theme, scale and language, moved once; everySetting and putTheseBack; deleteTheFile; Recent cut when written
// v1.2.68: The skipped version of the update; the first start and the newest version told about are gone
// v1.0.21: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.20: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.19: The slideshow's background color and its four fit modes
// v1.0.18: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.17: Whether the strip under the picture shows
// v1.0.16: The folder view's shape and columns, and the Thumbnails page
// v1.0.15: English of before 1.1.38 is read as US English
// v1.0.14: Open picture and Open folder each keep their own place and record
// v1.0.13: --reset skips reading the file at startup, and nothing more
// v1.0.12: The language the program speaks
// v1.0.11: Every radio button has its own command line, Custom and the associated player included
// v1.0.10: Every line the person wrote, for the player a video is really started in
// v1.0.9: A run may be started without reading the file, and the kind of video last played is gone
// v1.0.8: How many recent are kept, Loop images, sub-folders, the last folders, and where each window was left
// v1.0.7: Every setting of the settings window: the scale, the update check, the player and the keys
// v1.0.6: A write that failed once can work again, and the folder is asked why
// v1.0.5: File > Recent, one rule for a yes-or-no, and whether a write worked
// v1.0.4: The theme the person chose
// v1.0.3: The view's settings are kept under "view", since "General" is reserved
// v1.0.2: What a picture opens at, and whether the wheel zooms
// v1.0.1: What the folder is sorted on, and the edges that step through it
// v1.0.0: Initial release

using namespace chrono_viewer;

namespace {

// The keys a machine reads are deliberately not translatable (16.7.4).
constexpr auto kWindowMaximised = "window/maximised";
constexpr auto kWindowGeometry = "window/normal_geometry";
constexpr auto kWindowScreen = "window/screen";
constexpr auto kFolderSort = "folder/sorted_on";
constexpr auto kFolderDirection = "folder/sorted_which_way";
// Not "general/...": `General` is a reserved section in Qt's own settings
// files, and keys under it are kept at the top level or in a section called
// `%General`. These belong to the view, so they say so.
constexpr auto kStepByEdges = "view/step_by_clicking_the_edges";
constexpr auto kHowPicturesOpen = "view/a_picture_opens_at";
constexpr auto kTheirPercentage = "view/a_picture_opens_at_percentage";
constexpr auto kTheWheelZooms = "view/the_wheel_zooms";
// The theme, the scale and the language stand in the group "appearance" of
// every Chrono program (application-requirements.md 13.2); the keys of
// before 2.0.74 are moved there once, so nobody loses a choice.
constexpr auto kTheme = "appearance/theme";
constexpr auto kThemeOfBefore = "view/theme";
constexpr auto kShowTheStatusBar = "view/show_the_status_bar";
constexpr auto kRecentPictures = "recent/pictures";

// How long the list may be, and what belongs in it, in one place: a file
// written by hand, or by an older version, is held to the same length as one
// the program wrote itself.
QStringList theLastOfThem(QStringList paths, int howMany)
{
    paths.removeAll(QString());
    while (paths.size() > howMany)
        paths.removeLast();
    return paths;
}
constexpr auto kKeepTheRecent = "view/keep_the_recent_pictures";
constexpr auto kProgramScale = "appearance/scale";
constexpr auto kProgramScaleOfBefore = "view/how_large_the_program_draws_itself";
constexpr auto kLanguage = "appearance/language";
constexpr auto kLanguageOfBefore = "general/language";
constexpr auto kRememberTheWindow = "window/remember_where_it_was";
constexpr auto kHowOftenToCheck = "update/how_often_to_check";
constexpr auto kLastAnsweredCheck = "update/when_the_last_check_was_answered";
constexpr auto kSkippedVersion = "update/the_skipped_version";
constexpr auto kTheAssociatedPlayer = "videos/the_associated_player";
constexpr auto kThePlayer = "videos/the_player";
constexpr auto kTheLines = "videos/the_lines_of_words";
constexpr auto kTheChoiceWasCustom = "videos/the_choice_was_custom";

// Every key the person has set stands under this and the action's own name
// (13.9). A name a machine reads, so it is deliberately not translatable
// (16.7.4).
constexpr auto kKeysOfActions = "keys";

constexpr auto kHowManyRecent = "view/how_many_recent_are_kept";
constexpr auto kLoopImages = "view/loop_images";
constexpr auto kEscapeExits = "view/escape_exits_the_program";
constexpr auto kFolderShape = "thumbnails/the_folder_view";
constexpr auto kShowTheDimensions = "thumbnails/show_the_dimensions";
constexpr auto kNamesUnderThumbnails = "thumbnails/names_under_the_thumbnails";
constexpr auto kShowTheStrip = "thumbnails/the_strip_shows";
constexpr auto kSlideshow = "slideshow";
constexpr auto kCacheMegabytes = "thumbnails/cache_megabytes";
constexpr auto kColumnsOfDetails = "thumbnails/the_columns_of_details";
constexpr auto kIncludeSubFolders = "folder/include_sub_folders";
constexpr auto kLastFolderPicked = "folder/the_last_folder_picked";
constexpr auto kLastProgramFolder = "videos/the_last_program_folder";
// Every window of the program keeps its own geometry under this and a name
// of our own.
constexpr auto kWindowsOwnGeometry = "windows";
constexpr auto kThePickers = "pickers";


// Reading a yes-or-no, in the one place that says how. A value of the wrong
// kind, or one nobody wrote on purpose, falls back to the default and is not
// a fault (13.8); a file written by hand may say it in words, so "false" and
// "0" are understood as well as a real yes-or-no.
bool theAnswerTo(const QSettings &settings, const char *key, bool byDefault)
{
    const QVariant value = settings.value(QLatin1String(key), byDefault);
    if (value.typeId() == QMetaType::Bool)
        return value.toBool();

    const QString written = value.toString().trimmed().toLower();
    if (written == QLatin1String("true") || written == QLatin1String("1"))
        return true;
    if (written == QLatin1String("false") || written == QLatin1String("0"))
        return false;
    return byDefault;
}

} // namespace

const char *Settings::settingsFileVariable()
{
    return "CHRONO_VIEWER_SETTINGS";
}

namespace {

// **The one place the settings are opened.** The machine's own place for a
// program's settings (13.2), or the file a test or the check at release time
// was given in the environment (13.2.1). A write that has to start again
// opens them the same way, so that it reads and writes exactly where the
// first one did.
std::unique_ptr<QSettings> openTheSettings()
{
    const QString fileFromEnvironment = qEnvironmentVariable(Settings::settingsFileVariable());
    if (!fileFromEnvironment.isEmpty())
        return std::make_unique<QSettings>(fileFromEnvironment, QSettings::IniFormat);
    return std::make_unique<QSettings>();
}

} // namespace

Settings::Settings(Reading reading)
    : m_settings(openTheSettings())
{
    m_theFileCouldBeRead = m_settings->status() == QSettings::NoError;

    // **`--reset` reads nothing** (5.9), which leaves every value at its
    // default for this run — the same thing a damaged file does (13.8) —
    // while the file on the disk is left exactly as it was.
    m_readsTheFile = reading == Reading::TheFile;

    // `--reset` leaves the file exactly as it was (5.9).
    if (m_theFileCouldBeRead && m_readsTheFile)
        moveTheAppearanceOfBefore();
}

void Settings::moveTheAppearanceOfBefore()
{
    // Once: a value under its old key goes to its new one, unless the new
    // one was written already, and the old key is taken away.
    const std::pair<const char *, const char *> moves[] = {
        {kThemeOfBefore, kTheme}, {kProgramScaleOfBefore, kProgramScale}, {kLanguageOfBefore, kLanguage}};
    bool moved = false;
    for (const auto &[before, now] : moves) {
        if (!m_settings->contains(QLatin1String(before)))
            continue;
        QString value = m_settings->value(QLatin1String(before)).toString();
        if (before == kThemeOfBefore && value == QLatin1String("follow_the_system"))
            value = themeName(Theme::System);
        if (before == kLanguageOfBefore && value == QLatin1String("en"))
            value = QStringLiteral("en_US"); // plain English of before 1.1.38 was US English
        if (!m_settings->contains(QLatin1String(now)))
            m_settings->setValue(QLatin1String(now), value);
        m_settings->remove(QLatin1String(before));
        moved = true;
    }
    if (moved)
        m_settings->sync();
}

bool Settings::mayRead(const QString &key) const
{
    // **`--reset` skips reading the settings file at startup** (5.9), and
    // that is all it does: whatever this run writes is read back as in any
    // run. What the file held when the program started is all it leaves
    // unread. A file too damaged to read is not read at all (13.8).
    if (!m_theFileCouldBeRead)
        return false;
    if (m_readsTheFile)
        return true;
    if (m_writtenThisRun.contains(key))
        return true;
    const QString below = key + QLatin1Char('/');
    for (const QString &written : m_writtenThisRun) {
        if (written.startsWith(below))
            return true;
    }
    return false;
}

void Settings::write(const QString &key, const QVariant &value)
{
    if (m_listing) {
        m_listedWrites.insert(theWholeKey(key), value);
        return;
    }
    m_settings->setValue(key, value);
    m_writtenThisRun.insert(key);
}

void Settings::erase(const QString &key)
{
    if (m_listing) {
        // An erasure takes away what was listed before it under that key.
        const QString whole = theWholeKey(key);
        const QString below = whole + QLatin1Char('/');
        m_listedWrites.removeIf([&](const QHash<QString, QVariant>::iterator one) {
            return one.key() == whole || one.key().startsWith(below);
        });
        m_listedErasures.append(whole);
        return;
    }
    m_settings->remove(key);
    m_writtenThisRun.insert(key);
}

QString Settings::theWholeKey(const QString &key) const
{
    // A setter that writes inside a group gives the key below it.
    const QString group = m_settings->group();
    return group.isEmpty() ? key : group + QLatin1Char('/') + key;
}

Settings::~Settings() = default;

bool Settings::couldBeRead() const
{
    return m_theFileCouldBeRead;
}

bool Settings::writeOutNow()
{
    m_settings->sync();
    if (m_settings->status() == QSettings::NoError)
        return true;

    // **Qt never takes an access error back.** Measured with Qt 6.10.2 on
    // this machine: once a write has failed, `QSettings::status()` says so
    // for ever — even after a later write has really reached the disk, which
    // the same measurement showed it does. Asked again, it would have the
    // program say the writing failed when it worked, so Retry would ask the
    // same question for ever and the only way out of it would be Ignore,
    // which loses the settings (14.7.1).
    //
    // So a settings object that has failed is replaced by a fresh one
    // holding exactly the same values — every key we hold, with the values
    // we hold, which is what has to reach the disk — and that one answers
    // for itself. Nothing new is written and nothing is invented: the write
    // and the verdict on it are the same act.
    // **Opened exactly as the first one was**, and this matters: an object
    // built on the file alone would not read the machine's own settings,
    // where a machine has any, and every one of those keys would then look
    // like something of this person's that was missing — and would be
    // copied into their own file. Opened the same way, both see the same
    // thing and nothing of the machine's is ever written here.
    auto fresh = openTheSettings();

    // Only what the fresh one does not already have. Qt hands both objects
    // the same picture of the file, so in the ordinary way nothing at all is
    // copied — and a value still waiting to be written is copied, which is
    // what has to reach the disk. Copying every key instead would write
    // back a key another copy of the program had changed meanwhile.
    const QStringList keys = m_settings->allKeys();
    for (const QString &key : keys) {
        const QVariant ours = m_settings->value(key);
        if (fresh->value(key) != ours)
            fresh->setValue(key, ours);
    }

    fresh->sync();
    const bool itWorked = fresh->status() == QSettings::NoError;
    m_settings = std::move(fresh);
    return itWorked;
}

QString Settings::whyItCouldNotBeWritten() const
{
    // Qt says only that it failed, so the file itself is asked for the
    // reason. This runs on the thread that draws, but only when a write has
    // already failed and a question is about to be put to the person, so
    // nobody is kept waiting by it.
    const QString name = m_settings->fileName();

    // The file itself, where it is there and will not have us. Opening for
    // appending would **make** the file if it were not there, and asking
    // why something failed may not leave a file behind (1.4.3).
    QFile file(name);
    if (file.exists() && !file.open(QIODevice::Append))
        return file.errorString();

    // **The usual reason is the folder's, not the file's**: a home that is
    // read only lets the settings file itself open perfectly well. So the
    // folder is asked — by making the kind of file Qt would make there,
    // which takes itself away again at once. A disk with no room may answer
    // that it can make an empty file, and then there is no reason to give
    // and the program's own sentence stands alone, which 14.4 allows for.
    QTemporaryFile askingTheFolder(QFileInfo(name).absolutePath()
                                   + QLatin1String("/chrono-viewer-XXXXXX"));
    if (!askingTheFolder.open())
        return askingTheFolder.errorString();
    return QString();
}

void Settings::deleteTheFile()
{
    const QString file = m_settings->fileName();
    m_settings->clear();
    m_settings->sync();
    // A file that cannot be deleted is skipped: it holds no value any more.
    QFile::remove(file);
}

namespace {

bool isASetting(const QString &key)
{
    for (const char *notOne : {"window/", "windows/", "pickers/", "recent/"}) {
        if (key.startsWith(QLatin1String(notOne)))
            return false;
    }
    // **A check for updates never counts as a pending change**: when the
    // last check was answered, and the version the person chose to skip in
    // the update window, are the check's own records. They never light
    // Apply, never make Cancel ask, and Discard never puts them back.
    if (key == QLatin1String(kLastAnsweredCheck) || key == QLatin1String(kSkippedVersion))
        return false;
    return true;
}

} // namespace

QHash<QString, QVariant> Settings::everySetting() const
{
    QHash<QString, QVariant> every;
    for (const QString &key : m_settings->allKeys()) {
        if (isASetting(key) && mayRead(key))
            every.insert(key, m_settings->value(key));
    }
    return every;
}

void Settings::putTheseBack(const QHash<QString, QVariant> &settings)
{
    const QHash<QString, QVariant> now = everySetting();
    for (auto one = now.constBegin(); one != now.constEnd(); ++one) {
        if (!settings.contains(one.key()))
            m_settings->remove(one.key());
    }
    for (auto one = settings.constBegin(); one != settings.constEnd(); ++one) {
        if (now.value(one.key()) != one.value())
            write(one.key(), one.value());
    }
    m_settings->sync();
}

void Settings::startListing()
{
    m_listing = true;
    m_listedWrites.clear();
    m_listedErasures.clear();
}

QHash<QString, QVariant> Settings::whatWasListed(QHash<QString, QVariant> settings)
{
    m_listing = false;
    for (const QString &erased : std::as_const(m_listedErasures)) {
        const QString below = erased + QLatin1Char('/');
        settings.removeIf([&](const QHash<QString, QVariant>::iterator one) {
            return one.key() == erased || one.key().startsWith(below);
        });
    }
    for (auto one = m_listedWrites.constBegin(); one != m_listedWrites.constEnd(); ++one) {
        if (isASetting(one.key()))
            settings.insert(one.key(), one.value());
    }
    m_listedWrites.clear();
    m_listedErasures.clear();
    return settings;
}

WindowState Settings::windowState() const
{
    WindowState state;
    if (!mayRead(QLatin1String(kWindowGeometry)))
        return state;

    const QVariant geometry = m_settings->value(QLatin1String(kWindowGeometry));
    if (!geometry.canConvert<QRect>())
        return state;

    const QRect rect = geometry.toRect();
    if (!rect.isValid() || rect.isEmpty())
        return state;

    state.remembered = true;
    state.normalGeometry = rect;
    state.maximised = m_settings->value(QLatin1String(kWindowMaximised), false).toBool();
    state.screenName = m_settings->value(QLatin1String(kWindowScreen)).toString();
    return state;
}

FolderSort Settings::folderSort() const
{
    if (!mayRead(QLatin1String(kFolderSort)))
        return FolderSort::Name;
    return sortFromName(m_settings->value(QLatin1String(kFolderSort)).toString(),
                        FolderSort::Name);
}

SortDirection Settings::folderSortDirection() const
{
    if (!mayRead(QLatin1String(kFolderDirection)))
        return SortDirection::Ascending;
    return directionFromName(m_settings->value(QLatin1String(kFolderDirection)).toString(),
                             SortDirection::Ascending);
}

void Settings::setFolderOrder(FolderSort sort, SortDirection direction)
{
    write(QLatin1String(kFolderSort), nameOfSort(sort));
    write(QLatin1String(kFolderDirection), nameOfDirection(direction));
    m_settings->sync();
}

bool Settings::showTheStatusBar() const
{
    if (!mayRead(QLatin1String(kShowTheStatusBar)))
        return true;
    return theAnswerTo(*m_settings, kShowTheStatusBar, true);
}

void Settings::setShowTheStatusBar(bool showing)
{
    write(QLatin1String(kShowTheStatusBar), showing);
    m_settings->sync();
}

QStringList Settings::recentPictures() const
{
    if (!mayRead(QLatin1String(kRecentPictures)))
        return {};

    // A damaged value is no list at all, and that is not a fault: the list
    // is a convenience, never something the program needs (13.8).
    const QVariant value = m_settings->value(QLatin1String(kRecentPictures));
    return theLastOfThem(value.toStringList(), kMostRecentKept);
}

void Settings::setRecentPictures(const QStringList &paths)
{
    // **No `sync()` here, deliberately.** The window keeps this list while
    // the program runs and calls this once, when it closes, so there is
    // nothing to force out: `setValue` changes what Qt holds in memory, and
    // Qt and the `QSettings` destructor write it out. Clear writes through
    // the same way and is carried by the same two.
    //
    // A `sync()` here would take the file's lock, re-read it and write it
    // out, and it would do that on the thread that draws the window
    // (1.4.2, OR-5). The one caller that must not wait for that — Clear —
    // asks for it itself, with `writeOutNow`.
    write(QLatin1String(kRecentPictures), theLastOfThem(paths, howManyRecentAreKept()));
}

bool Settings::keepTheRecentPictures() const
{
    if (!mayRead(QLatin1String(kKeepTheRecent)))
        return true;
    return theAnswerTo(*m_settings, kKeepTheRecent, true);
}

void Settings::setKeepTheRecentPictures(bool keeping)
{
    write(QLatin1String(kKeepTheRecent), keeping);
    m_settings->sync();
}

Theme Settings::theme() const
{
    if (!mayRead(QLatin1String(kTheme)))
        return Theme::System;
    return themeFromName(m_settings->value(QLatin1String(kTheme)).toString());
}

void Settings::setTheme(Theme chosen)
{
    write(QLatin1String(kTheme), themeName(chosen));
    m_settings->sync();
}

HowAPictureOpens Settings::howPicturesOpen() const
{
    if (!mayRead(QLatin1String(kHowPicturesOpen)))
        return HowAPictureOpens::FitNeverEnlarging;
    return howAPictureOpensFromName(m_settings->value(QLatin1String(kHowPicturesOpen)).toString(),
                                    HowAPictureOpens::FitNeverEnlarging);
}

int Settings::theirOwnPercentage() const
{
    if (!mayRead(QLatin1String(kTheirPercentage)))
        return 100;
    bool ok = false;
    const int written = m_settings->value(QLatin1String(kTheirPercentage), 100).toInt(&ok);
    if (!ok)
        return 100;
    // Any whole number within the limits of 7.2 (7.1.0.4).
    return qBound(int(kSmallestZoom * 100), written, int(kLargestZoom * 100));
}

void Settings::setHowPicturesOpen(HowAPictureOpens how, int theirPercentage)
{
    write(QLatin1String(kHowPicturesOpen), nameOfHowAPictureOpens(how));
    write(QLatin1String(kTheirPercentage), theirPercentage);
    m_settings->sync();
}

bool Settings::theWheelZooms() const
{
    if (!mayRead(QLatin1String(kTheWheelZooms)))
        return true;
    return theAnswerTo(*m_settings, kTheWheelZooms, true);
}

void Settings::setTheWheelZooms(bool it)
{
    write(QLatin1String(kTheWheelZooms), it);
    m_settings->sync();
}

bool Settings::stepByClickingTheEdges() const
{
    if (!mayRead(QLatin1String(kStepByEdges)))
        return true;
    return theAnswerTo(*m_settings, kStepByEdges, true);
}

void Settings::setStepByClickingTheEdges(bool on)
{
    write(QLatin1String(kStepByEdges), on);
    m_settings->sync();
}

void Settings::setWindowState(const WindowState &state)
{
    if (!state.remembered)
        return;

    write(QLatin1String(kWindowGeometry), state.normalGeometry);
    write(QLatin1String(kWindowMaximised), state.maximised);
    write(QLatin1String(kWindowScreen), state.screenName);
    m_settings->sync();
}

QString Settings::language() const
{
    // The computer's language when the program has it, US English otherwise,
    // and US English for a language this copy does not have (8.1 item 8).
    if (!mayRead(QLatin1String(kLanguage)))
        return Appearance::defaultLanguage(QLocale::system().name());
    return Appearance::knownLanguage(m_settings->value(QLatin1String(kLanguage)).toString());
}

bool Settings::languageIsKept() const
{
    // A `--reset` run is no first start, and writes nothing unasked (5.9).
    if (!m_readsTheFile)
        return true;
    return mayRead(QLatin1String(kLanguage)) && m_settings->contains(QLatin1String(kLanguage));
}

void Settings::setLanguage(const QString &code)
{
    write(QLatin1String(kLanguage), code);
    m_settings->sync();
}

int Settings::programScale() const
{
    constexpr int standardScale = 100;
    if (!mayRead(QLatin1String(kProgramScale)))
        return standardScale;

    // A value that is not a number gives the standard size, never the smallest.
    bool ok = false;
    const int written = m_settings->value(QLatin1String(kProgramScale), standardScale).toInt(&ok);
    return ok ? validProgramScale(written) : standardScale;
}

void Settings::setProgramScale(int percent)
{
    write(QLatin1String(kProgramScale), validProgramScale(percent));
    m_settings->sync();
}

bool Settings::rememberTheWindow() const
{
    if (!mayRead(QLatin1String(kRememberTheWindow)))
        return true;
    return theAnswerTo(*m_settings, kRememberTheWindow, true);
}

void Settings::setRememberTheWindow(bool remembering)
{
    write(QLatin1String(kRememberTheWindow), remembering);
    m_settings->sync();
}

HowOftenToCheck Settings::howOftenToCheck() const
{
    if (!mayRead(QLatin1String(kHowOftenToCheck)))
        return HowOftenToCheck::Daily;
    return howOftenFromName(m_settings->value(QLatin1String(kHowOftenToCheck)).toString(),
                            HowOftenToCheck::Daily);
}

void Settings::setHowOftenToCheck(HowOftenToCheck how)
{
    write(QLatin1String(kHowOftenToCheck), nameOfHowOften(how));
    m_settings->sync();
}

QDateTime Settings::whenTheLastCheckWasAnswered() const
{
    if (!mayRead(QLatin1String(kLastAnsweredCheck)))
        return QDateTime();

    // Kept as text that says which part of the world it was written in, so
    // that a machine whose clock moves, or whose settings travelled from
    // another machine, is still read the same way. Anything that is not
    // such a time counts as never having checked (16.8.2.1).
    const QString written = m_settings->value(QLatin1String(kLastAnsweredCheck)).toString();
    if (written.isEmpty())
        return QDateTime();
    return QDateTime::fromString(written, Qt::ISODate);
}

void Settings::setWhenTheLastCheckWasAnswered(const QDateTime &when)
{
    if (!when.isValid()) {
        erase(QLatin1String(kLastAnsweredCheck));
    } else {
        write(QLatin1String(kLastAnsweredCheck),
                             when.toOffsetFromUtc(when.offsetFromUtc()).toString(Qt::ISODate));
    }
    m_settings->sync();
}

QString Settings::theSkippedVersion() const
{
    if (!mayRead(QLatin1String(kSkippedVersion)))
        return QString();
    return m_settings->value(QLatin1String(kSkippedVersion)).toString();
}

void Settings::setTheSkippedVersion(const QString &version)
{
    write(QLatin1String(kSkippedVersion), version);
    m_settings->sync();
}

PlayerWanted Settings::thePlayerWanted() const
{
    PlayerWanted wanted;
    if (!mayRead(QLatin1String(kThePlayer)))
        return wanted;

    wanted.theAssociatedOne = theAnswerTo(*m_settings, kTheAssociatedPlayer, true);
    wanted.program = m_settings->value(QLatin1String(kThePlayer)).toString();
    wanted.itIsCustom = !wanted.theAssociatedOne && theAnswerTo(*m_settings, kTheChoiceWasCustom, false);

    // A file that says a player is chosen but names none is read as the
    // associated one: that is the choice that always works (13.8).
    if (!wanted.theAssociatedOne && wanted.program.isEmpty()) {
        wanted.theAssociatedOne = true;
        wanted.itIsCustom = false;
    }

    // **Every radio button has its own line** (12.7.3.5), the associated
    // player and Custom included, so the line is the chosen button's and is
    // known here — whichever program a video is later started in.
    const QString itsLine = whichLineBelongsTo(wanted);
    wanted.line = theLineFor(itsLine);
    wanted.itHasALineOfItsOwn = thereIsALineFor(itsLine);
    return wanted;
}

void Settings::setThePlayerWanted(const PlayerWanted &wanted)
{
    write(QLatin1String(kTheAssociatedPlayer), wanted.theAssociatedOne);
    write(QLatin1String(kThePlayer), wanted.theAssociatedOne ? QString() : wanted.program);
    write(QLatin1String(kTheChoiceWasCustom), !wanted.theAssociatedOne && wanted.itIsCustom);

    // **A line is written only where there is one of the person's own**
    // (13.5.3.3). Writing one here for every player that is chosen would
    // make the line we know into a line of theirs the moment they picked
    // the player, and a later version of this program could never mend it
    // for them. `itHasALineOfItsOwn` is the caller saying there is one.
    if (wanted.itHasALineOfItsOwn)
        setTheLineFor(whichLineBelongsTo(wanted), wanted.line);
    m_settings->sync();
}

namespace {

// The lines are kept as one list, two entries to a player: the program's
// whole path and then the line it is given. A path may hold any character a
// file name may hold, so nothing of it is ever used as the name of a
// setting — which is what a path with a `/` in it would break.
QStringList theLinesWithout(const QStringList &lines, const QString &program)
{
    QStringList left;
    for (int at = 0; at + 1 < lines.size(); at += 2) {
        if (lines.at(at) == program)
            continue;
        left << lines.at(at) << lines.at(at + 1);
    }
    return left;
}

} // namespace

QString Settings::theLineFor(const QString &program) const
{
    if (!mayRead(QLatin1String(kTheLines)) || program.isEmpty())
        return QString();

    const QStringList lines = m_settings->value(QLatin1String(kTheLines)).toStringList();
    for (int at = 0; at + 1 < lines.size(); at += 2) {
        if (lines.at(at) == program)
            return lines.at(at + 1);
    }
    return QString();
}

bool Settings::thereIsALineFor(const QString &program) const
{
    if (!mayRead(QLatin1String(kTheLines)) || program.isEmpty())
        return false;

    const QStringList lines = m_settings->value(QLatin1String(kTheLines)).toStringList();
    for (int at = 0; at + 1 < lines.size(); at += 2) {
        if (lines.at(at) == program)
            return true;
    }
    return false;
}

void Settings::setTheLineFor(const QString &program, const QString &line)
{
    if (program.isEmpty())
        return;

    // **A run that read nothing starts from nothing here too.** Every other
    // setting is written over whole, so this run's view of it wins; this one
    // is the only one built on what the file already held. Left as it was, a
    // `--reset` run (5.9) that mended one player's line would quietly carry
    // every old line back into the file — lines it never showed the person,
    // and which would come back at the next ordinary start. The same holds
    // for a file too damaged to read (13.8).
    const QStringList written = mayRead(QLatin1String(kTheLines))
                                    ? m_settings->value(QLatin1String(kTheLines)).toStringList()
                                    : QStringList();
    QStringList lines = theLinesWithout(written, program);
    lines << program << line;
    write(QLatin1String(kTheLines), lines);
    m_settings->sync();
}

void Settings::forgetEveryLine()
{
    erase(QLatin1String(kTheLines));
    m_settings->sync();
}

TheKeysNow Settings::theKeysTheyHaveSet() const
{
    TheKeysNow set;
    if (!mayRead(QLatin1String(kKeysOfActions)))
        return set;

    // Only the actions the person really set stand here: an action that is
    // not in the file answers to what chapter 11 lists, so a key this
    // program changes in a later version reaches everybody who never
    // changed it. **An action set to no keys at all stands here with none**,
    // which is how a person switches a key off (11.1.3), and is why the
    // file is asked whether it holds the name rather than what it says.
    m_settings->beginGroup(QLatin1String(kKeysOfActions));
    const QStringList names = m_settings->childKeys();
    for (const QString &name : names) {
        if (!thereIsSuchAnAction(name))
            continue; // a name from a newer version, or one written by hand (13.8)
        // **Escape is nobody's** (10.1.1): a key file written before it was
        // fixed loses it here, so that it is never on an action and fixed
        // at the same time.
        QList<QKeySequence> keys = keysFromWritten(m_settings->value(name).toString());
        keys.removeAll(QKeySequence(Qt::Key_Escape));
        set.append({name, keys});
    }
    m_settings->endGroup();

    return set;
}

void Settings::setTheKeysTheyHaveSet(const TheKeysNow &keys)
{
    erase(QLatin1String(kKeysOfActions));

    m_settings->beginGroup(QLatin1String(kKeysOfActions));
    for (const KeysOfAnAction &one : keys) {
        if (!thereIsSuchAnAction(one.action))
            continue;

        // What chapter 11 gives this action anyway is not written down:
        // only what the person really changed. The order the keys stand in
        // does not make them different keys, so two tables holding the same
        // keys in another order are the same table.
        const auto written = [](const QList<QKeySequence> &keys) {
            QStringList all;
            for (const QKeySequence &key : keys)
                all << key.toString(QKeySequence::PortableText);
            all.sort();
            return all;
        };
        if (written(one.keys) == written(theDefaultKeysFor(one.action)))
            continue;

        write(one.action, keysWritten(one.keys));
    }
    m_settings->endGroup();
    m_settings->sync();
}

void Settings::forgetEveryKeyTheySet()
{
    erase(QLatin1String(kKeysOfActions));
    m_settings->sync();
}

int Settings::howManyRecentAreKept() const
{
    if (!mayRead(QLatin1String(kHowManyRecent)))
        return kRecentKeptToBeginWith;

    // A value of the wrong kind, or one outside what the page offers, falls
    // back to what the program starts with and is not a fault (13.8).
    bool itIsANumber = false;
    const int howMany = m_settings->value(QLatin1String(kHowManyRecent),
                                          kRecentKeptToBeginWith).toInt(&itIsANumber);
    if (!itIsANumber || howMany < kFewestRecentKept || howMany > kMostRecentKept)
        return kRecentKeptToBeginWith;
    return howMany;
}

void Settings::setHowManyRecentAreKept(int howMany)
{
    howMany = qBound(kFewestRecentKept, howMany, kMostRecentKept);
    write(QLatin1String(kHowManyRecent), howMany);
    // The list already written is cut when it is written next, at the close:
    // a number tried in the Settings window and cancelled loses nothing
    // (application-requirements.md 5.2).
    m_settings->sync();
}

bool Settings::escapeExitsTheProgram() const
{
    if (!mayRead(QLatin1String(kEscapeExits)))
        return true;
    return theAnswerTo(*m_settings, kEscapeExits, true);
}

void Settings::setEscapeExitsTheProgram(bool exits)
{
    write(QLatin1String(kEscapeExits), exits);
    m_settings->sync();
}

bool Settings::loopImages() const
{
    if (!mayRead(QLatin1String(kLoopImages)))
        return false;
    return theAnswerTo(*m_settings, kLoopImages, false);
}

void Settings::setLoopImages(bool looping)
{
    write(QLatin1String(kLoopImages), looping);
    m_settings->sync();
}

FolderShape Settings::folderShape() const
{
    if (!mayRead(QLatin1String(kFolderShape)))
        return kFolderShapeToBeginWith;
    return shapeFromName(m_settings->value(QLatin1String(kFolderShape)).toString());
}

void Settings::setFolderShape(FolderShape shape)
{
    write(QLatin1String(kFolderShape), nameOfShape(shape));
    m_settings->sync();
}

bool Settings::showTheDimensions() const
{
    if (!mayRead(QLatin1String(kShowTheDimensions)))
        return false;
    return theAnswerTo(*m_settings, kShowTheDimensions, false);
}

void Settings::setShowTheDimensions(bool showing)
{
    write(QLatin1String(kShowTheDimensions), showing);
    m_settings->sync();
}

bool Settings::namesUnderTheThumbnails() const
{
    if (!mayRead(QLatin1String(kNamesUnderThumbnails)))
        return true;
    return theAnswerTo(*m_settings, kNamesUnderThumbnails, true);
}

void Settings::setNamesUnderTheThumbnails(bool showing)
{
    write(QLatin1String(kNamesUnderThumbnails), showing);
    m_settings->sync();
}

bool Settings::showTheStrip() const
{
    if (!mayRead(QLatin1String(kShowTheStrip)))
        return false;
    return theAnswerTo(*m_settings, kShowTheStrip, false);
}

void Settings::setShowTheStrip(bool showing)
{
    write(QLatin1String(kShowTheStrip), showing);
    m_settings->sync();
}

namespace {

QString aSlideshowKey(const char *name)
{
    return QLatin1String(kSlideshow) + QLatin1Char('/') + QLatin1String(name);
}

QString aKeyOfAText(const QString &text, const char *name)
{
    return QLatin1String(kSlideshow) + QLatin1Char('/') + text + QLatin1Char('/') + QLatin1String(name);
}

// A whole number within what the page offers, or what it starts as.
int aNumberWithin(const QVariant &value, int lowest, int highest, int byDefault)
{
    bool itIsANumber = false;
    const int number = value.toInt(&itIsANumber);
    if (!itIsANumber || number < lowest || number > highest)
        return byDefault;
    return number;
}

bool aYesOrNo(const QVariant &value, bool byDefault)
{
    if (value.typeId() == QMetaType::Bool)
        return value.toBool();
    const QString written = value.toString().trimmed().toLower();
    if (written == QLatin1String("true") || written == QLatin1String("1"))
        return true;
    if (written == QLatin1String("false") || written == QLatin1String("0"))
        return false;
    return byDefault;
}

const char *const kTexts[] = {"countdown", "file_name", "details"};

} // namespace

SlideshowSettings Settings::slideshow() const
{
    SlideshowSettings read;
    const auto value = [this](const QString &key) {
        return mayRead(key) ? m_settings->value(key) : QVariant();
    };

    read.seconds = aNumberWithin(value(aSlideshowKey("seconds")), SlideshowSettings::kFewestSeconds,
                                 SlideshowSettings::kMostSeconds, read.seconds);
    read.loop = aYesOrNo(value(aSlideshowKey("loop")), read.loop);
    Transition transition = read.transition;
    if (transitionFromName(value(aSlideshowKey("transition")).toString(), &transition))
        read.transition = transition;
    read.transitionMilliseconds = aNumberWithin(value(aSlideshowKey("transition_milliseconds")),
                                                SlideshowSettings::kShortestTransition,
                                                SlideshowSettings::kLongestTransition,
                                                read.transitionMilliseconds);
    read.startInFullScreen = aYesOrNo(value(aSlideshowKey("start_in_full_screen")), read.startInFullScreen);
    read.keepTheScreenAwake = aYesOrNo(value(aSlideshowKey("keep_the_screen_awake")), read.keepTheScreenAwake);
    FitMode mode = read.fit.mode;
    if (fitModeFromName(value(aSlideshowKey("fit_mode")).toString(), &mode))
        read.fit.mode = mode;
    read.fit.maxZoom = aNumberWithin(value(aSlideshowKey("max_zoom")), 0, SlideFit::kMostZoom, read.fit.maxZoom);
    read.fit.maxStretch =
        aNumberWithin(value(aSlideshowKey("max_stretch")), 0, SlideFit::kMostStretch, read.fit.maxStretch);
    read.fit.maxGap = aNumberWithin(value(aSlideshowKey("max_gap")), 0, SlideFit::kMostGap, read.fit.maxGap);
    read.fit.anchor = aNumberWithin(value(aSlideshowKey("anchor")), 0, 100, read.fit.anchor);
    read.pauseMarkOpacity =
        aNumberWithin(value(aSlideshowKey("pause_mark_opacity")), 0, 100, read.pauseMarkOpacity);
    const QColor background = QColor::fromString(value(aSlideshowKey("background")).toString());
    if (background.isValid())
        read.fit.background = background;

    TextLook *const looks[] = {&read.countdown, &read.fileName, &read.details};
    for (int which = 0; which < 3; ++which) {
        TextLook &look = *looks[which];
        const QString text = QLatin1String(kTexts[which]);
        look.shown = aYesOrNo(value(aKeyOfAText(text, "shown")), look.shown);
        Corner corner = look.corner;
        if (cornerFromName(value(aKeyOfAText(text, "corner")).toString(), &corner))
            look.corner = corner;
        const QVariant typeface = value(aKeyOfAText(text, "typeface"));
        if (typeface.isValid())
            look.typeface = typeface.toString().left(200);
        const QColor colour = QColor::fromString(value(aKeyOfAText(text, "colour")).toString());
        if (colour.isValid())
            look.colour = colour;
        look.pointSize = aNumberWithin(value(aKeyOfAText(text, "size")), SlideshowSettings::kSmallestPoints,
                                       SlideshowSettings::kLargestPoints, look.pointSize);
        const int weight = aNumberWithin(value(aKeyOfAText(text, "weight")), 1, 1000, look.weight);
        if (theWeightsOffered().contains(weight))
            look.weight = weight;
        look.shadow = aYesOrNo(value(aKeyOfAText(text, "shadow")), look.shadow);
        look.outline = aYesOrNo(value(aKeyOfAText(text, "outline")), look.outline);
        look.opacity = aNumberWithin(value(aKeyOfAText(text, "opacity")), 0, 100, look.opacity);
    }
    return read;
}

void Settings::setSlideshow(const SlideshowSettings &slideshow)
{
    write(aSlideshowKey("seconds"), qBound(SlideshowSettings::kFewestSeconds, slideshow.seconds,
                                           SlideshowSettings::kMostSeconds));
    write(aSlideshowKey("loop"), slideshow.loop);
    write(aSlideshowKey("transition"), nameOfTransition(slideshow.transition));
    write(aSlideshowKey("transition_milliseconds"),
          qBound(SlideshowSettings::kShortestTransition, slideshow.transitionMilliseconds,
                 SlideshowSettings::kLongestTransition));
    write(aSlideshowKey("start_in_full_screen"), slideshow.startInFullScreen);
    write(aSlideshowKey("keep_the_screen_awake"), slideshow.keepTheScreenAwake);
    write(aSlideshowKey("fit_mode"), nameOfFitMode(slideshow.fit.mode));
    write(aSlideshowKey("max_zoom"), qBound(0, slideshow.fit.maxZoom, int(SlideFit::kMostZoom)));
    write(aSlideshowKey("max_stretch"), qBound(0, slideshow.fit.maxStretch, int(SlideFit::kMostStretch)));
    write(aSlideshowKey("max_gap"), qBound(0, slideshow.fit.maxGap, int(SlideFit::kMostGap)));
    write(aSlideshowKey("anchor"), qBound(0, slideshow.fit.anchor, 100));
    write(aSlideshowKey("pause_mark_opacity"), qBound(0, slideshow.pauseMarkOpacity, 100));
    write(aSlideshowKey("background"), slideshow.fit.background.name(QColor::HexRgb));

    const TextLook *const looks[] = {&slideshow.countdown, &slideshow.fileName, &slideshow.details};
    for (int which = 0; which < 3; ++which) {
        const TextLook &look = *looks[which];
        const QString text = QLatin1String(kTexts[which]);
        write(aKeyOfAText(text, "shown"), look.shown);
        write(aKeyOfAText(text, "corner"), nameOfCorner(look.corner));
        write(aKeyOfAText(text, "typeface"), look.typeface);
        write(aKeyOfAText(text, "colour"), look.colour.name(QColor::HexRgb));
        write(aKeyOfAText(text, "size"), qBound(SlideshowSettings::kSmallestPoints, look.pointSize,
                                                SlideshowSettings::kLargestPoints));
        write(aKeyOfAText(text, "weight"), look.weight);
        write(aKeyOfAText(text, "shadow"), look.shadow);
        write(aKeyOfAText(text, "outline"), look.outline);
        write(aKeyOfAText(text, "opacity"), qBound(0, look.opacity, 100));
    }
    m_settings->sync();
}

int Settings::thumbnailCacheMegabytes() const
{
    if (!mayRead(QLatin1String(kCacheMegabytes)))
        return kCacheMegabytesToBeginWith;

    // A value of the wrong kind, or one outside what the page offers, falls
    // back to what the program starts with and is not a fault (13.8).
    bool itIsANumber = false;
    const int megabytes = m_settings->value(QLatin1String(kCacheMegabytes)).toInt(&itIsANumber);
    if (!itIsANumber || megabytes < kSmallestCacheMegabytes || megabytes > kLargestCacheMegabytes)
        return kCacheMegabytesToBeginWith;
    return megabytes;
}

void Settings::setThumbnailCacheMegabytes(int megabytes)
{
    write(QLatin1String(kCacheMegabytes), qBound(kSmallestCacheMegabytes, megabytes, kLargestCacheMegabytes));
    m_settings->sync();
}

QByteArray Settings::theColumnsOfDetails() const
{
    if (!mayRead(QLatin1String(kColumnsOfDetails)))
        return {};
    return m_settings->value(QLatin1String(kColumnsOfDetails)).toByteArray();
}

void Settings::setTheColumnsOfDetails(const QByteArray &record)
{
    write(QLatin1String(kColumnsOfDetails), record);
    m_settings->sync();
}

bool Settings::includeSubFolders() const
{
    if (!mayRead(QLatin1String(kIncludeSubFolders)))
        return false;
    return theAnswerTo(*m_settings, kIncludeSubFolders, false);
}

void Settings::setIncludeSubFolders(bool including)
{
    write(QLatin1String(kIncludeSubFolders), including);
    m_settings->sync();
}

QString Settings::theLastFolderPicked() const
{
    if (!mayRead(QLatin1String(kLastFolderPicked)))
        return QString();
    return m_settings->value(QLatin1String(kLastFolderPicked)).toString();
}

void Settings::setTheLastFolderPicked(const QString &folder)
{
    write(QLatin1String(kLastFolderPicked), folder);
    m_settings->sync();
}

QByteArray Settings::theGeometryOf(const QString &window) const
{
    if (!mayRead(QLatin1String(kWindowsOwnGeometry) + QLatin1Char('/') + window) || window.isEmpty())
        return QByteArray();
    return m_settings->value(QLatin1String(kWindowsOwnGeometry) + QLatin1Char('/') + window)
        .toByteArray();
}

void Settings::setTheGeometryOf(const QString &window, const QByteArray &geometry)
{
    if (window.isEmpty())
        return;

    // Written at once: a window is remembered the moment it closes, and the
    // program may be closed straight after.
    write(QLatin1String(kWindowsOwnGeometry) + QLatin1Char('/') + window,
                         geometry);
    m_settings->sync();
}

QString Settings::theLastProgramFolder() const
{
    if (!mayRead(QLatin1String(kLastProgramFolder)))
        return QString();
    return m_settings->value(QLatin1String(kLastProgramFolder)).toString();
}

void Settings::setTheLastProgramFolder(const QString &folder)
{
    write(QLatin1String(kLastProgramFolder), folder);
    m_settings->sync();
}

namespace {
QString thePickersKey(const QString &picker, const char *what)
{
    return QLatin1String(kThePickers) + QLatin1Char('/') + picker + QLatin1Char('/') + QLatin1String(what);
}
} // namespace

QRect Settings::thePlaceOfThePicker(const QString &picker) const
{
    const QString key = thePickersKey(picker, "place");
    if (picker.isEmpty() || !mayRead(key))
        return QRect();
    const QRect place = m_settings->value(key).toRect();
    return place.isValid() && !place.isEmpty() ? place : QRect();
}

void Settings::setThePlaceOfThePicker(const QString &picker, const QRect &place)
{
    if (picker.isEmpty())
        return;
    write(thePickersKey(picker, "place"), place);
    m_settings->sync();
}

QByteArray Settings::theRecordOfThePicker(const QString &picker) const
{
    const QString key = thePickersKey(picker, "record");
    if (picker.isEmpty() || !mayRead(key))
        return QByteArray();
    return m_settings->value(key).toByteArray();
}

void Settings::setTheRecordOfThePicker(const QString &picker, const QByteArray &record)
{
    if (picker.isEmpty())
        return;
    write(thePickersKey(picker, "record"), record);
    m_settings->sync();
}
