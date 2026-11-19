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

#include "save_turn.h"
#include "video_start.h"
#include "folder.h"
#include "folder_shape.h"
#include "folder_lister.h"
#include "image_loader.h"
#include "settings_window.h"
#include "sheet_lookup.h"
#include "video_mark.h"
#include "shortcuts.h"
#include "slideshow_settings.h"
#include "start_request.h"

#include <QDateTime>
#include <QDialog>
#include <QFuture>
#include <QHash>
#include <QSet>
#include <QMainWindow>
#include <QPointF>
#include <QRect>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// main_window.h 1.0.27

// --- Version history ----------------------------------------------------
// v1.0.27: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.26: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.25: The strip under the picture (9.10)
// v1.0.24: The folder view, the thumbnail cache and the fifth order (chapter 9)
// v1.0.23: Every word of the window is said again the moment another language is chosen
// v1.0.22: Sub-folders only for the folder chosen in Open folder with its tick
// v1.0.21: The busy mark and the busy pointer while a video player starts
// v1.0.20: The play button stands on the status bar over a place the row keeps for it
// v1.0.19: Save the rotation
// v1.0.18: Edit > Preferences…
// v1.0.17: The marks are measured again when the program's size changes, and never hang off the window
// v1.0.16: Play video, the block read as every picture opens, and the mark that says there is one
// v1.0.15: Qt's own pickers, Loop images, the number of recent, and F1 opening About
// v1.0.14: The settings window, the keys the person set, the scale and the update check
// v1.0.13: The double-click that starts the video at a thumbnail's moment (chapter 12)
// v1.0.12: Full screen, the line over the picture, and the title and status bar of 6.2 and 6.3
// v1.0.11: No odd situations handled, and the paths, the reasons and the writes
// v1.0.10: The menu bar, Recent, the clipboard and the file manager
// v1.0.9: The status bar in full, and Ctrl+I
// v1.0.8: The zoom keys are answered where the event itself says if it is a repeat
// v1.0.7: A repeat is asked of the key event; the reading message goes when the picture comes
// v1.0.6: The keys of the view: zoom, pan, turning, and the zoom in the status bar
// v1.0.5: A size is believed only once the window is still an ordinary one
// v1.0.4: A listing still on its way cannot take over the folder being browsed
// v1.0.3: A folder that has gone, and no count where there is no number
// v1.0.2: The folder, going through it, opening and dropping, reading ahead
// v1.0.1: Words a person can actually understand, and the count of 5.3 in one sentence
// v1.0.0: Initial release

class FolderView;
class ImageView;
class KeepAwake;
class Slideshow;
class SlideshowTexts;
class TransitionLayer;
class MessageLine;
class PixelSizes;
class ThumbnailCache;
class ThumbnailMaker;
class ThumbnailStrip;
class UpdateCheck;
class QAction;
class QMenu;
class QLabel;
class QPushButton;
class WordsThatFit;
class QTimer;
class Settings;

// The one window (5.6): the picture area, the five menus of 6.5 and the
// right-click menu of chapter 11, the status bar of 6.3 with the place where
// messages appear (6.3.5), full screen (chapter 10) with the line of text
// over the picture (10.3.1), the theme of 6.7, the folder view of chapter 9
// and the strip under the picture (9.10).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Settings &settings, QWidget *parent = nullptr);
    ~MainWindow() override;

    // What the program was started with (5.1 to 5.5).
    void openFromStart(const StartRequest &request);

    // What a second start handed over (5.6.2.1).
    void takeHandOver(const StartRequest &request);

    // Un-minimised, raised, and given the keyboard (5.6.2.2).
    void raiseAndActivate();

    // Said for eight seconds (14.1.1), as plain text and cut (14.10). A new
    // message replaces the one before it. Where it is said is one decision
    // and is made here: the status bar while it is on the screen, and the
    // line over the picture whenever it is not — in full screen, and
    // equally in a window whose status bar the person turned off (10.3.1).
    void say(const QString &message);

    // **A message that offers a page to open** (16.8.5): a newer version
    // was found. It stands where every other message stands, and where it
    // is said is the same question (10.3.1) — but it waits there until the
    // person does something else instead of going after eight seconds, and
    // a click on it opens that release's page.
    void sayAndOffer(const QString &words);

    // **What the one offered line does when it is clicked**: it offers the
    // release page of a newer version (16.8.5), or — where the browser
    // would not open — the copying of that page's address, which 16.8.5.2
    // asks for and which only the person may do to their own clipboard.
    enum class WhatTheOfferDoes
    {
        OpenThePage,
        CopyTheAddress
    };

    void theOfferWasTaken();
    void openTheReleasePage();
    void copyTheAddressOfThePage();

    // Full screen (chapter 10): F11 and a double-click that no thumbnail
    // claimed enter and leave it; Escape leaves it (10.1, 10.1.1). Leaving
    // puts the window back exactly where and how it was (10.5), and full
    // screen is never remembered (10.5.1).
    void toggleFullScreen();
    void leaveFullScreen();
    bool inFullScreen() const;

    // The line over the picture, for the tests and for the window itself.
    const MessageLine *theLineOverThePicture() const;

    // One picture, by its whole path (5.1). This is what the Open dialog's
    // answer goes to, so the tests reach it without a dialog.
    void openThisPicture(const QString &given);

    // One folder: its first picture in the order being used (5.2).
    // `withWhatIsBelow` only from Open folder, with its tick (8.1.1); every
    // other way a folder is opened reads that folder alone.
    void openThisFolder(const QString &given, bool withWhatIsBelow = false);

    // What was dropped on the window: the first picture among them, and how
    // many were left (5.7).
    void openTheseDropped(const QStringList &given);

    // Going through the folder (8.5). Each does nothing, and says why, when
    // there is nowhere to go or the folder has not been read yet.
    void goNext();
    void goPrevious();
    void goFirst();
    void goLast();
    void goOnBy(int howMany);
    void goToNumber(int number);

    // The view (chapter 7).
    void resetTheView();
    void actualSize();
    void fitToWindow();
    void turnRight();
    void turnLeft();

    // **Save the rotation** (7.12): the picture on the screen written turned
    // into its file, away from this thread (OR-5). Greyed while the picture
    // is not turned or is of a kind that cannot be written (7.12.1).
    void saveTheRotation();
    void startSavingTheTurn(const QString &path, int quarterTurns, WhenNotWhole whenNotWhole);
    void theTurnWasSaved(const QString &path, int quarterTurns, const SaveTurnAnswer &answer);
    void sayWhetherTheTurnCanBeSaved();
    void panLeft();
    void panRight();
    void panUp();
    void panDown();

    // The entries of 6.5.9 and the Help menu.
    void showInTheFileManager();
    void copyThePicture();
    void copyThePath();
    void rememberThisPicture(const QString &path);
    void forgetThisPicture(const QString &path);
    void rebuildTheRecentMenu();
    void clearTheRecent();
    void aboutThisProgram();

    // **The settings window** (chapter 13), opened with Ctrl+Shift+P, from
    // Edit > Preferences… and from the right-click menu. One at a time, and
    // the window it stands over goes on drawing pictures.
    void openTheSettings();

    // Everything the settings say is read again and put in use: what the
    // person pressed OK on (13.1.3). The theme and the scale are already in
    // use by then, because they did not wait for OK (13.7.2).
    void applyTheSettingsAgain();

    // Quit, and the two keys that go ten pictures on and back, as actions of
    // their own so that their keys are the person's like every other
    // (11.1).
    void closeThisWindow();
    void tenPicturesOn();
    void tenPicturesBack();

    // **Checking whether there is a newer version** (16.8). The hourly look
    // asks when the time has come; the About box's button asks at once,
    // whatever the setting says, because the person is asking (16.8.5.1).
    void checkForANewerVersion(bool thePersonAsked);
    void lookAtTheClock();
    void onTheCheckAnswered(bool couldBeReached, const QString &theNewest);

    // What the About box shows, apart from the icon (16.5), and the list of
    // formats under it (4.1.0.5).
    QString theAboutText() const;
    QString theFormatsThisCopyCanOpen() const;
    void showTheKeys();

    // The table of chapter 11 as the F1 box shows it, built from the
    // program's own actions so that it can never disagree with them (11.1).
    void sortBy(FolderSort sort);
    void sortTheOtherWay(SortDirection direction);

    // **The folder view** (chapter 9): Shift+T opens and closes it, and
    // Escape, Enter and a double-click on a picture close it (9.1,
    // 9.4.2). It fills the window in place of the picture.
    void showOrHideTheFolderView();
    void openTheFolderView();
    void closeTheFolderView();
    bool theFolderViewIsOpen() const;
    FolderView *theFolderView() const;

    // **Which of the four views it shows** (9.0.1): from the View menu,
    // which opens the folder view while a picture is on the screen
    // (9.0.3.1), and one step at a time with Ctrl+wheel.
    void chooseTheShape(FolderShape shape);
    void stepTheShape(bool towardsLarger);

    // A picture opened from the folder view, which closes it (9.4.2).
    void openFromTheFolderView(const QString &path);

    // **The strip under the picture** (9.10): T and View > Thumbnail strip
    // turn it on and off, and whether it shows is remembered (9.10.2). It is
    // not shown while the folder view is open (9.10.2.3).
    void showOrHideTheStrip();
    bool theStripIsShown() const;
    ThumbnailStrip *theStrip() const;

    // A single click on the strip opens that picture (9.10.3).
    void openFromTheStrip(const QString &path);

    // **A click on a heading of Details** (9.0.2): sorts by it, and the
    // same heading again turns the order round.
    void sortAskedInDetails(FolderSort sort);

    // **The Dimensions column on or off** (9.0.4), from the settings.
    void showTheDimensions(bool showing);

    // The thumbnails kept on disk (9.7), for the settings window's button.
    ThumbnailCache *theThumbnailCache() const;

    // For the tests, and for the window itself.
    const Folder &folder() const;
    const ImageView *view() const;

    // Whether the reader is already holding this picture, so that moving to
    // it would be instant (8.6, 15.3).
    bool readerHolds(const QString &path) const;

    // What the status bar is saying now, and the zoom it shows (6.3.4).
    // The status bar is hidden and shown with Ctrl+I, and whether it is
    // shown is remembered always (6.4).
    void showOrHideTheStatusBar();

    // **Play the video this picture carries, from its beginning** (12.11):
    // the key of chapter 11, and a click on the mark. On a picture that
    // carries nothing it does nothing and says nothing.
    void playTheVideo();

    // **The slideshow** (10.7): Space starts it, and while it is on pauses
    // and resumes it; in Thumbnails view it opens the picture selected there
    // and starts from it (10.7.1). Escape stops it (10.7.3).
    void startOrPauseTheSlideshow();
    void stopTheSlideshow();
    bool theSlideshowIsOn() const;
    bool theSlideshowIsPaused() const;

    // For the tests: the clock, which a test can make run out without
    // waiting (OR-11), the texts and the transition over the picture, and
    // whether the screen is being kept awake (10.7.6).
    Slideshow *theSlideshow() const;
    const SlideshowTexts *theSlideshowTexts() const;
    const TransitionLayer *theTransition() const;
    bool theScreenIsKeptAwake() const;

    QString messageNow() const;
    QString zoomNow() const;

    // Whether a picture is being read at this moment, which is what the busy
    // mark of 7.7 says.
    bool somethingIsBeingRead() const;

    // **A video player is starting** (12.11.4): the busy mark and the busy
    // pointer are up for it.
    bool aVideoIsStarting() const;

protected:
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    // **A language chosen takes effect at once** (13.3): every word of this
    // window is said again in it.
    void sayEverythingAgainInTheNewLanguage();
    void sayTheZoomEntries();
    QHash<QString, QString> theWordsOfTheActions() const;

protected:
    void closeEvent(QCloseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    // Slots so that a test can drive them without starting a player
    // (OR-11); nothing outside this window calls them.
    void showThatTheVideoIsStarting();
    void stopShowingThatTheVideoIsStarting();
    void onTheVideoWasAskedFor(quint64 request,
                               int result,
                               const QString &video,
                               const QString &reason);

private:
    void makeTheActions();
    void makeTheMenus();

    // **While the folder view is open only the keys of 9.4.5 act**: every
    // other action is dead until it closes. Called wherever the actions are
    // made live or greyed, so that nothing makes them live again under it.
    void applyWhatTheFolderViewAllows();

    // The folder being browsed has changed, or its order has: the folder
    // view shows it as it is now, and the sizes in pixels are asked for.
    void theFolderChanged();

    // **The strip shows when the person wants it and the folder view is not
    // open** (9.10.2.3), and is given the folder the moment it appears.
    void putTheStripWhereItBelongs();

    // **In a window the strip takes its own room** under the picture, and
    // the picture has that much less (9.10.2.1); **in full screen it lies
    // over the bottom of the picture**, and the bands and the line of text
    // stop above it (9.10.2.2, 7.11.3.2).
    void placeThePictureAndTheStrip();

    // **The sizes in pixels, read only while the Dimensions column is on**
    // (9.0.4), and what is done when more of them are known.
    void readTheSizesIfTheyAreWanted();
    void moreSizesAreKnown();
    void everySizeIsKnown();
    void sortByDimensionsWhenTheSizesAreIn();
    QHash<QString, qint64> thePixelsKnown() const;
    QHash<QString, QSize> theSizesKnown() const;

    // The sort order of the whole program, in the one place that changes
    // it, so that the menu, the headings and the folder all agree.
    void putTheOrderInUse(FolderSort sort, SortDirection direction);

    // **Play video in the folder view** plays the video of the picture
    // selected there (9.4.2), which is not the picture behind it.
    void playTheVideoOfTheSelected();
    void onTheSelectedSheetAnswered(quint64 request,
                                    const QString &path,
                                    const SheetData &data,
                                    int transformation,
                                    const QSize &storedSize);

    // **Measured once, just after the window is on the screen** (9.7.2).
    void trimTheThumbnailCacheOnce();
    void makeTheRightClickMenu();
    QAction *anAction(QLatin1String which) const;

    // The key a given action answers to, as this machine writes it, and the
    // one line that tells a person to open something first. Both are built
    // from the actions, so that a key is never written into a sentence by
    // hand (6.5.6).
    // What the program calls itself in a title: the name with the version
    // after it (6.2).
    static QString theProgramAndItsVersion();

    QString theKeyFor(QLatin1String which) const;
    QString openAPictureFirst() const;

    // True, and says so, when there is nothing on the screen for an action
    // to work on (6.5.8). A picture on its way in is its own answer, so
    // nothing tells the person to open one while one is opening. The first
    // asks the view; the second is for the entries of 6.5.9, which ask about
    // the path rather than the picture.
    bool thereIsNoPictureToWorkOn();
    bool thereIsNothingToWorkOn(bool nothingToWorkOn);
    void act(const StartRequest &request);
    void showPicture(const QString &path);
    void goTo(const QString &path);
    void updateTitle();
    void updateTheStatusBar();

    // The busy mark of 7.7, which stands in the status bar while it is
    // there and in the line over the picture while it is not (10.3.1).
    void showTheBusyMark(bool being);

    // Nothing is being said any more, wherever it was being said.
    void stopSaying();

    // **Whatever is being said follows the place it is said in.** The
    // status bar and the line over the picture take turns (10.3.1), and a
    // message must not be lost because the place it stood in has gone:
    // entering or leaving full screen, and Ctrl+I, all move it. What has to
    // travel is the words, whether they are the "being read" message of 7.7
    // — which something else is waiting to take away again — and whether a
    // picture is being read at all.
    struct WhatIsBeingSaid
    {
        QString words;
        bool theReadingMessage = false;
        bool somethingIsBeingRead = false;

        // Whether these words are the message that offers a page to open
        // (16.8.5), which goes on offering it wherever it is moved to.
        bool offeringThePage = false;
    };

    WhatIsBeingSaid whatIsBeingSaid() const;
    void sayItAgain(const WhatIsBeingSaid &saying);

    // **The window is the authority on whether it is full screen, not
    // us.** A desktop can take a window out of full screen without asking
    // — its own shortcut, or anything that resizes the window — and a
    // program that kept its own idea of it would then show an ordinary
    // window with no menu bar and no status bar in it. So everything that
    // goes with full screen is applied from the window's real state,
    // wherever that state was changed (10.3).
    void followTheWindowIntoOrOutOfFullScreen();

    // **Whether the window was maximised while it was not full screen**,
    // kept up to date as it changes rather than written down at the moment
    // F11 is pressed: full screen can be entered by the desktop as well,
    // and then there is no such moment. Where the ordinary window stood is
    // not kept twice: `m_normalGeometry` is already that, and full screen
    // leaves it alone (6.6).
    void noteWhatTheWindowIsWhileItIsOrdinary();

    // What full screen is showing now, which is what the line above is
    // compared against.
    bool m_showingFullScreen = false;

    // A save of a turn is under way; and what the person answered about a
    // JPEG that cannot be turned exactly, which holds for this run (7.12.6.1).
    bool m_savingTheTurn = false;
    // The picture just saved turned, until it has been read again: the old,
    // turned one is still on the screen meanwhile and must not be saved twice.
    QString m_waitingForTheSavedPicture;
    WhenNotWhole m_whenNotWhole = WhenNotWhole::Ask;

    // Where a message goes now, which is the one question `say` answers.
    bool theStatusBarIsOnTheScreen() const;
    void applyRememberedGeometry();
    void rememberGeometry();
    void stopSayingItIsBeingRead();
    void stopShowingItUnlessThePlayerIsComing();

    // **Every listing says whether it goes below the folder** (8.1.1): only
    // a folder chosen in Open folder with its tick does, and a re-read of a
    // folder keeps the answer it was opened with.
    void listThisFolder(const QString &folder, bool withWhatIsBelow);
    void noteTheGeometry();
    void onLoaded(const QString &path, const QImage &image);
    void onFailed(const QString &path, LoadFailure failure, const QString &reason);
    void onListed(const QString &folder,
                  const QList<FolderEntry> &entries,
                  bool theFolderIsThere);
    void watchThisFolder(const QString &folder);
    void listAgainSoon();
    void readAroundTheOneShown();

    // The slideshow's own steps (10.7): starting it from the picture on the
    // screen, the next picture when the time is up, and the texts over the
    // picture, with the details read away from this thread (4.2).
    void startTheSlideshowHere();
    void theSlideshowTimeIsUp();
    void showTheSlideshowTexts();
    void askForTheDetailsOf(const QString &path);
    void placeTheSlideshowLayers();
    void tellTheViewWhereOneCanGo();
    void updateWhatCanBeDone();
    void letEveryKeyWorkAgain();
    void askForAPicture();
    void askForAFolder();
    void askForANumber();
    // Writes the settings and, if that fails, asks the person what to do
    // (14.7). False only when they said Cancel while the window was closing,
    // which means the close never happened.
    bool theSettingsAreWritten(bool whileClosing);

    bool theFolderIsNotReadYet();

    // **The double-click of chapter 12.** It does nothing at the instant it
    // is made: the block behind the picture is read away from this thread,
    // and the video, or the full-screen toggle, happens the moment the
    // answer is there (12.3.1.1). A hit on a thumbnail starts the video at
    // that thumbnail's moment; anything else enters or leaves full screen,
    // exactly as on any other picture (12.2).
    void onDoubleClicked(const QPointF &inThePicture);

    // Looks for the block behind the picture on the screen, away from this
    // thread, so that the mark can say whether there is a video.
    void lookForTheVideoBehindThisPicture();

    // Puts the mark where it belongs: in the status bar while that is on
    // the screen, and over the picture while it is not (10.3.1).
    void showOrHideTheVideoMark();
    void putTheMarkInTheBarInItsPlace();
    void putTheMarkOverThePictureInItsPlace();
    void lookAgainIfTheMarkIsForAnotherPicture();

    // Who is waiting for the answer to a reading, beside the mark, which
    // always is.
    enum class WhoIsWaiting { TheMarkAlone, ThePlay, TheDoubleClick };

    // Asks for the block behind the picture on the screen and says which
    // request that is: the one place that asks at all. Whoever is waiting
    // is written down before the asking, because a kept answer comes back
    // inside the ask itself.
    quint64 askForTheBlockBehindIt(WhoIsWaiting who);

    // Lets go of a Play video that is waiting for an answer, because the
    // person has since asked for something else.
    void letGoOfAWaitingPlay();

    // Starts a video with the player and the line of words the settings
    // name, in the one place that does it.
    void startThisVideo(const QString &video, double seconds, quint64 request, const QString &sheet);
    void onTheSheetAnswered(quint64 request,
                            const QString &path,
                            const SheetData &data,
                            int transformation,
                            const QSize &storedSize);
    // What could not be done, said plainly, with what to do about it
    // (12.8), and how a kind of video is named to a person in all of them.
    static QString theKindOfVideo(const QString &video);
    void sayItCannotBeDone(const QString &what, const QString &andThen);


    // Where the folder ends, and the folder that holds nothing at all: the
    // one place those words are written (8.5.4).
    void sayWhereTheFolderEnds(bool back);

    // The person has asked for something else, so whatever folder was being
    // waited for is forgotten and the folder being browsed is the one we ask
    // about again. Without this, a listing still on its way would arrive and
    // quietly make its folder the one being browsed, under a picture from
    // another folder.
    void theFolderWeAreInIsTheOneWeAskAbout();
    void tryTheNextDropped();
    PictureWanted wantedFor(const QString &path) const;

    Settings &m_settings;

    // **What every action answers to now**: the table of chapter 11 with
    // what the person has set laid over it (11.1). Read when the actions
    // are made and again when the settings window writes new keys, and it
    // is the one place the window's own key handler asks (11.1.4).
    TheKeysNow m_keys;

    ImageView *m_view = nullptr;
    WordsThatFit *m_path = nullptr;

    // `12 of 318`, in the middle of the status bar (6.3).
    QLabel *m_count = nullptr;
    QLabel *m_pixels = nullptr;
    QLabel *m_onDisk = nullptr;
    QLabel *m_zoom = nullptr;
    VideoMark *m_markInTheBar = nullptr;
    QWidget *m_markInTheBarPlace = nullptr; // the empty room the row keeps for it
    VideoMark *m_markOverThePicture = nullptr;
    WordsThatFit *m_message = nullptr;

    // The picture's details stand at the right of the status bar, and a
    // message takes their place for its eight seconds (6.3, 14.1.1).
    QWidget *m_details = nullptr;

    // The line of text over the picture, where everything is said whenever
    // the status bar is not on the screen (10.3.1).
    MessageLine *m_line = nullptr;
    QTimer *m_messageTimer = nullptr;

    // **While a video player is starting** (12.11.4): from the moment a video
    // is handed to it until this window loses the focus to it, the start
    // fails or is dropped, or ten seconds have gone by. A player is another
    // program and nothing says when its window appears; taking the focus is
    // the sign it gives on both systems.
    QTimer *m_theVideoIsStarting = nullptr;
    bool m_thePlayerWasStarted = false;   // its answer came back as started
    bool m_theBusyPointerIsUp = false;

    // Whether the folder asked for, and the folder being browsed, were
    // opened with everything below them (8.1.1).
    bool m_askingWithWhatIsBelow = false;
    bool m_browsingWithWhatIsBelow = false;

    // **A picture opened by hand** — a drop, Open picture, Recent, the
    // command line — reads its own folder alone when it arrives, even where
    // the folder being browsed went below itself and already holds it
    // (8.1.1). Moving through the listing keeps the listing.
    QString m_openedByHand;
    QMenu *m_recent = nullptr;
    QMenu *m_rightClick = nullptr;

    // The two zoom entries show their key without owning it (D-007), so
    // they are not in the table of actions and are held here to be greyed
    // with the rest (6.5.8).
    QAction *m_zoomIn = nullptr;
    QAction *m_zoomOut = nullptr;
    QHash<QString, QAction *> m_actions;

    // The last ten pictures of File > Recent, kept here while the program
    // runs and written when the window closes (6.5.9.2).
    QStringList m_recentPictures;
    ImageLoader m_loader;
    FolderLister m_lister;
    Folder m_folder;
    QTimer *m_listAgain = nullptr;

    // The sheet behind the picture, read only on a double-click (12.3.1),
    // and the starting of the video (12.7), both away from this thread.
    SheetLookup m_sheet;
    VideoStart m_video;

    // **What a double-click belongs to.** An answer that arrives after the
    // person has moved to another picture, or into or out of full screen,
    // is dropped and nothing happens at all (12.3.1.2).
    quint64 m_doubleClicks = 0;

    // **The block behind the picture on the screen**, looked for as the
    // picture opens so that the mark can be shown (12.3.1.3). It is the
    // same reading the double-click uses, on the same thread, and its
    // answer is kept, so a double-click after it reads nothing at all.
    quint64 m_theMarkWaitedFor = 0;
    QString m_theMarkIsFor;

    // **The reading now in flight**, and the picture it is of, in one place.
    // One reading happens at a time (12.3.1.1), and the mark, Play video
    // and the double-click all wait on whichever one it is — whoever
    // started it. Nothing else may work out which that is, which was the
    // cause of three faults in a row.
    quint64 m_theReadingInFlight = 0;
    QString m_theReadingIsOf;

    // **The file as it was when the mark was asked for**, so that a picture
    // written again under the same name — a turn saved, a file replaced —
    // is asked about again rather than keeping a mark that is no longer
    // true (12.3.2).
    qint64 m_theMarkIsForSize = -1;
    QDateTime m_theMarkIsForChanged;

    bool m_thisPictureCarriesAVideo = false;

    // **What was asked for while a reading of another picture was in
    // flight.** One reading happens at a time (12.3.1.1), so a key or a
    // click in that moment is remembered and acted on when the reading of
    // the picture on the screen answers — never dropped, which would leave
    // the person pressing a key that did nothing.
    bool m_playWhenWeKnow = false;
    QString m_playWhenWeKnowFor;
    bool m_theDoubleClickWhenWeKnow = false;

    // What a Play video asked for and is waiting for an answer to.
    quint64 m_thePlayWaitedFor = 0;
    quint64 m_theDoubleClickWaitedFor = 0;
    QPointF m_doubleClickedAt;
    QString m_doubleClickedOn;
    bool m_doubleClickedInFullScreen = false;

    QString m_pictureOnScreen;
    QRect m_normalGeometry;

    // Whether the window was maximised before it went full screen, so that
    // leaving puts it back exactly how it was (10.5) and a program closed
    // in full screen comes back as the ordinary window it was (10.5.1).
    // Where it stood is `m_normalGeometry`, which full screen never
    // touches, so it is not kept twice.
    bool m_maximisedBeforeFullScreen = false;

    QTimer *m_believeTheGeometry = nullptr;

    // While a large picture is still being decoded, a small busy mark stands
    // in the status bar, and after half a second the status bar says which
    // file is being read (7.7). That message goes the moment the picture is
    // there: it would otherwise stand for its eight seconds and say a
    // picture is being read that the person is already looking at.
    QLabel *m_busy = nullptr;

    // **The place the busy mark stands in, whose width is measured** (7.7):
    // it is measured again whenever the program's own size changes, because
    // a mark measured at one scale leaves the details sliding sideways at
    // another (6.9.4).
    QWidget *m_busyPlace = nullptr;
    QTimer *m_sayWhatIsBeingRead = nullptr;
    QString m_beingRead;
    bool m_theReadingMessageIsShown = false;
    QRect m_geometryNotBelievedYet;
    int m_othersLeft = 0;

    // The folder the lister was asked for. A listing for any other folder is
    // one we have left, and is thrown away.
    QString m_folderAskedFor;

    // While a folder has been asked for and its listing has not arrived, the
    // first picture of it is what we are waiting to show (5.2).
    QString m_waitingForFirstOf;

    // What was dropped and has not been tried yet (5.7).
    QStringList m_droppedLeft;
    int m_droppedInAll = 0;

    // **The settings window, one at a time** (13.1). It stands over this
    // window and shuts nothing out: the pictures go on being shown behind
    // it.
    SettingsWindow *m_settingsWindow = nullptr;

    // The About box, which is not a message box: it holds a button that
    // asks whether there is a newer version and answers in the box itself,
    // and it shuts out nothing else while it waits (16.8.5.1).
    QDialog *m_aboutBox = nullptr;
    QLabel *m_aboutSays = nullptr;
    QPushButton *m_checkNow = nullptr;

    // Checking whether there is a newer version (16.8).
    UpdateCheck *m_update = nullptr;
    QTimer *m_lookAtTheClock = nullptr;

    // Whether the check in flight is the one the person asked for in the
    // About box: that one answers, and the one the program made by itself
    // says nothing at all when it fails (16.8.6).
    bool m_thePersonAskedForTheCheck = false;

    // **The first start of all on this machine**, which asks nothing by
    // itself (16.8.2.1).
    bool m_theFirstStartEver = false;

    // When the last check got an answer, as this run saw it. The settings
    // hold it too; this is what the program goes by when they cannot be
    // written (16.8.2.4).
    QDateTime m_lastAnsweredHere;

    // The release page of the version that was found, which the line of
    // 16.8.5 offers to open. Built by us, never taken out of the answer
    // (16.8.4.5).
    QString m_theReleasePage;

    // The words of that offer, so that a message moved from the status bar
    // to the line over the picture, or back, goes on offering the page
    // (10.3.1).
    QString m_theOffer;
    WhatTheOfferDoes m_whatTheOfferDoes = WhatTheOfferDoes::OpenThePage;

    QPushButton *m_openThePage = nullptr;

    // --- The slideshow (10.7) ---
    Slideshow *m_slideshow = nullptr;
    KeepAwake *m_keepAwake = nullptr;
    TransitionLayer *m_transition = nullptr;
    SlideshowTexts *m_slideshowTexts = nullptr;
    SlideshowSettings m_slideshowSettings;

    // Whether the slideshow itself went full screen, and leaves it again
    // when it stops (10.7.6); and whether the picture now on its way was
    // asked for by the slideshow, which is the one change a transition
    // belongs to (10.7.7).
    bool m_theSlideshowWentFullScreen = false;
    bool m_theSlideshowAskedForIt = false;

    // The details already read, as their line, and the one being read now.
    QHash<QString, QString> m_detailsRead;
    QSet<QString> m_detailsBeingRead;

    // --- The folder view (chapter 9) ---
    ThumbnailCache *m_thumbnailCache = nullptr;
    ThumbnailMaker *m_thumbnailMaker = nullptr;
    FolderView *m_folderView = nullptr;

    // **The strip, with threads of its own** (9.10.6): its thumbnails come
    // from the same cache as the folder view's, but it asks its own maker,
    // so that neither ever empties the other's queue. The two never work at
    // once, since the strip is hidden while the folder view is open.
    ThumbnailMaker *m_stripMaker = nullptr;
    ThumbnailStrip *m_strip = nullptr;
    bool m_theStripIsWanted = false;

    // The picture and the strip under it, together the window's central
    // place (6.1).
    QWidget *m_pictureArea = nullptr;
    PixelSizes *m_pixelSizes = nullptr;

    // The video of the picture selected in the folder view is read from its
    // own sheet, apart from the picture on the screen (9.4.2).
    SheetLookup m_sheetOfTheSelected;
    quint64 m_selectedPlays = 0;

    // **Sorting by dimensions waits until every size is known** (9.0.4.1):
    // the direction it will sort in, while it waits.
    bool m_waitingToSortByDimensions = false;
    SortDirection m_dimensionsWillSort = SortDirection::Ascending;

    // The cache is measured once a run (9.7.2), away from this thread, and
    // waited for before the cache goes.
    bool m_theCacheWasMeasured = false;
    QFuture<void> m_trimming;
};
