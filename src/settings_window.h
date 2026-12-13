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

#include "players_here.h"
#include "video_player.h"
#include "player_line.h"
#include "shortcuts.h"
#include "theme.h"
#include "view_scale.h"

#include <QDialog>
#include <QFuture>
#include <QPixmap>
#include <QSize>
#include <QHash>
#include <QString>
#include <QVariant>
#include <QVector>

// --- Version ------------------------------------------------------------
// settings_window.h 2.0.78

// --- Version history ----------------------------------------------------
// v2.0.78: goesToAnotherPage: Page Up and Page Down
// v2.0.76: addThePage takes a page that scrolls itself; the Check Now answer belongs to one opening
// v2.0.75: Apply lights only when a setting differs from what was saved; m_whatTheUnchangedPagesWrite
// v2.0.74: The window of application-requirements.md: General's five groups, the Pictures page, every page in
//          framed groups, every change at once, OK, Apply, Cancel with its warning, Restore Defaults that asks
// v1.0.12: Half a line of space around the UI scaling slider
// v1.0.11: A change of UI scaling scales the window's own size; a new language keeps it and only widens
// v1.0.10: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.9: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.8: The Thumbnails page (13.4)
// v1.0.7: A language chosen takes effect at once, and Cancel puts the one before back
// v1.0.6: Language, the first field of the General page
// v1.0.5: Every radio button has its own command line, Custom and the associated player included
// v1.0.4: The field is filled for one player in one place
// v1.0.3: The command line is a block of its own, and the Recent line carries its number
// v1.0.2: The file types in four columns, read downwards
// v1.0.1: Less tall, remembered, the slider on release, the labels, and every player on the machine
// v1.0.0: Initial release

class QAbstractButton;
class QCloseEvent;
class QEvent;
class QCheckBox;
class QComboBox;
class QKeyEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QRadioButton;
class QScrollArea;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QVBoxLayout;
class Settings;
class SettingsPage;
class ThumbnailCache;
class ShortcutsPage;
class SlideshowPage;
class Updater;

// **What this machine has to say about videos** (13.5.1): every player found
// on it, and the program it opens a kind of video with. Finding it out reads
// the disk and asks the desktop, so it is done away from the thread that
// draws the window (OR-5) and handed to the page when it is known.
struct TheVideosHere
{
    // **Every program on this machine that opens a video**, not only the
    // ones we know how to drive (13.5.1.2, the owner's word of 17 November
    // 2026).
    QVector<APlayerHere> players;
    VideoPlayer theAssociatedOne;

    // The kind of video the associated one was asked about, as an ending
    // without the dot, so the page can say which video it means (12.7.3.6).
    QString theKind;

    bool itWasLookedFor = false;
};

// Looks for them. **It touches the disk and may wait on the desktop**, so
// it is never called on the thread that draws (OR-5).
TheVideosHere lookForThePlayers();

// **The Settings window** (application-requirements.md, sections 2 to 7): a
// window of its own, the sections as a list on the left, the page of the
// chosen one on the right, and Restore Defaults, OK, Apply and Cancel under
// the page.
//
// **Every setting takes effect the moment it is changed** (5.2), and Cancel
// puts back every setting as it was when the window opened or at the last
// Apply. The buttons that act on something that is no setting — Clear list,
// Empty the cache, Register — happen at once and are not undone.
class SettingsWindow : public QDialog
{
    Q_OBJECT

public:
    // The sections, in the order of the list down the left. File types is
    // there on Windows alone (13.6).
    enum Page
    {
        General,
        Pictures,
        Thumbnails,
        Slideshow,
        Videos,
        KeyboardShortcuts,
        FileTypes
    };

    // `theWordsOfActions` is each action's own menu words, by the name a
    // machine reads, for the Keyboard shortcuts page (13.5.5). The updater
    // answers Check Now; a test may give none.
    SettingsWindow(Settings &settings,
                   const QHash<QString, QString> &theWordsOfActions,
                   QWidget *parent = nullptr,
                   Updater *updater = nullptr);

    // What was found about the videos on this machine, handed in when the
    // looking is done (13.5.1). Until it arrives the Videos page says it is
    // looking.
    void takeWhatWasFound(const TheVideosHere &found);

    // **A section is known by its page, never by its words** (3.2 item 6).
    Page thePageShown() const;
    void showThisPage(Page which);

    // For the tests: the sections, by the words in the list down the left.
    QStringList thePages() const;

    // **The words of the actions in the language now in use**, given by the
    // main window when the language changes, so the Keyboard shortcuts page
    // says them again (13.3).
    void takeTheWordsOfActions(const QHash<QString, QString> &theWordsOfActions);

    // **The thumbnail cache**, for the button on the Thumbnails page that
    // says how much it holds and empties it (9.7.5). Measured away from the
    // thread that draws (OR-5).
    void takeTheThumbnailCache(ThumbnailCache *cache);

    // Whether something changed since the window opened or the last Apply.
    bool hasUnsavedChanges() const;

    ~SettingsWindow() override;

signals:
    // A setting changed, was saved or was put back: what shows it puts the
    // settings in use again.
    void theSettingsWereChanged();

    // **Clear list** was pressed, which acts at once (13.7.1).
    void theRecentWasEmptied();

    // **Delete All Settings** was confirmed: every settings file goes and the
    // program starts again (application-requirements.md 12).
    void factoryResetRequested();

public slots:
    // OK: saves every change and closes.
    void accept() override;
    // Undoes every unsaved change and closes, without asking.
    void reject() override;
    // Cancel, Esc and the close button: asks first when something is not
    // saved (5.3 rule 7), then discards or saves.
    void cancel();
    // What OK does, without closing.
    void apply();
    // Asks first, then puts the page shown back to its defaults (5.3).
    void restoreTheDefaultsOfThePageShown();

protected:
    void done(int result) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    // Enter never presses OK; Esc is a click on Cancel (5.3 rule 5).
    void keyPressEvent(QKeyEvent *event) override;
    // A new layout of General measures the least height again.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // A page scrolls as a whole, unless it holds a list that scrolls itself
    // inside its own frame (the Keyboard shortcuts, 19.2).
    enum Scrolling { ThePageScrolls, ItScrollsItself };
    void addThePage(Page which, const char *words, QWidget *page, Scrolling scrolling = ThePageScrolls);
    void fitTheSidebar();
    void fitTheUpdates();
    void keepTheLeastHeight();

    // A setting was changed on a page: it is written and put in use at once.
    void somethingChanged();
    // Every field of a page, so that a change of any of them is seen.
    void watch(QWidget *page);
    void writeEverything();
    void learnWhatTheUnchangedPagesWrite();
    bool goesToAnotherPage(QObject *watched, const QKeyEvent *key);
    void showApply();
    void putTheDefaultsBack(Page which);

    // --- General ---
    SettingsPage *theGeneralPage();
    void showTheGeneralPage();
    void writeTheGeneralPage();
    void putTheGeneralPageBack();
    void showTheLanguages();
    void showTheScale();
    void showTheUpdateAnswer();
    void askForTheFactoryReset();

    // --- Pictures ---
    SettingsPage *thePicturesPage();
    void showThePicturesPage();
    void writeThePicturesPage();
    void putThePicturesPageBack();
    QString theStatusBarSaysItsKey() const;

    // --- Thumbnails ---
    SettingsPage *theThumbnailsPage();
    void showTheThumbnailsPage();
    void writeTheThumbnailsPage();
    void putTheThumbnailsPageBack();
    void measureTheCache();
    void emptyTheCache();
    void sayWhatTheCacheHolds(qint64 bytes, bool known);

    // --- Videos ---
    SettingsPage *theVideosPage();
    QString theLineExplainedInWords() const;
    void writeTheVideosPage();
    void putTheVideosPageBack();
    void buildThePlayers();
    void showTheLineOfTheChosenPlayer();
    // The field is given the line of one radio button: what was written in
    // this window, else what the settings hold, else the line we know for
    // that program (12.7.3.3, 12.7.3.7).
    void fillTheFieldFor(const QString &whichLine, const VideoPlayer &asWeDriveIt);
    VideoPlayer thePlayerOfThisProgram(const QString &program) const;
    PlayerWanted theChosenPlayer() const;
    void keepTheLineOfTheChosenPlayer();
    void chooseCustom();
    static QString theBrowseIsWanted();
    QPixmap theMarkForAPlayerWeCannotDrive() const;

    // --- File types ---
    SettingsPage *theFileTypesPage();

    Settings &m_settings;
    Updater *m_updater = nullptr;

    QListWidget *m_pages = nullptr;
    QStackedWidget *m_pageShown = nullptr;
    QVector<Page> m_pageOfRow;
    QPushButton *m_restoreDefaults = nullptr;
    QPushButton *m_ok = nullptr;
    QPushButton *m_apply = nullptr;
    QPushButton *m_cancel = nullptr;

    // Every setting as it was saved last: what Cancel puts back (5.3).
    QHash<QString, QVariant> m_saved;
    // The same, with every setting the pages show spelled out as they write
    // it while nothing has changed: a setting never stored, written at the
    // value the page shows, is no change (5.3 rule 2).
    QHash<QString, QVariant> m_whatTheUnchangedPagesWrite;
    chrono_viewer::Theme m_themeSaved = chrono_viewer::Theme::System;
    int m_scaleSaved = 100;
    QString m_languageSaved;
    // While fields are filled by the window itself, nothing is written.
    bool m_filling = false;

    // --- General ---
    QComboBox *m_language = nullptr;
    QRadioButton *m_light = nullptr;
    QRadioButton *m_dark = nullptr;
    QRadioButton *m_followTheSystem = nullptr;
    QSlider *m_scale = nullptr;
    QLabel *m_scaleSays = nullptr;
    QComboBox *m_howOften = nullptr;
    QPushButton *m_checkNow = nullptr;
    QLabel *m_updateAnswer = nullptr;
    QPushButton *m_deleteAllSettings = nullptr;
    SettingsPage *m_general = nullptr;

    // --- Pictures ---
    QComboBox *m_picturesOpenAt = nullptr;
    QSpinBox *m_theirPercentage = nullptr;
    QCheckBox *m_stepByTheEdges = nullptr;
    QCheckBox *m_loopImages = nullptr;
    QCheckBox *m_theWheelZooms = nullptr;
    QCheckBox *m_rememberTheWindow = nullptr;
    QCheckBox *m_showTheStatusBar = nullptr;
    QCheckBox *m_escapeExits = nullptr;
    QCheckBox *m_keepTheRecent = nullptr;
    QSpinBox *m_howManyRecent = nullptr;
    QPushButton *m_emptyTheRecent = nullptr;
    QLabel *m_recentSays = nullptr;

    // --- Thumbnails ---
    QComboBox *m_folderShape = nullptr;
    QCheckBox *m_showTheDimensions = nullptr;
    QCheckBox *m_namesUnder = nullptr;
    QSpinBox *m_cacheMegabytes = nullptr;
    QPushButton *m_emptyTheCache = nullptr;
    QLabel *m_cacheSays = nullptr;
    ThumbnailCache *m_cache = nullptr;
    QFuture<void> m_cacheWork;

    // --- Slideshow and Keyboard shortcuts ---
    SlideshowPage *m_slideshow = nullptr;
    ShortcutsPage *m_shortcuts = nullptr;

    // --- Videos ---
    TheVideosHere m_found;
    QVBoxLayout *m_playersStandHere = nullptr;
    // The command line and everything that belongs to it, as one block, so
    // that it can be put back at the end of the players once they are here.
    QWidget *m_theLineBlock = nullptr;
    QLabel *m_lookingForPlayers = nullptr;
    QVector<QRadioButton *> m_players;
    QVector<QLabel *> m_marksOnPlayers;
    QRadioButton *m_theAssociatedOne = nullptr;
    QRadioButton *m_custom = nullptr;
    QPushButton *m_browse = nullptr;
    QLabel *m_customSays = nullptr;
    QLineEdit *m_line = nullptr;
    QLabel *m_lineExplained = nullptr;
    QPushButton *m_resetTheLine = nullptr;
    QLabel *m_videosSay = nullptr;

    // What the person has written for each radio button while this window
    // stands open, under the name `whichLineBelongsTo` gives that button
    // (12.7.3.5).
    QHash<QString, QString> m_linesWritten;

    // The button the radio buttons were standing at, so that the line can
    // be kept for it when another is chosen.
    QString m_lineBelongsTo;
    QString m_customProgram;

    // Restore Defaults was pressed on the Videos page, so every line the
    // person ever wrote goes back to what we know (13.7).
    bool m_everyLineBack = false;
    // Restore Defaults was pressed while the looking was still out: the
    // associated player is what the page says, whatever comes back.
    bool m_theDefaultsWereAskedFor = false;

    // --- File types ---
    QVector<QCheckBox *> m_fileTypes;
    QPushButton *m_register = nullptr;
    QLabel *m_registerSays = nullptr;
};
