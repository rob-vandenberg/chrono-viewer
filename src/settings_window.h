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
#include <QVector>

// --- Version ------------------------------------------------------------
// settings_window.h 1.0.12

// --- Version history ----------------------------------------------------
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

class QEvent;
class QCheckBox;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QRadioButton;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QVBoxLayout;
class Settings;
class ThumbnailCache;
class ShortcutsPage;
class SlideshowPage;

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

// **The settings window** (13.1): a window of its own, the pages as a plain
// list down the left, the settings of the chosen page filling the area on
// the right, and OK, Cancel and Restore defaults at the bottom right.
//
// Everything waits for OK, with three exceptions: the theme and the scale,
// which change as they are chosen so that the person sees what they are
// choosing and which Cancel puts back (13.7.2), and the buttons that act at
// once (13.7.1).
class SettingsWindow : public QDialog
{
    Q_OBJECT

public:
    // `theWordsOfActions` is each action's own menu words, by the name a
    // machine reads, for the Keyboard shortcuts page (13.5.5).
    SettingsWindow(Settings &settings,
                   const QHash<QString, QString> &theWordsOfActions,
                   QWidget *parent = nullptr);

    // What was found about the videos on this machine, handed in when the
    // looking is done (13.5.1). Until it arrives the Videos page says it is
    // looking.
    void takeWhatWasFound(const TheVideosHere &found);

    // Which page is being shown, which is the page Restore defaults works
    // on (13.7).
    int thePageShown() const;
    void showThisPage(int which);

    // For the tests and for the window: the pages, by the words in the
    // list down the left.
    QStringList thePages() const;

    // **The words of the actions in the language now in use**, given by the
    // main window when the language changes, so the Keyboard shortcuts page
    // says them again (13.3).
    void takeTheWordsOfActions(const QHash<QString, QString> &theWordsOfActions);

    // **The thumbnail cache**, for the button on the Thumbnails page that
    // says how much it holds and empties it (9.7.5). Measured away from the
    // thread that draws (OR-5).
    void takeTheThumbnailCache(ThumbnailCache *cache);

    ~SettingsWindow() override;

signals:
    // OK was pressed and every page's changes are written: the window reads
    // the settings again and applies them.
    void theSettingsWereChanged();

    // The list of recent pictures was emptied, which happens the moment the
    // button is pressed and Cancel does not undo (13.7.1).
    void theRecentWasEmptied();

protected:
    void done(int result) override;
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;

public slots:
    void accept() override;
    void reject() override;

    // **Restore defaults puts every setting of the page being shown back,
    // and says which page it did** (13.7). It takes effect only when OK is
    // pressed, as every other change here does.
    void restoreTheDefaultsOfThePageShown();

private:
    // **Room for the pages themselves, inside the monitor** (13.1.4),
    // worked out again whenever the program's own size changes or a page
    // grows.
    // It only ever grows, and never touches a size the person left.
    void makeItFit();
    // The room the pages want at the scale in use, at least the first size;
    // the list down the left is given its width on the way.
    QSize theRoomItWants(bool withTheFirstSize = true);
    QSize heldInsideTheMonitor(QSize wanted) const;
    // A change of UI scaling: the window's own size times new over old.
    void scaleWithTheProgram();
    // The size the last change of scale asked for, until it is reached.
    void giveItTheSizeAskedFor();
    // A new language: the person's size kept, wider only where needed.
    void fitTheNewWords();
    void putItBackWhereItWas();
    void widestPercentage();
    void spaceAroundTheScale();
    static void asWideAsItsWidestLine(QComboBox *box);
    QString theStatusBarSaysItsKey() const;
    QPixmap theMarkForAPlayerWeCannotDrive() const;

    QWidget *theGeneralPage();
    QWidget *theVideosPage();
    QWidget *theFileTypesPage();
    QWidget *theThumbnailsPage();
    void showTheThumbnailsPage();
    void writeTheThumbnailsPage();
    void putTheThumbnailsPageBack();
    void measureTheCache();
    void emptyTheCache();
    void sayWhatTheCacheHolds(qint64 bytes, bool known);
    void addThePage(const char *words, QWidget *page);

    // Every word of this window said again in the language just chosen
    // (13.3): the ones that stand still through `SaidAgain`, and the ones
    // with something in them that varies, worked out again here.
    void sayEverythingAgainInTheNewLanguage();
    QString theLineExplainedInWords() const;
    void languageAsChosen();

    void showTheGeneralPage();      // the settings as they stand now
    void writeTheGeneralPage();
    void putTheGeneralPageBack();   // what 13.3 says each one starts as

    void showTheVideosPage();
    void writeTheVideosPage();
    void putTheVideosPageBack();
    void buildThePlayers();
    void showTheLineOfTheChosenPlayer();

    // The field filled for one radio button (12.7.3.5): what this window
    // already holds, then what the settings hold, then the line we know for
    // the program behind it (12.7.3.3). One place, because every button is
    // filled by the same rule.
    void fillTheFieldFor(const QString &whichLine, const VideoPlayer &asWeDriveIt);

    static QString theBrowseIsWanted();
    void keepTheLineOfTheChosenPlayer();
    void chooseCustom();

    // Which player the radio buttons are standing at now.
    PlayerWanted theChosenPlayer() const;

    // What this page knows about the player of that whole path, out of what
    // the looking brought back, so that nothing asks the disk again on the
    // thread that draws (OR-5).
    VideoPlayer thePlayerOfThisProgram(const QString &program) const;

    void themeAsChosen();           // the theme, at once (6.7.5)
    void scaleAsChosen();           // the scale, at once (6.9.4)

    Settings &m_settings;

    QListWidget *m_pages = nullptr;
    QStackedWidget *m_pageShown = nullptr;

    // The pages themselves, not the things they scroll in: only they know
    // how much room their settings want (13.1.4).
    QVector<QWidget *> m_thePagesThemselves;
    QVector<QLabel *> m_marksOnPlayers;
    QPushButton *m_restoreDefaults = nullptr;

    // What the window has just done, at the bottom left: which page
    // Restore defaults put back (13.7), and what a button that acted at
    // once did (13.7.1).
    QLabel *m_says = nullptr;

    // --- The General page ---
    QRadioButton *m_light = nullptr;
    QRadioButton *m_dark = nullptr;
    QRadioButton *m_followTheSystem = nullptr;
    QSlider *m_scale = nullptr;
    QLabel *m_scaleSays = nullptr;
    // The row of the slider, for the half line of space around it (6.9.1).
    QHBoxLayout *m_scaleRow = nullptr;
    QComboBox *m_language = nullptr;
    QComboBox *m_howOften = nullptr;
    QComboBox *m_picturesOpenAt = nullptr;
    QSpinBox *m_theirPercentage = nullptr;
    QCheckBox *m_stepByTheEdges = nullptr;
    QCheckBox *m_rememberTheWindow = nullptr;
    QCheckBox *m_showTheStatusBar = nullptr;
    QCheckBox *m_keepTheRecent = nullptr;
    QLabel *m_recentSaysTheRest = nullptr;
    QPushButton *m_emptyTheRecent = nullptr;
    QCheckBox *m_theWheelZooms = nullptr;

    // --- The Videos page ---
    QVBoxLayout *m_playersStandHere = nullptr;
    // The command line and everything that belongs to it, as one block, so
    // that it can be put back at the end of the players once they are here.
    QWidget *m_theLineBlock = nullptr;
    QLabel *m_lookingForPlayers = nullptr;
    QVector<QRadioButton *> m_players;
    QRadioButton *m_theAssociatedOne = nullptr;
    QRadioButton *m_custom = nullptr;
    QPushButton *m_browse = nullptr;
    QLabel *m_customSays = nullptr;
    QLineEdit *m_line = nullptr;
    QLabel *m_lineExplained = nullptr;
    QPushButton *m_resetTheLine = nullptr;

    // What the person has written for each radio button while this window
    // stands open, under the name `whichLineBelongsTo` gives that button
    // (12.7.3.5). Nothing of it is written until OK.
    QHash<QString, QString> m_linesWritten;

    // The button the radio buttons were standing at, so that the line can
    // be kept for it when another is chosen.
    QString m_lineBelongsTo;
    QString m_customProgram;

    // Restore defaults was pressed on the Videos page, so every line the
    // person ever wrote goes back to what we know when OK is pressed
    // (13.7).
    bool m_everyLineBack = false;

    // Restore defaults was pressed on the Videos page, so the associated
    // player is what this page says — even where the looking for players
    // had not come back yet and there were no buttons to tick (13.7).
    bool m_theDefaultsWereAskedFor = false;

    // Whether the room has been worked out once already, after which the
    // window is only ever given more of it and never less (13.1.4, G-2).
    bool m_itHasBeenFittedOnce = false;
    bool m_itWasPutBack = false;
    QCheckBox *m_loopImages = nullptr;
    QCheckBox *m_escapeExits = nullptr;
    QSpinBox *m_howManyRecent = nullptr;

    TheVideosHere m_found;

    // --- The Thumbnails page (13.4) ---
    QComboBox *m_folderShape = nullptr;
    QCheckBox *m_showTheDimensions = nullptr;
    QCheckBox *m_namesUnder = nullptr;
    QSpinBox *m_cacheMegabytes = nullptr;
    QPushButton *m_emptyTheCache = nullptr;
    ThumbnailCache *m_cache = nullptr;
    QFuture<void> m_cacheWork;

    // --- The Keyboard shortcuts page ---
    ShortcutsPage *m_shortcuts = nullptr;
    SlideshowPage *m_slideshow = nullptr;

    // --- The File types page ---
    QVector<QCheckBox *> m_fileTypes;
    QPushButton *m_register = nullptr;
    QLabel *m_registerSays = nullptr;

    // **What the theme and the scale were when this window opened**, so
    // that Cancel puts them back (13.7.2).
    Theme m_themeWhenOpened = Theme::FollowTheSystem;
    int m_scaleWhenOpened = 100;
    // **The scale the window's present size was drawn at**, so that a
    // change of scale multiplies that size by new over old (13.1.4).
    int m_scaleDrawnAt = 100;
    // **The person's own size, as it would be at 100%**, which every change
    // of scale is worked out from; and whether the window is giving itself
    // a size this moment, which is therefore not theirs.
    QSizeF m_theirSizeAtAHundred;
    bool m_itIsSizingItself = false;
    QSize m_sizeAskedFor;
    // **A size the person gave the window at the scale it is drawn at**,
    // not yet taken into their size; never one the window gave itself, nor
    // one Qt gave it between two scales.
    QSize m_sizeAtTheScaleDrawn;
    QString m_languageWhenOpened;
};
