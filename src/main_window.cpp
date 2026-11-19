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

#include "main_window.h"

#include "said_again.h"

#include "program_scale.h"
#include "settings_window.h"
#include "shortcuts.h"
#include "update_check.h"
#include "words_that_fit.h"

#include <QDesktopServices>
#include <QPushButton>
#include <QFutureWatcher>
#include <QUrl>
#include <QtConcurrent>

#include <functional>
#include <limits>

#include "display_text.h"
#include "folder_view.h"
#include "thumbnail_strip.h"
#include "image_view.h"
#include "pixel_sizes.h"
#include "thumbnail_cache.h"
#include "thumbnail_maker.h"
#include "message_line.h"
#include "settings.h"
#include "picture_details.h"
#include "slideshow.h"
#include "slideshow_layers.h"
#include "theme.h"
#include "window_geometry.h"

#include <utility>

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QShowEvent>
#include <QContextMenuEvent>
#include <QCursor>
#include <QDir>
#include <QRandomGenerator>
#include <QDragEnterEvent>
#include <QEvent>
#include <QDropEvent>
#include "file_pickers.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QImageReader>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QPainter>
#include <QProcess>
#include <QResizeEvent>
#include <QScreen>
#include <QStatusBar>
#include <QStyleHints>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QWindow>

// --- Version ------------------------------------------------------------
// main_window.cpp 1.0.40

// --- Version history ----------------------------------------------------
// v1.0.40: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.39: The picture holds the keyboard focus, so the menu bar never keeps Escape
// v1.0.38: The slideshow's background color and its four fit modes
// v1.0.37: Paused, a pause mark stands over the picture, and no words are said
// v1.0.36: Space in Thumbnails with nothing selected starts at the first picture
// v1.0.35: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.34: Plus and Minus step through the four views in Thumbnails
// v1.0.33: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.32: The strip under the picture (9.10)
// v1.0.31: The folder view, the thumbnail cache, Details, Dimensions and the fifth order (chapter 9)
// v1.0.30: Every word is said again the moment another language is chosen; the video is looked for beside the sheet
// v1.0.29: Sub-folders only for the folder chosen in Open folder with its tick
// v1.0.28: The busy mark and the busy pointer while a video player starts
// v1.0.27: A folder opened with its sub-folders stays whole, and the play button stands on the bar as tall as it
// v1.0.26: Save the rotation
// v1.0.25: Edit > Settings… is called Preferences…
// v1.0.24: The menus read File Edit View Go Help, and a kind of video with no program asks the desktop
// v1.0.23: The marks are measured again when the program's size changes, and never hang off the window
// v1.0.22: Play video, the block read as every picture opens, and the mark that says there is one
// v1.0.21: Qt's own pickers, Loop images, the number of recent, and F1 opening About
// v1.0.20: The settings window, the keys the person set, the scale and the update check
// v1.0.19: The double-click that starts the video at a thumbnail's moment (chapter 12)
// v1.0.18: Full screen, the line over the picture, and the title and status bar of 6.2 and 6.3
// v1.0.17: The title bar says which version is running
// v1.0.16: Escape quits, the owner's own choice and not in the brief
// v1.0.15: No odd situations handled, and the paths, the reasons and the writes
// v1.0.14: The menu bar, Recent, the clipboard, the file manager, About and F1
// v1.0.13: The status bar in full, and Ctrl+I
// v1.0.12: The zoom keys are answered where the event itself says if it is a repeat
// v1.0.11: A repeat is asked of the key event; the reading message goes when the picture comes
// v1.0.10: The keys of the view: zoom, pan, turning, and the zoom in the status bar
// v1.0.9: A size is believed only once the window is still an ordinary one
// v1.0.8: Going back to the folder we are in asks for it again where it was never read
// v1.0.7: A listing still on its way cannot take over the folder being browsed
// v1.0.6: The place moves only onto a listed picture; a chosen folder that is gone
// v1.0.5: A damaged picture no longer blocks the way, and four smaller faults
// v1.0.4: A folder that comes back is watched again; the count of 8.7.1 reads properly
// v1.0.3: A folder that has gone, no count where there is no number, exact neighbours
// v1.0.2: The folder, going through it, opening and dropping, reading ahead
// v1.0.1: Words a person can actually understand, and the count of 5.3 in one sentence
// v1.0.0: Initial release

namespace {

// How long the busy mark says a video player is starting, at most (12.11.4).
constexpr int kAtMostThisLongStarting = 10000;

// Watching a folder tells the program only that something in it changed, so
// the folder is read again (8.7.2). A folder that changes often says so many
// times over, and this gathers those up so the window never stutters.
constexpr int kSettleBeforeListingAgain = 150;

// Ten pictures on and ten back (8.5.3).
constexpr int kPageOfPictures = 10;

// **A check for a newer version never delays the window coming up**
// (16.8.2.3), so the first look at the clock waits until the window is on
// the screen and the first pictures are being read.
constexpr int kBeforeTheFirstLookAtTheClock = 5000;

// **Zooming in and out, and the key that leaves full screen or quits, are
// answered by the window itself** and not by an action: only the key event
// says whether the machine is repeating a held key (7.3.2,
// decisions/D-007.md), and Escape does one thing at a time (10.1.1). Their
// keys are the person's like every other key (11.1.4), so they are read
// from the same store as the rest and are **not** written into the program
// here.

// The modifiers that say which key was pressed, and not where on the
// keyboard it was.
Qt::KeyboardModifiers theOnesThatMatter(Qt::KeyboardModifiers all)
{
    return all & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
}

// Whether this key event is one of the keys of an action. The modifiers
// must be the ones of the key, so that Ctrl+Up pans and Up zooms — and the
// two rules about one physical key are asked where they live, in
// `shortcuts.h`, so that the key the window answers and the key the
// settings window stores can never be two different keys (7.3.1).
bool theEventIsOneOfThese(const QList<QKeySequence> &keys, const QKeyEvent *event)
{
    const Qt::KeyboardModifiers held = theOnesThatMatter(event->modifiers());
    const Qt::Key pressed = Qt::Key(event->key());

    // As it arrived, and as the table of chapter 11 holds it. A key that is
    // not one of the four of 7.3.1 comes to the same thing twice, which
    // costs nothing.
    if (keys.contains(QKeySequence(QKeyCombination(held, pressed))))
        return true;
    return keys.contains(theKeyAsTheTableHoldsIt(held, pressed));
}

// The keys of an action, written the way this machine writes them.
QString theseKeysWritten(const QList<QKeySequence> &keys, int howMany, const QString &between)
{
    QStringList written;
    for (int which = 0; which < keys.size() && which < howMany; ++which)
        written << keys.at(which).toString(QKeySequence::NativeText);
    return written.join(between);
}

// A menu entry has room for one key (6.5.6); the list behind F1 has room
// for every one of them (11.1).
constexpr int kOneKey = 1;
constexpr int kEveryKey = std::numeric_limits<int>::max();


// **The names the actions are kept under live in `shortcuts.h`**, because
// the settings and the Keyboard shortcuts page read them too: a second copy
// here is a second table to keep right (11.1).



// The label that draws what fits — the whole path, a message somebody else
// wrote — stands in `words_that_fit.h`, so that the window can name its
// type and ask it for what only it can do.

QList<ScreenInfo> screensNow()
{
    QList<ScreenInfo> screens;
    const QScreen *primary = QGuiApplication::primaryScreen();
    const QList<QScreen *> all = QGuiApplication::screens();
    screens.reserve(all.size());
    for (const QScreen *screen : all) {
        ScreenInfo info;
        info.name = screen->name();
        info.availableGeometry = screen->availableGeometry();
        info.primary = screen == primary;
        screens.append(info);
    }
    return screens;
}

// Some systems do not let a program place its own windows, and Wayland is
// one: there the position is left to the system (6.6.2).
bool theSystemPlacesWindows()
{
    return QGuiApplication::platformName().contains(QLatin1String("wayland"),
                                                    Qt::CaseInsensitive);
}

} // namespace

MainWindow::MainWindow(Settings &settings, QWidget *parent)
    : QMainWindow(parent)
    , m_settings(settings)
    , m_view(new ImageView(this))
    , m_path(new WordsThatFit(Qt::ElideMiddle, this))
    , m_count(new QLabel(this))
    , m_pixels(new QLabel(this))
    , m_onDisk(new QLabel(this))
    , m_zoom(new QLabel(this))
    , m_message(new WordsThatFit(Qt::ElideRight, this))
    , m_line(new MessageLine(m_view))
    , m_messageTimer(new QTimer(this))
    , m_theVideoIsStarting(new QTimer(this))
    , m_listAgain(new QTimer(this))
    , m_believeTheGeometry(new QTimer(this))
    , m_busy(new QLabel(this))
    , m_sayWhatIsBeingRead(new QTimer(this))
{
    // **The picture and the strip under it** share the window's central
    // place (6.1, 9.10): the strip is placed by hand, because in a window it
    // takes its own room and in full screen it lies over the picture
    // (9.10.2.1, 9.10.2.2).
    m_pictureArea = new QWidget(this);
    m_pictureArea->setObjectName(QStringLiteral("the_picture_and_the_strip"));
    m_view->setParent(m_pictureArea);
    setCentralWidget(m_pictureArea);
    // The line of 5.5 names the real key of the real action, so it is set
    // once the actions exist: see the end of this constructor.
    m_view->setEdgesStep(m_settings.stepByClickingTheEdges());
    m_view->setHowPicturesOpen(m_settings.howPicturesOpen(), m_settings.theirOwnPercentage());
    m_view->setTheWheelZooms(m_settings.theWheelZooms());

    // Whatever is shown there was written by somebody else, so it is shown
    // as plain text and never as something that may hold links (14.10).
    for (QLabel *field : {m_count, m_pixels, m_onDisk, m_zoom}) {
        field->setTextFormat(Qt::PlainText);
        field->setTextInteractionFlags(Qt::NoTextInteraction);
    }

    // Each field has a name a machine can find it by, so that the tests
    // read the field they mean and not the one beside it. A name a machine
    // reads is deliberately not translatable (16.7.4).
    m_path->setObjectName(QStringLiteral("the_path"));
    m_count->setObjectName(QStringLiteral("which_picture"));
    m_pixels->setObjectName(QStringLiteral("the_size_in_pixels"));
    m_onDisk->setObjectName(QStringLiteral("the_size_on_disk"));
    m_zoom->setObjectName(QStringLiteral("the_zoom"));
    m_message->setObjectName(QStringLiteral("what_is_said"));
    m_busy->setObjectName(QStringLiteral("the_busy_mark"));

    // **The status bar holds three places** (6.3): the whole path at the
    // left, which picture of how many in the middle, and the picture's
    // details at the right.
    //
    // They stand in three columns, the two outer ones always the same
    // width as each other, so that **the middle one really is the middle**
    // whatever stands at the left or the right — a long path, a long
    // message, a picture being read. A layout where the middle slid about
    // as those changed would have the count jumping under the person's eye
    // at every picture.
    auto *places = new QWidget(this);
    places->setObjectName(QStringLiteral("the_three_places"));
    auto *inThree = new QGridLayout(places);
    inThree->setContentsMargins(0, 0, 0, 0);
    inThree->setSpacing(6);

    // The details, the message that stands in their place for its eight
    // seconds (6.3.5), and the busy mark of 7.7 beside them — **beside**,
    // so that a message never takes the mark away while a picture is still
    // being read.
    m_details = new QWidget(this);
    m_details->setObjectName(QStringLiteral("the_details"));
    auto *detailsSideBySide = new QHBoxLayout(m_details);
    detailsSideBySide->setContentsMargins(0, 0, 0, 0);
    detailsSideBySide->addWidget(m_pixels);
    detailsSideBySide->addWidget(m_onDisk);
    detailsSideBySide->addWidget(m_zoom);

    // A small busy mark while a picture is being read (7.7), in a place of
    // its own width that is always there: a mark that took its room only
    // when it appeared would shift the details sideways at every picture.
    m_busy->setTextFormat(Qt::PlainText);
    m_busy->setText(QStringLiteral("\u22ef")); // three dots, mid-height
    m_busyPlace = new QWidget(this);
    m_busyPlace->setObjectName(QStringLiteral("the_busy_place"));
    m_busyPlace->setFixedWidth(m_busy->sizeHint().width());
    auto *busyIn = new QHBoxLayout(m_busyPlace);
    busyIn->setContentsMargins(0, 0, 0, 0);
    busyIn->addWidget(m_busy);
    m_busy->hide();

    // **The mark that says this picture carries a video** (12.11.2), at the
    // far right, after the picture's details, and only on a picture that
    // has one.
    //
    // **It is as tall as the status bar** (12.11.2), not as tall as the row
    // of words in it: the bar is a few pixels taller than its words, and a
    // mark held to the words, with room taken off every side, came out a
    // speck that had to be aimed at. A mark inside the row cannot be taller
    // than the row without making the bar taller by as much — the bar adds
    // its own room under whatever its row needs — so **the row holds only
    // an empty place for it**, and the mark itself stands on the bar over
    // that place, from one pixel under the bar's top to one above its
    // bottom.
    m_markInTheBarPlace = new QWidget(this);
    m_markInTheBarPlace->setObjectName(QStringLiteral("the_place_of_the_video_mark"));

    // **Its place is always there**, as the busy mark's is: a mark that took
    // its room only when it appeared would shift what is beside it sideways
    // at every picture that carries a video (6.3.6). **And it is no wider
    // than the mark itself**, so the mark stands at the far right and a
    // click beside it does nothing. Its width follows the bar's height.
    m_markInTheBarPlace->setFixedWidth(1);
    m_markInTheBarPlace->installEventFilter(this);

    m_markInTheBar = new VideoMark(statusBar());
    m_markInTheBar->setObjectName(QStringLiteral("the_video_mark_in_the_bar"));
    m_markInTheBar->hide();
    connect(m_markInTheBar, &VideoMark::clicked, this, &MainWindow::playTheVideo);
    statusBar()->installEventFilter(this);

    auto *atTheRight = new QWidget(this);
    atTheRight->setObjectName(QStringLiteral("the_right_of_the_bar"));
    auto *rightSideBySide = new QHBoxLayout(atTheRight);
    rightSideBySide->setContentsMargins(0, 0, 0, 0);
    rightSideBySide->addWidget(m_details);
    rightSideBySide->addWidget(m_message, 1);
    rightSideBySide->addWidget(m_busyPlace);
    rightSideBySide->addWidget(m_markInTheBarPlace);
    m_message->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_message->hide();

    inThree->addWidget(m_path, 0, 0);
    inThree->addWidget(m_count, 0, 1, Qt::AlignCenter);
    inThree->addWidget(atTheRight, 0, 2);
    inThree->setColumnStretch(0, 1);
    inThree->setColumnStretch(2, 1);
    statusBar()->addWidget(places, 1);

    statusBar()->setVisible(m_settings.showTheStatusBar());

    // A name a machine reads, so that a test can hold the eight seconds and
    // what happens at the end of them without waiting eight seconds
    // (16.7.4).
    // **At most ten seconds of "starting"** (12.11.4): where a desktop does
    // not hand the focus to a new window, this is what ends it.
    m_theVideoIsStarting->setObjectName(QStringLiteral("the_video_is_starting_timer"));
    m_theVideoIsStarting->setSingleShot(true);
    m_theVideoIsStarting->setInterval(kAtMostThisLongStarting);
    connect(m_theVideoIsStarting, &QTimer::timeout, this, &MainWindow::stopShowingThatTheVideoIsStarting);

    m_messageTimer->setObjectName(QStringLiteral("what_is_said_timer"));
    m_messageTimer->setSingleShot(true);
    m_messageTimer->setInterval(kHowLongAMessageStands);
    connect(m_messageTimer, &QTimer::timeout, this, [this] {
        m_message->clear();
        m_message->hide();
        m_details->show();
    });

    // A name a machine reads, so that a test can wait for the turn of the
    // event loop this stands for rather than for a length of time
    // (16.7.4, OR-11).
    m_believeTheGeometry->setObjectName(QStringLiteral("believe_the_geometry"));
    m_believeTheGeometry->setSingleShot(true);
    m_believeTheGeometry->setInterval(0);
    connect(m_believeTheGeometry, &QTimer::timeout, this, [this] {
        if (windowState() == Qt::WindowNoState && m_geometryNotBelievedYet.isValid())
            m_normalGeometry = m_geometryNotBelievedYet;
    });

    // If decoding takes longer than half a second the status bar says which
    // file is being read (7.7).
    // A name a machine reads, so that a test can hold the half second of
    // 7.7 and what is said at the end of it without waiting (16.7.4).
    m_sayWhatIsBeingRead->setObjectName(QStringLiteral("say_what_is_being_read"));
    m_sayWhatIsBeingRead->setSingleShot(true);
    m_sayWhatIsBeingRead->setInterval(500);
    connect(m_sayWhatIsBeingRead, &QTimer::timeout, this, [this] {
        if (m_beingRead.isEmpty())
            return;
        say(tr("Reading %1").arg(textForDisplay(QFileInfo(m_beingRead).fileName())));
        m_theReadingMessageIsShown = true;
    });

    m_listAgain->setSingleShot(true);
    m_listAgain->setInterval(kSettleBeforeListingAgain);
    connect(m_listAgain, &QTimer::timeout, this, [this] {
        if (!m_folderAskedFor.isEmpty())
            listThisFolder(m_folderAskedFor, m_askingWithWhatIsBelow);
    });

    m_folder.setOrder(m_settings.folderSort(), m_settings.folderSortDirection());

    // --- The folder view (chapter 9) ---
    //
    // **The thumbnails kept on disk, and the threads that make them** (9.5,
    // 9.7). The folder view lies over the picture, filling the same place,
    // and is shown only while it is open (9.1).
    m_thumbnailCache = new ThumbnailCache();
    m_thumbnailMaker = new ThumbnailMaker(m_thumbnailCache, this);
    m_folderView = new FolderView(m_thumbnailMaker, m_view);
    m_folderView->hide();
    m_folderView->setShape(m_settings.folderShape());
    m_folderView->setNamesUnderTheThumbnails(m_settings.namesUnderTheThumbnails());
    m_folderView->setShowTheDimensions(m_settings.showTheDimensions());
    m_folderView->putTheColumnsBack(m_settings.theColumnsOfDetails());
    m_folderView->showTheOrder(m_folder.sort(), m_folder.direction());
    m_view->installEventFilter(this);
    connect(m_folderView, &FolderView::openThis, this, &MainWindow::openFromTheFolderView);
    connect(m_folderView, &FolderView::sortAsked, this, &MainWindow::sortAskedInDetails);
    connect(m_folderView, &FolderView::stepTheShape, this, &MainWindow::stepTheShape);

    // --- The strip under the picture (9.10) ---
    //
    // Off to begin with, and whether it shows is remembered (13.9). It is
    // made hidden, and nothing is read for it until it is shown (9.10.5).
    m_theStripIsWanted = m_settings.showTheStrip();
    m_stripMaker = new ThumbnailMaker(m_thumbnailCache, this);
    m_strip = new ThumbnailStrip(m_stripMaker, m_pictureArea);
    m_strip->hide();
    connect(m_strip, &ThumbnailStrip::openThis, this, &MainWindow::openFromTheStrip);
    connect(m_strip, &ThumbnailStrip::itsHeightChanged, this, &MainWindow::placeThePictureAndTheStrip);
    m_pictureArea->installEventFilter(this);

    // --- The slideshow (10.7) ---
    //
    // Its transition and its texts lie over the picture, above the strip,
    // and take no click; they show only while it is on.
    m_slideshow = new Slideshow(this);
    m_keepAwake = new KeepAwake(this);
    m_transition = new TransitionLayer(m_pictureArea);
    m_slideshowTexts = new SlideshowTexts(m_pictureArea);
    connect(m_slideshow, &Slideshow::timeIsUp, this, &MainWindow::theSlideshowTimeIsUp);
    connect(m_slideshow, &Slideshow::secondsLeftChanged, this, [this](int seconds) {
        m_slideshowTexts->setTheWords(SlideshowTexts::Which::Countdown,
                                      seconds >= 0 ? QString::number(seconds) : QString());
    });

    // **The sizes in pixels, only while the Dimensions column is on**
    // (9.0.4).
    m_pixelSizes = new PixelSizes(this);
    connect(m_pixelSizes, &PixelSizes::found, this, &MainWindow::moreSizesAreKnown);
    connect(m_pixelSizes, &PixelSizes::allFound, this, &MainWindow::everySizeIsKnown);

    connect(&m_sheetOfTheSelected, &SheetLookup::answered, this, &MainWindow::onTheSelectedSheetAnswered);

    connect(&m_loader, &ImageLoader::loaded, this, &MainWindow::onLoaded);
    connect(&m_loader, &ImageLoader::failed, this, &MainWindow::onFailed);
    // **No folder goes below itself unless Open folder said so** (8.1.1):
    // the tick box is Open folder's own, and a folder opened any other way —
    // the command line, a drop, a picture — is that folder alone.
    m_lister.setAlsoBelow(false);

    connect(&m_lister, &FolderLister::listed, this, &MainWindow::onListed);

    // The folder is watched by the one that reads it, away from this thread
    // (1.4.2): asking the system to watch a folder is a call about a folder.
    connect(&m_lister, &FolderLister::folderChanged, this, &MainWindow::listAgainSoon);

    // The zoom, as a whole percentage (6.3.4).
    connect(m_view, &ImageView::zoomChanged, this, [this](int percentage) {
        m_zoom->setText(m_view->pictureSize().isEmpty() ? QString()
                                                        : tr("%1%").arg(percentage));
    });

    // A double-click that no band claimed: the sheet behind the picture is
    // looked at first, and a thumbnail under the point starts the video at
    // its moment (12.2.1). On an ordinary picture, on the margin of a sheet
    // or in the gap between two thumbnails it enters and leaves full screen
    // (12.2.2).
    connect(m_view, &ImageView::doubleClicked, this, &MainWindow::onDoubleClicked);
    connect(&m_sheet, &SheetLookup::answered, this, &MainWindow::onTheSheetAnswered);
    connect(&m_video, &VideoStart::done, this, &MainWindow::onTheVideoWasAskedFor);

    // **The line over the picture offers the same thing the status bar
    // does** (10.3.1): in full screen, and in a window whose status bar the
    // person turned off, it is the only place the offer of 16.8.5 stands,
    // so a click on it must do what a click in the status bar does.
    connect(m_line, &MessageLine::theOfferWasClicked, this, &MainWindow::theOfferWasTaken);

    // **The same mark over the picture**, for the times the status bar is
    // not on the screen: full screen, and a window whose status bar the
    // person turned off (10.3.1). It is a child of the view, so a click on
    // it is its own and never reaches the picture or an edge band under it.
    m_markOverThePicture = new VideoMark(m_view);
    m_markOverThePicture->setObjectName(QStringLiteral("the_video_mark_over_the_picture"));
    m_markOverThePicture->setItIsOverThePicture(true);
    m_markOverThePicture->hide();
    connect(m_markOverThePicture, &VideoMark::clicked, this, &MainWindow::playTheVideo);
    connect(m_markOverThePicture, &VideoMark::thePointerMovedOverIt, m_view, &ImageView::thePointerMoved);

    connect(m_view, &ImageView::stepForward, this, &MainWindow::goNext);
    connect(m_view, &ImageView::stepBack, this, &MainWindow::goPrevious);
    // With Follow the system chosen, a machine that begins to say which it
    // is set to, or that changes, is followed from that moment, with no
    // restart (6.7.6).
    if (QStyleHints *hints = QGuiApplication::styleHints()) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) {
            if (m_settings.theme() == Theme::FollowTheSystem)
                putTheThemeInUse(qobject_cast<QApplication *>(QCoreApplication::instance()),
                                 Theme::FollowTheSystem);
        });
    }

    // A picture dropped on the window is opened (5.7).
    setAcceptDrops(true);

    // What File > Recent holds is read once, here, and kept in memory while
    // the program runs; see `rememberThisPicture`.
    m_recentPictures = m_settings.recentPictures();

    makeTheActions();
    m_view->setLineWhenEmpty(tr("Open a picture (%1) or drop one here")
                                 .arg(theKeyFor(kActionOpenPicture)));
    m_folderView->setLineWhenNothingIsOpen(tr("Open a picture (%1) or drop one here")
                                               .arg(theKeyFor(kActionOpenPicture)));
    makeTheMenus();
    sayWhetherTheTurnCanBeSaved(); // greyed until a picture is on the screen and turned (7.12.1)
    makeTheRightClickMenu();

    // **The strip as it was left** (9.10.2, 13.9).
    putTheStripWhereItBelongs();

    // **A remembered order by dimensions with the column off becomes by
    // name, upwards** (9.0.4.3), and the status bar says so: an order nobody
    // can see is not an order.
    if (m_folder.sort() == FolderSort::Dimensions && !m_settings.showTheDimensions()) {
        putTheOrderInUse(FolderSort::Name, SortDirection::Ascending);
        say(tr("Sorted by name: the Dimensions column is off"));
    }
    updateTitle();
    applyRememberedGeometry();

    // --- Checking whether there is a newer version (16.8) ---
    //
    // **Never on the first start of all** (16.8.2.1): a machine that has
    // never run this program does not ask until the second start, so that
    // nothing goes out before the person has had the chance to see the
    // setting and say no. That it has run is written down now, and this run
    // asks nothing by itself.
    m_theFirstStartEver = !m_settings.theProgramHasRunHere();
    if (m_theFirstStartEver)
        m_settings.setTheProgramHasRunHere(true);

    m_update = new UpdateCheck(this);
    connect(m_update, &UpdateCheck::answered, this, &MainWindow::onTheCheckAnswered);

    // **The button in the About box is dead while a check is in flight**
    // (16.8.7), so it is given back the moment one is over — even where the
    // answer itself was thrown away because the setting was put to Never
    // meanwhile.
    connect(m_update, &UpdateCheck::itIsOver, this, [this] {
        if (m_checkNow != nullptr)
            m_checkNow->setEnabled(true);
    });

    // The program looks at the clock about once an hour while it runs, and
    // asks when the time has come (16.8.2.2). **A check never delays the
    // window coming up** (16.8.2.3), so the first look waits until the
    // window is on the screen and the first pictures are read.
    m_lookAtTheClock = new QTimer(this);
    m_lookAtTheClock->setObjectName(QStringLiteral("look_at_the_clock"));
    m_lookAtTheClock->setInterval(kLookAtTheClockEveryMilliseconds);
    connect(m_lookAtTheClock, &QTimer::timeout, this, &MainWindow::lookAtTheClock);
    m_lookAtTheClock->start();

    auto *theFirstLook = new QTimer(this);
    theFirstLook->setObjectName(QStringLiteral("the_first_look_at_the_clock"));
    theFirstLook->setSingleShot(true);
    theFirstLook->setInterval(kBeforeTheFirstLookAtTheClock);
    connect(theFirstLook, &QTimer::timeout, this, &MainWindow::lookAtTheClock);
    theFirstLook->start();
}

MainWindow::~MainWindow()
{
    // A measuring of the cache still under way is waited for: it works on
    // the cache that goes below (9.7.2).
    m_trimming.waitForFinished();

    // The settings window may be measuring or emptying the cache, and waits
    // for that as it goes, so it goes before the cache does.
    delete m_settingsWindow;
    m_settingsWindow = nullptr;

    // The folder view and the strip ask their makers for thumbnails, and the
    // makers write into the cache, so they go in that order and the cache
    // last.
    delete m_folderView;
    m_folderView = nullptr;
    delete m_strip;
    m_strip = nullptr;
    delete m_thumbnailMaker;
    m_thumbnailMaker = nullptr;
    delete m_stripMaker;
    m_stripMaker = nullptr;
    delete m_thumbnailCache;
    m_thumbnailCache = nullptr;

    // The busy pointer belongs to the whole program; a window closed while a
    // player was starting gives it back (12.11.4).
    if (m_theBusyPointerIsUp)
        QGuiApplication::restoreOverrideCursor();
}

void MainWindow::makeTheActions()
{
    // **What every action answers to now**: the table of chapter 11 with
    // what the person set laid over it (11.1). It is read once, here, and
    // every key in the window comes from it — the menus, the list behind
    // F1, and the keys the window answers itself (11.1.4).
    m_keys = theDefaultsWith(m_settings.theKeysTheyHaveSet());

    // The actions own the keys, so that every key still works where the menu
    // bar is hidden (6.5.7): the menu bar is a way to reach them, never the
    // thing that owns them.
    const auto add = [this](QLatin1String itsName,
                            const char *what,
                            void (MainWindow::*doIt)()) {
        // Its words are said through `SaidAgain`, so they are said again in
        // whatever language is chosen next (13.3).
        auto *action = new QAction(this);
        SaidAgain::say(action, "MainWindow", what);
        action->setShortcuts(theKeysFor(m_keys, itsName));
        action->setShortcutContext(Qt::WindowShortcut);

        // **Holding a key does not do it again**, unless doing it again is
        // what holding it means. Ctrl+I held down would otherwise hide and
        // show the status bar, and write the settings file, about thirty
        // times a second; the ones where repeating is the point — going
        // through the folder, and panning — say so for themselves below.
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this, doIt);
        addAction(action);
        // Kept under a name **a machine reads**, so that the menus of 6.5
        // and the list of keys of 11.1 are built from the program's own
        // actions and can never disagree with them. Deliberately not the
        // words the person sees, and deliberately not translatable
        // (16.7.4): keyed by those, this table would break the day the
        // program is translated, and two actions whose words translate the
        // same would quietly become one.
        m_actions.insert(itsName, action);
        return action;
    };

    // Holding one of these means "again": going through the folder and
    // panning are the only ones where that is so.
    const auto repeating = [](QAction *action) {
        action->setAutoRepeat(true);
        return action;
    };

    add(kActionOpenPicture, QT_TR_NOOP("Open picture…"), &MainWindow::askForAPicture);
    add(kActionOpenFolder, QT_TR_NOOP("Open folder…"),
        &MainWindow::askForAFolder);

    add(kActionResetTheView, QT_TR_NOOP("Reset the view"), &MainWindow::resetTheView);
    add(kActionActualSize, QT_TR_NOOP("Actual size"), &MainWindow::actualSize);
    add(kActionFitToWindow, QT_TR_NOOP("Fit to window"), &MainWindow::fitToWindow);

    add(kActionTurnRight, QT_TR_NOOP("Turn right"), &MainWindow::turnRight);
    add(kActionTurnLeft, QT_TR_NOOP("Turn left"), &MainWindow::turnLeft);
    add(kActionSaveTheRotation, QT_TR_NOOP("Save the rotation"), &MainWindow::saveTheRotation);

    // Ctrl with an arrow key pans by a tenth of the window (7.4.2).
    repeating(
        add(kActionPanLeft, QT_TR_NOOP("Pan left"), &MainWindow::panLeft));
    repeating(
        add(kActionPanRight, QT_TR_NOOP("Pan right"), &MainWindow::panRight));
    repeating(
        add(kActionPanUp, QT_TR_NOOP("Pan up"), &MainWindow::panUp));
    repeating(
        add(kActionPanDown, QT_TR_NOOP("Pan down"), &MainWindow::panDown));

    repeating(add(kActionNextPicture, QT_TR_NOOP("Next picture"),
        &MainWindow::goNext));
    repeating(add(kActionPreviousPicture, QT_TR_NOOP("Previous picture"),
        &MainWindow::goPrevious));
    add(kActionFirstPicture, QT_TR_NOOP("First picture"), &MainWindow::goFirst);
    add(kActionLastPicture, QT_TR_NOOP("Last picture"), &MainWindow::goLast);
    add(kActionGoTo, QT_TR_NOOP("Go to…"), &MainWindow::askForANumber);

    QAction *theStatusBar = add(kActionStatusBar, QT_TR_NOOP("Status bar"),
                               &MainWindow::showOrHideTheStatusBar);

    // A thing that is on or off shows which it is (6.4, G-2): the Sort by
    // entries do, and this is the same kind of entry.
    theStatusBar->setCheckable(true);
    theStatusBar->setChecked(m_settings.showTheStatusBar());

    // Full screen (chapter 10). The entry is checkable, so that the menu
    // says which it is, as the status bar entry does (6.4, G-2).
    QAction *fullScreen = add(kActionFullScreen, QT_TR_NOOP("Full screen toggle"),
                              &MainWindow::toggleFullScreen);
    fullScreen->setCheckable(true);
    fullScreen->setChecked(false);

    // **The slideshow** (10.7), on Space, shown as on while it runs or is
    // paused.
    QAction *slideshow =
        add(kActionSlideshow, QT_TR_NOOP("Slideshow start/pause"), &MainWindow::startOrPauseTheSlideshow);
    slideshow->setCheckable(true);
    slideshow->setChecked(false);

    // **Stopping it has an action of its own** (10.7.3), by the owner's word
    // of 20 November 2026: S, and the person's to change.
    add(kActionSlideshowStop, QT_TR_NOOP("Slideshow stop"), &MainWindow::stopTheSlideshow);

    // **The folder view** (9.1), on Shift+T, and shown as on or off in the
    // menu as full screen is.
    QAction *folderView = add(kActionFolderView, QT_TR_NOOP("Thumbnails"),
                              &MainWindow::showOrHideTheFolderView);
    folderView->setCheckable(true);
    folderView->setChecked(false);

    // **The strip under the picture** (9.10.2), on T, shown as on or off in
    // the menu as the folder view is.
    QAction *strip = add(kActionThumbnailStrip, QT_TR_NOOP("Thumbnail strip"),
                         &MainWindow::showOrHideTheStrip);
    strip->setCheckable(true);
    strip->setChecked(m_theStripIsWanted);

    // **Play the video this picture carries** (12.11). It has no menu
    // entry of its own — 6.5 fixes what the menus hold — but it is an
    // action like any other, so its key is the person's to change and the
    // Keyboard shortcuts page knows it by these words.
    add(kActionPlayVideo, QT_TR_NOOP("Play video"), &MainWindow::playTheVideo);

    add(kActionShowInFileManager, QT_TR_NOOP("Show in file manager"),
        &MainWindow::showInTheFileManager);
    add(kActionCopyPicture, QT_TR_NOOP("Copy picture"), &MainWindow::copyThePicture);
    add(kActionCopyPath, QT_TR_NOOP("Copy path"),
        &MainWindow::copyThePath);
    add(kActionAbout, QT_TR_NOOP("About Chrono Viewer"), &MainWindow::aboutThisProgram);
    add(kActionKeyboardShortcuts, QT_TR_NOOP("Keyboard shortcuts…"), &MainWindow::showTheKeys);

    // **The settings window** (13.1), which the person reaches with
    // Ctrl+Shift+P, from Edit > Preferences… and from the right-click menu.
    // The entry is called Preferences by the owner's word of 17 November
    // 2026; the window it opens keeps its title, Settings.
    add(kActionSettings, QT_TR_NOOP("Preferences…"), &MainWindow::openTheSettings);

    add(kActionQuit, QT_TR_NOOP("Quit"), &MainWindow::closeThisWindow);

    // **Escape is not an action, and nobody's to set** (10.1.1): it backs
    // out one level at a time, and is answered in the window's own key
    // handler.

    repeating(add(kActionTenPicturesOn, QT_TR_NOOP("Ten pictures forward"), &MainWindow::tenPicturesOn));
    repeating(add(kActionTenPicturesBack, QT_TR_NOOP("Ten pictures back"), &MainWindow::tenPicturesBack));
}

void MainWindow::closeThisWindow()
{
    close();
}

void MainWindow::tenPicturesOn()
{
    goOnBy(kPageOfPictures);
}

void MainWindow::tenPicturesBack()
{
    goOnBy(-kPageOfPictures);
}

QString MainWindow::theProgramAndItsVersion()
{
    // The name with the version after it, so that a person can see at a
    // glance which one they are running (6.2). The version comes from the
    // one place it lives, through the build (CPP-2).
    return tr("Chrono Viewer %1").arg(QLatin1String(CHRONO_VIEWER_VERSION));
}

QString MainWindow::theKeyFor(QLatin1String which) const
{
    // The keys are defined once, in `makeTheActions`, and every line of text
    // that names one asks for it here. Writing "Ctrl+O" into a sentence
    // would be the same key written down twice.
    const QAction *action = anAction(which);
    return action ? action->shortcut().toString(QKeySequence::NativeText) : QString();
}

QString MainWindow::openAPictureFirst() const
{
    // What is wrong, and what to do about it: a person who pressed a key
    // before opening anything needs the second half (D-005, G-2).
    return tr("No picture open (%1 to open one)").arg(theKeyFor(kActionOpenPicture));
}

QAction *MainWindow::anAction(QLatin1String which) const
{
    return m_actions.value(which, nullptr);
}

void MainWindow::makeTheMenus()
{
    // The menus of this version hold what the brief lists, less the entries
    // whose actions do not exist yet: nothing is greyed for ever with no
    // reason a person can see (6.5, 6.5.8). Each entry shows the first key
    // of chapter 11 for that action, which is the action's own first
    // shortcut (6.5.6).
    QMenu *file = menuBar()->addMenu(QString());
    SaidAgain::say(file, "MainWindow", QT_TR_NOOP("&File"));
    file->addAction(anAction(kActionOpenPicture));
    file->addAction(anAction(kActionOpenFolder));
    file->addAction(anAction(kActionSaveTheRotation));
    file->addSeparator();
    file->addAction(anAction(kActionShowInFileManager));
    m_recent = file->addMenu(QString());
    SaidAgain::say(m_recent, "MainWindow", QT_TR_NOOP("Recent"));

    // The list is built as the **File** menu opens, not as Recent itself
    // opens. A sub-menu with nothing in it is greyed, and a greyed sub-menu
    // cannot be opened from the menu bar — so building it on its own
    // `aboutToShow` left it greyed for good once it had ever been empty.
    connect(file, &QMenu::aboutToShow, this, &MainWindow::rebuildTheRecentMenu);
    file->addSeparator();
    file->addAction(anAction(kActionQuit));

    QMenu *edit = menuBar()->addMenu(QString());
    SaidAgain::say(edit, "MainWindow", QT_TR_NOOP("&Edit"));
    edit->addAction(anAction(kActionCopyPicture));
    edit->addAction(anAction(kActionCopyPath));
    edit->addSeparator();
    edit->addAction(anAction(kActionSettings));

    QMenu *view = menuBar()->addMenu(QString());
    SaidAgain::say(view, "MainWindow", QT_TR_NOOP("&View"));

    // The two zoom entries show their key without owning it: the key is
    // answered in `keyPressEvent`, because only the key event says whether
    // the machine is repeating a held key (7.3.2, decisions/D-007.md).
    m_zoomIn = view->addAction(tr("Zoom in"), this, [this] {
        if (!thereIsNoPictureToWorkOn())
            m_view->zoomIn(false);
    });

    m_zoomOut = view->addAction(tr("Zoom out"), this, [this] {
        if (!thereIsNoPictureToWorkOn())
            m_view->zoomOut(false);
    });
    sayTheZoomEntries();

    view->addAction(anAction(kActionActualSize));
    view->addAction(anAction(kActionFitToWindow));
    view->addAction(anAction(kActionResetTheView));
    view->addSeparator();
    view->addAction(anAction(kActionTurnRight));
    view->addAction(anAction(kActionTurnLeft));
    view->addSeparator();
    view->addAction(anAction(kActionFullScreen));
    view->addAction(anAction(kActionSlideshow));
    view->addAction(anAction(kActionSlideshowStop));
    view->addAction(anAction(kActionThumbnailStrip));
    view->addAction(anAction(kActionFolderView));
    view->addSeparator();

    // **The four views of the folder** (9.0.1), one of them chosen, in the
    // order Ctrl+wheel steps through them.
    const QList<QPair<const char *, FolderShape>> shapes{{QT_TR_NOOP("Large icons"), FolderShape::LargeIcons},
                                                         {QT_TR_NOOP("Medium icons"), FolderShape::MediumIcons},
                                                         {QT_TR_NOOP("Small icons"), FolderShape::SmallIcons},
                                                         {QT_TR_NOOP("Details"), FolderShape::Details}};
    auto *whichShape = new QActionGroup(this);
    for (const auto &one : shapes) {
        QAction *entry = view->addAction(QString(), this, [this, one] { chooseTheShape(one.second); });
        SaidAgain::say(entry, "MainWindow", one.first);
        entry->setCheckable(true);
        entry->setChecked(m_settings.folderShape() == one.second);
        whichShape->addAction(entry);
        m_actions.insert(QStringLiteral("shape:") + nameOfShape(one.second), entry);
    }
    view->addSeparator();

    // Sort by: the order the whole program uses (8.2, 8.2.0).
    QMenu *sort = view->addMenu(QString());
    SaidAgain::say(sort, "MainWindow", QT_TR_NOOP("Sort by"));
    const QList<QPair<const char *, FolderSort>> orders{{QT_TR_NOOP("Name"), FolderSort::Name},
                                                        {QT_TR_NOOP("Date modified"), FolderSort::DateModified},
                                                        {QT_TR_NOOP("Type"), FolderSort::Type},
                                                        {QT_TR_NOOP("Size"), FolderSort::Size},
                                                        {QT_TR_NOOP("Dimensions"), FolderSort::Dimensions}};
    auto *whichOrder = new QActionGroup(this);
    for (const auto &one : orders) {
        QAction *entry = sort->addAction(QString(), this, [this, one] { sortBy(one.second); });
        SaidAgain::say(entry, "MainWindow", one.first);
        entry->setCheckable(true);
        entry->setChecked(m_folder.sort() == one.second);
        whichOrder->addAction(entry);
        m_actions.insert(QStringLiteral("sort:") + nameOfSort(one.second), entry);

        // **Dimensions is an order only while its column is on** (8.2,
        // 9.0.4.2).
        if (one.second == FolderSort::Dimensions)
            entry->setVisible(m_settings.showTheDimensions());
    }
    sort->addSeparator();
    auto *whichWay = new QActionGroup(this);
    const QList<QPair<const char *, SortDirection>> ways{
        {QT_TR_NOOP("Ascending"), SortDirection::Ascending},
        {QT_TR_NOOP("Descending"), SortDirection::Descending}};
    for (const auto &one : ways) {
        QAction *entry = sort->addAction(QString(), this, [this, one] {
            sortTheOtherWay(one.second);
        });
        SaidAgain::say(entry, "MainWindow", one.first);
        entry->setCheckable(true);
        entry->setChecked(m_folder.direction() == one.second);
        whichWay->addAction(entry);
        m_actions.insert(QStringLiteral("way:") + nameOfDirection(one.second), entry);
    }

    view->addSeparator();
    view->addAction(anAction(kActionStatusBar));

    QMenu *go = menuBar()->addMenu(QString());
    SaidAgain::say(go, "MainWindow", QT_TR_NOOP("&Go"));
    // The five entries 6.5.3 lists, and no others: the builder adds none
    // unasked (6.5). Page down and Page up are keys of chapter 11 and work,
    // with no entry of their own.
    go->addAction(anAction(kActionNextPicture));
    go->addAction(anAction(kActionPreviousPicture));
    go->addSeparator();
    go->addAction(anAction(kActionFirstPicture));
    go->addAction(anAction(kActionLastPicture));
    go->addSeparator();
    go->addAction(anAction(kActionGoTo));

    QMenu *help = menuBar()->addMenu(QString());
    SaidAgain::say(help, "MainWindow", QT_TR_NOOP("&Help"));
    help->addAction(anAction(kActionAbout));
    help->addAction(anAction(kActionKeyboardShortcuts));

    // What is greyed is decided as a menu opens and undone as it closes, for
    // the reason in `updateWhatCanBeDone`.
    for (QMenu *menu : {file, view, go, edit, help}) {
        connect(menu, &QMenu::aboutToShow, this, &MainWindow::updateWhatCanBeDone);
        connect(menu, &QMenu::aboutToHide, this, &MainWindow::letEveryKeyWorkAgain);
    }
}

void MainWindow::makeTheRightClickMenu()
{
    // A small menu (chapter 11), less the entries whose actions do not exist
    // yet.
    m_rightClick = new QMenu(this);

    // A name a machine can find it by, since it has no title of its own and
    // the menu bar keeps a titleless menu too. Not translatable (16.7.4).
    m_rightClick->setObjectName(QStringLiteral("the_right_click_menu"));
    m_rightClick->addAction(anAction(kActionOpenPicture));
    m_rightClick->addAction(anAction(kActionCopyPicture));
    m_rightClick->addAction(anAction(kActionCopyPath));
    m_rightClick->addAction(anAction(kActionShowInFileManager));
    m_rightClick->addAction(anAction(kActionFullScreen));
    m_rightClick->addAction(anAction(kActionSlideshow));
    m_rightClick->addAction(anAction(kActionSettings));
    connect(m_rightClick, &QMenu::aboutToShow, this, &MainWindow::updateWhatCanBeDone);
    connect(m_rightClick, &QMenu::aboutToHide, this, &MainWindow::letEveryKeyWorkAgain);
    setContextMenuPolicy(Qt::DefaultContextMenu);
}

void MainWindow::contextMenuEvent(QContextMenuEvent *event)
{
    // A click that was waiting out the double-click time is dropped when a
    // menu opens over the picture (7.11.6.1).
    m_view->dropAWaitingClick();
    if (m_rightClick)
        m_rightClick->popup(event->globalPos());
    event->accept();
}

void MainWindow::aboutThisProgram()
{
    m_view->dropAWaitingClick();

    // One box at a time: asked for again, the one already standing is
    // brought forward.
    if (m_aboutBox != nullptr) {
        m_aboutBox->raise();
        m_aboutBox->activateWindow();
        return;
    }

    // **It is not a message box.** It holds a Check for update button that
    // answers in the box itself, so the box has to stand there while the
    // asking goes on — and it **shuts out nothing else** while it waits
    // (16.8.5.1).
    m_aboutBox = new QDialog(this);
    m_aboutBox->setObjectName(QStringLiteral("the_about_box"));
    SaidAgain::say(m_aboutBox, "MainWindow", QT_TR_NOOP("About Chrono Viewer"), SaidAgain::Where::WindowTitle);
    m_aboutBox->setAttribute(Qt::WA_DeleteOnClose);

    auto *icon = new QLabel(m_aboutBox);
    icon->setPixmap(windowIcon().pixmap(64, 64));
    icon->setAlignment(Qt::AlignTop);

    auto *says = new QLabel(theAboutText(), m_aboutBox);
    says->setObjectName(QStringLiteral("what_the_about_box_says"));
    says->setTextFormat(Qt::RichText);
    says->setWordWrap(true);

    auto *formats = new QLabel(theFormatsThisCopyCanOpen(), m_aboutBox);
    formats->setObjectName(QStringLiteral("the_formats_this_copy_opens"));
    formats->setTextFormat(Qt::PlainText);
    formats->setWordWrap(true);

    // What the check answered, in the box itself (16.8.5.1).
    m_aboutSays = new QLabel(m_aboutBox);
    m_aboutSays->setObjectName(QStringLiteral("what_the_check_said"));
    m_aboutSays->setTextFormat(Qt::PlainText);
    m_aboutSays->setWordWrap(true);

    // **These words can be taken hold of and copied** (16.8.5.2): where the
    // browser will not open, the address of the release page stands here.
    m_aboutSays->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_checkNow = new QPushButton(m_aboutBox);
    SaidAgain::say(m_checkNow, "MainWindow", QT_TR_NOOP("Check for update"));
    m_checkNow->setObjectName(QStringLiteral("check_for_update"));
    connect(m_checkNow, &QPushButton::clicked, this, [this] { checkForANewerVersion(true); });

    auto *close = new QPushButton(m_aboutBox);
    SaidAgain::say(close, "MainWindow", QT_TR_NOOP("Close"));
    close->setObjectName(QStringLiteral("close_the_about_box"));
    connect(close, &QPushButton::clicked, m_aboutBox, &QDialog::close);

    connect(m_aboutBox, &QObject::destroyed, this, [this] {
        m_aboutBox = nullptr;
        m_aboutSays = nullptr;
        m_checkNow = nullptr;
        m_openThePage = nullptr;
    });

    auto *words = new QVBoxLayout;
    words->addWidget(says);
    words->addWidget(formats);
    words->addWidget(m_aboutSays);
    words->addStretch(1);

    auto *sideBySide = new QHBoxLayout;
    sideBySide->addWidget(icon);
    sideBySide->addLayout(words, 1);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_checkNow);

    // Beside the answer, a button that opens that release's page (16.8.5.1).
    // It is not there until there is a page to open.
    m_openThePage = new QPushButton(m_aboutBox);
    SaidAgain::say(m_openThePage, "MainWindow", QT_TR_NOOP("Release page"));
    m_openThePage->setObjectName(QStringLiteral("open_the_release_page"));
    m_openThePage->setVisible(false);
    connect(m_openThePage, &QPushButton::clicked, this, &MainWindow::openTheReleasePage);
    buttons->addWidget(m_openThePage);

    buttons->addStretch(1);
    buttons->addWidget(close);

    auto *oneUnderTheOther = new QVBoxLayout(m_aboutBox);
    oneUnderTheOther->addLayout(sideBySide, 1);
    oneUnderTheOther->addLayout(buttons);

    // **While one check is in flight the button is dead** (16.8.7).
    m_checkNow->setEnabled(m_update == nullptr || !m_update->oneIsInFlight());

    m_aboutBox->show();
}

QString MainWindow::theFormatsThisCopyCanOpen() const
{
    // What this copy can really open, asked of Qt itself, because it depends
    // on what was built (4.1.0.5). Asking for the list reads the plugins Qt
    // has already loaded and no file of the person's.
    QStringList formats;
    const QList<QByteArray> canOpen = QImageReader::supportedImageFormats();
    formats.reserve(canOpen.size());
    for (const QByteArray &one : canOpen)
        formats << QString::fromLatin1(one);
    formats.sort();
    return tr("Formats: %1").arg(formats.join(u", "));
}

QString MainWindow::theAboutText() const
{
    // The name, the version, the owner, the licence and the Qt it is built
    // against (16.5); the formats this copy can open stand under it, in
    // `theFormatsThisCopyCanOpen`. **Nothing else**: no advertisement, no
    // address to write to. The Check for update button belongs with the
    // update check itself (16.8.5.1) and is not here yet.
    return tr("<p><b>Chrono Viewer %1</b></p>"
              "<p>Copyright © 2026 Rob Vandenberg</p>"
              "<p>GNU Affero General Public License, version 3 only.<br>"
              "This program comes with no warranty of any kind.</p>"
              "<p>Built against Qt %2.</p>")
        .arg(QApplication::applicationVersion(), QLatin1String(QT_VERSION_STR));
}

void MainWindow::showTheKeys()
{
    m_view->dropAWaitingClick();

    // **The list of keys has a page of its own now**, where they can also
    // be changed: Settings > Keyboard shortcuts. The window that only
    // showed them is gone, and this entry opens that page straight away
    // (`TODO.md` 14).
    openTheSettings();
    if (m_settingsWindow == nullptr)
        return;

    const int which = m_settingsWindow->thePages().indexOf(tr("Keyboard shortcuts"));
    if (which >= 0)
        m_settingsWindow->showThisPage(which);
}

void MainWindow::applyRememberedGeometry()
{
    // **Only while the person wants it remembered** (13.3): turned off, the
    // window opens at 6.6.1 every time, as it does on a machine that has
    // never run this program.
    const WindowState state = m_settings.rememberTheWindow() ? m_settings.windowState() : WindowState();
    const QList<ScreenInfo> screens = screensNow();

    QRect where;
    if (state.remembered)
        where = geometryForRestore(state.normalGeometry, state.screenName, screens);
    if (!where.isValid() || where.isEmpty()) {
        const QScreen *underMouse = QGuiApplication::screenAt(QCursor::pos());
        where = geometryForFirstStart(screens, underMouse ? underMouse->name() : QString());
    }

    if (theSystemPlacesWindows())
        resize(where.size());
    else
        setGeometry(where);

    m_normalGeometry = where;

    // A window that was left maximised comes back maximised, and the size it
    // had before being maximised is remembered too (6.6).
    if (state.remembered && state.maximised)
        setWindowState(windowState() | Qt::WindowMaximized);
}

void MainWindow::rememberGeometry()
{
    // A size written down a moment ago and not yet believed is believed now,
    // if the window is still an ordinary one: closing can come before the
    // next turn of the event loop.
    if (m_believeTheGeometry->isActive() && windowState() == Qt::WindowNoState
        && m_geometryNotBelievedYet.isValid()) {
        m_normalGeometry = m_geometryNotBelievedYet;
    }

    WindowState state;
    state.remembered = true;
    state.maximised = isMaximized();

    // **A program closed while in full screen comes back as an ordinary
    // window**, in the state it had before full screen (10.5.1): nobody
    // wants a program that starts full screen because of how they left it
    // last week. So what is written down is what the window was before.
    if (inFullScreen())
        state.maximised = m_maximisedBeforeFullScreen;
    // What we track ourselves comes first, because it is the one that knows
    // about the ordering of 6.6 above; Qt's own answer stands in where ours
    // has nothing, and the window's own geometry where neither has.
    if (m_normalGeometry.isValid() && !m_normalGeometry.isEmpty()) {
        state.normalGeometry = m_normalGeometry;
    } else {
        const QRect fromQt = normalGeometry();
        state.normalGeometry = (fromQt.isValid() && !fromQt.isEmpty()) ? fromQt : geometry();
    }
    if (const QScreen *screen = this->screen())
        state.screenName = screen->name();

    // Turned off, nothing is written down at all: a place kept while the
    // setting is off would come back the day it is turned on, which is not
    // what the person left behind (13.3).
    if (m_settings.rememberTheWindow())
        m_settings.setWindowState(state);
}

void MainWindow::noteTheGeometry()
{
    // Some systems make the window its new size **before** they say it is
    // maximised, and this machine's own does so now and then: measured on
    // 15 November 2026, two starts in eight. The size would then be taken
    // for an ordinary window's when it is the maximised one, and
    // un-maximising afterwards would give back the wrong size (6.6). Qt's
    // own `normalGeometry()` is caught by exactly the same thing, so it is
    // no answer either.
    //
    // So a size is written down at once but **believed only on the next
    // turn of the event loop**, and only if the window is still an ordinary
    // one by then. Whatever the system sent with that resize — a word about
    // being maximised among it — has been delivered by that point.
    if (windowState() != Qt::WindowNoState)
        return;
    m_geometryNotBelievedYet = geometry();
    m_believeTheGeometry->start();
}

void MainWindow::moveEvent(QMoveEvent *event)
{
    QMainWindow::moveEvent(event);
    noteTheGeometry();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    noteTheGeometry();

    // The mark over the picture keeps its corner as the window changes
    // size (12.11.2).
    putTheMarkOverThePictureInItsPlace();

    // A resize can be what took the window out of full screen, and some
    // systems clear the state without saying so in a word of their own, so
    // the window is asked here as well as in `changeEvent`. It does nothing
    // when nothing has changed.
    followTheWindowIntoOrOutOfFullScreen();
}

bool MainWindow::theSettingsAreWritten(bool whileClosing)
{
    // **The person is never left in the dark about this** (14.7): a write
    // that fails is put to them, with the reason where the system gives one,
    // and they say what to do about it.
    //
    // Retry writes again. Ignore goes on as though it had worked, which
    // while closing means the program closes and the settings are lost.
    // Cancel is offered only while closing, and means the close never
    // happened at all.
    forever {
        if (m_settings.writeOutNow())
            return true;

        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("Chrono Viewer"));
        box.setText(tr("The settings could not be written."));
        const QString why = m_settings.whyItCouldNotBeWritten();
        if (!why.isEmpty())
            box.setInformativeText(textForDisplay(why));

        QMessageBox::StandardButtons buttons = QMessageBox::Retry | QMessageBox::Ignore;
        if (whileClosing)
            buttons |= QMessageBox::Cancel;
        box.setStandardButtons(buttons);
        box.setDefaultButton(QMessageBox::Retry);

        const int said = box.exec();
        if (said == QMessageBox::Retry)
            continue;
        return said != QMessageBox::Cancel;
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    rememberGeometry();

    // The order is written where it changes — `sortBy` and `sortTheOtherWay`
    // are the only two places it can — so there is nothing to write here.

    // The last ten pictures, written once, here (6.5.9.2); with the setting
    // off, nothing is kept at all (13.3).
    if (m_settings.keepTheRecentPictures())
        m_settings.setRecentPictures(m_recentPictures);

    // The widths of the columns of Details (9.0.3).
    if (m_folderView != nullptr)
        m_settings.setTheColumnsOfDetails(m_folderView->theColumns());

    // **The settings are written before the window goes**, so there is still
    // a window to put the question in and Cancel can really mean that the
    // close never happened (14.7).
    if (!theSettingsAreWritten(true)) {
        event->ignore();
        return;
    }

    QMainWindow::closeEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // A key drops a click that was waiting out the double-click time
    // (7.11.6.1).
    m_view->dropAWaitingClick();

    // **Escape backs out, one level at a time, and is nobody's to set**
    // (10.1.1), by the owner's word of 20 November 2026: one key may belong
    // to one action only (11.1.2), and Escape is the one key that has to do
    // four things. A dialog that is open closes itself and never reaches this
    // window; then a slideshow stops; then the folder view closes; then full
    // screen is left; and with nothing left to back out of it exits the
    // program, if the person's setting says so (13.3).
    if (!event->isAutoRepeat() && event->key() == Qt::Key_Escape
        && theOnesThatMatter(event->modifiers()) == Qt::NoModifier) {
        if (theSlideshowIsOn())
            stopTheSlideshow();
        else if (theFolderViewIsOpen())
            closeTheFolderView();
        else if (inFullScreen())
            leaveFullScreen();
        else if (m_settings.escapeExitsTheProgram())
            close();
        event->accept();
        return;
    }

    // The zoom keys are answered here and not by an action's shortcut,
    // because only the key event itself says whether the machine is
    // repeating a held key — and every repeat is a smaller step, so that
    // holding the key zooms smoothly instead of jumping (7.3.2). Plus and Up
    // zoom in, Minus and Down zoom out, each of them on the main keyboard
    // and on the number pad alike, and the key that gives a plus with Shift
    // on this keyboard counts as Plus (7.3.1).
    {
        const bool aRepeat = event->isAutoRepeat();
        const bool inwards = theEventIsOneOfThese(theKeysFor(m_keys, kActionZoomIn), event);
        const bool outwards = !inwards && theEventIsOneOfThese(theKeysFor(m_keys, kActionZoomOut), event);

        // **In Thumbnails view the zoom keys step through the four views**
        // (9.0.1, 9.4.5), Plus towards Large icons and Minus towards Details,
        // no further than either end, as Ctrl+wheel does. A held key steps
        // once, not once per repeat. Up and Down never get here while it is
        // open: they move the selection, and the view keeps them.
        if ((inwards || outwards) && theFolderViewIsOpen()) {
            if (!aRepeat)
                stepTheShape(inwards);
            event->accept();
            return;
        }
        if (inwards || outwards) {
            // With nothing open these keys said nothing at all, which 6.5.8
            // does not allow. It is the same decision the view's own actions
            // make, so it is made in the same place; a held key says it
            // once, not on every repeat.
            if (m_view->pictureSize().isEmpty()) {
                if (aRepeat) {
                    event->accept();
                    return;
                }
                thereIsNoPictureToWorkOn();
                event->accept();
                return;
            }
            if (inwards)
                m_view->zoomIn(aRepeat);
            else
                m_view->zoomOut(aRepeat);
            event->accept();
            return;
        }
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    // The back and forward buttons of a mouse that has them do previous and
    // next (chapter 11).
    if (event->button() == Qt::BackButton) {
        goPrevious();
        event->accept();
        return;
    }
    if (event->button() == Qt::ForwardButton) {
        goNext();
        event->accept();
        return;
    }
    QMainWindow::mousePressEvent(event);
}

bool MainWindow::theStatusBarIsOnTheScreen() const
{
    return statusBar()->isVisible();
}

const MessageLine *MainWindow::theLineOverThePicture() const
{
    return m_line;
}

void MainWindow::say(const QString &message)
{
    // A new message replaces the one before it; they never pile up (14.1.3)
    // — the one that offered a page among them, which is what "until the
    // person does something else" means (16.8.5).
    m_theReadingMessageIsShown = false;
    m_theOffer.clear();

    // **Where it is said is decided in this one place.** With the status
    // bar on the screen it goes there, in the picture's details' place for
    // its eight seconds (6.3.5). With the status bar not there — full
    // screen, or a window whose status bar the person turned off with
    // Ctrl+I — it goes in the line over the picture, so that a person is
    // never left without the message (10.3.1).
    if (theStatusBarIsOnTheScreen()) {
        m_line->clearIt();
        m_message->whenClicked(nullptr); // an ordinary message offers nothing to open
        m_message->setText(textForDisplay(message));
        m_details->hide();
        m_message->show();
        m_messageTimer->start();
        return;
    }

    m_message->whenClicked(nullptr);
    m_message->clear();
    m_message->hide();
    m_details->show();
    m_messageTimer->stop();
    m_line->say(message);
}

void MainWindow::sayAndOffer(const QString &words)
{
    // **A newer version was found** (16.8.5): one line where the pictures'
    // messages go, with a part that can be clicked to open that release's
    // page. It waits there until the person does something else rather than
    // standing for its eight seconds, it never interrupts and it never
    // takes the keyboard.
    //
    // Where it is said is the one question `say` answers, and it is
    // answered the same way here (10.3.1).
    m_theReadingMessageIsShown = false;
    m_theOffer = words;

    if (theStatusBarIsOnTheScreen()) {
        m_line->clearIt();
        m_message->setText(textForDisplay(words));
        m_message->whenClicked([this] { theOfferWasTaken(); });
        m_details->hide();
        m_message->show();
        m_messageTimer->stop(); // it does not go after eight seconds
        return;
    }

    m_message->whenClicked(nullptr);
    m_message->clear();
    m_message->hide();
    m_details->show();
    m_messageTimer->stop();
    m_line->sayAndOffer(words);
}

void MainWindow::openTheReleasePage()
{
    if (m_theReleasePage.isEmpty())
        return;

    // The address was built by us from the version that came back, never
    // taken out of the answer (16.8.4.5). **If the browser cannot be
    // opened**, the line says so and gives the address as plain text, to be
    // copied (16.8.5.2).
    //
    // **A line of text over a picture cannot be copied from**, and neither
    // can the status bar: both are drawn, not read. So the line offers to
    // copy the address, and **the person does the copying** — their
    // clipboard is theirs, and a program that emptied it to make room for
    // something they had not asked for would be worse than the browser not
    // opening (G-2). In the About box, where there is room for words a
    // person can take hold of, the whole address stands there as well.
    const QString page = m_theReleasePage;
    if (!QDesktopServices::openUrl(QUrl(page))) {
        if (m_aboutSays != nullptr)
            m_aboutSays->setText(tr("No browser could be opened. The page is %1").arg(page));
        m_whatTheOfferDoes = WhatTheOfferDoes::CopyTheAddress;
        sayAndOffer(tr("No browser could be opened — click to copy the address"));
        return;
    }

    // The offer has been taken, so the line goes: it stood until the person
    // did something else, and this was it. **Only the offer goes**: a
    // message that had taken its place meanwhile is somebody else's and is
    // left alone (14.1.3).
    if (!m_theOffer.isEmpty() && messageNow() == m_theOffer) {
        m_theOffer.clear();
        stopSaying();
        return;
    }
    m_theOffer.clear();
}

void MainWindow::copyTheAddressOfThePage()
{
    if (m_theReleasePage.isEmpty())
        return;

    // **The person asked for this**, by clicking the line that offered it
    // (16.8.5.2), so their clipboard is theirs to change.
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(m_theReleasePage);

    m_theOffer.clear();
    say(tr("Address copied: %1").arg(m_theReleasePage));
}

void MainWindow::theOfferWasTaken()
{
    // One line can offer one of two things: the page itself, or — where the
    // browser would not open — its address (16.8.5, 16.8.5.2).
    if (m_whatTheOfferDoes == WhatTheOfferDoes::CopyTheAddress) {
        copyTheAddressOfThePage();
        return;
    }
    openTheReleasePage();
}

MainWindow::WhatIsBeingSaid MainWindow::whatIsBeingSaid() const
{
    WhatIsBeingSaid saying;
    saying.words = messageNow();
    saying.theReadingMessage = m_theReadingMessageIsShown;
    saying.somethingIsBeingRead = somethingIsBeingRead();

    // The message that offers a page to open travels like any other, and
    // goes on offering it (16.8.5).
    saying.offeringThePage = !m_theOffer.isEmpty() && saying.words == m_theOffer;
    return saying;
}

void MainWindow::sayItAgain(const WhatIsBeingSaid &saying)
{
    if (saying.offeringThePage) {
        sayAndOffer(saying.words);
        showTheBusyMark(saying.somethingIsBeingRead);
        return;
    }

    if (!saying.words.isEmpty()) {
        say(saying.words);

        // `say` has just said this is not the "being read" message, because
        // for a new message it never is. This one is not new: it is the
        // same message moved, so what it was stands — and whatever is
        // waiting to take it away again (7.7, 8.4) still can.
        m_theReadingMessageIsShown = saying.theReadingMessage;
    }
    showTheBusyMark(saying.somethingIsBeingRead);
}

void MainWindow::showTheBusyMark(bool being)
{
    // The mark stands wherever the messages are going (10.3.1), while a
    // picture is being read and while a video player is starting (12.11.4).
    const bool shown = being || m_theVideoIsStarting->isActive();
    m_busy->setVisible(shown && theStatusBarIsOnTheScreen());
    m_line->showTheBusyMark(shown && !theStatusBarIsOnTheScreen());
}

bool MainWindow::aVideoIsStarting() const
{
    return m_theVideoIsStarting->isActive();
}

void MainWindow::showThatTheVideoIsStarting()
{
    m_thePlayerWasStarted = false;
    m_theVideoIsStarting->start();
    if (!m_theBusyPointerIsUp) {
        QGuiApplication::setOverrideCursor(Qt::BusyCursor);
        m_theBusyPointerIsUp = true;
    }
    showTheBusyMark(somethingIsBeingRead());
}

void MainWindow::stopShowingThatTheVideoIsStarting()
{
    m_theVideoIsStarting->stop();
    if (m_theBusyPointerIsUp) {
        QGuiApplication::restoreOverrideCursor();
        m_theBusyPointerIsUp = false;
    }
    showTheBusyMark(somethingIsBeingRead());
}

void MainWindow::stopShowingItUnlessThePlayerIsComing()
{
    // A video dropped before its player was started never comes; one whose
    // player has started is still on its way, whatever the person does here.
    if (!m_thePlayerWasStarted)
        stopShowingThatTheVideoIsStarting();
}

const Folder &MainWindow::folder() const
{
    return m_folder;
}

const ImageView *MainWindow::view() const
{
    return m_view;
}

bool MainWindow::inFullScreen() const
{
    return windowState().testFlag(Qt::WindowFullScreen);
}

void MainWindow::noteWhatTheWindowIsWhileItIsOrdinary()
{
    // In full screen there is nothing to note: what the window was is
    // already written down, and the full screen's own size and place are
    // not it.
    if (inFullScreen())
        return;

    m_maximisedBeforeFullScreen = isMaximized();
}

void MainWindow::toggleFullScreen()
{
    if (inFullScreen()) {
        leaveFullScreen();
        return;
    }

    // A size written down a moment ago and not yet believed is believed
    // here, for the reason in `noteTheGeometry`: a key press is not the
    // window manager's own order of events, so by now it is the real one.
    if (m_believeTheGeometry->isActive() && windowState() == Qt::WindowNoState
        && m_geometryNotBelievedYet.isValid()) {
        m_normalGeometry = m_geometryNotBelievedYet;
    }

    noteWhatTheWindowIsWhileItIsOrdinary();
    showFullScreen();

    // Asked for at once rather than waited for, so that nobody ever sees
    // the menu bar standing over a full screen picture; the window's own
    // word about it arrives through `changeEvent` and finds this done.
    followTheWindowIntoOrOutOfFullScreen();
}

void MainWindow::leaveFullScreen()
{
    if (!inFullScreen())
        return;

    // Read before anything moves: the window becoming an ordinary one is
    // itself a change that notes what it now is, and that would overwrite
    // the very thing being put back.
    const bool wasMaximised = m_maximisedBeforeFullScreen;
    const QRect wasAt = m_normalGeometry;

    // The window goes back exactly as it was (10.5). Some systems do not
    // let a program place its own windows, and there the place is left to
    // the system (6.6.2).
    if (wasMaximised) {
        showMaximized();
    } else {
        showNormal();
        if (wasAt.isValid() && !wasAt.isEmpty()) {
            if (theSystemPlacesWindows())
                resize(wasAt.size());
            else
                setGeometry(wasAt);
            m_normalGeometry = wasAt;
        }
    }

    followTheWindowIntoOrOutOfFullScreen();
}

void MainWindow::followTheWindowIntoOrOutOfFullScreen()
{
    if (inFullScreen() == m_showingFullScreen)
        return;
    m_showingFullScreen = inFullScreen();

    // The person has gone into or out of full screen, so a video still being
    // looked for is dropped and no video starts (12.3.1.2).
    m_video.nobodyWantsItAnyMore();
    stopShowingItUnlessThePlayerIsComing();

    // **Asked before anything moves**, because where a message is being
    // said is what says where to read it from: with the status bar off it
    // is standing in the line over the picture (10.3.1).
    // **Full screen is the last thing the person asked for**, so a Play
    // video still waiting for an answer is let go, as a double-click is by
    // the check on the state it was made in (12.3.1.2). Without this the
    // video started after they had gone into or out of full screen.
    letGoOfAWaitingPlay();

    const WhatIsBeingSaid saying = whatIsBeingSaid();
    stopSaying();

    if (m_showingFullScreen) {
        // The menu bar and the status bar are hidden, and every key still
        // works (10.3, 6.5.7): the menu bar is a way to reach the actions,
        // never the thing that owns them. The picture stands on black
        // (10.2), and the pointer hides itself after two seconds (10.4).
        menuBar()->hide();
        statusBar()->hide();
        showOrHideTheVideoMark();
    } else {
        menuBar()->show();
        statusBar()->setVisible(m_settings.showTheStatusBar());
        showOrHideTheVideoMark();
    }
    m_view->setFullScreen(m_showingFullScreen);
    if (m_folderView != nullptr)
        m_folderView->setInFullScreen(m_showingFullScreen);

    // **The strip takes its own room in a window and lies over the picture
    // in full screen** (9.10.2.1, 9.10.2.2).
    if (m_strip != nullptr) {
        m_strip->setInFullScreen(m_showingFullScreen);
        placeThePictureAndTheStrip();
    }

    // And it is said again, where messages go now.
    sayItAgain(saying);

    if (QAction *entry = anAction(kActionFullScreen))
        entry->setChecked(m_showingFullScreen);
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);

    if (event->type() == QEvent::LanguageChange)
        sayEverythingAgainInTheNewLanguage();

    // **The player's window has come up and taken the focus**, which is the
    // sign that it is there: the busy mark has said enough (12.11.4).
    if (event->type() == QEvent::ActivationChange && !isActiveWindow()
        && m_theVideoIsStarting->isActive())
        stopShowingThatTheVideoIsStarting();

    // The window may be taken into or out of full screen by something that
    // is not this program — a desktop's own shortcut, or anything that
    // resizes the window, which on some systems clears full screen. The
    // menu bar, the status bar and the black background follow the window
    // itself, so the person is never left with an ordinary window that has
    // no menus in it.
    if (event->type() == QEvent::WindowStateChange) {
        noteWhatTheWindowIsWhileItIsOrdinary();
        followTheWindowIntoOrOutOfFullScreen();
    }

    // **The program's own size has changed** (6.9.4). The busy mark's place
    // is as wide as the mark itself, and that was measured when the window
    // was built: at another size it would leave the details sliding
    // sideways at every picture, which is exactly what the place exists to
    // prevent (7.7).
    if (event->type() == QEvent::FontChange) {
        if (m_busyPlace != nullptr && m_busy != nullptr)
            m_busyPlace->setFixedWidth(m_busy->sizeHint().width());

        // The mark is drawn by us and grows with the program's size, so its
        // place in the bar and its corner over the picture are both worked
        // out again (12.11.2).
        putTheMarkInTheBarInItsPlace();
        putTheMarkOverThePictureInItsPlace();
    }
}

void MainWindow::showOrHideTheStatusBar()
{
    // **In full screen it changes the setting and nothing else** (10.3.2):
    // the status bar is not brought over the picture, and the change is
    // seen when full screen is left. Nothing is lost by it, because
    // messages reach the person by the line over the picture either way
    // (10.3.1).
    if (inFullScreen()) {
        const bool wanted = !m_settings.showTheStatusBar();
        m_settings.setShowTheStatusBar(wanted);
        if (QAction *entry = anAction(kActionStatusBar))
            entry->setChecked(wanted);
        theSettingsAreWritten(false);
        return;
    }

    // The message being said follows the status bar, in either direction:
    // turning the bar off must not take a message away with it, and
    // turning it on must not leave the same words standing over the picture
    // (10.3.1).
    const WhatIsBeingSaid saying = whatIsBeingSaid();
    stopSaying();

    const bool showing = !statusBar()->isVisible();
    statusBar()->setVisible(showing);
    showOrHideTheVideoMark();
    sayItAgain(saying);
    m_settings.setShowTheStatusBar(showing);
    if (QAction *entry = anAction(kActionStatusBar))
        entry->setChecked(showing);
    theSettingsAreWritten(false);
}

void MainWindow::updateTheStatusBar()
{
    if (m_pictureOnScreen.isEmpty()) {
        m_path->clear();
        m_count->clear();
        m_pixels->clear();
        m_onDisk->clear();
        m_zoom->clear();
        return;
    }

    m_path->setText(textForDisplay(m_pictureOnScreen));

    // Which picture of how many, in the middle (6.3). While the folder has
    // not been read yet there is no count to show, and nor is there for a
    // picture the folder does not list — a hidden file, or one it leaves
    // out (8.7.1). The number is of the picture that can be **seen**, which
    // is not always the place the person has moved to (7.7.1, 14.2).
    const int number = m_folder.hasBeenListed() ? m_folder.numberOf(m_pictureOnScreen) : 0;
    m_count->setText(number > 0 ? tr("%1 of %2").arg(number).arg(m_folder.count())
                                : QString());

    const QSize pixels = m_view->pictureSize();
    m_pixels->setText(pixels.isEmpty()
                          ? QString()
                          : tr("%1 × %2").arg(pixels.width()).arg(pixels.height()));

    // Its size on disk, as the folder listing already said. **Nothing here
    // asks the disk**: the listing is read away from this thread (1.4.2,
    // OR-5), and a picture it does not yet hold leaves the field empty until
    // the listing arrives, which is a moment later. A file on a hung mount
    // would otherwise stop the window from drawing at all.
    qint64 bytes = 0;
    for (const FolderEntry &entry : m_folder.entries()) {
        if (entry.path == m_pictureOnScreen) {
            bytes = entry.size;
            break;
        }
    }
    // Written as 6.3.3 writes it: `2.4 MB`, the thousand-based form with one
    // figure after the point — not Qt's default `2.40 MiB`. The program
    // ships in English alone (16.7), so the point is a point on every
    // machine.
    m_onDisk->setText(bytes > 0 ? QLocale::c().formattedDataSize(bytes, 1,
                                                                 QLocale::DataSizeSIFormat)
                                : QString());

    m_zoom->setText(tr("%1%").arg(m_view->zoomAsAPercentage()));
}

void MainWindow::updateTitle()
{
    // **The title bar reads the program and its version, and nothing else**
    // (6.2): a person can see at a glance which one they are running
    // (6.2.1), and which picture of how many they are looking at stands in
    // the status bar, where the picture's own things are (6.3).
    setWindowTitle(theProgramAndItsVersion());
}

void MainWindow::stopSaying()
{
    m_theOffer.clear();
    m_message->whenClicked(nullptr);
    m_message->clear();
    m_message->hide();
    m_details->show();
    m_messageTimer->stop();
    m_line->clearIt();
}

void MainWindow::stopSayingItIsBeingRead()
{
    m_beingRead.clear();
    showTheBusyMark(false);
    m_sayWhatIsBeingRead->stop();

    // The picture is there, so "Reading it" is no longer true. Anything
    // somebody else has said in the meantime stands.
    if (m_theReadingMessageIsShown) {
        m_theReadingMessageIsShown = false;
        stopSaying();
    }
}

QString MainWindow::messageNow() const
{
    // Whichever place is saying it (10.3.1).
    return theStatusBarIsOnTheScreen() ? m_message->text() : m_line->wordsNow();
}

bool MainWindow::somethingIsBeingRead() const
{
    return !m_beingRead.isEmpty();
}

QString MainWindow::zoomNow() const
{
    return m_zoom->text();
}

bool MainWindow::readerHolds(const QString &path) const
{
    const PictureWanted wanted = wantedFor(path);
    return m_loader.held().holds(wanted.path, wanted.fileSize, wanted.changed);
}

PictureWanted MainWindow::wantedFor(const QString &path) const
{
    PictureWanted wanted;
    wanted.path = path;
    for (const FolderEntry &entry : m_folder.entries()) {
        if (entry.path == path) {
            wanted.fileSize = entry.size;
            wanted.changed = entry.changed;
            break;
        }
    }
    return wanted;
}

// --- The double-click that starts the video (chapter 12) -----------------

void MainWindow::lookForTheVideoBehindThisPicture()
{
    // **Asked for every picture as it opens** (12.11.1), so that the mark
    // can say at once whether there is a video behind it. The reading is
    // the same one a double-click uses, on the same thread of its own, and
    // the answer is kept with the picture — so a double-click after this
    // reads nothing at all and answers in the same breath.
    //
    // The picture itself is never waited for: it is already on the screen
    // by the time this is asked (OR-5, 4.2).
    if (m_pictureOnScreen.isEmpty()) {
        m_theMarkIsFor.clear();
        m_thisPictureCarriesAVideo = false;
        showOrHideTheVideoMark();
        return;
    }

    // **The file as it is now**, not merely its name: a picture written
    // again under the same name — a turn saved, a file replaced — is asked
    // about again, or its mark would go on saying what was true of the file
    // before it (12.3.2).
    const PictureWanted wanted = wantedFor(m_pictureOnScreen);
    if (m_theMarkIsFor == m_pictureOnScreen && m_theMarkIsForSize == wanted.fileSize
        && m_theMarkIsForChanged == wanted.changed) {
        return; // already asked about this very file
    }

    // **The mark goes the moment the picture does**, before anything else:
    // what is known is known about the picture before this one, and a mark
    // left standing would say of this picture what was true of that one
    // (12.11.2). Stepping through a folder showed the mark of the picture
    // before on every picture that had none.
    m_thisPictureCarriesAVideo = false;
    showOrHideTheVideoMark();

    // One reading at a time (12.3.1.1). What is in flight is for another
    // picture, and the answer to it brings us back here.
    if (m_theReadingInFlight != 0)
        return;

    // **Whoever was waiting for this picture waits for this reading**, and
    // it is worked out **before** the asking, not after: a key pressed or a
    // double-click made while another picture was being read is not
    // dropped, and a kept answer — or a thread that has stopped answering —
    // comes back inside the ask itself, so anybody written down after it
    // would be waiting for something that had already happened.
    WhoIsWaiting who = WhoIsWaiting::TheMarkAlone;

    if (m_playWhenWeKnow) {
        m_playWhenWeKnow = false;

        // It was asked for one picture and no other: a person who pressed
        // the key and then stepped on did not ask for this one's video.
        if (m_playWhenWeKnowFor == m_pictureOnScreen)
            who = WhoIsWaiting::ThePlay;
        m_playWhenWeKnowFor.clear();
    }
    if (m_theDoubleClickWhenWeKnow) {
        m_theDoubleClickWhenWeKnow = false;
        if (m_doubleClickedOn == m_pictureOnScreen && m_doubleClickedInFullScreen == inFullScreen())
            who = WhoIsWaiting::TheDoubleClick;
    }

    askForTheBlockBehindIt(who);
}

quint64 MainWindow::askForTheBlockBehindIt(WhoIsWaiting who)
{
    // **The one place that asks at all.** Which reading is in flight, and
    // of which picture, is written down here and nowhere else: the mark,
    // Play video and the double-click all wait on whichever one it is,
    // whoever started it. Working that out in three places instead was the
    // cause of three faults in a row.
    //
    // **Everybody waiting is written down before the asking**, because a
    // kept answer comes back inside the ask itself: a waiter written down
    // after it would be waiting for something that had already happened,
    // and nothing would ever come of it.
    const PictureWanted wanted = wantedFor(m_pictureOnScreen);

    ++m_doubleClicks;
    const quint64 reading = m_doubleClicks;

    m_theReadingInFlight = reading;
    m_theReadingIsOf = m_pictureOnScreen;

    m_theMarkWaitedFor = reading;
    m_theMarkIsFor = m_pictureOnScreen;
    m_theMarkIsForSize = wanted.fileSize;
    m_theMarkIsForChanged = wanted.changed;

    if (who == WhoIsWaiting::ThePlay)
        m_thePlayWaitedFor = reading;
    if (who == WhoIsWaiting::TheDoubleClick)
        m_theDoubleClickWaitedFor = reading;

    m_sheet.ask(wanted.path, wanted.fileSize, wanted.changed, reading);
    return reading;
}

void MainWindow::letGoOfAWaitingPlay()
{
    m_thePlayWaitedFor = 0;
    m_playWhenWeKnow = false;
    m_playWhenWeKnowFor.clear();
}

void MainWindow::showOrHideTheVideoMark()
{
    // **One mark, in whichever place the person can see** (12.11.2): the
    // status bar while it is on the screen, and the picture itself while it
    // is not — in full screen, and in a window whose status bar was turned
    // off, which is the same rule the line of 10.3.1 follows.
    // Not while the folder view is open: the picture is not what is on the
    // screen then (9.1).
    const bool thereIsOne = m_thisPictureCarriesAVideo && !m_pictureOnScreen.isEmpty() && !theFolderViewIsOpen();
    const bool theBarIsThere = statusBar()->isVisible();

    if (m_markInTheBar != nullptr)
        m_markInTheBar->setVisible(thereIsOne && theBarIsThere);

    if (m_markOverThePicture != nullptr) {
        m_markOverThePicture->setVisible(thereIsOne && !theBarIsThere);
        if (thereIsOne && !theBarIsThere) {
            putTheMarkOverThePictureInItsPlace();
            m_markOverThePicture->raise();
        }
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // **The mark in the bar follows the bar and its own place**: the bar
    // changes height with the program's size and the theme, and the place
    // moves whenever the words beside it change width.
    const bool theBar = m_markInTheBar != nullptr && watched == m_markInTheBar->parentWidget();
    const bool itsPlace = m_markInTheBarPlace != nullptr && watched == m_markInTheBarPlace;
    if ((theBar || itsPlace)
        && (event->type() == QEvent::Resize || event->type() == QEvent::Move
            || event->type() == QEvent::LayoutRequest)) {
        putTheMarkInTheBarInItsPlace();
    }

    // **The folder view fills the place of the picture** (9.1), whatever
    // size that place is.
    if (watched == m_view && event->type() == QEvent::Resize && m_folderView != nullptr)
        m_folderView->setGeometry(m_view->rect());

    // **The picture and the strip share the central place**, whatever size
    // it is (9.10.2).
    if (watched == m_pictureArea && event->type() == QEvent::Resize)
        placeThePictureAndTheStrip();
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::putTheMarkInTheBarInItsPlace()
{
    if (m_markInTheBar == nullptr || m_markInTheBarPlace == nullptr)
        return;

    // From one pixel under the top of the bar to one above its bottom, and
    // as wide as it is tall. The width of the place depends on the bar's
    // height alone, never the other way round, so setting it cannot make
    // the bar change again.
    QWidget *theBar = m_markInTheBar->parentWidget();
    const QRect inside = theBar->contentsRect();
    const int across = qMax(VideoMark::kSmallestMark, inside.height() - 2);
    if (m_markInTheBarPlace->width() != across)
        m_markInTheBarPlace->setFixedWidth(across);

    const QPoint where = m_markInTheBarPlace->mapTo(theBar, QPoint(0, 0));
    const QRect itsRoom(where.x(), inside.top() + (inside.height() - across) / 2, across, across);
    if (m_markInTheBar->geometry() != itsRoom)
        m_markInTheBar->setGeometry(itsRoom);
    m_markInTheBar->raise();
}

void MainWindow::putTheMarkOverThePictureInItsPlace()
{
    if (m_markOverThePicture == nullptr || m_view == nullptr)
        return;

    // The top right corner of the picture area, a little in from both
    // edges, and it grows with the program's own size because its own
    // measurements do (6.9).
    const QSize wants = m_markOverThePicture->sizeHint();
    const int away = qMax(6, wants.width() / 2);

    // **Never off the left of the picture.** The mark is four times the
    // words, so at a large scale in a narrow window the corner it wants is
    // further left than the window begins; then it simply sits at the
    // left edge rather than half out of sight.
    const int across = qMax(0, m_view->width() - wants.width() - away);
    const int down = qMax(0, qMin(away, m_view->height() - wants.height()));
    m_markOverThePicture->setGeometry(across, down, wants.width(), wants.height());
}

void MainWindow::playTheVideo()
{
    // **Plays the video this picture carries, from its beginning** (12.11).
    // A key, or a click on the mark; both come here.
    m_view->dropAWaitingClick();

    // **In the folder view it is the picture selected there** (9.4.2).
    if (theFolderViewIsOpen()) {
        playTheVideoOfTheSelected();
        return;
    }

    if (m_pictureOnScreen.isEmpty()) {
        say(tr("No picture open (%1 to open one)").arg(theKeyFor(kActionOpenPicture)));
        return;
    }

    // **It is always asked**, even on a picture whose mark says it carries
    // nothing: the answer to that question is kept, so asking again costs
    // no reading at all — and a reading that was given up on, which also
    // left no mark, is tried once more rather than leaving the key dead for
    // as long as the person stays on that picture (12.3.2).
    //
    // One reading at a time (12.3.1.1). An answer on its way for this same
    // picture is waited for; one for another picture is followed by a
    // reading of this one, and this press waits for that.
    // **The last thing the person asked for is what happens.** A
    // double-click waiting for an answer asked for a moment in the video;
    // this asks for its beginning, and it came later, so that one is let
    // go rather than both being answered.
    m_theDoubleClickWaitedFor = 0;
    m_theDoubleClickWhenWeKnow = false;

    if (m_theReadingInFlight != 0) {
        // A reading of this same picture — whoever started it — is what
        // this press waits for. One of another picture is followed by a
        // reading of this one, and this press waits for that instead.
        if (m_theReadingIsOf == m_pictureOnScreen) {
            m_thePlayWaitedFor = m_theReadingInFlight;
        } else {
            m_playWhenWeKnow = true;
            m_playWhenWeKnowFor = m_pictureOnScreen;
        }
        return;
    }

    // Nothing of an earlier press is left standing: this one asks for
    // itself, and a press that was still waiting on some other reading has
    // been answered by this one.
    letGoOfAWaitingPlay();
    askForTheBlockBehindIt(WhoIsWaiting::ThePlay);
}

void MainWindow::onDoubleClicked(const QPointF &inThePicture)
{
    // Nothing happens at this instant. Reading the block touches a disk, so
    // it is done away from this thread and the answer decides what the
    // double-click meant (12.3.1.1).
    if (m_pictureOnScreen.isEmpty()) {
        toggleFullScreen();
        return;
    }

    // **A second double-click while the first is still being answered is
    // ignored** (12.3.1.1), and ignored means the first one still happens:
    // nothing of what the first is waiting for may be overwritten here, or
    // both would be lost and the person would get no video and no full
    // screen at all.
    //
    // **The reading in flight may not be anybody's double-click**, though:
    // every picture is read as it opens, for the mark (12.11.1), and a
    // double-click made in that moment — the commonest thing there is,
    // right after a picture appears — must not be thrown away with it.
    if (m_theReadingInFlight != 0 && m_theDoubleClickWaitedFor != 0)
        return;

    m_doubleClickedAt = inThePicture;
    m_doubleClickedOn = m_pictureOnScreen;
    m_doubleClickedInFullScreen = inFullScreen();

    // **The last thing the person asked for is what happens** (the same
    // rule as in `playTheVideo`): a Play waiting for an answer is let go,
    // since this double-click came after it.
    letGoOfAWaitingPlay();

    if (m_theReadingInFlight != 0) {
        // A reading of this same picture is what this double-click waits
        // for; one of another picture is followed by a reading of this one.
        if (m_theReadingIsOf == m_pictureOnScreen)
            m_theDoubleClickWaitedFor = m_theReadingInFlight;
        else
            m_theDoubleClickWhenWeKnow = true;
        return;
    }

    askForTheBlockBehindIt(WhoIsWaiting::TheDoubleClick);
}

void MainWindow::onTheSheetAnswered(quint64 request,
                                    const QString &path,
                                    const SheetData &data,
                                    int transformation,
                                    const QSize &storedSize)
{
    // Nothing is in flight any more, whoever had been waiting for it.
    if (request == m_theReadingInFlight) {
        m_theReadingInFlight = 0;
        m_theReadingIsOf.clear();
    }

    // **What the block says about the picture on the screen** (12.11.1),
    // whoever asked for it: the mark is drawn from this, and a second ask
    // for the same picture never reads the file again.
    if (request == m_theMarkWaitedFor && path == m_pictureOnScreen) {
        m_theMarkWaitedFor = 0;
        m_thisPictureCarriesAVideo = !data.video.isEmpty();
        showOrHideTheVideoMark();
    }

    // **Play video was waiting for this one** (12.11): from the beginning,
    // whatever thumbnail may be under any pointer.
    if (request == m_thePlayWaitedFor) {
        m_thePlayWaitedFor = 0;
        if (path == m_pictureOnScreen && !data.video.isEmpty()) {
            startThisVideo(data.video, 0.0, request, m_pictureOnScreen);
            lookAgainIfTheMarkIsForAnotherPicture();
            return;
        }
    }

    // The picture moved on while this was being read, so the mark is for
    // one that is no longer on the screen: it is asked for again, and not
    // from inside this call, since a kept answer comes back in the same
    // breath as the asking.
    lookAgainIfTheMarkIsForAnotherPicture();

    // **An answer that arrives too late is thrown away** (12.3.1.2): the
    // person has double-clicked again, moved to another picture, or gone
    // into or out of full screen meanwhile. It belongs to the picture that
    // was double-clicked and to no other, so nothing happens at all.
    if (request != m_theDoubleClickWaitedFor)
        return;
    if (path != m_pictureOnScreen || path != m_doubleClickedOn)
        return;
    if (inFullScreen() != m_doubleClickedInFullScreen)
        return;

    m_theDoubleClickWaitedFor = 0;

    // From here on the video is being looked for, which takes up to a
    // second, and the person may move on inside it. What they do then tells
    // the video start that nobody wants it any more (12.3.1.2).
    const int which = whichFrameWasClicked(data, m_doubleClickedAt, storedSize, transformation);
    if (which < 0) {
        // No block, a damaged one, the margin of a sheet, the gap between
        // two thumbnails, or a point outside the picture altogether: the
        // double-click is the one of 12.2.2 and nothing is said (12.4.3,
        // 12.8.4).
        toggleFullScreen();
        return;
    }

    startThisVideo(data.video, data.frames.at(which).seconds, request, m_pictureOnScreen);
}

void MainWindow::startThisVideo(const QString &video, double seconds, quint64 request, const QString &sheet)
{
    // **The player is whatever Settings > Videos names** (12.7.1), with the
    // line of words the person wrote for it. In one place, so that a
    // double-click and Play video can never come to differ.
    showThatTheVideoIsStarting();
    m_video.start(video, theVideoBesideTheSheet(video, sheet), seconds, request,
                  m_settings.thePlayerWanted());
}

void MainWindow::lookAgainIfTheMarkIsForAnotherPicture()
{
    if (m_theMarkIsFor == m_pictureOnScreen)
        return;

    // Never from inside the answering itself: a kept answer is given back
    // in the same call as the asking, and this would then call itself.
    QTimer::singleShot(0, this, &MainWindow::lookForTheVideoBehindThisPicture);
}

void MainWindow::onTheVideoWasAskedFor(quint64 request,
                                      int result,
                                      const QString &video,
                                      const QString &reason)
{
    Q_UNUSED(request)

    // No player is coming, whatever is said about it below: the start failed,
    // or the desktop is showing its own window instead (12.11.4).
    if (VideoStartResult(result) != VideoStartResult::Started)
        stopShowingThatTheVideoIsStarting();

    switch (VideoStartResult(result)) {
    case VideoStartResult::Started:
        // The video is running. Nothing is said: the person asked for a video
        // and they have one. **The busy mark stays** until its window takes
        // the focus, or for ten seconds at most (12.11.4).
        m_thePlayerWasStarted = true;
        return;

    case VideoStartResult::NotOnThisMachine:
        // A sheet carries the path of the machine that made it, so the path
        // it gave is named (12.8.1). It is somebody else's writing, so it
        // is shown as plain text and cut (14.10).
        say(tr("Video not found: %1").arg(video));
        return;

    case VideoStartResult::NoPlayer:
        // The player the settings name is not there any more (12.8.2).
        // **Nothing is started and the video is never handed to the
        // system**, and the person is pointed at the page where any player
        // at all can be chosen by hand (13.5.1.3). **Each of these three
        // says which of them it was and names the kind of video**, as 12.8.2
        // asks.
        sayItCannotBeDone(tr("The chosen video player was not found."),
                          tr("Choose another in Settings > Videos."));
        return;

    case VideoStartResult::NoAssociatedPlayer:
        // This machine says nothing at all about that kind of video (12.8.2).
        sayItCannotBeDone(tr("No program is associated with %1 videos.")
                              .arg(theKindOfVideo(video)),
                          tr("Choose a player in Settings > Videos."));
        return;

    case VideoStartResult::TheDesktopWasAskedToChoose:
        // This machine says nothing at all about that kind of video, so the
        // desktop is showing its own Open with dialog (12.8.2.1). It opens
        // this one video itself, from its beginning; from then on the kind
        // is associated and every later video starts at the moment asked
        // for.
        // It says what is true whichever way the desktop answers: a desktop
        // that shows its chooser and one that simply opens the video both
        // start this one at its beginning.
        say(tr("No program is set for %1 videos. Choose one in the window that opened; this video then "
               "starts at its beginning.")
                .arg(theKindOfVideo(video)));
        return;

    case VideoStartResult::TheMachinesPlayerCannotBeUsed:
        // It names one, and it is not a program this one will run: a shell,
        // or a command that needs settings put around it (12.7.2.3, 12.8.2).
        sayItCannotBeDone(tr("The associated %1 player cannot be started safely.")
                              .arg(theKindOfVideo(video)),
                          tr("Choose a player in Settings > Videos."));
        return;

    case VideoStartResult::TheQuoteInTheLineIsNotClosed:
        // The line of words is the person's own writing, so they can see
        // what is wrong and mend it (12.8.6).
        sayItCannotBeDone(tr("Unclosed quote in the command line."),
                          tr("Correct it in Settings > Videos."));
        return;

    case VideoStartResult::TheLineIsTooLong:
        sayItCannotBeDone(tr("The command line is too long."),
                          tr("Correct it in Settings > Videos."));
        return;

    case VideoStartResult::WouldNotStart:
        // The player is there and it refused to run, with the system's own
        // words after our own sentence (12.8.3, 14.4).
        sayItCannotBeDone(tr("The video player would not start."), reason);
        return;
    }
}

QString MainWindow::theKindOfVideo(const QString &video)
{
    // How a kind of video is named to a person, in the one place that says
    // so: the ending with its dot, out of the video's own path. It is
    // somebody else's writing, so only the ending is used and nothing of
    // the path itself (14.10).
    const QString ending = QFileInfo(video).suffix().toLower();
    if (ending.isEmpty())
        return tr("video");
    return QLatin1Char('.') + ending;
}

void MainWindow::sayItCannotBeDone(const QString &what, const QString &andThen)
{
    // **A message box, and every one of these is said plainly** (12.8): the
    // person asked for a video and did not get one, so they are told why and
    // what to do about it (G-2, D-005).
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(theProgramAndItsVersion());
    box.setText(what);
    if (!andThen.isEmpty())
        box.setInformativeText(andThen);
    box.setStandardButtons(QMessageBox::Close);
    box.exec();
}

void MainWindow::showPicture(const QString &path)
{
    // **The person has asked for another picture, and that is the moment
    // the double-click before it stops meaning anything** (12.3.1.2) — not
    // when the new picture arrives, which can be a moment later: until then
    // the old picture is still the one on the screen, and a video would
    // start under a picture the person has already left.
    if (path != m_pictureOnScreen) {
        m_theDoubleClickWaitedFor = 0;
        m_theDoubleClickWhenWeKnow = false;
        letGoOfAWaitingPlay();
        m_video.nobodyWantsItAnyMore();
        stopShowingItUnlessThePlayerIsComing();
    }

    // The place in the folder moves the moment the person asks for a
    // picture, and not when it arrives. A damaged picture must not block the
    // way past it: a folder full of damaged files can be walked through from
    // end to end (14.2).
    //
    // It moves only onto a picture the listing really holds. A path that is
    // not in it — one that does not exist, one that is no picture, a hidden
    // name — would otherwise leave the place nowhere, and next would jump to
    // the first picture of the folder instead of going on from where the
    // person stands. A picture somewhere else, and anything asked for before
    // the folder has been read, waits for its answer: `onLoaded` settles the
    // place when the picture really arrives.
    if (m_folder.hasBeenListed() && m_folder.numberOf(path) > 0) {
        m_folder.showing(path);
        tellTheViewWhereOneCanGo();
    }

    // The window keeps showing the previous picture, with a small busy mark
    // in the status bar: the window is never blank or white between two
    // pictures (7.7). The title bar and the status bar still describe the
    // picture on the screen until the new one is really there (7.7.1).
    m_beingRead = path;
    showTheBusyMark(true);
    m_sayWhatIsBeingRead->start();

    m_view->dropAWaitingClick();
    m_loader.show(wantedFor(path));
}

void MainWindow::goTo(const QString &path)
{
    if (path.isEmpty())
        return;
    m_droppedLeft.clear();
    m_droppedInAll = 0;
    m_othersLeft = 0;
    showPicture(path);
}

void MainWindow::onLoaded(const QString &path, const QImage &image)
{
    stopSayingItIsBeingRead();

    // Another picture is on the screen, so a video still being looked for
    // belongs to a picture the person has left: it is dropped and no video
    // starts (12.3.1.2).
    if (path != m_pictureOnScreen) {
        m_video.nobodyWantsItAnyMore();
        stopShowingItUnlessThePlayerIsComing();
    }

    // **The slideshow's own change gets its transition** (10.7.7): the
    // picture as it stood, and the new one as it now stands, blended over
    // the top for the transition time. A picture reached by hand changes at
    // once.
    const bool aTransition = m_slideshow->isOn() && m_theSlideshowAskedForIt && !theFolderViewIsOpen()
                             && m_slideshowSettings.transition != Transition::None && m_view->isVisible()
                             && !m_view->pictureSize().isEmpty();
    const QPixmap before = aTransition ? m_view->grab() : QPixmap();
    m_theSlideshowAskedForIt = false;

    m_pictureOnScreen = path;
    m_view->showImage(image);

    if (aTransition) {
        Transition kind = m_slideshowSettings.transition;
        if (kind == Transition::Random) {
            const QList<Transition> &ten = theTransitionsRandomChoosesFrom();
            kind = ten.at(int(QRandomGenerator::global()->bounded(quint32(ten.size()))));
        }
        placeTheSlideshowLayers();
        m_transition->run(before, m_view->grab(), kind, m_slideshowSettings.transitionMilliseconds);
        m_slideshowTexts->raise();
        m_line->raise();
    }

    // **Its time starts now it is on the screen** (10.7.4).
    if (m_slideshow->isOn()) {
        m_slideshow->startTheTimeAgain();
        showTheSlideshowTexts();
    }

    // **The picture being shown is marked in the strip**, and kept in sight
    // (9.10.1).
    if (theStripIsShown())
        m_strip->markThis(path);
    m_waitingForTheSavedPicture.clear();
    sayWhetherTheTurnCanBeSaved();

    // **The picture is on the screen first**, and only then is the block
    // behind it looked for (4.2, 12.11.1): it decides whether the mark is
    // shown, and nothing waits on it.
    lookForTheVideoBehindThisPicture();

    // The folder of the picture that is open is the folder being browsed,
    // and opening a picture in another folder changes it (8.1).
    //
    // **A picture the listing already holds is in the folder being
    // browsed**, wherever below it the picture lies. A folder opened with
    // its sub-folders holds pictures whose own folder is one of those
    // sub-folders; comparing folder paths alone took the first of them for
    // "another folder" and narrowed the whole listing down to it.
    const QString folder = QFileInfo(path).absolutePath();
    const bool inTheListing = m_folder.numberOf(path) > 0;

    // **Opened by hand, it reads its own folder alone** (8.1.1): the folder
    // being browsed went below itself only because Open folder said so, and
    // that was for that folder, not for a file opened afterwards.
    const bool byHand = !m_openedByHand.isEmpty() && path == m_openedByHand;
    if (byHand)
        m_openedByHand.clear();
    const bool aloneThisTime = byHand && m_browsingWithWhatIsBelow;

    if ((folder != m_folder.folderPath() && !inTheListing) || aloneThisTime) {
        const FolderSort sort = m_folder.sort();
        const SortDirection direction = m_folder.direction();
        m_folder = Folder();
        m_folder.setOrder(sort, direction);
        m_folder.showing(path);
        m_loader.forgetWhatIsHeld();
        m_folderAskedFor = folder;
        listThisFolder(folder, false);
        watchThisFolder(folder);
        theFolderChanged();
    } else {
        if (m_folder.numberOf(path) != m_folder.currentNumber() || m_folder.current() != path)
            m_folder.showing(path);

        // A folder that went away took its watch with it, so it is asked for
        // again whenever a listing of it arrives: a drive pulled out and
        // plugged back in would otherwise never be watched again (8.7, 8.8).
        // The one that does the watching knows whether it is already
        // watching this folder, so asking costs nothing. It is the folder
        // being browsed that is watched, not the sub-folder this picture
        // happens to lie in, so the watch keeps every folder of the walk.
        watchThisFolder(m_folder.folderPath());
    }

    rememberThisPicture(path);
    updateTitle();
    updateTheStatusBar();
    tellTheViewWhereOneCanGo();
    readAroundTheOneShown();

    // The count of what was left is said once the picture is really there
    // (5.3, 5.7).
    m_droppedLeft.clear();
    if (m_othersLeft > 0)
        say(tr("Opened the first picture; %1 not opened").arg(m_othersLeft));
    m_othersLeft = 0;
}

void MainWindow::onFailed(const QString &path, LoadFailure failure, const QString &reason)
{
    stopSayingItIsBeingRead();

    // **A picture that cannot be read has its turn, with its message, and
    // the slideshow goes on** (10.7.4).
    m_theSlideshowAskedForIt = false;
    if (m_slideshow->isOn())
        m_slideshow->startTheTimeAgain();

    // A folder, wherever it came from, shows its first picture (5.2, 5.7).
    // The reader is what found out that it is a folder, away from the window
    // (1.4.2), so nothing here had to touch the disk to learn it.
    if (failure == LoadFailure::IsAFolder) {
        m_droppedLeft.clear();
        m_droppedInAll = 0;
        m_othersLeft = 0;
        openThisFolder(path);
        return;
    }

    // Several files were dropped and this one was not a picture: the next is
    // tried, and nothing is said about the ones passed over (5.7).
    if (!m_droppedLeft.isEmpty()) {
        tryTheNextDropped();
        return;
    }

    m_othersLeft = 0;
    m_droppedInAll = 0;

    const QString whole = textForDisplay(path);
    const QString name = textForDisplay(QFileInfo(path).fileName());
    switch (failure) {
    case LoadFailure::NotThere:
        // A remembered picture that has gone is taken off the list the
        // moment the reader says it is not there (6.5.9.2).
        forgetThisPicture(path);
        say(tr("Cannot find that file: %1").arg(whole));
        break;
    case LoadFailure::IsAFolder:
        break; // answered above
    case LoadFailure::NotAPlainFile:
        say(tr("That file cannot be opened: %1").arg(whole));
        break;
    case LoadFailure::CouldNotBeRead:
        // The program's own sentence, and then the system's words for why,
        // as a second string: the sentence is translated once however many
        // reasons there turn out to be (14.4). A reason the system does not
        // give leaves the sentence alone.
        say(reason.isEmpty()
                ? tr("The picture could not be read: %1.").arg(name)
                : tr("The picture could not be read: %1.").arg(name) + QLatin1Char(' ')
                      + textForDisplay(reason));
        break;
    case LoadFailure::TooLargeForThisMachine:
        say(tr("Picture too large: %1").arg(name));
        break;
    }
}

void MainWindow::onListed(const QString &folder,
                          const QList<FolderEntry> &entries,
                          bool theFolderIsThere)
{
    if (folder != m_folderAskedFor)
        return; // a listing for a folder we have left

    // The folder itself has vanished, for example because a drive was
    // pulled out: the picture stays on the screen, the status bar says so,
    // and what we knew about the folder is left alone rather than emptied
    // (8.8).
    if (!theFolderIsThere) {
        const bool itWasChosen = folder == m_waitingForFirstOf;
        m_waitingForFirstOf.clear();
        say(tr("Folder no longer exists: %1").arg(textForDisplay(folder)));

        // A folder the person chose and that is not there leaves them where
        // they were, so what we ask about goes back to the folder being
        // browsed. A folder being browsed that has vanished keeps its own,
        // because it is still the one being browsed (8.8).
        if (itWasChosen)
            theFolderWeAreInIsTheOneWeAskAbout();
        return;
    }

    const bool itIsTheOneWeWaitFor = !m_waitingForFirstOf.isEmpty()
                                     && folder == m_waitingForFirstOf;

    // A folder was asked for and this is its listing: its first picture is
    // what the person asked to see (5.2).
    if (itIsTheOneWeWaitFor) {
        m_waitingForFirstOf.clear();
        if (entries.isEmpty()) {
            // The folder being browsed is left as it was, so the person
            // keeps the picture and the folder they had.
            say(tr("No pictures in that folder: %1").arg(textForDisplay(folder)));
            theFolderWeAreInIsTheOneWeAskAbout();
            return;
        }

        const FolderSort sort = m_folder.sort();
        const SortDirection direction = m_folder.direction();
        m_folder = Folder();
        m_folder.setOrder(sort, direction);
        m_loader.forgetWhatIsHeld();
    }

    m_folder.take(folder, entries);
    m_browsingWithWhatIsBelow = m_askingWithWhatIsBelow;
    watchThisFolder(folder);
    theFolderChanged();

    if (itIsTheOneWeWaitFor) {
        {
            // The first picture of that folder in the order being used, not
            // the first the file system happened to hand us (5.2, 8.2).
            tellTheViewWhereOneCanGo();
            showPicture(m_folder.entries().first().path);
            return; // the rest is worked out when it is really on the screen
        }
    }

    // **Nothing on the screen changes because a listing arrived without the
    // picture being shown in it** (8.7): the picture stays, the title keeps
    // its number and the status bar keeps its count, and the person finds
    // out by moving, which lands them on a picture that is really there.
    //
    // When the listing does hold it, the title and the status bar are worked
    // out again, which is how the count and the size on disk appear the
    // moment the folder has been read (6.2, 6.3.2).
    if (m_folder.numberOf(m_pictureOnScreen) > 0) {
        updateTitle();
        updateTheStatusBar();
    }

    // "The folder is still being read" is no longer true: the listing is
    // here. Anything somebody else has said in the meantime stands, which is
    // what the mark is for.
    if (m_theReadingMessageIsShown && m_beingRead.isEmpty()) {
        m_theReadingMessageIsShown = false;
        stopSaying();
    }

    tellTheViewWhereOneCanGo();
    readAroundTheOneShown();
}

void MainWindow::watchThisFolder(const QString &folder)
{
    m_lister.watch(folder);
}

void MainWindow::listAgainSoon()
{
    // Reading it again happens away from the window, as in 8.4 (8.7.2). The
    // timer is not restarted by a further change: a folder being written to
    // without pause would otherwise never be read again at all, and it is
    // read at most once every sixth of a second either way.
    if (!m_listAgain->isActive())
        m_listAgain->start();
}

void MainWindow::tellTheViewWhereOneCanGo()
{
    // **With Loop images on there is no end**: at the last picture, next
    // goes to the first, so both arrows always have somewhere to go. A
    // folder of one picture is the exception — going round it arrives where
    // it started — and there both arrows are gone.
    const bool ready = m_folder.hasBeenListed();
    const bool goingRound = m_settings.loopImages() && m_folder.count() > 1;
    m_view->setWhereOneCanGo(ready && (goingRound || !m_folder.isAtFirst()),
                             ready && (goingRound || !m_folder.isAtLast()));

    // A listing, or a picture handed over by a second start, can arrive
    // while a menu stands open. Then what is greyed is put right at once,
    // so that nobody reads a stale menu; with no menu open there is nothing
    // to grey, and greying then would only take the keys away (6.5.8).
    if (QApplication::activePopupWidget())
        updateWhatCanBeDone();
}

void MainWindow::updateWhatCanBeDone()
{
    // An action that cannot be done now is greyed, **and the key says why in
    // the status bar for the person who tries it instead** (6.5.8). Both
    // halves of that are needed, and they pull against each other: Qt does
    // not fire a disabled action's shortcut, so an action left disabled has
    // a key that does nothing and says nothing.
    //
    // So the greying lasts exactly as long as a menu is open, which is the
    // only time a person can see it. `letEveryKeyWorkAgain` undoes it when
    // the menu closes, and the keys then reach the actions and say why.
    const bool aPicture = !m_pictureOnScreen.isEmpty();
    for (const QLatin1String which : {kActionShowInFileManager, kActionCopyPath}) {
        if (QAction *action = anAction(which))
            action->setEnabled(aPicture);
    }
    const bool somethingToLookAt = !m_view->pictureSize().isEmpty();
    if (QAction *copy = anAction(kActionCopyPicture))
        copy->setEnabled(somethingToLookAt);

    // Everything of the view needs a picture to work on (6.5.8).
    for (const QLatin1String which : {kActionResetTheView,
                                      kActionActualSize,
                                      kActionFitToWindow,
                                      kActionTurnRight,
                                      kActionTurnLeft,
                                      kActionPanLeft,
                                      kActionPanRight,
                                      kActionPanUp,
                                      kActionPanDown}) {
        if (QAction *action = anAction(which))
            action->setEnabled(somethingToLookAt);
    }
    for (QAction *zoom : {m_zoomIn, m_zoomOut}) {
        if (zoom)
            zoom->setEnabled(somethingToLookAt);
    }

    const bool ready = m_folder.hasBeenListed();
    const bool back = ready && !m_folder.isAtFirst();
    const bool forward = ready && !m_folder.isAtLast();
    for (const QLatin1String which :
         {kActionPreviousPicture, kActionTenPicturesBack, kActionFirstPicture}) {
        if (QAction *action = anAction(which))
            action->setEnabled(back);
    }
    for (const QLatin1String which :
         {kActionNextPicture, kActionTenPicturesOn, kActionLastPicture}) {
        if (QAction *action = anAction(which))
            action->setEnabled(forward);
    }
    if (QAction *goTo = anAction(kActionGoTo))
        goTo->setEnabled(ready && m_folder.count() > 0);

    applyWhatTheFolderViewAllows();
}

void MainWindow::letEveryKeyWorkAgain()
{
    // Every action is live again the moment no menu is open, so that its key
    // reaches it and says why it cannot be done (6.5.8).
    for (QAction *action : std::as_const(m_actions)) {
        if (action)
            action->setEnabled(true);
    }
    for (QAction *zoom : {m_zoomIn, m_zoomOut}) {
        if (zoom)
            zoom->setEnabled(true);
    }
    applyWhatTheFolderViewAllows();
}

void MainWindow::readAroundTheOneShown()
{
    if (!m_folder.hasBeenListed())
        return;

    // The next two and the previous two are decoded in the background and
    // kept, so that going through a folder is instant (8.6).
    QList<PictureWanted> around;
    for (int distance = -PictureStore::kHowFarIsKept; distance <= PictureStore::kHowFarIsKept;
         ++distance) {
        if (distance == 0)
            continue;
        const QString path = m_folder.neighbour(distance);
        if (path.isEmpty())
            continue;
        PictureWanted wanted = wantedFor(path);
        wanted.distance = distance;
        around.append(wanted);
    }
    m_loader.readAhead(around);
}

void MainWindow::theFolderWeAreInIsTheOneWeAskAbout()
{
    m_waitingForFirstOf.clear();
    m_folderAskedFor = m_folder.folderPath();

    // **Back to the folder being browsed, with the answer it was opened
    // with** (8.1.1): a folder chosen with the tick that turned out empty or
    // gone must not leave its "with what is below" behind for the next
    // re-read of the folder the person is still in.
    m_askingWithWhatIsBelow = m_browsingWithWhatIsBelow;
    m_lister.setAlsoBelow(m_browsingWithWhatIsBelow);
    if (m_folderAskedFor.isEmpty())
        return; // there is no folder yet; the picture's arrival settles it

    watchThisFolder(m_folderAskedFor);

    // Its own listing may have been dropped while another folder was the one
    // we asked about. Without asking again it would never be read at all,
    // and the person would be told "the folder is still being read" for ever
    // (8.4).
    if (!m_folder.hasBeenListed())
        listThisFolder(m_folderAskedFor, m_browsingWithWhatIsBelow);
}

void MainWindow::sayWhereTheFolderEnds(bool back)
{
    // The one place these words are written. A folder holding nothing at all
    // is a third answer, and "Last picture of this folder" would be untrue
    // in it (8.5.4, 6.5.8).
    if (m_folder.count() == 0)
        say(tr("No pictures in this folder"));
    else if (back)
        say(tr("First picture of this folder"));
    else
        say(tr("Last picture of this folder"));
}

bool MainWindow::theFolderIsNotReadYet()
{
    if (m_folder.hasBeenListed())
        return false;

    // Until it is read, nothing that moves through the folder does anything,
    // and the person is not left wondering (8.4, 6.5.8). A key pressed in
    // that moment is not remembered and not acted on later.
    //
    // Two different states, and each says its own thing: a folder on its way
    // in, and nothing open at all.
    if (!m_pictureOnScreen.isEmpty() || !m_waitingForFirstOf.isEmpty()
        || !m_beingRead.isEmpty()) {
        // A picture being read right now counts: its folder is on its way in
        // behind it, and telling the person to open a picture while one is
        // opening would be untrue.
        //
        // Marked, like the other "still being read" lines, so that it is
        // taken back the moment it stops being true rather than standing for
        // its full eight seconds beside the picture itself.
        say(tr("Reading the folder…"));
        m_theReadingMessageIsShown = true;
    } else {
        say(openAPictureFirst());
    }
    return true;
}

bool MainWindow::thereIsNoPictureToWorkOn()
{
    return thereIsNothingToWorkOn(m_view->pictureSize().isEmpty());
}

bool MainWindow::thereIsNothingToWorkOn(bool nothingToWorkOn)
{
    // Whatever comes of it, the key has been pressed (7.11.6.1).
    m_view->dropAWaitingClick();
    if (!nothingToWorkOn)
        return false;

    // **Nothing ever does nothing in silence** (6.5.8). Everything that
    // needs something on the screen comes through here — the view's own
    // actions, the zoom keys, and the three entries of 6.5.9 — so the answer
    // is the same wherever the person pressed.
    //
    // Something on its way in is a third state, and it gets the truth: a
    // person who presses a key while a picture or a folder is opening has
    // not been told to open one. Both sentences are **taken back when they
    // stop being true**, the moment the picture arrives, which is what the
    // mark on the reading message is for; without it the status bar would
    // still say "still being read" beside the picture itself.
    if (!m_beingRead.isEmpty()) {
        say(tr("Reading the picture…"));
        m_theReadingMessageIsShown = true;
    } else if (!m_waitingForFirstOf.isEmpty()) {
        say(tr("Reading the folder…"));
        m_theReadingMessageIsShown = true;
    } else {
        say(openAPictureFirst());
    }
    return true;
}

void MainWindow::resetTheView()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->reset();
    sayWhetherTheTurnCanBeSaved();
}

void MainWindow::actualSize()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->actualSize();
}

void MainWindow::fitToWindow()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->fitToWindow();
}

void MainWindow::turnRight()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->turnRight();
    sayWhetherTheTurnCanBeSaved();
}

void MainWindow::turnLeft()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->turnLeft();
    sayWhetherTheTurnCanBeSaved();
}

void MainWindow::sayWhetherTheTurnCanBeSaved()
{
    // **There only while the picture on the screen is turned, and greyed
    // otherwise** (7.12.1), and greyed for a kind of picture the program
    // cannot write (7.12.6.2). Asked by the name alone: no disk.
    if (QAction *save = anAction(kActionSaveTheRotation)) {
        save->setEnabled(!m_pictureOnScreen.isEmpty() && m_view->quarterTurns() != 0 && !m_savingTheTurn
                         && m_waitingForTheSavedPicture.isEmpty() && aTurnCanBeSavedInto(m_pictureOnScreen));
    }
}

void MainWindow::saveTheRotation()
{
    if (thereIsNoPictureToWorkOn() || m_view->quarterTurns() == 0 || m_savingTheTurn)
        return;
    startSavingTheTurn(m_pictureOnScreen, m_view->quarterTurns(), m_whenNotWhole);
}

void MainWindow::startSavingTheTurn(const QString &path, int quarterTurns, WhenNotWhole whenNotWhole)
{
    m_savingTheTurn = true;
    sayWhetherTheTurnCanBeSaved();
    auto *watcher = new QFutureWatcher<SaveTurnAnswer>(this);
    connect(watcher, &QFutureWatcher<SaveTurnAnswer>::finished, this, [this, watcher, path, quarterTurns] {
        const SaveTurnAnswer answer = watcher->result();
        watcher->deleteLater();
        m_savingTheTurn = false;
        theTurnWasSaved(path, quarterTurns, answer);
        sayWhetherTheTurnCanBeSaved();
    });
    watcher->setFuture(QtConcurrent::run(saveTheTurn, path, quarterTurns, whenNotWhole));
}

void MainWindow::theTurnWasSaved(const QString &path, int quarterTurns, const SaveTurnAnswer &answer)
{
    switch (answer.kind) {
    case SaveTurnAnswer::Kind::Saved:
        // **The file now holds what the screen shows**, so the picture is
        // read again and stands unturned (7.12.5). Until it arrives the old,
        // turned picture is still on the screen, and saving it again would
        // turn the file twice, so the command waits for it.
        if (path == m_pictureOnScreen) {
            m_waitingForTheSavedPicture = path;
            showPicture(path);
        }
        say(tr("Saved turned"));
        return;
    case SaveTurnAnswer::Kind::Refused:
        say(answer.why);
        return;
    case SaveTurnAnswer::Kind::LeftAsItWas:
        say(tr("Left as it was: this JPEG cannot be turned exactly"));
        return;
    case SaveTurnAnswer::Kind::AskFirst:
        break;
    }

    // **Where it cannot be exact, it is not done quietly** (7.12.6.1): the
    // two honest ways out, and the answer holds for the rest of this run.
    QMessageBox ask(QMessageBox::Question, tr("Save the rotation"),
                    tr("This JPEG cannot be turned exactly: its sides are not whole blocks of the format, and "
                       "up to fifteen pixels at an edge would be lost."),
                    QMessageBox::NoButton, this);
    QPushButton *again = ask.addButton(tr("Encode it again at the highest quality"), QMessageBox::AcceptRole);
    QPushButton *leave = ask.addButton(tr("Leave it as it is"), QMessageBox::RejectRole);
    ask.setDefaultButton(leave);
    ask.exec();
    m_whenNotWhole = ask.clickedButton() == again ? WhenNotWhole::EncodeAgain : WhenNotWhole::LeaveIt;
    startSavingTheTurn(path, quarterTurns, m_whenNotWhole);
}

void MainWindow::panLeft()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->panLeft();
}

void MainWindow::panRight()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->panRight();
}

void MainWindow::panUp()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->panUp();
}

void MainWindow::panDown()
{
    if (thereIsNoPictureToWorkOn())
        return;
    m_view->panDown();
}

void MainWindow::showInTheFileManager()
{
    if (thereIsNothingToWorkOn(m_pictureOnScreen.isEmpty()))
        return;

    // The picture's folder in the machine's own file manager, with the
    // picture picked out where the machine can do that (6.5.9.1).
    const QFileInfo about(m_pictureOnScreen);

#ifdef Q_OS_WIN
    // Windows picks the picture out in its folder, which 6.5.9.1 asks for.
    // Explorer wants `/select,` and the path as **one** piece of its command
    // line, and it does not understand the quoting Qt would otherwise put
    // around them — the trap 6.5.9.1 warns about. So the line is given to it
    // as it stands, with the path in quotes and written with this machine's
    // own separators.
    const QString line = QStringLiteral("/select,\"%1\"")
                             .arg(QDir::toNativeSeparators(about.absoluteFilePath()));
    QProcess explorer;
    explorer.setProgram(QStringLiteral("explorer.exe"));
    explorer.setNativeArguments(line);
    if (!explorer.startDetached()) {
        say(tr("The file manager could not be opened"));
        return;
    }
#else
    // On Linux the folder is what we get without bringing anything else in
    // (6.5.9.1). **A file name is somebody else's writing** (14.10): the
    // path is given whole, as one word, to the program itself, and never
    // written into a line that a shell takes apart (3.5.1.1).
    if (!QProcess::startDetached(QStringLiteral("xdg-open"), {about.absolutePath()})) {
        say(tr("The file manager could not be opened"));
        return;
    }
#endif
}

void MainWindow::copyThePicture()
{
    if (thereIsNothingToWorkOn(m_view->pictureSize().isEmpty()))
        return;

    // The picture as it stands: the right way up, turned as the person
    // turned it, at its own size and not as it is zoomed (6.5.9.3).
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        say(tr("The clipboard cannot be reached"));
        return;
    }

    // Turning a very large picture asks for room for a second one of it, and
    // a machine that cannot give it hands back nothing. Nothing is then put
    // on the clipboard and nothing is claimed: the person would otherwise
    // paste an empty picture over what they had (G-2).
    const QImage asTheySeeIt = m_view->pictureAsTheySeeIt();
    if (asTheySeeIt.isNull()) {
        say(tr("Picture too large to copy"));
        return;
    }
    clipboard->setImage(asTheySeeIt);
    say(tr("Picture copied"));
}

void MainWindow::copyThePath()
{
    if (thereIsNothingToWorkOn(m_pictureOnScreen.isEmpty()))
        return;

    // The whole path, written as this machine writes a path (6.5.9.4).
    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(QDir::toNativeSeparators(m_pictureOnScreen));
        say(tr("Path copied"));
    }
}

void MainWindow::rememberThisPicture(const QString &path)
{
    if (path.isEmpty() || !m_settings.keepTheRecentPictures())
        return;

    // The last ten pictures, newest first, by their whole path (6.5.9.2).
    if (!m_recentPictures.isEmpty() && m_recentPictures.constFirst() == path)
        return; // nothing has changed

    // **The list is kept here while the program runs and written once, when
    // the window closes.** Writing it on every picture would put a settings
    // file on the thread that draws the window — Qt writes its own file from
    // the event loop, which is this thread — and holding an arrow key down
    // through a folder would do it on every step (1.4.2, OR-5).
    //
    // Losing the newest entries if the program is killed costs nothing: a
    // list of recent pictures is a convenience, and 13.9 asks no more of it.
    m_recentPictures.removeAll(path);
    m_recentPictures.prepend(path);
    while (m_recentPictures.size() > m_settings.howManyRecentAreKept())
        m_recentPictures.removeLast();
}

void MainWindow::forgetThisPicture(const QString &path)
{
    m_recentPictures.removeAll(path);
}

void MainWindow::rebuildTheRecentMenu()
{
    if (!m_recent)
        return;
    m_recent->clear();

    const QStringList recent =
        m_settings.keepTheRecentPictures() ? m_recentPictures : QStringList();
    m_recent->setEnabled(!recent.isEmpty());
    for (const QString &path : recent) {
        // A picture that is no longer there is still listed (6.5.9.2).
        // Choosing it simply opens it: the reader finds out that it is gone,
        // away from this thread (1.4.2, OR-5), and `onFailed` is what says
        // so and takes it off the list. Asking the disk here would stop the
        // window on a dead mount, which is where a remembered picture is
        // likeliest to be.
        //
        // Qt reads a single & in an entry's text as the marker before a
        // keyboard letter, so a path holding one is shown with it doubled:
        // `Tom & Jerry.jpg` must read as itself (6.5.9.2, 14.10).
        QString shown = textForDisplay(path);
        shown.replace(QLatin1Char('&'), QLatin1String("&&"));
        m_recent->addAction(shown, this, [this, path] { openThisPicture(path); });
    }

    if (recent.isEmpty())
        return;
    m_recent->addSeparator();
    m_recent->addAction(tr("Clear"), this, &MainWindow::clearTheRecent);
}

void MainWindow::clearTheRecent()
{
    // Clear empties the list at once, with no question (6.5.9.2).
    //
    // It is a deliberate act of the person's, so it is **written out here
    // and now**, unlike the list itself, which is written when the window
    // closes. A list of pictures that came back because the program was
    // killed after they cleared it would be worse than not offering Clear at
    // all (G-2). One write on a click is nothing; it is a write on every
    // picture that the list is kept in memory to avoid.
    m_recentPictures.clear();
    m_settings.setRecentPictures(QStringList());
    theSettingsAreWritten(false);
}

void MainWindow::sortBy(FolderSort sort)
{
    m_view->dropAWaitingClick();

    // **Sorting by dimensions waits until every size is known** (9.0.4.1),
    // in the direction the folder is sorted in now.
    if (sort == FolderSort::Dimensions) {
        m_dimensionsWillSort = m_waitingToSortByDimensions ? m_dimensionsWillSort : m_folder.direction();
        sortByDimensionsWhenTheSizesAreIn();
        return;
    }

    // It is the same order the whole program uses, so changing it here
    // changes next and previous with it (8.2, 8.2.0).
    m_waitingToSortByDimensions = false;
    putTheOrderInUse(sort, m_folder.direction());
}

void MainWindow::sortTheOtherWay(SortDirection direction)
{
    m_view->dropAWaitingClick();

    // While the sizes are still being read, the order it will sort in is
    // what turns round (9.0.4.1).
    if (m_waitingToSortByDimensions) {
        m_dimensionsWillSort = direction;
        if (QAction *way = m_actions.value(QLatin1String("way:") + nameOfDirection(direction)))
            way->setChecked(true);
        return;
    }
    putTheOrderInUse(m_folder.sort(), direction);
}

void MainWindow::putTheOrderInUse(FolderSort sort, SortDirection direction)
{
    // **One order, and everything follows it** (8.2.0): the folder, next
    // and previous, the menu, the headings of Details and the settings.
    if (sort == FolderSort::Dimensions)
        m_folder.takeThePixels(thePixelsKnown());
    m_folder.setOrder(sort, direction);
    m_settings.setFolderOrder(m_folder.sort(), m_folder.direction());
    theSettingsAreWritten(false);

    if (QAction *entry = m_actions.value(QLatin1String("sort:") + nameOfSort(m_folder.sort())))
        entry->setChecked(true);
    if (QAction *entry = m_actions.value(QLatin1String("way:") + nameOfDirection(m_folder.direction())))
        entry->setChecked(true);

    updateTitle();
    updateTheStatusBar();
    tellTheViewWhereOneCanGo();
    readAroundTheOneShown();
    theFolderChanged();
}

void MainWindow::goNext()
{
    // A key drops a click that was waiting out the double-click time, even
    // one that turns out to have nowhere to go (7.11.6.1). These are reached
    // by their keys, which are the actions' own and never pass through
    // keyPressEvent.
    m_view->dropAWaitingClick();
    if (theFolderIsNotReadYet())
        return;
    QString there = m_folder.next();

    // **Loop images**: at the last picture, next goes to the first, so
    // there is no end to say anything about. Off, it stops and says where
    // it is, which is 8.5.4.
    if (there.isEmpty() && m_settings.loopImages())
        there = m_folder.first();

    // **Going round a folder of one picture arrives where it started.**
    // Reading that picture again would throw away the zoom and the pan the
    // person had set on it, and nothing would seem to have happened. It is
    // an end like any other, and is said so.
    if (there == m_pictureOnScreen)
        there.clear();

    if (there.isEmpty()) {
        sayWhereTheFolderEnds(false);
        return;
    }
    goTo(there);
}

void MainWindow::goPrevious()
{
    // A key drops a click that was waiting out the double-click time, even
    // one that turns out to have nowhere to go (7.11.6.1). These are reached
    // by their keys, which are the actions' own and never pass through
    // keyPressEvent.
    m_view->dropAWaitingClick();
    if (theFolderIsNotReadYet())
        return;
    QString there = m_folder.previous();
    if (there.isEmpty() && m_settings.loopImages())
        there = m_folder.last();
    if (there == m_pictureOnScreen)
        there.clear();
    if (there.isEmpty()) {
        sayWhereTheFolderEnds(true);
        return;
    }
    goTo(there);
}

void MainWindow::goFirst()
{
    // A key drops a click that was waiting out the double-click time, even
    // one that turns out to have nowhere to go (7.11.6.1). These are reached
    // by their keys, which are the actions' own and never pass through
    // keyPressEvent.
    m_view->dropAWaitingClick();
    if (theFolderIsNotReadYet())
        return;
    const QString there = m_folder.first();
    if (there.isEmpty()) {
        // Nothing is ever greyed or dead without the person being told why
        // (6.5.8).
        sayWhereTheFolderEnds(true);
        return;
    }
    goTo(there);
}

void MainWindow::goLast()
{
    // A key drops a click that was waiting out the double-click time, even
    // one that turns out to have nowhere to go (7.11.6.1). These are reached
    // by their keys, which are the actions' own and never pass through
    // keyPressEvent.
    m_view->dropAWaitingClick();
    if (theFolderIsNotReadYet())
        return;
    const QString there = m_folder.last();
    if (there.isEmpty()) {
        sayWhereTheFolderEnds(false);
        return;
    }
    goTo(there);
}

void MainWindow::goOnBy(int howMany)
{
    m_view->dropAWaitingClick();
    if (theFolderIsNotReadYet())
        return;
    const QString there = m_folder.onFrom(howMany);
    if (there.isEmpty()) {
        sayWhereTheFolderEnds(howMany <= 0);
        return;
    }
    goTo(there);
}

void MainWindow::goToNumber(int number)
{
    m_view->dropAWaitingClick();
    if (theFolderIsNotReadYet())
        return;

    // Out of the folder altogether is worth saying; the number of the
    // picture already on the screen is not, because the person asked for
    // what they already have and the dialog offers it as its own answer.
    if (number < 1 || number > m_folder.count()) {
        say(tr("No picture number %1 in this folder").arg(number));
        return;
    }

    const QString there = m_folder.numbered(number);
    if (there.isEmpty())
        return;
    goTo(there);
}

void MainWindow::openThisPicture(const QString &given)
{
    closeTheFolderView(); // opening a picture closes it (9.1)
    // Whole and absolute at the door, so that nothing below ever holds a
    // relative path (`theWholePath`).
    const QString path = theWholePath(given);
    if (path.isEmpty())
        return;
    m_droppedLeft.clear();
    m_droppedInAll = 0;
    m_othersLeft = 0;
    theFolderWeAreInIsTheOneWeAskAbout();
    m_openedByHand = path;
    showPicture(path);
}

void MainWindow::openThisFolder(const QString &given, bool withWhatIsBelow)
{
    closeTheFolderView(); // a folder opened shows its first picture (5.2, 9.1)
    const QString path = theWholePath(given);
    if (path.isEmpty())
        return;

    // Cleaned once, here: a folder given with a slash on the end would
    // otherwise not match the folder a picture of it says it is in, and the
    // program would list it twice and throw away what it had read ahead.
    const QString folder = QDir(path).absolutePath();

    // Here alone the folder must be read before any picture can be, since
    // nothing else says which picture is meant; the window is up while that
    // happens (5.2). **The folder being browsed is left exactly as it is**
    // until the listing proves to hold a picture: a person who chooses a
    // folder with nothing in it keeps the one they were looking at, and
    // next and previous go on working.
    m_waitingForFirstOf = folder;
    m_folderAskedFor = folder;
    listThisFolder(folder, withWhatIsBelow);
}

void MainWindow::listThisFolder(const QString &folder, bool withWhatIsBelow)
{
    m_askingWithWhatIsBelow = withWhatIsBelow;
    m_lister.setAlsoBelow(withWhatIsBelow);
    m_lister.list(folder);
}

void MainWindow::openTheseDropped(const QStringList &given)
{
    closeTheFolderView();
    QStringList paths;
    paths.reserve(given.size());
    for (const QString &one : given)
        paths.append(theWholePath(one));

    if (paths.isEmpty())
        return;
    m_droppedInAll = int(paths.size());
    m_droppedLeft = paths;
    theFolderWeAreInIsTheOneWeAskAbout();
    tryTheNextDropped();
}

void MainWindow::tryTheNextDropped()
{
    if (m_droppedLeft.isEmpty())
        return;
    const QString next = m_droppedLeft.takeFirst();

    // How many were left is counted as 5.3 counts it: every other path that
    // was given, whichever of them turned out to be the picture (5.7).
    m_othersLeft = m_droppedInAll - 1;
    m_openedByHand = next;
    showPicture(next);
}

void MainWindow::askForAPicture()
{
    stopTheSlideshow(); // 10.7.3
    // A dialog opening drops a click that was waiting (7.11.6.1).
    m_view->dropAWaitingClick();

    // **Qt's own picker, never the desktop's** (file_pickers.h), so it is
    // this program's window: our theme, our size, and remembered where it
    // was left.
    const QString chosen = FilePickers::askForAPicture(this, m_settings, m_folder.folderPath());
    if (!chosen.isEmpty())
        openThisPicture(chosen);
}

void MainWindow::askForAFolder()
{
    stopTheSlideshow(); // 10.7.3
    m_view->dropAWaitingClick();

    // **With the tick box of 8.1.1 in it**: a folder may be opened with
    // everything below it, and the answer is remembered for next time.
    const FilePickers::FolderChosen said =
        FilePickers::askForAFolder(this, m_settings, m_folder.folderPath());

    // **The tick box is for this folder alone** (8.1.1, by the owner's word
    // of 18 November 2026): it is what the folder chosen here is read with,
    // and nothing else. Open folder remembers how it was left for the next
    // time it opens; no other way of opening a file or folder reads it.
    if (said.folder.isEmpty())
        return;
    openThisFolder(said.folder, said.includingSubFolders);
}

void MainWindow::askForANumber()
{
    // Whatever comes of it, the key has been pressed (7.11.6.1).
    m_view->dropAWaitingClick();

    if (theFolderIsNotReadYet())
        return;
    if (m_folder.count() == 0) {
        // It used to do nothing and say nothing (6.5.8).
        sayWhereTheFolderEnds(true);
        return;
    }

    bool said = false;
    const int number = QInputDialog::getInt(this,
                                            tr("Go to picture"),
                                            tr("Picture number:"),
                                            qMax(1, m_folder.currentNumber()),
                                            1,
                                            m_folder.count(),
                                            1,
                                            &said);
    if (said)
        goToNumber(number);
}

void MainWindow::act(const StartRequest &request)
{
    // Started with nothing: an empty window and the line in the middle of
    // it, and no dialog opens by itself (5.5).
    if (request.path.isEmpty())
        return;

    // **What a second start hands over closes the folder view** (5.6.2.1.1).
    closeTheFolderView();

    // Whatever folder was being waited for, this is what the person wants
    // now: a listing arriving later must neither pull them to its first
    // picture nor become the folder they are browsing.
    theFolderWeAreInIsTheOneWeAskAbout();
    m_othersLeft = request.othersLeft;
    m_openedByHand = request.path;
    showPicture(request.path);
}

void MainWindow::openFromStart(const StartRequest &request)
{
    act(request);
}

void MainWindow::takeHandOver(const StartRequest &request)
{
    raiseAndActivate();

    // A click that was waiting is dropped when the program is handed another
    // picture (7.11.6.1).
    m_view->dropAWaitingClick();

    // Nothing at all is somebody starting the program again from its icon:
    // it opens nothing and changes nothing (5.6.2.1.2). `act` answers that
    // on its own, and the window has already come forward.
    act(request);
}

void MainWindow::raiseAndActivate()
{
    if (isMinimized())
        setWindowState(windowState() & ~Qt::WindowMinimized);
    show();
    raise();
    activateWindow();

    if (QWindow *handle = windowHandle())
        handle->requestActivate();

    // Where the system does not let a program raise its own window, it is
    // marked as wanting attention instead (5.6.2.2).
    if (!isActiveWindow())
        QApplication::alert(this);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    QStringList paths;
    paths.reserve(urls.size());
    for (const QUrl &url : urls) {
        // Only what is on this machine: nothing is ever fetched for a
        // picture (2.1).
        if (!url.isLocalFile())
            continue;
        paths.append(url.toLocalFile());
    }

    if (paths.isEmpty())
        return;

    event->acceptProposedAction();
    m_view->dropAWaitingClick();
    openTheseDropped(paths);
}

// --- The settings window (chapter 13) -----------------------------------

void MainWindow::openTheSettings()
{
    m_view->dropAWaitingClick();

    // One at a time: asked for again, the window already standing is
    // brought forward (13.1).
    if (m_settingsWindow != nullptr) {
        m_settingsWindow->raise();
        m_settingsWindow->activateWindow();
        return;
    }

    m_settingsWindow = new SettingsWindow(m_settings, theWordsOfTheActions(), this);
    m_settingsWindow->setAttribute(Qt::WA_DeleteOnClose);
    m_settingsWindow->takeTheThumbnailCache(m_thumbnailCache);
    connect(m_settingsWindow, &QObject::destroyed, this, [this] { m_settingsWindow = nullptr; });
    connect(m_settingsWindow, &SettingsWindow::theSettingsWereChanged,
            this, &MainWindow::applyTheSettingsAgain);
    connect(m_settingsWindow, &SettingsWindow::theRecentWasEmptied, this, &MainWindow::clearTheRecent);

    // **Which players this machine has, and which program it opens a video
    // with, is read off the disk** — and never on the thread that draws
    // (OR-5, 15.6). The page says it is looking until the answer is here;
    // an answer for a window the person has closed meanwhile is dropped.
    auto *watching = new QFutureWatcher<TheVideosHere>(this);
    connect(watching, &QFutureWatcher<TheVideosHere>::finished, this, [this, watching] {
        if (m_settingsWindow != nullptr)
            m_settingsWindow->takeWhatWasFound(watching->result());
        watching->deleteLater();
    });
    watching->setFuture(QtConcurrent::run(lookForThePlayers));

    m_settingsWindow->show();
}

QHash<QString, QString> MainWindow::theWordsOfTheActions() const
{
    // The words of each action's own menu entry, so that the Keyboard
    // shortcuts page knows every action by the same words as its menu entry
    // and the two can never drift apart (13.5.5).
    QHash<QString, QString> words;
    for (auto one = m_actions.constBegin(); one != m_actions.constEnd(); ++one) {
        if (one.value() == nullptr)
            continue;

        // The entries that show a key without owning one carry it in their
        // own text, after a tab; the words are what stands before it.
        words.insert(one.key(), one.value()->text().section(QLatin1Char('\t'), 0, 0));
    }

    // The two the window answers itself have no menu entry of their own
    // (D-007), so they are named here, in the words the list behind F1 uses.
    words.insert(kActionZoomIn, tr("Zoom in"));
    words.insert(kActionZoomOut, tr("Zoom out"));

    return words;
}

void MainWindow::sayTheZoomEntries()
{
    // The two entries that show a key without owning it say what the key is
    // now (6.5.6), in the language in use.
    if (m_zoomIn != nullptr) {
        m_zoomIn->setText(tr("Zoom in") + QLatin1Char('\t')
                          + theseKeysWritten(theKeysFor(m_keys, kActionZoomIn), kOneKey, QString()));
    }
    if (m_zoomOut != nullptr) {
        m_zoomOut->setText(tr("Zoom out") + QLatin1Char('\t')
                           + theseKeysWritten(theKeysFor(m_keys, kActionZoomOut), kOneKey, QString()));
    }
}

void MainWindow::sayEverythingAgainInTheNewLanguage()
{
    // **A language has been chosen** (13.3): every word that stands in this
    // window is said again in it, at once. The words that stand still were
    // set through `SaidAgain`; the ones with something in them that varies
    // are worked out again here. A message already on the screen keeps its
    // words until the next one comes.
    SaidAgain::sayEverythingAgain(this);
    sayTheZoomEntries();
    m_view->setLineWhenEmpty(tr("Open a picture (%1) or drop one here")
                                 .arg(theKeyFor(kActionOpenPicture)));
    m_folderView->setLineWhenNothingIsOpen(tr("Open a picture (%1) or drop one here")
                                               .arg(theKeyFor(kActionOpenPicture)));
    updateTitle();
    updateTheStatusBar();
    if (m_aboutBox != nullptr) {
        if (auto *says = m_aboutBox->findChild<QLabel *>(QStringLiteral("what_the_about_box_says")))
            says->setText(theAboutText());
        if (auto *formats = m_aboutBox->findChild<QLabel *>(QStringLiteral("the_formats_this_copy_opens")))
            formats->setText(theFormatsThisCopyCanOpen());
    }
    if (m_settingsWindow != nullptr)
        m_settingsWindow->takeTheWordsOfActions(theWordsOfTheActions());
}

void MainWindow::applyTheSettingsAgain()
{
    // **What OK was pressed on** (13.1.3). The theme and the scale are
    // already in use, because they did not wait for OK (13.7.2); everything
    // else is put in use here, in one place, so that nothing is applied in
    // two.
    // **A slideshow that is on takes the new Slideshow page at once**: the
    // time from the next picture on, and the texts as they are now asked
    // for (13.4.1).
    if (theSlideshowIsOn()) {
        m_slideshowSettings = m_settings.slideshow();
        m_slideshow->setMillisecondsPerSlide(m_slideshowSettings.seconds * 1000);
        m_view->setTheSlideFit(m_slideshowSettings.fit);
        m_slideshowTexts->setTheLooks(m_slideshowSettings);
        showTheSlideshowTexts();
        if (m_slideshowSettings.keepTheScreenAwake)
            m_keepAwake->hold();
        else
            m_keepAwake->letGo();
    }

    m_view->setEdgesStep(m_settings.stepByClickingTheEdges());
    m_view->setHowPicturesOpen(m_settings.howPicturesOpen(), m_settings.theirOwnPercentage());
    m_view->setTheWheelZooms(m_settings.theWheelZooms());

    // **What is being said is taken down before the place it stands in can
    // change**, and said again afterwards (10.3.1). `whatIsBeingSaid` reads
    // whichever place is on the screen at the moment it is asked, so asking
    // it after the status bar had already gone would read the empty one and
    // the message would be lost — the message that offers a newer version
    // among them (16.8.5). This is the same order `showOrHideTheStatusBar`
    // keeps, for the same reason.
    const WhatIsBeingSaid saying = whatIsBeingSaid();
    stopSaying();

    statusBar()->setVisible(!inFullScreen() && m_settings.showTheStatusBar());
    showOrHideTheVideoMark();
    if (QAction *entry = anAction(kActionStatusBar))
        entry->setChecked(m_settings.showTheStatusBar());

    sayItAgain(saying);

    // **The keys the person set**, laid over the table of chapter 11, and
    // given to the actions that own them. The list behind F1 is built from
    // the same store, so it says what the keys really are (11.1).
    m_keys = theDefaultsWith(m_settings.theKeysTheyHaveSet());
    for (auto one = m_actions.constBegin(); one != m_actions.constEnd(); ++one) {
        if (one.value() == nullptr || !thereIsSuchAnAction(one.key()))
            continue;
        one.value()->setShortcuts(theKeysFor(m_keys, one.key()));
    }

    // The two entries that show a key without owning it say what the key is
    // now (6.5.6).
    sayTheZoomEntries();

    // The line of 5.5 names the real key of the real action (6.5.6).
    m_view->setLineWhenEmpty(tr("Open a picture (%1) or drop one here")
                                 .arg(theKeyFor(kActionOpenPicture)));
    m_folderView->setLineWhenNothingIsOpen(tr("Open a picture (%1) or drop one here")
                                               .arg(theKeyFor(kActionOpenPicture)));

    // **The Thumbnails page** (13.4): the shape, the names under the
    // thumbnails and the Dimensions column. The size of the cache is
    // measured at the next start (9.7.2).
    m_folderView->setShape(m_settings.folderShape());
    if (QAction *entry = m_actions.value(QLatin1String("shape:") + nameOfShape(m_settings.folderShape())))
        entry->setChecked(true);
    m_folderView->setNamesUnderTheThumbnails(m_settings.namesUnderTheThumbnails());
    showTheDimensions(m_settings.showTheDimensions());

    // **The list this window keeps is cut to the new number first.** The
    // settings cut what is written down; this is the copy the menu is built
    // from, and without this the menu went on showing ten entries after the
    // person had asked for three (13.3).
    while (m_recentPictures.size() > m_settings.howManyRecentAreKept())
        m_recentPictures.removeLast();

    // File > Recent is empty and greyed while they are not kept (13.3).
    rebuildTheRecentMenu();

    // **Loop images decides whether either end is a dead end**, and with it
    // whether the arrows are drawn at all (7.11.4, 8.5.4.1). Turned on
    // while the person sits at the last picture, the forward arrow has
    // somewhere to go from that moment, not from the next step.
    tellTheViewWhereOneCanGo();

    // **A check in flight is not stopped by a setting**, but an answer that
    // arrives after the setting was put to Never is thrown away without
    // being shown (16.8.7).
    if (m_update != nullptr && m_update->oneIsInFlight()
        && m_settings.howOftenToCheck() == HowOftenToCheck::Never && !m_thePersonAskedForTheCheck) {
        m_update->nobodyWantsTheAnswer();
    }
}

// --- Checking whether there is a newer version (16.8) -------------------

void MainWindow::lookAtTheClock()
{
    // The program looks at the clock about once an hour while it runs, and
    // asks when the time has come (16.8.2.2). **While one check is in
    // flight the hourly look does nothing** (16.8.7).
    if (m_update != nullptr && m_update->oneIsInFlight())
        return;

    // **Never on the first start of all** (16.8.2.1): a machine that has
    // never run this program does not ask until the second start, so that
    // nothing goes out before the person has had the chance to see the
    // setting and say no.
    if (!m_settings.theProgramHasRunHere())
        return;

    if (m_theFirstStartEver)
        return;

    // **If the settings cannot be written at all, the time is kept only in
    // memory for that run**, so the program does not ask again and again
    // (16.8.2.4, 14.7).
    QDateTime last = m_settings.whenTheLastCheckWasAnswered();
    if (m_lastAnsweredHere.isValid() && (!last.isValid() || m_lastAnsweredHere > last))
        last = m_lastAnsweredHere;

    if (!theTimeHasComeToCheck(m_settings.howOftenToCheck(), last, QDateTime::currentDateTime()))
        return;

    checkForANewerVersion(false);
}

void MainWindow::checkForANewerVersion(bool thePersonAsked)
{
    if (m_update == nullptr)
        return;

    // **While one check is in flight nothing else starts one** (16.8.7).
    if (m_update->oneIsInFlight())
        return;

    m_thePersonAskedForTheCheck = thePersonAsked;
    if (!m_update->askNow()) {
        if (thePersonAsked && m_aboutSays != nullptr)
            m_aboutSays->setText(tr("Could not check for updates."));
        return;
    }

    if (thePersonAsked && m_aboutSays != nullptr)
        m_aboutSays->setText(tr("Checking…"));
    if (m_checkNow != nullptr)
        m_checkNow->setEnabled(false); // dead until it comes back (16.8.7)
}

void MainWindow::onTheCheckAnswered(bool couldBeReached, const QString &theNewest)
{
    const bool thePersonAsked = m_thePersonAskedForTheCheck;
    m_thePersonAskedForTheCheck = false;
    if (m_checkNow != nullptr)
        m_checkNow->setEnabled(true);

    // **The time of the last answered check is only moved by an answer we
    // could read** (16.8.6), so the next attempt comes when it would have
    // come.
    if (couldBeReached) {
        const QDateTime now = QDateTime::currentDateTime();
        m_lastAnsweredHere = now;
        m_settings.setWhenTheLastCheckWasAnswered(now);
    }

    if (!couldBeReached) {
        // A check the program made by itself says nothing at all: a person
        // browsing pictures is not to be interrupted by our housekeeping.
        // The one the person asked for says plainly that it could not be
        // reached (16.8.6).
        if (thePersonAsked && m_aboutSays != nullptr)
            m_aboutSays->setText(tr("Could not check for updates."));
        return;
    }

    const QString ours = QApplication::applicationVersion();
    if (!itIsNewerThanOurs(theNewest, ours)) {
        // Ours is the same or newer, so there is nothing to tell. Only the
        // one the person asked for answers (16.8.4.3).
        if (thePersonAsked && m_aboutSays != nullptr)
            m_aboutSays->setText(tr("You have the latest version."));
        return;
    }

    // **The text is built again from the numbers that were read** (16.8.4.4),
    // and the address of the release page is built by us (16.8.4.5).
    m_theReleasePage = theReleasePageFor(theNewest);

    if (thePersonAsked) {
        if (m_aboutSays != nullptr)
            m_aboutSays->setText(tr("Version %1 is available.").arg(theNewest));
        if (m_openThePage != nullptr)
            m_openThePage->setVisible(!m_theReleasePage.isEmpty());
        return;
    }

    // **It is said once per version found, not once per check** (16.8.5).
    if (m_settings.theNewestAlreadyToldAbout() == theNewest)
        return;
    m_settings.setTheNewestAlreadyToldAbout(theNewest);

    // One line where the pictures' messages go, with a part that can be
    // clicked to open that release's page. It waits there until the person
    // does something else, and it never interrupts and never takes the
    // keyboard (16.8.5).
    m_whatTheOfferDoes = WhatTheOfferDoes::OpenThePage;
    sayAndOffer(tr("Version %1 is available — click to open its page").arg(theNewest));
}

// --- The folder view (chapter 9) -----------------------------------------

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);

    // **The keyboard starts at the picture** (10.7.3), and a menu or a
    // picker that closes gives it back there, since that is where it was.
    if (focusWidget() == nullptr || focusWidget() == menuBar())
        m_view->setFocus(Qt::OtherFocusReason);

    // **The cache is measured once, just after the window is on the
    // screen** (9.7.2), never before it appears (15.1).
    if (!m_theCacheWasMeasured)
        QTimer::singleShot(1000, this, &MainWindow::trimTheThumbnailCacheOnce);
}

void MainWindow::trimTheThumbnailCacheOnce()
{
    if (m_theCacheWasMeasured || m_thumbnailCache == nullptr)
        return;
    m_theCacheWasMeasured = true;

    ThumbnailCache *cache = m_thumbnailCache;
    const qint64 most = qint64(m_settings.thumbnailCacheMegabytes()) * 1024 * 1024;
    QPointer<MainWindow> self(this);
    m_trimming = QtConcurrent::run([cache, most, self] {
        if (cache->trimTo(most) != ThumbnailCache::Trimmed::NotOurs)
            return;
        // **Not ours: nothing is deleted, and the status bar says so**
        // (9.7.6).
        const QString folder = cache->folder();
        QMetaObject::invokeMethod(
            self.data(), [self, folder] {
                if (self)
                    self->say(tr("The thumbnail folder is not this program's own, so nothing in it was "
                                 "deleted: %1")
                                  .arg(textForDisplay(folder)));
            },
            Qt::QueuedConnection);
    });
}

ThumbnailCache *MainWindow::theThumbnailCache() const
{
    return m_thumbnailCache;
}

bool MainWindow::theFolderViewIsOpen() const
{
    return m_folderView != nullptr && m_folderView->isVisible();
}

FolderView *MainWindow::theFolderView() const
{
    return m_folderView;
}

void MainWindow::showOrHideTheFolderView()
{
    if (theFolderViewIsOpen())
        closeTheFolderView();
    else
        openTheFolderView();
}

void MainWindow::openTheFolderView()
{
    if (m_folderView == nullptr || theFolderViewIsOpen())
        return;
    stopTheSlideshow(); // 10.7.3
    m_view->dropAWaitingClick();

    // **It fills the window in place of the picture** (9.1), on the black of
    // full screen when the window is full screen (9.1.1).
    m_folderView->setGeometry(m_view->rect());
    m_folderView->setInFullScreen(inFullScreen());
    m_folderView->showTheOrder(m_folder.sort(), m_folder.direction());
    m_folderView->show();
    m_folderView->raise();

    // The line of 10.3.1 stays over it, so that what is said in full screen
    // is still seen.
    m_line->raise();

    theFolderChanged();

    // **The picture that was open is the one selected**, scrolled into
    // sight (9.4.4).
    m_folderView->select(m_pictureOnScreen);

    showOrHideTheVideoMark();
    applyWhatTheFolderViewAllows();

    // **The strip is not shown while the folder view is open**, and nothing
    // is read for it (9.10.2.3).
    putTheStripWhereItBelongs();
    m_folderView->takeTheKeyboard();
    if (QAction *entry = anAction(kActionFolderView))
        entry->setChecked(true);
}

void MainWindow::closeTheFolderView()
{
    if (!theFolderViewIsOpen())
        return;

    m_settings.setTheColumnsOfDetails(m_folderView->theColumns());
    m_folderView->hide();

    // Every key is the picture's again.
    letEveryKeyWorkAgain();
    showOrHideTheVideoMark();

    // **Closing the folder view brings the strip back if it was on**
    // (9.10.2.3).
    putTheStripWhereItBelongs();
    m_view->setFocus(Qt::OtherFocusReason);
    if (QAction *entry = anAction(kActionFolderView))
        entry->setChecked(false);
}

void MainWindow::applyWhatTheFolderViewAllows()
{
    if (!theFolderViewIsOpen())
        return;

    // **Only these act while the folder view is open** (9.4.5): Ctrl+O,
    // Ctrl+Shift+O, Ctrl+Shift+P, F1, F11, Ctrl+Q, Ctrl+I, Ctrl+Enter, and the
    // key that closes the folder view itself; the entries of the View menu
    // that choose the shape and the order are about the folder, and stay.
    // Everything else belongs to the picture, and does nothing.
    static const QSet<QString> allowed{QString(kActionOpenPicture), QString(kActionOpenFolder),
                                       QString(kActionSettings),    QString(kActionAbout),
                                       QString(kActionKeyboardShortcuts), QString(kActionFullScreen),
                                       QString(kActionQuit),        QString(kActionStatusBar),
                                       QString(kActionPlayVideo),   QString(kActionFolderView),
                                       QString(kActionSlideshow)};
    for (auto one = m_actions.constBegin(); one != m_actions.constEnd(); ++one) {
        if (one.value() == nullptr)
            continue;
        const QString &name = one.key();
        const bool aboutTheFolder = name.startsWith(QLatin1String("sort:")) || name.startsWith(QLatin1String("way:"))
                                    || name.startsWith(QLatin1String("shape:"));
        one.value()->setEnabled(aboutTheFolder || allowed.contains(name));
    }
    for (QAction *zoom : {m_zoomIn, m_zoomOut}) {
        if (zoom)
            zoom->setEnabled(false);
    }
}

void MainWindow::theFolderChanged()
{
    // **The sizes in pixels known so far go with the folder**, so that the
    // fifth order has them (9.0.4.2).
    if (m_settings.showTheDimensions())
        m_folder.takeThePixels(thePixelsKnown());

    if (theFolderViewIsOpen()) {
        // **With no folder open at all it is empty, with the line of 5.5**;
        // while a folder is still being read it is empty and fills in as
        // the folder comes (9.1.2).
        const bool nothingIsOpen = m_pictureOnScreen.isEmpty() && m_folderAskedFor.isEmpty()
                                   && m_folder.folderPath().isEmpty() && m_beingRead.isEmpty();
        m_folderView->setNothingIsOpen(nothingIsOpen);
        m_folderView->takeTheFolder(m_folder.entries(), m_pictureOnScreen);
        m_folderView->showTheOrder(m_folder.sort(), m_folder.direction());
    }

    // The strip holds the folder only while it is shown (9.10.5); it is
    // given the folder again the moment it appears.
    if (theStripIsShown())
        m_strip->takeTheFolder(m_folder.entries(), m_pictureOnScreen);
    readTheSizesIfTheyAreWanted();
}

void MainWindow::chooseTheShape(FolderShape shape)
{
    m_view->dropAWaitingClick();
    m_settings.setFolderShape(shape);
    theSettingsAreWritten(false);
    m_folderView->setShape(shape);
    if (QAction *entry = m_actions.value(QLatin1String("shape:") + nameOfShape(shape)))
        entry->setChecked(true);

    // **Choosing one while a picture is on the screen opens the folder view
    // in that shape** (9.0.3.1): somebody choosing Details is asking to see
    // the folder.
    if (!theFolderViewIsOpen() && !m_pictureOnScreen.isEmpty())
        openTheFolderView();
}

void MainWindow::stepTheShape(bool towardsLarger)
{
    const FolderShape now = m_folderView->shape();
    const FolderShape next = theShapeOneStepOn(now, towardsLarger);
    if (next == now)
        return; // no further than either end
    m_settings.setFolderShape(next);
    theSettingsAreWritten(false);
    m_folderView->setShape(next);
    if (QAction *entry = m_actions.value(QLatin1String("shape:") + nameOfShape(next)))
        entry->setChecked(true);
}

void MainWindow::showOrHideTheStrip()
{
    // **T does nothing while the folder view is open** (9.4.5, 9.10.2.3);
    // its action is dead then, and this says so once more.
    if (theFolderViewIsOpen())
        return;
    m_view->dropAWaitingClick();
    m_theStripIsWanted = !m_theStripIsWanted;
    m_settings.setShowTheStrip(m_theStripIsWanted);
    theSettingsAreWritten(false);
    putTheStripWhereItBelongs();
}

bool MainWindow::theStripIsShown() const
{
    return m_strip != nullptr && !m_strip->isHidden();
}

ThumbnailStrip *MainWindow::theStrip() const
{
    return m_strip;
}

void MainWindow::putTheStripWhereItBelongs()
{
    if (m_strip == nullptr)
        return;
    const bool shows = m_theStripIsWanted && !theFolderViewIsOpen();
    if (shows && m_strip->isHidden()) {
        // **It appears at once**, with grey squares that fill in (15.4):
        // the folder as it is now, the picture on the screen marked.
        // It is placed before it is shown, so that it appears at its real
        // width with the picture in its middle.
        m_strip->setInFullScreen(m_showingFullScreen);
        m_strip->takeTheFolder(m_folder.entries(), m_pictureOnScreen);
        placeThePictureAndTheStrip();
        m_strip->show();
    } else if (!shows && !m_strip->isHidden()) {
        // **Turning it off stops the work** (9.10.5).
        m_strip->hide();
    }
    placeThePictureAndTheStrip();
    if (QAction *entry = anAction(kActionThumbnailStrip))
        entry->setChecked(m_theStripIsWanted);
}

void MainWindow::placeThePictureAndTheStrip()
{
    if (m_pictureArea == nullptr || m_strip == nullptr)
        return;
    const QRect area = m_pictureArea->rect();

    // Where it is to be, not whether it is already shown: it is placed just
    // before it appears.
    const bool stripThere = m_theStripIsWanted && !theFolderViewIsOpen();
    const int high = stripThere ? qMin(m_strip->sizeHint().height(), area.height()) : 0;

    if (!stripThere) {
        m_view->setGeometry(area);
    } else if (m_showingFullScreen) {
        // Over the bottom of the picture, which keeps the whole monitor.
        m_view->setGeometry(area);
        m_strip->setGeometry(0, area.height() - high, area.width(), high);
        m_strip->raise();
    } else {
        // Its own room: the picture has that much less, and is fitted again
        // as 7.9 says by the resize itself.
        m_view->setGeometry(0, 0, area.width(), area.height() - high);
        m_strip->setGeometry(0, area.height() - high, area.width(), high);
    }

    // **The bands and the line of text stop above the strip** where it lies
    // over the picture (7.11.3.2, 9.10.2.2).
    const int over = stripThere && m_showingFullScreen ? high : 0;
    m_view->setRoomTakenAtTheBottom(over);
    m_line->setRoomTakenBelow(over);
    placeTheSlideshowLayers();
}

void MainWindow::openFromTheStrip(const QString &path)
{
    // **A single click opens that picture**; the strip stays as it is
    // (9.10.3). The one already on the screen is simply there again.
    m_view->dropAWaitingClick();
    if (!path.isEmpty() && path != m_pictureOnScreen)
        goTo(path);
}

void MainWindow::openFromTheFolderView(const QString &path)
{
    // **Opening a picture closes the folder view** (9.1, 9.4.2). The one
    // already on the screen is simply there again.
    closeTheFolderView();
    if (!path.isEmpty() && path != m_pictureOnScreen)
        goTo(path);
}

void MainWindow::sortAskedInDetails(FolderSort sort)
{
    // **Clicking a heading sorts by it; clicking the same heading again
    // turns the order round** (9.0.2). A heading clicked for the first time
    // sorts upwards, as a file manager's does.
    const FolderSort now = m_waitingToSortByDimensions ? FolderSort::Dimensions : m_folder.sort();
    const SortDirection way = m_waitingToSortByDimensions ? m_dimensionsWillSort : m_folder.direction();
    if (sort == now) {
        const SortDirection turned = way == SortDirection::Ascending ? SortDirection::Descending
                                                                    : SortDirection::Ascending;
        sortTheOtherWay(turned);
    } else if (sort == FolderSort::Dimensions) {
        m_dimensionsWillSort = SortDirection::Ascending;
        sortByDimensionsWhenTheSizesAreIn();
    } else {
        m_waitingToSortByDimensions = false;
        putTheOrderInUse(sort, SortDirection::Ascending);
    }

    // The heading shows the order really in use, never the one Qt guessed
    // at the click.
    m_folderView->showTheOrder(m_folder.sort(), m_folder.direction());
}

void MainWindow::showTheDimensions(bool showing)
{
    m_folderView->setShowTheDimensions(showing);
    if (QAction *entry = m_actions.value(QLatin1String("sort:") + nameOfSort(FolderSort::Dimensions)))
        entry->setVisible(showing);

    if (!showing) {
        m_pixelSizes->stop();
        m_waitingToSortByDimensions = false;

        // **Turned off while the folder is sorted by it**, the order goes
        // back to by name, upwards, and the status bar says so (9.0.4.3).
        if (m_folder.sort() == FolderSort::Dimensions) {
            putTheOrderInUse(FolderSort::Name, SortDirection::Ascending);
            say(tr("Sorted by name: the Dimensions column is off"));
        }
    }
    readTheSizesIfTheyAreWanted();
}

QHash<QString, qint64> MainWindow::thePixelsKnown() const
{
    QHash<QString, qint64> pixels;
    for (const FolderEntry &entry : m_folder.entries()) {
        if (!m_pixelSizes->isKnown(entry))
            continue;
        const QSize size = m_pixelSizes->sizeOf(entry);
        pixels.insert(entry.path, size.isEmpty() ? 0 : qint64(size.width()) * size.height());
    }
    return pixels;
}

QHash<QString, QSize> MainWindow::theSizesKnown() const
{
    QHash<QString, QSize> sizes;
    for (const FolderEntry &entry : m_folder.entries()) {
        if (m_pixelSizes->isKnown(entry))
            sizes.insert(entry.path, m_pixelSizes->sizeOf(entry));
    }
    return sizes;
}

void MainWindow::readTheSizesIfTheyAreWanted()
{
    // **Turned off, not a single file is opened for it** (9.0.4).
    if (!m_settings.showTheDimensions()) {
        m_pixelSizes->stop();
        if (m_folderView != nullptr)
            m_folderView->takeTheSizes({}, false);
        return;
    }
    if (!m_folder.hasBeenListed())
        return;

    const bool allKnown = m_pixelSizes->allAreKnown(m_folder.entries());
    if (theFolderViewIsOpen())
        m_folderView->takeTheSizes(theSizesKnown(), !allKnown);
    if (!allKnown)
        m_pixelSizes->want(m_folder.entries());
}

void MainWindow::moreSizesAreKnown()
{
    // The rows fill in as they come, and nothing is sorted under the
    // person's hands meanwhile (9.0.4, 8.2.0.2).
    if (theFolderViewIsOpen())
        m_folderView->takeTheSizes(theSizesKnown(), true);
}

void MainWindow::everySizeIsKnown()
{
    if (!m_settings.showTheDimensions())
        return;
    if (theFolderViewIsOpen())
        m_folderView->takeTheSizes(theSizesKnown(), false);

    if (m_waitingToSortByDimensions) {
        sortByDimensionsWhenTheSizesAreIn();
        return;
    }

    // Already sorted by them: the folder takes its place among them once,
    // now that they are all in.
    if (m_folder.sort() == FolderSort::Dimensions)
        putTheOrderInUse(FolderSort::Dimensions, m_folder.direction());
}

void MainWindow::sortByDimensionsWhenTheSizesAreIn()
{
    if (!m_settings.showTheDimensions()) {
        m_waitingToSortByDimensions = false;
        return;
    }

    // **It sorts the moment they are all in** (9.0.4.1); on a folder read
    // before they are already known, and it is instant.
    if (m_folder.hasBeenListed() && m_pixelSizes->allAreKnown(m_folder.entries())) {
        const bool itWasWaiting = m_waitingToSortByDimensions;
        m_waitingToSortByDimensions = false;
        putTheOrderInUse(FolderSort::Dimensions, m_dimensionsWillSort);
        if (itWasWaiting && messageNow() == tr("Reading the sizes…"))
            stopSaying();
        return;
    }

    // **Until then the view says so**, and the order in use stays what it
    // is: the menu and the headings go on showing it.
    m_waitingToSortByDimensions = true;
    say(tr("Reading the sizes…"));
    if (QAction *entry = m_actions.value(QLatin1String("sort:") + nameOfSort(m_folder.sort())))
        entry->setChecked(true);
    if (m_folderView != nullptr)
        m_folderView->showTheOrder(m_folder.sort(), m_folder.direction());
    readTheSizesIfTheyAreWanted();
}

void MainWindow::playTheVideoOfTheSelected()
{
    const QString path = m_folderView->selected();
    if (path.isEmpty())
        return;

    // Read from the selected picture's own file, away from this thread
    // (12.3.1.1); a picture that carries nothing does nothing and says
    // nothing (12.11).
    const PictureWanted wanted = wantedFor(path);
    ++m_selectedPlays;
    m_sheetOfTheSelected.ask(path, wanted.fileSize, wanted.changed, m_selectedPlays);
}

void MainWindow::onTheSelectedSheetAnswered(quint64 request,
                                            const QString &path,
                                            const SheetData &data,
                                            int transformation,
                                            const QSize &storedSize)
{
    Q_UNUSED(transformation)
    Q_UNUSED(storedSize)
    if (request != m_selectedPlays || data.video.isEmpty())
        return;
    startThisVideo(data.video, 0.0, request, path);
}

// --- The slideshow (10.7) ----------------------------------------------------

void MainWindow::startOrPauseTheSlideshow()
{
    // The key is the menu entry's too, and the entry ticks itself when it is
    // chosen: it is set back to what is true at the end, whatever happened.
    const auto sayWhetherItIsOn = [this] {
        if (QAction *entry = anAction(kActionSlideshow))
            entry->setChecked(theSlideshowIsOn());
    };

    // **While it is on, the same key pauses and resumes it** (10.7.2).
    if (m_slideshow->state() == Slideshow::State::Running) {
        // **Paused, the pause mark says so**, and no message does (10.7.2).
        m_slideshow->pause();
        m_slideshowTexts->setPaused(true);
        sayWhetherItIsOn();
        return;
    }
    if (m_slideshow->state() == Slideshow::State::Paused) {
        m_slideshow->resume();
        m_slideshowTexts->setPaused(false);
        sayWhetherItIsOn();
        return;
    }

    // **In Thumbnails view it opens the picture selected there, and starts
    // from it** (10.7.1).
    if (theFolderViewIsOpen()) {
        // **With nothing selected it starts at the first picture of the
        // folder**, by the owner's word of 19 November 2026; a folder with
        // no pictures has nothing to start.
        QString selected = m_folderView->selected();
        if (selected.isEmpty() && m_folder.hasBeenListed())
            selected = m_folder.first();
        if (!selected.isEmpty()) {
            openFromTheFolderView(selected);
            startTheSlideshowHere();
        }
        sayWhetherItIsOn();
        return;
    }

    if (!thereIsNoPictureToWorkOn())
        startTheSlideshowHere();
    sayWhetherItIsOn();
}

void MainWindow::startTheSlideshowHere()
{
    m_slideshowSettings = m_settings.slideshow();
    m_detailsRead.clear();
    m_slideshowTexts->setTheLooks(m_slideshowSettings);

    // **Start in full screen** (10.7.6), and remember that it was the
    // slideshow that went there.
    m_theSlideshowWentFullScreen = false;
    if (m_slideshowSettings.startInFullScreen && !inFullScreen()) {
        toggleFullScreen();
        m_theSlideshowWentFullScreen = true;
    }
    if (m_slideshowSettings.keepTheScreenAwake)
        m_keepAwake->hold();

    // **The picture fills the screen as the page says, on its background
    // color** (10.7.9).
    m_view->setTheSlideFit(m_slideshowSettings.fit);

    m_slideshow->start(m_slideshowSettings.seconds * 1000);

    // A picture still on its way has its time from when it arrives.
    if (!m_beingRead.isEmpty() && m_beingRead != m_pictureOnScreen)
        m_slideshow->waitForThePicture();

    placeTheSlideshowLayers();
    m_slideshowTexts->show();
    m_slideshowTexts->raise();
    m_line->raise();
    showTheSlideshowTexts();
    if (QAction *entry = anAction(kActionSlideshow))
        entry->setChecked(true);
}

void MainWindow::stopTheSlideshow()
{
    if (!theSlideshowIsOn())
        return;
    m_slideshow->stop();
    m_keepAwake->letGo();
    m_transition->stop();
    m_view->clearTheSlideFit();
    m_slideshowTexts->setPaused(false);
    m_slideshowTexts->hide();
    m_theSlideshowAskedForIt = false;

    // **The window goes back to how it was** (10.7.3).
    if (m_theSlideshowWentFullScreen && inFullScreen())
        leaveFullScreen();
    m_theSlideshowWentFullScreen = false;
    if (QAction *entry = anAction(kActionSlideshow))
        entry->setChecked(false);
}

bool MainWindow::theSlideshowIsOn() const
{
    return m_slideshow != nullptr && m_slideshow->isOn();
}

bool MainWindow::theSlideshowIsPaused() const
{
    return m_slideshow != nullptr && m_slideshow->state() == Slideshow::State::Paused;
}

Slideshow *MainWindow::theSlideshow() const
{
    return m_slideshow;
}

const SlideshowTexts *MainWindow::theSlideshowTexts() const
{
    return m_slideshowTexts;
}

const TransitionLayer *MainWindow::theTransition() const
{
    return m_transition;
}

bool MainWindow::theScreenIsKeptAwake() const
{
    return m_keepAwake != nullptr && m_keepAwake->isHeld();
}

void MainWindow::theSlideshowTimeIsUp()
{
    // A folder not read yet has nothing to go on to: the picture keeps the
    // screen for another turn.
    if (!m_folder.hasBeenListed()) {
        m_slideshow->startTheTimeAgain();
        return;
    }

    QString there = m_folder.next();

    // **At the last picture** (10.7.5): Loop goes on at the first, and
    // without it the slideshow ends there.
    if (there.isEmpty()) {
        if (!m_slideshowSettings.loop) {
            stopTheSlideshow();
            say(tr("Slideshow ended"));
            return;
        }
        there = m_folder.first();
    }

    // A folder of one picture: it stays, for another turn, without being
    // read again.
    if (there.isEmpty() || there == m_pictureOnScreen) {
        m_slideshow->startTheTimeAgain();
        return;
    }

    // **No time passes until the next picture is on the screen** (10.7.4).
    m_slideshow->waitForThePicture();
    m_theSlideshowAskedForIt = true;
    goTo(there);
}

void MainWindow::showTheSlideshowTexts()
{
    if (!theSlideshowIsOn())
        return;
    const QString name = m_pictureOnScreen.isEmpty() ? QString()
                                                     : textForDisplay(QFileInfo(m_pictureOnScreen).fileName());
    m_slideshowTexts->setTheWords(SlideshowTexts::Which::FileName, name);

    // **The details are read only while they are shown** (4.7), away from
    // this thread, and the next picture's with them, so that they are there
    // when it is (10.7.4).
    if (!m_slideshowSettings.details.shown || m_pictureOnScreen.isEmpty()) {
        m_slideshowTexts->setTheWords(SlideshowTexts::Which::Details, QString());
        return;
    }
    m_slideshowTexts->setTheWords(SlideshowTexts::Which::Details, m_detailsRead.value(m_pictureOnScreen));
    askForTheDetailsOf(m_pictureOnScreen);
    if (m_folder.hasBeenListed()) {
        const QString next = m_folder.next();
        askForTheDetailsOf(next.isEmpty() && m_slideshowSettings.loop ? m_folder.first() : next);
    }
}

void MainWindow::askForTheDetailsOf(const QString &path)
{
    if (path.isEmpty() || m_detailsRead.contains(path) || m_detailsBeingRead.contains(path))
        return;

    // A long slideshow keeps only what it may still need.
    if (m_detailsRead.size() > 64)
        m_detailsRead.clear();
    m_detailsBeingRead.insert(path);
    QtConcurrent::run(readThePictureDetails, path).then(this, [this, path](const PictureDetails &details) {
        m_detailsBeingRead.remove(path);
        const QString line = textForDisplay(theDetailsInOneLine(details));
        m_detailsRead.insert(path, line);
        if (theSlideshowIsOn() && path == m_pictureOnScreen && m_slideshowSettings.details.shown)
            m_slideshowTexts->setTheWords(SlideshowTexts::Which::Details, line);
    });
}

void MainWindow::placeTheSlideshowLayers()
{
    if (m_slideshowTexts == nullptr || m_transition == nullptr || m_view == nullptr)
        return;

    // Over the picture exactly, and the texts above what lies over its
    // bottom in full screen: the strip (9.10.2.2).
    const QRect picture = m_view->geometry();
    if (m_transition->geometry() != picture) {
        m_transition->stop();
        m_transition->setGeometry(picture);
    }
    m_slideshowTexts->setGeometry(picture);
    const bool stripOver = m_showingFullScreen && m_strip != nullptr && m_theStripIsWanted && !theFolderViewIsOpen();
    m_slideshowTexts->setRoomTakenAtTheBottom(stripOver ? m_strip->height() : 0);
}
