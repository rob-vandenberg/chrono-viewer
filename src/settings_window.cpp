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


#include "settings_window.h"

#include "slideshow_page.h"

#include "file_types.h"
#include "languages.h"
#include "program_scale.h"
#include "settings.h"
#include "shortcuts_page.h"
#include "theme.h"
#include "thumbnail_cache.h"
#include "update_check.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include "file_pickers.h"
#include "remembered_window.h"
#include "said_again.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QPainter>
#include <QPixmap>
#include <QRadioButton>
#include <QEvent>
#include <QScreen>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWindow>
#include <QLocale>
#include <QResizeEvent>
#include <QMetaObject>
#include <QPointer>
#include <QtConcurrent>

// --- Version ------------------------------------------------------------
// settings_window.cpp 1.0.20

// --- Version history ----------------------------------------------------
// v1.0.20: Only the inside of the first size scales; the desktop's title bar does not
// v1.0.19: The window first opens at 730 by 650, and 650 is the least height; taller pages scroll
// v1.0.18: The UI scaling slider in steps of 5%, marks every 25% above it, half a line of space around it
// v1.0.17: A change of UI scaling scales the window's own size (D-036); a new language keeps it and only widens
// v1.0.16: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.15: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.14: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
// v1.0.13: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.12: The Thumbnails page, and the button that empties the cache (13.4, 9.7.5)
// v1.0.11: Language, the first field of the General page
// v1.0.10: The window first opens at 730 by 760 for the whole window at 100%, grown with the scale
// v1.0.9: Every radio button has its own command line, Custom and the associated player included; a Custom line typed before any player is kept
// v1.0.8: The command line is live for every choice of player, and dead only before they arrive
// v1.0.7: No line names a kind of video, the command line stands under the players and waits for them, and the number stands in the Recent sentence
// v1.0.6: The file types in four columns, read downwards
// v1.0.5: Less tall, remembered, the slider on release, the labels, and every player on the machine
// v1.0.4: A scale turned back down takes the window with it, and the room is worked out row by row
// v1.0.3: Room for the pages themselves at every scale, and only a written line is kept
// v1.0.2: Restore defaults means the associated player even before the looking comes back
// v1.0.1: Four faults the reviewers found: the four ways OK could write a player nobody chose
// v1.0.0: Initial release

namespace {

// Says a lasting text of this window through `SaidAgain`, so it is said
// again in whatever language is chosen next (13.3). Its words are marked with
// QT_TR_NOOP where they are written, and gathered under this window's name.
void said(QObject *object, const char *words, SaidAgain::Where where = SaidAgain::Where::Text)
{
    SaidAgain::say(object, "SettingsWindow", words, where);
}

// One line of a dropdown, said the same way.
void anItem(QComboBox *box, const char *words, int value)
{
    box->addItem(QString(), value);
    SaidAgain::sayItem(box, box->count() - 1, "SettingsWindow", words);
}

// The words before a field of a row, said the same way.
QLabel *aRowCalled(QWidget *page, const char *words)
{
    auto *called = new QLabel(page);
    said(called, words);
    return called;
}

// How many columns the types stand in on the File types page (13.6).
constexpr int kTypeColumns = 4;

// The pages, in the order they stand in the list down the left (13.1.1).
enum ThePage
{
    General,
    Thumbnails,
    Slideshow,
    Videos,
    KeyboardShortcuts,
    FileTypes
};

// Where a page needs more room than the monitor has, the window is kept
// inside the monitor and the page scrolls (13.1.4). This is how much of the
// monitor it may take.
constexpr double kAtMostOfTheMonitor = 0.9;

// **The size the window first opens at, at a scale of 100%: the whole
// window, title bar and border included** (13.1.4). It is a first size and
// never a fixed one: a page that needs more room gets it, it grows with the
// program's own size, and a size the person left the window at wins.
constexpr int kTheFirstWidth = 730;
constexpr int kTheFirstHeight = 650;

QScrollArea *inSomethingThatScrolls(QWidget *page)
{
    auto *scrolls = new QScrollArea;
    scrolls->setWidgetResizable(true);
    scrolls->setFrameShape(QFrame::NoFrame);
    scrolls->setWidget(page);
    return scrolls;
}

} // namespace

TheVideosHere lookForThePlayers()
{
    TheVideosHere found;
    found.itWasLookedFor = true;
    found.players = everyPlayerOnThisMachine();

    // **The associated player is the one of `mp4`.** Nothing remembers which
    // kind of video was played last any more, and the page no longer says
    // which program that kind comes to, so the one kind every machine has an
    // answer for is the one asked about.
    const QString kind = QStringLiteral("mp4");
    found.theKind = kind;
    found.theAssociatedOne = VideoPlayers::ownOfThisMachine(QStringLiteral("a.") + kind);
    return found;
}

SettingsWindow::SettingsWindow(Settings &settings,
                               const QHash<QString, QString> &theWordsOfActions,
                               QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_themeWhenOpened(settings.theme())
    , m_scaleWhenOpened(settings.programScale())
    , m_scaleDrawnAt(theProgramScaleInUse())
    , m_languageWhenOpened(theLanguageInUse())
{
    setObjectName(QStringLiteral("the_settings_window"));
    said(this, QT_TR_NOOP("Settings"), SaidAgain::Where::WindowTitle);

    // **The pages stand as a plain list down the left** — not tabs, not
    // icons, not a tree — one of them always chosen and marked as chosen
    // (13.1.1).
    m_pages = new QListWidget(this);
    m_pages->setObjectName(QStringLiteral("the_pages"));
    m_pageShown = new QStackedWidget(this);
    m_pageShown->setObjectName(QStringLiteral("the_page_shown"));

    addThePage(QT_TR_NOOP("General"), theGeneralPage());
    addThePage(QT_TR_NOOP("Thumbnails"), theThumbnailsPage());

    // **The Slideshow page** (13.4.1), between Thumbnails and Videos.
    m_slideshow = new SlideshowPage;
    addThePage(QT_TR_NOOP("Slideshow"), m_slideshow);
    addThePage(QT_TR_NOOP("Videos"), theVideosPage());

    m_shortcuts = new ShortcutsPage(theWordsOfActions, m_settings.theKeysTheyHaveSet());
    addThePage(QT_TR_NOOP("Keyboard shortcuts"), m_shortcuts);

    // On Linux the File types page is not there at all: the desktop settles
    // that itself (13.6).
    if (thereIsAFileTypesPage())
        addThePage(QT_TR_NOOP("File types"), theFileTypesPage());

    connect(m_pages, &QListWidget::currentRowChanged, m_pageShown, &QStackedWidget::setCurrentIndex);
    m_pages->setCurrentRow(0);

    // The list is as wide as its widest page name and no wider: the
    // settings themselves are what the room is for. The width itself is
    // measured in `theRoomItWants`, which is asked again whenever the program's
    // own size changes.
    m_pages->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Expanding);

    // **OK, Cancel and Restore defaults sit at the bottom right** (13.1.3).
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->setObjectName(QStringLiteral("the_buttons"));
    m_restoreDefaults = buttons->addButton(QString(), QDialogButtonBox::ResetRole);
    said(m_restoreDefaults, QT_TR_NOOP("Restore defaults"));
    m_restoreDefaults->setObjectName(QStringLiteral("restore_defaults"));
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsWindow::reject);
    connect(m_restoreDefaults, &QPushButton::clicked, this, &SettingsWindow::restoreTheDefaultsOfThePageShown);

    m_says = new QLabel(this);
    m_says->setObjectName(QStringLiteral("what_the_window_says"));
    m_says->setTextFormat(Qt::PlainText);
    m_says->setWordWrap(true);

    // What it says never decides how wide this window is: it takes the room
    // that is left beside the buttons, and wraps (13.1.4).
    m_says->setMinimumWidth(1);
    m_says->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    auto *sideBySide = new QHBoxLayout;
    sideBySide->addWidget(m_pages);
    sideBySide->addWidget(m_pageShown, 1);

    auto *atTheBottom = new QHBoxLayout;
    atTheBottom->addWidget(m_says, 1);
    atTheBottom->addWidget(buttons);

    auto *oneUnderTheOther = new QVBoxLayout(this);
    oneUnderTheOther->addLayout(sideBySide, 1);
    oneUnderTheOther->addLayout(atTheBottom);

    showTheGeneralPage();
    showTheThumbnailsPage();
    m_slideshow->showTheSettings(m_settings.slideshow());
    showTheVideosPage();

    // The window is made before it is shown, so that the frame the desktop
    // draws around it is known where the system can say it in advance, and
    // the first size counts it (13.1.4).
    create();

    makeItFit();
    putItBackWhereItWas();
}

void SettingsWindow::addThePage(const char *words, QWidget *page)
{
    m_pages->addItem(QString());
    SaidAgain::sayItem(m_pages, m_pages->count() - 1, "SettingsWindow", words);
    m_thePagesThemselves.append(page);
    m_pageShown->addWidget(inSomethingThatScrolls(page));
}

QSize SettingsWindow::theRoomItWants(bool withTheFirstSize)
{
    // **Big enough that no page needs scrolling at a scale of 100% on an
    // ordinary monitor, and kept inside the monitor where it would not fit**
    // — a small screen, or a large scale — with the page scrolling instead
    // of the window growing off the edge (13.1.4).
    //
    // **The pages themselves are asked how much room they want**, never the
    // thing they scroll in: a scroll area asks for a size of its own that
    // has nothing to do with what is in it, so a window built to that would
    // scroll at every scale, which is exactly what 13.1.4 forbids.
    // **The Keyboard shortcuts page is not counted for height.** It is one
    // row for every action of chapter 11 — thirty of them — and no ordinary
    // monitor holds that many. Sizing the window to it made the window open
    // as tall as the screen, with the other pages sitting in empty space.
    // That page scrolls instead, which 13.1.4 allows in so many words.
    QSize theBiggestPage;
    for (const QWidget *page : m_thePagesThemselves) {
        if (page == nullptr)
            continue;
        const QSize wants = page->sizeHint();
        theBiggestPage.setWidth(qMax(theBiggestPage.width(), wants.width()));
        if (page != m_shortcuts)
            theBiggestPage.setHeight(qMax(theBiggestPage.height(), wants.height()));
    }

    // The list down the left is as wide as its widest page name and no
    // wider, and that is measured again here because the words are as large
    // as the program is now (6.9.2).
    //
    // **It is given that width, not merely held to it.** A list of this
    // kind asks for a width of its own that has nothing to do with the
    // words in it — about 256 pixels, whatever they say — so a width set
    // only as a limit would leave the page names cut off at a large scale,
    // with a scroll bar under them.
    const int roomForTheList = m_pages->sizeHintForColumn(0) + m_pages->frameWidth() * 2
                               + m_pages->style()->pixelMetric(QStyle::PM_ScrollBarExtent);
    m_pages->setFixedWidth(roomForTheList);

    // **Everything here is asked of the layout and not of the window as it
    // stands.** The first of these calls happens before the window has ever
    // been laid out, where the real sizes are the defaults Qt starts with
    // and say nothing at all: a window built from those would open at the
    // size of the monitor.
    // **The room the whole window wants, worked out row by row.**
    // Subtracting the page's own hint from the window's would take the
    // taller of the list and the page for the top row, and where the list
    // is the taller of the two the window would come out short and the
    // page would scroll at 100% — which is what 13.1.4 forbids.
    const QSize theWindowWants = sizeHint();
    const QSize thePageAreaWants = m_pageShown->sizeHint();
    const int theTopRowWants = qMax(theBiggestPage.height(), m_pages->sizeHint().height());
    const int underTheTopRow = qMax(0, theWindowWants.height() - qMax(thePageAreaWants.height(),
                                                                     m_pages->sizeHint().height()));

    // The list is counted once, because it has just been given its width:
    // adding it a second time would open the window a whole list wider
    // than it needs, and the rule below would then keep it that way.
    const int besideThePage = qMax(0, theWindowWants.width() - thePageAreaWants.width());

    QSize wanted(theBiggestPage.width() + besideThePage, theTopRowWants + underTheTopRow);
    wanted = wanted.expandedTo(theWindowWants);


    // **The first size is the owner's 730 by 650 for the whole window, and
    // 650 is also the least height it can be made**, grown with the
    // program's own size (6.9), by his word of 22 November 2026. A page
    // taller than that scrolls (13.1.4). What is set here is
    // the window inside its frame, so the title bar and border the desktop
    // draws around it are taken off. **Where the desktop says how large
    // they are only once the window is on screen** — Linux — the window it
    // was opened from is asked instead: it is on screen already, and the
    // desktop draws the same title bar and border around both.
    const auto theFrameOf = [](const QWidget *window) {
        const QWindow *native = window != nullptr ? window->windowHandle() : nullptr;
        const QMargins around = native != nullptr ? native->frameMargins() : QMargins();
        return QSize(around.left() + around.right(), around.top() + around.bottom());
    };
    QSize theFrame = theFrameOf(this);
    if (theFrame.isNull() && parentWidget() != nullptr)
        theFrame = theFrameOf(parentWidget()->window());
    const int percent = theProgramScaleInUse();
    // **Only the inside scales**: the title bar and the border are the
    // desktop's, drawn at the desktop's own size whatever this program's
    // scale, so what is left for the pages at 50% is half of what is left
    // at 100%, and everything that fits at 100% fits at 50% (6.9.2).
    const QSize inside = (QSize(kTheFirstWidth, kTheFirstHeight) - theFrame) * percent / 100;
    setMinimumHeight(inside.height());

    // What the pages themselves need, without the first size: a new
    // language asks only that, so a window the person made narrower than
    // the first size is not made wider while the words still fit.
    if (!withTheFirstSize)
        return wanted;

    // The height is the first height and never what the tallest page
    // wants; the width is what the pages want, and at least the first.
    return QSize(qMax(wanted.width(), inside.width()), inside.height());
}

QSize SettingsWindow::heldInsideTheMonitor(QSize wanted) const
{
    if (const QScreen *screen = this->screen()) {
        const QSize room = screen->availableGeometry().size() * kAtMostOfTheMonitor;
        wanted = QSize(qMin(wanted.width(), room.width()), qMin(wanted.height(), room.height()));
    }
    return wanted;
}

void SettingsWindow::makeItFit()
{
    QSize wanted = theRoomItWants();

    // **The window does not shrink under the person while they are using
    // it** (G-2): the pages grow as the players on this machine arrive, and
    // that is only ever given more room.
    if (m_itHasBeenFittedOnce)
        wanted = wanted.expandedTo(size());

    // A window the person has sized themselves is theirs: nothing here
    // takes room away from it or gives it more.
    if (m_itWasPutBack)
        return;

    wanted = heldInsideTheMonitor(wanted);
    m_itHasBeenFittedOnce = true;
    if (wanted != size())
        resize(wanted);
}

void SettingsWindow::scaleWithTheProgram()
{
    // **A change of UI scaling scales the window's own size, by the owner's
    // word of 22 November 2026** (13.1.4): from 100% to 150% the window the
    // person has is one and a half times as large, and back again at 100%.
    // Nothing is worked out again from the pages or from the first size —
    // doing that threw the person's size away and opened the window nearly
    // as tall as the monitor. A page that no longer fits scrolls.
    //
    // **It is done once every part of the window has its new font.** Qt
    // tells each widget of the change separately, in no set order, so the
    // window can hear of it before its own list and buttons; its smallest
    // size is then still the one of the old scale, and a window made
    // smaller was held at that and stayed there. This is therefore asked
    // for after the changes already waiting for every widget, and the
    // layout is worked out again before the window is sized.
    //
    // **It is worked out from the person's own size, kept as it would be at
    // 100%**, never from the size of the step before: where the monitor
    // held the window in at a large scale, or a step was rounded, the next
    // step would otherwise start from that, and back at 100% the person
    // would not get their own size again.
    theRoomItWants();  // the list down the left, measured at the new size
    if (layout() != nullptr)
        layout()->activate();
    const int percent = theProgramScaleInUse();
    if (percent == m_scaleDrawnAt || m_scaleDrawnAt <= 0)
        return;
    // **The person's size is the last one they gave the window** — a drag,
    // a size put back, a page that grew — kept as it would be at 100%. A
    // size the window gave itself for a scale is never theirs: not one the
    // monitor held in, not the extra width a page needed at that scale, not
    // one Qt gave it between two scales. The next step works from theirs.
    if (m_theirSizeAtAHundred.isEmpty() || m_sizeAtTheScaleDrawn.isValid()) {
        const QSize theirs = m_sizeAtTheScaleDrawn.isValid() ? m_sizeAtTheScaleDrawn : size();
        m_theirSizeAtAHundred = QSizeF(theirs) * 100.0 / m_scaleDrawnAt;
    }
    m_scaleDrawnAt = percent;
    m_sizeAtTheScaleDrawn = QSize();

    // A page wider than that at the new scale makes the window wider, as it
    // does at the first size (13.1.4), rather than scroll across.
    const QSize scaled = (m_theirSizeAtAHundred * percent / 100.0).toSize();
    const int thePagesWant = theRoomItWants(false).width();
    m_sizeAskedFor = heldInsideTheMonitor(QSize(qMax(scaled.width(), thePagesWant), scaled.height()));
    giveItTheSizeAskedFor();
}

void SettingsWindow::giveItTheSizeAskedFor()
{
    if (!m_sizeAskedFor.isValid() || m_scaleDrawnAt != theProgramScaleInUse())
        return;
    if (m_sizeAskedFor != size()) {
        m_itIsSizingItself = true;
        resize(m_sizeAskedFor);
        m_itIsSizingItself = false;
    }
    // Reached: from here on the size is the person's again.
    if (m_sizeAskedFor == size())
        m_sizeAskedFor = QSize();
}

bool SettingsWindow::event(QEvent *event)
{
    const bool handled = QDialog::event(event);

    // **The size a change of scale asked for is given again once the
    // layout is worked out anew, until it is reached.** Qt tells the parts
    // of this window of a new font one by one, in no set order, so when the
    // window is sized for a new scale some parts can still be drawn at the
    // old one, and the window cannot then be made smaller than they are.
    // When the last of them has its new font the layout is worked out
    // again, and the window takes the size it should have.
    if (event->type() == QEvent::LayoutRequest)
        giveItTheSizeAskedFor();
    return handled;
}

void SettingsWindow::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);

    // **Every other size is the person's own** — dragged by them, put back
    // where they left it, or grown for a page — so a size a change of scale
    // asked for and did not reach is given up: the size the window has at
    // the next change of scale is theirs. Not a size the window gives
    // itself, and not one Qt gives it between two scales, while the window
    // still stands at the size of the old one.
    if (m_itIsSizingItself || m_scaleDrawnAt <= 0 || theProgramScaleInUse() != m_scaleDrawnAt)
        return;
    m_sizeAskedFor = QSize();
    m_sizeAtTheScaleDrawn = event->size();
}

void SettingsWindow::fitTheNewWords()
{
    // **A new language keeps the person's size** and only makes the window
    // wider where the words of the widest page no longer fit beside the
    // list (13.3, 13.1.4). The height stays: a language changes how long
    // words are, not how many rows a page has, and asking the tallest page
    // for its height is what opened the window nearly as tall as the
    // monitor.
    const QSize wants = theRoomItWants(false);
    if (layout() != nullptr)
        layout()->activate();
    const QSize wanted = heldInsideTheMonitor(QSize(qMax(size().width(), wants.width()), size().height()));
    if (wanted != size())
        resize(wanted);
}

void SettingsWindow::putItBackWhereItWas()
{
    // **Where the person left it last time wins over anything worked out
    // here**, because they chose it. The size worked out above is what a
    // window that has never been moved opens at, and it stays the window's
    // smallest sensible size.
    const QSize worked = size();
    RememberedWindow::putItBack(this, m_settings, QLatin1String(RememberedWindow::kTheSettings));
    if (size() != worked)
        m_itWasPutBack = true;
}

void SettingsWindow::done(int result)
{
    // Remembered however it is closed — OK, Cancel, or the window's own
    // cross — and before the window goes. **At the size of the scale in use
    // by then**: Cancel puts the scale the window opened with back, and the
    // window would otherwise be remembered at the size of the scale it is
    // leaving, and open that small the next time.
    if (theProgramScaleInUse() != m_scaleDrawnAt)
        scaleWithTheProgram();
    RememberedWindow::rememberIt(this, m_settings, QLatin1String(RememberedWindow::kTheSettings));
    QDialog::done(result);
}

void SettingsWindow::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);

    // **The program's own size has changed** (6.9.4), so everything here is
    // drawn larger or smaller: the room the pages want, and the width of
    // the list down the left. Both are worked out again, and the window is
    // held inside the monitor (13.1.4).
    if (event->type() == QEvent::FontChange) {
        widestPercentage();
        spaceAroundTheScale();

        // **The mark beside a player is drawn by us**, so it does not grow
        // with the words of itself: it is drawn again at the size they are
        // now (6.9.2).
        for (QLabel *mark : m_marksOnPlayers) {
            if (mark != nullptr)
                mark->setPixmap(theMarkForAPlayerWeCannotDrive());
        }

        QMetaObject::invokeMethod(this, &SettingsWindow::scaleWithTheProgram, Qt::QueuedConnection);
    }

    // **A language has been chosen** (13.3), here or anywhere: every word
    // of this window is said again in it, at once.
    if (event->type() == QEvent::LanguageChange)
        sayEverythingAgainInTheNewLanguage();
}

void SettingsWindow::sayEverythingAgainInTheNewLanguage()
{
    SaidAgain::sayEverythingAgain(this);
    measureTheCache(); // the button says the amount again, in the new language
    if (m_showTheStatusBar != nullptr)
        m_showTheStatusBar->setText(theStatusBarSaysItsKey());
    if (m_lineExplained != nullptr)
        m_lineExplained->setText(theLineExplainedInWords());
    const QString note = tr("Note: this video player will start playing from the start of the video.");
    for (QLabel *mark : m_marksOnPlayers) {
        if (mark != nullptr)
            mark->setToolTip(note);
    }
    for (QRadioButton *player : m_players) {
        if (player != nullptr && player->property("carriesTheNote").toBool())
            player->setToolTip(player->property("theProgram").toString() + QLatin1Char('\n') + note);
    }

    // Words of another length want another width: the dropdowns are as wide
    // as their widest line, and the window fits what it holds (13.1.4).
    for (QComboBox *box : {m_picturesOpenAt, m_howOften}) {
        if (box != nullptr)
            asWideAsItsWidestLine(box);
    }
    fitTheNewWords();
}

void SettingsWindow::takeTheWordsOfActions(const QHash<QString, QString> &theWordsOfActions)
{
    if (m_shortcuts != nullptr)
        m_shortcuts->takeTheWordsOfActions(theWordsOfActions);
}

int SettingsWindow::thePageShown() const
{
    return m_pages->currentRow();
}

void SettingsWindow::showThisPage(int which)
{
    m_pages->setCurrentRow(which);
}

QStringList SettingsWindow::thePages() const
{
    QStringList words;
    for (int row = 0; row < m_pages->count(); ++row)
        words << m_pages->item(row)->text();
    return words;
}

// --- The General page ---------------------------------------------------

void SettingsWindow::spaceAroundTheScale()
{
    // **Half a line of empty space above the slider and half a line below
    // it** (6.9.1), by the owner's word of 22 November 2026: a line of the
    // words as large as the program draws them now, so it grows with them.
    if (m_scaleRow == nullptr)
        return;
    const int half = fontMetrics().height() / 2;
    m_scaleRow->setContentsMargins(0, half, 0, half);
}

void SettingsWindow::widestPercentage()
{
    if (!m_scaleSays)
        return;

    // **The number beside the slider is given the room its widest value
    // needs**, measured in the words as they are drawn now. With no width
    // of its own it was the first thing squeezed when the page ran short of
    // room, and "125%" came out as "12".
    const QString widest = tr("%1%").arg(kLargestProgramScale);
    const int room = m_scaleSays->fontMetrics().horizontalAdvance(widest);
    m_scaleSays->setMinimumWidth(room);
}

void SettingsWindow::asWideAsItsWidestLine(QComboBox *box)
{
    if (!box)
        return;

    // Qt grows such a box to whatever it is given unless it is told to ask
    // what is in it.
    box->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    box->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
}

QString SettingsWindow::theStatusBarSaysItsKey() const
{
    // **The key stands beside the setting**, and it is the key as this
    // person has set it, not the one chapter 11 lists. An action they have
    // taken every key off shows no brackets at all.
    const TheKeysNow keys = theDefaultsWith(m_settings.theKeysTheyHaveSet());
    const QList<QKeySequence> its = theKeysFor(keys, QLatin1String(kActionStatusBar));
    if (its.isEmpty())
        return tr("Show the status bar");
    return tr("Show the status bar (%1)").arg(its.first().toString(QKeySequence::NativeText));
}


QWidget *SettingsWindow::theGeneralPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("the_general_page"));
    auto *oneUnderTheOther = new QVBoxLayout(page);

    // **Language, the very first field of the page**, by the owner's word of
    // 17 November 2026 (13.3). Each language is listed by its own name, in
    // the alphabetical order of those names, so a person finds theirs
    // whichever one the program speaks. **A choice takes effect at once**,
    // in every window, and Cancel puts the one before back (13.7.2).
    auto *languageRow = new QFormLayout;
    m_language = new QComboBox(page);
    m_language->setObjectName(QStringLiteral("the_language"));
    for (const QString &code : theLanguagesThatShip())
        m_language->addItem(theNameOfTheLanguage(code), code);
    m_language->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    auto *languageSideBySide = new QHBoxLayout;
    languageSideBySide->addWidget(m_language);
    languageSideBySide->addStretch(1);
    languageRow->addRow(aRowCalled(page, QT_TR_NOOP("Language")), languageSideBySide);
    oneUnderTheOther->addLayout(languageRow);
    connect(m_language, &QComboBox::currentIndexChanged, this, &SettingsWindow::languageAsChosen);

    // The theme (6.7), which takes effect at once (6.7.5).
    auto *theme = new QGroupBox(page);
    said(theme, QT_TR_NOOP("Theme"));
    auto *themeUnder = new QVBoxLayout(theme);
    m_light = new QRadioButton(theme);
    m_dark = new QRadioButton(theme);
    m_followTheSystem = new QRadioButton(theme);
    said(m_light, QT_TR_NOOP("Light"));
    said(m_dark, QT_TR_NOOP("Dark"));
    said(m_followTheSystem, QT_TR_NOOP("Follow the system"));
    m_light->setObjectName(QStringLiteral("the_light_theme"));
    m_dark->setObjectName(QStringLiteral("the_dark_theme"));
    m_followTheSystem->setObjectName(QStringLiteral("follow_the_system"));
    themeUnder->addWidget(m_light);
    themeUnder->addWidget(m_dark);
    themeUnder->addWidget(m_followTheSystem);
    for (QRadioButton *one : {m_light, m_dark, m_followTheSystem})
        connect(one, &QRadioButton::toggled, this, [this](bool on) { if (on) themeAsChosen(); });
    oneUnderTheOther->addWidget(theme);

    auto *theRest = new QFormLayout;

    // **How large the program draws itself** (6.9), a row like any other:
    // the words, then the slider, then what it says now.
    m_scale = new QSlider(Qt::Horizontal, page);
    m_scale->setObjectName(QStringLiteral("the_scale"));
    m_scale->setRange(kSmallestProgramScale, kLargestProgramScale);
    m_scale->setTickInterval(kProgramScaleMarkEvery);
    m_scale->setTickPosition(QSlider::TicksAbove);
    m_scale->setSingleStep(kProgramScaleStep);
    m_scale->setPageStep(kProgramScalePageStep);
    m_scaleSays = new QLabel(page);
    m_scaleSays->setObjectName(QStringLiteral("the_scale_says"));
    m_scaleSays->setTextFormat(Qt::PlainText);
    widestPercentage();

    // **Nothing happens while the slider is being dragged.** Everything in
    // this window is drawn larger or smaller as the scale changes, the
    // slider under the hand with it, so a scale that followed the drag took
    // the slider out from under the pointer and could not be aimed. It
    // takes effect when the slider is let go. A value set any other way —
    // the arrow keys, Page up, a click on the groove — is not a drag and
    // takes effect at once.
    connect(m_scale, &QSlider::valueChanged, this, [this](int value) {
        // **Steps of 5%** (6.9.1): a drag lands on the nearer step.
        const int step = programScaleHeldToItsLimits(value);
        if (step != value) {
            m_scale->setValue(step);
            return;
        }
        m_scaleSays->setText(tr("%1%").arg(value));
        if (!m_scale->isSliderDown())
            scaleAsChosen();
    });
    connect(m_scale, &QSlider::sliderReleased, this, [this] { scaleAsChosen(); });

    auto *scaleSideBySide = new QHBoxLayout;
    scaleSideBySide->addWidget(m_scale, 1);
    scaleSideBySide->addWidget(m_scaleSays);
    m_scaleRow = scaleSideBySide;
    spaceAroundTheScale();
    theRest->addRow(aRowCalled(page, QT_TR_NOOP("UI scaling")), scaleSideBySide);

    // What a picture opens at (7.1), in the order the brief lists them.
    m_picturesOpenAt = new QComboBox(page);
    m_picturesOpenAt->setObjectName(QStringLiteral("a_picture_opens_at"));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Fit to window, never enlarging"), int(HowAPictureOpens::FitNeverEnlarging));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Fit to window"), int(HowAPictureOpens::Fit));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Actual size"), int(HowAPictureOpens::ActualSize));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Custom percentage"), int(HowAPictureOpens::APercentage));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Keep the previous zoom"), int(HowAPictureOpens::KeepTheLastZoom));

    m_theirPercentage = new QSpinBox(page);
    m_theirPercentage->setObjectName(QStringLiteral("their_own_percentage"));
    m_theirPercentage->setRange(int(kSmallestZoom * 100), int(kLargestZoom * 100));
    m_theirPercentage->setSuffix(tr("%"));

    // The percentage means something only under the one choice that asks
    // for it, so it is only alive there (G-2).
    const auto onlyWithAPercentage = [this] {
        const bool theirs = m_picturesOpenAt->currentData().toInt() == int(HowAPictureOpens::APercentage);
        m_theirPercentage->setEnabled(theirs);
    };
    connect(m_picturesOpenAt, &QComboBox::currentIndexChanged, this, [onlyWithAPercentage](int) {
        onlyWithAPercentage();
    });

    // **A dropdown is as wide as its longest line and no wider.** Stretched
    // across the row it says nothing more and makes the window wider than
    // it needs to be.
    asWideAsItsWidestLine(m_picturesOpenAt);

    auto *openAt = new QHBoxLayout;
    openAt->addWidget(m_picturesOpenAt);
    openAt->addWidget(m_theirPercentage);
    openAt->addStretch(1);
    theRest->addRow(aRowCalled(page, QT_TR_NOOP("Open pictures at")), openAt);

    // How often the program asks whether there is a newer version (16.8.2).
    m_howOften = new QComboBox(page);
    m_howOften->setObjectName(QStringLiteral("how_often_to_check"));
    anItem(m_howOften, QT_TR_NOOP("Daily"), int(HowOftenToCheck::Daily));
    anItem(m_howOften, QT_TR_NOOP("Weekly"), int(HowOftenToCheck::Weekly));
    anItem(m_howOften, QT_TR_NOOP("Monthly"), int(HowOftenToCheck::Monthly));
    anItem(m_howOften, QT_TR_NOOP("Never"), int(HowOftenToCheck::Never));
    asWideAsItsWidestLine(m_howOften);
    auto *howOftenRow = new QHBoxLayout;
    howOftenRow->addWidget(m_howOften);
    howOftenRow->addStretch(1);
    theRest->addRow(aRowCalled(page, QT_TR_NOOP("Check for updates")), howOftenRow);
    oneUnderTheOther->addLayout(theRest);

    m_stepByTheEdges = new QCheckBox(page);
    said(m_stepByTheEdges, QT_TR_NOOP("Show the navigation arrows"));
    m_stepByTheEdges->setObjectName(QStringLiteral("step_by_clicking_the_edges"));
    m_rememberTheWindow = new QCheckBox(page);
    said(m_rememberTheWindow, QT_TR_NOOP("Remember the window's location and size"));
    m_rememberTheWindow->setObjectName(QStringLiteral("remember_the_window"));
    m_showTheStatusBar = new QCheckBox(theStatusBarSaysItsKey(), page);
    m_showTheStatusBar->setObjectName(QStringLiteral("show_the_status_bar"));
    m_theWheelZooms = new QCheckBox(page);
    said(m_theWheelZooms, QT_TR_NOOP("Mouse wheel zooms (off = Mouse wheel navigates)"));
    m_theWheelZooms->setObjectName(QStringLiteral("the_wheel_zooms"));
    // **Go round at the ends** (8.5.4 as the owner changed it): at the last
    // picture, next goes to the first.
    m_loopImages = new QCheckBox(page);
    said(m_loopImages, QT_TR_NOOP("Loop images"));
    m_loopImages->setObjectName(QStringLiteral("loop_images"));

    // **Escape, with nothing left to back out of, exits** — or not, as the
    // person says (10.1.1), by the owner's word of 20 November 2026.
    m_escapeExits = new QCheckBox(page);
    said(m_escapeExits, QT_TR_NOOP("Use the Esc key to exit the program"));
    m_escapeExits->setObjectName(QStringLiteral("escape_exits_the_program"));

    for (QCheckBox *one : {m_stepByTheEdges, m_loopImages, m_rememberTheWindow,
                           m_showTheStatusBar, m_theWheelZooms, m_escapeExits})
        oneUnderTheOther->addWidget(one);

    // **The number stands in the sentence, where the word ten stood**:
    // `Keep the last [10] pictures in File > Recent`. The sentence is in two
    // strings because a box stands in the middle of it, and neither half is
    // glued to the other anywhere in the code (16.7).
    m_keepTheRecent = new QCheckBox(page);
    said(m_keepTheRecent, QT_TR_NOOP("Keep the last"));
    m_keepTheRecent->setObjectName(QStringLiteral("keep_the_recent_pictures"));

    // **How many of them**, which used to be ten and nothing else.
    m_howManyRecent = new QSpinBox(page);
    m_howManyRecent->setObjectName(QStringLiteral("how_many_recent"));
    m_howManyRecent->setRange(Settings::kFewestRecentKept, Settings::kMostRecentKept);

    m_recentSaysTheRest = new QLabel(page);
    said(m_recentSaysTheRest, QT_TR_NOOP("pictures in File > Recent"));
    m_recentSaysTheRest->setObjectName(QStringLiteral("the_rest_of_the_recent_line"));
    m_recentSaysTheRest->setTextFormat(Qt::PlainText);

    // The number means nothing while the list is not kept at all, so it is
    // only alive with the box ticked (G-2).
    connect(m_keepTheRecent, &QCheckBox::toggled, this, [this](bool keeping) {
        m_howManyRecent->setEnabled(keeping);
        m_recentSaysTheRest->setEnabled(keeping);
    });
    m_emptyTheRecent = new QPushButton(page);
    said(m_emptyTheRecent, QT_TR_NOOP("Clear list"));
    m_emptyTheRecent->setObjectName(QStringLiteral("empty_the_recent"));

    // **This button is not a setting and does not wait for OK** (13.7.1):
    // it happens the moment it is pressed, Cancel does not undo it, and it
    // says what it did.
    connect(m_emptyTheRecent, &QPushButton::clicked, this, [this] {
        emit theRecentWasEmptied();
        m_says->setText(tr("Recent list cleared."));
    });
    auto *recent = new QHBoxLayout;
    recent->addWidget(m_keepTheRecent);
    recent->addWidget(m_howManyRecent);
    recent->addWidget(m_recentSaysTheRest);
    recent->addStretch(1);
    recent->addWidget(m_emptyTheRecent);
    oneUnderTheOther->addLayout(recent);

    oneUnderTheOther->addStretch(1);
    return page;
}

void SettingsWindow::showTheGeneralPage()
{
    const int language = m_language->findData(m_settings.language());
    m_language->setCurrentIndex(language < 0 ? 0 : language);

    const Theme theme = m_settings.theme();
    m_light->setChecked(theme == Theme::Light);
    m_dark->setChecked(theme == Theme::Dark);
    m_followTheSystem->setChecked(theme == Theme::FollowTheSystem);

    m_scale->setValue(m_settings.programScale());
    m_scaleSays->setText(tr("%1%").arg(m_scale->value()));

    const int howOften = m_howOften->findData(int(m_settings.howOftenToCheck()));
    m_howOften->setCurrentIndex(howOften < 0 ? 0 : howOften);

    const int openAt = m_picturesOpenAt->findData(int(m_settings.howPicturesOpen()));
    m_picturesOpenAt->setCurrentIndex(openAt < 0 ? 0 : openAt);
    m_theirPercentage->setValue(m_settings.theirOwnPercentage());
    m_theirPercentage->setEnabled(m_settings.howPicturesOpen() == HowAPictureOpens::APercentage);

    m_stepByTheEdges->setChecked(m_settings.stepByClickingTheEdges());
    m_rememberTheWindow->setChecked(m_settings.rememberTheWindow());
    m_showTheStatusBar->setChecked(m_settings.showTheStatusBar());
    m_keepTheRecent->setChecked(m_settings.keepTheRecentPictures());
    m_howManyRecent->setValue(m_settings.howManyRecentAreKept());
    m_howManyRecent->setEnabled(m_settings.keepTheRecentPictures());
    m_recentSaysTheRest->setEnabled(m_settings.keepTheRecentPictures());
    m_loopImages->setChecked(m_settings.loopImages());
    m_theWheelZooms->setChecked(m_settings.theWheelZooms());
    m_escapeExits->setChecked(m_settings.escapeExitsTheProgram());
}

void SettingsWindow::writeTheGeneralPage()
{
    m_settings.setLanguage(m_language->currentData().toString());
    m_settings.setTheme(m_light->isChecked() ? Theme::Light
                                             : (m_dark->isChecked() ? Theme::Dark : Theme::FollowTheSystem));
    m_settings.setProgramScale(m_scale->value());
    m_settings.setHowOftenToCheck(HowOftenToCheck(m_howOften->currentData().toInt()));
    m_settings.setHowPicturesOpen(HowAPictureOpens(m_picturesOpenAt->currentData().toInt()),
                                  m_theirPercentage->value());
    m_settings.setStepByClickingTheEdges(m_stepByTheEdges->isChecked());
    m_settings.setRememberTheWindow(m_rememberTheWindow->isChecked());
    m_settings.setShowTheStatusBar(m_showTheStatusBar->isChecked());
    m_settings.setKeepTheRecentPictures(m_keepTheRecent->isChecked());
    m_settings.setHowManyRecentAreKept(m_howManyRecent->value());
    m_settings.setLoopImages(m_loopImages->isChecked());
    m_settings.setTheWheelZooms(m_theWheelZooms->isChecked());
    m_settings.setEscapeExitsTheProgram(m_escapeExits->isChecked());
}

void SettingsWindow::putTheGeneralPageBack()
{
    // What 13.3 says each one starts as. The theme and the scale show at
    // once, as they do when they are chosen by hand (13.7.2).
    const int language = m_language->findData(theLanguageToBeginWith(theLanguagesThatShip(), QLocale::system()));
    m_language->setCurrentIndex(language < 0 ? 0 : language);
    m_followTheSystem->setChecked(true);
    m_scale->setValue(kProgramScaleToBeginWith);

    const int daily = m_howOften->findData(int(HowOftenToCheck::Daily));
    m_howOften->setCurrentIndex(daily < 0 ? 0 : daily);

    const int fit = m_picturesOpenAt->findData(int(HowAPictureOpens::FitNeverEnlarging));
    m_picturesOpenAt->setCurrentIndex(fit < 0 ? 0 : fit);
    m_theirPercentage->setValue(100);
    m_theirPercentage->setEnabled(false);

    m_stepByTheEdges->setChecked(true);
    m_rememberTheWindow->setChecked(true);
    m_showTheStatusBar->setChecked(true);
    m_keepTheRecent->setChecked(true);
    m_howManyRecent->setValue(Settings::kRecentKeptToBeginWith);
    m_howManyRecent->setEnabled(true);
    m_recentSaysTheRest->setEnabled(true);
    m_loopImages->setChecked(false);
    m_theWheelZooms->setChecked(true);
    m_escapeExits->setChecked(true);
}

void SettingsWindow::themeAsChosen()
{
    // **At once**, on every window of the program, and nothing is written
    // until OK (6.7.5, 13.7.2).
    const Theme chosen = m_light->isChecked()
                             ? Theme::Light
                             : (m_dark->isChecked() ? Theme::Dark : Theme::FollowTheSystem);
    putTheThemeInUse(qobject_cast<QApplication *>(QCoreApplication::instance()), chosen);
}

void SettingsWindow::languageAsChosen()
{
    // **At once** (13.3): the program speaks the language the moment it is
    // picked. It is written down with OK, like every setting (13.1.3).
    const QString code = m_language->currentData().toString();
    if (!code.isEmpty() && code != theLanguageInUse())
        switchToTheLanguage(code);
}

void SettingsWindow::scaleAsChosen()
{
    m_scaleSays->setText(tr("%1%").arg(m_scale->value()));
    putTheProgramScaleInUse(qobject_cast<QApplication *>(QCoreApplication::instance()), m_scale->value());
}

// --- The Videos page -----------------------------------------------------

QPixmap SettingsWindow::theMarkForAPlayerWeCannotDrive() const
{
    // **Drawn here, not taken from the desktop**, so it is the same mark on
    // both systems and in both themes, and so no icon theme has to be there
    // for it to appear. A small blue circle with an i in it, as large as
    // the words beside it and no larger, so it grows with the scale (6.9).
    const int across = qMax(12, fontMetrics().height());
    const qreal howFine = devicePixelRatioF();

    QPixmap mark(QSize(across, across) * howFine);
    mark.setDevicePixelRatio(howFine);
    mark.fill(Qt::transparent);

    QPainter painter(&mark);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QColor blue(0x1E, 0x88, 0xE5);
    painter.setPen(Qt::NoPen);
    painter.setBrush(blue);
    painter.drawEllipse(QRectF(0.5, 0.5, across - 1.0, across - 1.0));

    QFont letter = font();
    letter.setPixelSize(qMax(7, int(across * 0.68)));
    letter.setBold(true);
    painter.setFont(letter);
    painter.setPen(Qt::white);
    painter.drawText(QRect(0, 0, across, across), Qt::AlignCenter, QStringLiteral("i"));
    return mark;
}


QWidget *SettingsWindow::theVideosPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("the_videos_page"));
    auto *oneUnderTheOther = new QVBoxLayout(page);

    auto *which = new QGroupBox(page);
    said(which, QT_TR_NOOP("Video player"));
    m_playersStandHere = new QVBoxLayout(which);

    // Finding out which players this machine has reads the disk and asks
    // the desktop, so it is done away from this thread (OR-5) and the page
    // says so until the answer is here.
    m_lookingForPlayers = new QLabel(which);
    said(m_lookingForPlayers, QT_TR_NOOP("Searching for players…"));
    m_lookingForPlayers->setObjectName(QStringLiteral("looking_for_the_players"));
    m_lookingForPlayers->setTextFormat(Qt::PlainText);
    m_playersStandHere->addWidget(m_lookingForPlayers);

    // **The line of words stands in the same block as the players** (13.5.3).
    // It belongs to whichever player is chosen above it, and a border drawn
    // round the choices alone, with the line outside, read as though the
    // line belonged to the last choice in the box.
    auto *line = new QWidget(which);
    m_theLineBlock = line;
    auto *lineUnder = new QVBoxLayout(line);
    lineUnder->setContentsMargins(0, 0, 0, 0);

    auto *lineIsCalled = new QLabel(line);
    said(lineIsCalled, QT_TR_NOOP("Command line"));
    lineIsCalled->setObjectName(QStringLiteral("the_line_is_called"));
    lineIsCalled->setTextFormat(Qt::PlainText);
    lineUnder->addWidget(lineIsCalled);

    m_line = new QLineEdit(line);
    m_line->setObjectName(QStringLiteral("the_line_of_words"));
    m_line->setMaxLength(kLongestLine);

    // **Until the players are here there is no player for a line to belong
    // to**, so the field cannot be written in. It stood there empty and
    // ready while the page said "Searching for players…", and whatever was
    // typed into it was thrown away the moment the list arrived — which is
    // the program taking something from somebody without saying so (G-2).
    // `showTheLineOfTheChosenPlayer` decides from then on, as it always did.
    m_line->setEnabled(false);
    lineUnder->addWidget(m_line);

    // **Directly under it, a line that explains them** (13.5.3.2).
    m_lineExplained = new QLabel(theLineExplainedInWords(), line);
    m_lineExplained->setObjectName(QStringLiteral("the_line_explained"));
    m_lineExplained->setTextFormat(Qt::PlainText);
    m_lineExplained->setWordWrap(true);
    lineUnder->addWidget(m_lineExplained);

    // **Reset to what we know** beside the field puts ours back (13.5.3.3).
    m_resetTheLine = new QPushButton(line);
    said(m_resetTheLine, QT_TR_NOOP("Reset"));
    m_resetTheLine->setObjectName(QStringLiteral("reset_the_line"));
    m_resetTheLine->setEnabled(false); // for the reason beside the field
    connect(m_resetTheLine, &QPushButton::clicked, this, [this] {
        // **Reset puts back the line we know for whichever player is
        // chosen**, the associated one among them (13.5.3.3). For a player
        // we have never heard of there is no line we know, so the field is
        // emptied, which is what "what we know" is for them (13.7).
        const PlayerWanted chosen = theChosenPlayer();
        const VideoPlayer asWeDriveIt = chosen.theAssociatedOne ? m_found.theAssociatedOne
                                        : chosen.program.isEmpty() ? VideoPlayer()
                                                                   : thePlayerOfThisProgram(chosen.program);
        m_line->setText(theLineWeKnowFor(asWeDriveIt));
        keepTheLineOfTheChosenPlayer();
    });
    auto *resetSideBySide = new QHBoxLayout;
    resetSideBySide->addStretch(1);
    resetSideBySide->addWidget(m_resetTheLine);
    lineUnder->addLayout(resetSideBySide);
    m_playersStandHere->addWidget(line);
    oneUnderTheOther->addWidget(which);

    oneUnderTheOther->addStretch(1);

    connect(m_line, &QLineEdit::textEdited, this, [this](const QString &) {
        keepTheLineOfTheChosenPlayer();
    });

    return page;
}

QString SettingsWindow::theLineExplainedInWords() const
{
    return tr("%1 = video file · %2 = seconds (62.250) · %3 = milliseconds (62250) · "
              "%4 = time (00:01:02)\nExample: --start-time=%2 %1")
        .arg(QStringLiteral("%video%"),
             QStringLiteral("%seconds%"),
             QStringLiteral("%milliseconds%"),
             QStringLiteral("%clock%"));
}

void SettingsWindow::showTheVideosPage()
{
    // Nothing of this page is read from the settings here: the player, its
    // line and Browse all wait for the looking at the disk to come back.
}

void SettingsWindow::takeWhatWasFound(const TheVideosHere &found)
{
    m_found = found;
    buildThePlayers();

    // The Videos page has just grown by a row for every player on this
    // machine, so the window is given room for it rather than leaving the
    // page to scroll (13.1.4).
    makeItFit();
}

void SettingsWindow::buildThePlayers()
{
    if (m_playersStandHere == nullptr)
        return;

    if (m_lookingForPlayers != nullptr) {
        m_playersStandHere->removeWidget(m_lookingForPlayers);
        m_lookingForPlayers->deleteLater();
        m_lookingForPlayers = nullptr;
    }

    m_players.clear();
    m_marksOnPlayers.clear();
    QWidget *where = m_playersStandHere->parentWidget();
    const PlayerWanted wanted = m_settings.thePlayerWanted();

    // **The associated player**, the first choice (13.5.1.1): the program
    // this machine opens that kind of video with, worked out by us and
    // started by us.
    m_theAssociatedOne = new QRadioButton(where);
    said(m_theAssociatedOne, QT_TR_NOOP("Associated player"));
    m_theAssociatedOne->setObjectName(QStringLiteral("the_associated_player"));
    m_playersStandHere->addWidget(m_theAssociatedOne);

    // **Every player found on this machine**, by the name a person knows it
    // by. Only players actually present are offered (13.5.1.2).
    for (const APlayerHere &one : m_found.players) {
        auto *button = new QRadioButton(one.name, where);
        button->setObjectName(QStringLiteral("the_player_") + QFileInfo(one.program).fileName());
        button->setToolTip(one.program);
        button->setProperty("theProgram", one.program);
        m_players.append(button);

        if (one.weCanTellItAMoment) {
            m_playersStandHere->addWidget(button);
            continue;
        }

        // **A player we cannot tell a moment to is marked**, with a small
        // blue circle holding an i after its name, and the note on hover.
        // It still starts the video; it starts it at the beginning, and
        // nobody should have to find that out by trying it (G-2).
        auto *marked = new QWidget(where);
        auto *sideBySide = new QHBoxLayout(marked);
        sideBySide->setContentsMargins(0, 0, 0, 0);
        auto *mark = new QLabel(marked);
        mark->setObjectName(QStringLiteral("the_mark_on_") + QFileInfo(one.program).fileName());
        mark->setPixmap(theMarkForAPlayerWeCannotDrive());
        m_marksOnPlayers.append(mark);
        const QString note = tr("Note: this video player will start playing from the start of the video.");
        mark->setToolTip(note);
        button->setToolTip(one.program + QLatin1Char('\n') + note);
        button->setProperty("carriesTheNote", true);
        sideBySide->addWidget(button);
        sideBySide->addWidget(mark);
        sideBySide->addStretch(1);
        m_playersStandHere->addWidget(marked);
    }

    // **Custom**, with a Browse button and the path of the chosen program
    // beside it (13.5.1.3).
    m_custom = new QRadioButton(where);
    said(m_custom, QT_TR_NOOP("Custom"));
    m_custom->setObjectName(QStringLiteral("a_custom_player"));
    m_browse = new QPushButton(where);
    said(m_browse, QT_TR_NOOP("Browse…"));
    m_browse->setObjectName(QStringLiteral("browse_for_a_player"));
    m_customSays = new QLabel(where);
    m_customSays->setObjectName(QStringLiteral("the_custom_player"));
    m_customSays->setTextFormat(Qt::PlainText);
    m_customSays->setWordWrap(true);
    connect(m_browse, &QPushButton::clicked, this, &SettingsWindow::chooseCustom);

    auto *customSideBySide = new QHBoxLayout;
    customSideBySide->addWidget(m_custom);
    customSideBySide->addWidget(m_browse);
    customSideBySide->addWidget(m_customSays, 1);
    m_playersStandHere->addLayout(customSideBySide);

    // **The command line stands under the players** (13.5.3). This page is
    // built in two moments — the line at the first, the players when the
    // looking at the disk comes back — so the line is moved to the end here,
    // where the players it belongs to are finally known.
    if (m_theLineBlock != nullptr) {
        m_playersStandHere->removeWidget(m_theLineBlock);
        m_playersStandHere->addWidget(m_theLineBlock);
    }

    // Which of them the settings name. A player that was chosen once and
    // has been removed since is no longer in the list, so the choice falls
    // back to Custom holding its path, where the person can see what it was
    // (13.8).
    //
    // **Unless Restore defaults was pressed while the looking was still
    // out**, in which case what this page says is the associated player and
    // the settings have nothing to say about it (13.7).
    bool oneIsChosen = false;
    if (m_theDefaultsWereAskedFor) {
        m_theAssociatedOne->setChecked(true);
        oneIsChosen = true;
    } else if (wanted.theAssociatedOne) {
        m_theAssociatedOne->setChecked(true);
        oneIsChosen = true;
    } else {
        // **Custom is a button of its own** (12.7.3.5): a program reached by
        // Custom comes back on Custom with Custom's line, even where that
        // same program also has a button of its own in the list.
        for (QRadioButton *one : m_players) {
            if (wanted.itIsCustom)
                break;
            if (one->property("theProgram").toString() != wanted.program)
                continue;
            one->setChecked(true);
            oneIsChosen = true;
            break;
        }
        if (!oneIsChosen) {
            m_customProgram = wanted.program;
            m_customSays->setText(wanted.program);
            m_custom->setChecked(true);
            oneIsChosen = true;
        }
    }
    if (!oneIsChosen)
        m_theAssociatedOne->setChecked(true);

    // Every button says, as it is chosen, which line belongs to it.
    const auto whenChosen = [this](bool on) {
        if (on)
            showTheLineOfTheChosenPlayer();
    };
    connect(m_theAssociatedOne, &QRadioButton::toggled, this, whenChosen);
    connect(m_custom, &QRadioButton::toggled, this, whenChosen);
    for (QRadioButton *one : m_players)
        connect(one, &QRadioButton::toggled, this, whenChosen);

    m_lineBelongsTo.clear();
    showTheLineOfTheChosenPlayer();
}

PlayerWanted SettingsWindow::theChosenPlayer() const
{
    PlayerWanted wanted;
    if (m_theAssociatedOne == nullptr || m_theAssociatedOne->isChecked())
        return wanted; // the associated one, which is also what an unbuilt page means

    for (QRadioButton *one : m_players) {
        if (!one->isChecked())
            continue;
        wanted.theAssociatedOne = false;
        wanted.program = one->property("theProgram").toString();
        return wanted;
    }

    if (m_custom != nullptr && m_custom->isChecked()) {
        // **Custom with nothing browsed to is not the associated player.**
        // It is a choice the person has not finished making: the page says
        // so, and OK writes nothing about the player, rather than giving
        // them a player they never ticked (G-2).
        wanted.theAssociatedOne = false;
        wanted.itIsCustom = true;
        wanted.program = m_customProgram;
        return wanted;
    }

    return wanted;
}

void SettingsWindow::keepTheLineOfTheChosenPlayer()
{
    // **What the person writes** is remembered for that player (12.7.3.3),
    // here, while the window stands open; OK writes it. It is called when
    // they write in the field and when they press Reset to what we know,
    // and at no other time: both of those are acts of theirs.
    if (m_lineBelongsTo.isEmpty())
        return;
    m_linesWritten.insert(m_lineBelongsTo, m_line->text());
}

// The one line that asks for Browse, in one place, so that what writes it
// and what clears it can never come to differ.
QString SettingsWindow::theBrowseIsWanted()
{
    return tr("Choose a program with Browse…");
}

void SettingsWindow::showTheLineOfTheChosenPlayer()
{
    // **Dead while no radio button is chosen at all**, which is the one
    // case the owner left it grey for (13.5.3.0): until the looking at the
    // disk comes back there are no players to tick, so nobody could tell
    // whose line they were editing, and whatever was typed could only be
    // thrown away. Restore defaults can reach here in that moment too.
    if (!m_found.itWasLookedFor) {
        m_lineBelongsTo.clear();
        m_line->setEnabled(false);
        m_resetTheLine->setEnabled(false);
        return;
    }

    const PlayerWanted chosen = theChosenPlayer();

    // **Asking for Browse goes the moment it is no longer true**, and it is
    // cleared here, where every road through this function passes — the
    // associated player as much as a player by name. A window that still
    // asks for Browse beside a choice already made reads as though the
    // choice had not been taken (G-2). Only our own line is cleared:
    // anything else the window is saying is not ours to wipe.
    if (m_says->text() == theBrowseIsWanted())
        m_says->clear();

    // **Nothing is remembered for merely looking at a player.** Only what
    // the person writes is theirs (13.5.3.3), and a line kept just because
    // they clicked a radio button would turn the line we know into a line
    // of their own — and then a later version of this program could never
    // mend it for them.

    // **The field and its Reset button are live for every choice**, by the
    // owner's word of 17 November 2026: the associated player, a player
    // found by name and Custom alike. They are dead only while no radio
    // button is chosen at all, which can happen only before the players
    // have arrived — then nobody could tell whose line they were editing
    // (13.5.3.0), and the page is built that way.
    m_line->setReadOnly(false);
    m_line->setEnabled(true);
    m_resetTheLine->setEnabled(true);

    // **Every radio button has its own line** (12.7.3.5): the associated
    // player, each player found by name, and Custom. So what the person
    // types is always kept for the button they ticked — even Custom with no
    // program named yet, because a person may write the line first, install
    // the player it is for, and come back to point at it.
    if (chosen.theAssociatedOne) {
        fillTheFieldFor(whichLineBelongsTo(chosen), m_found.theAssociatedOne);
        return;
    }

    if (chosen.itIsCustom) {
        // Where no program is named yet the line we know is nothing, and
        // the page says what Browse is for (13.5.1.3). Nothing of the
        // person's line is touched by that.
        fillTheFieldFor(whichLineBelongsTo(chosen),
                        chosen.program.isEmpty() ? VideoPlayer() : thePlayerOfThisProgram(chosen.program));
        if (chosen.program.isEmpty())
            m_says->setText(theBrowseIsWanted());
        return;
    }

    fillTheFieldFor(whichLineBelongsTo(chosen), thePlayerOfThisProgram(chosen.program));
}

void SettingsWindow::fillTheFieldFor(const QString &whichLine, const VideoPlayer &asWeDriveIt)
{
    m_lineBelongsTo = whichLine;

    // What this window already holds, then what the settings hold, and
    // where neither has anything, the line we know for the program behind
    // that button (12.7.3.3, 12.7.3.7). **A line the person wrote always
    // wins**: browsing Custom to another program leaves their line alone.
    const auto written = m_linesWritten.constFind(whichLine);
    if (written != m_linesWritten.constEnd()) {
        m_line->setText(*written);
        return;
    }

    // **A line the person wrote is not the same as no line at all**, even
    // when it is empty: an empty one they wrote on purpose starts the
    // player with the video alone (13.5.3.4), so the settings are asked
    // whether there is a line and not whether it says anything.
    //
    // After Restore defaults on this page there is nothing kept any more,
    // whatever is still in the settings until OK is pressed (13.7).
    if (!m_everyLineBack && m_settings.thereIsALineFor(whichLine)) {
        m_line->setText(m_settings.theLineFor(whichLine));
        return;
    }

    m_line->setText(theLineWeKnowFor(asWeDriveIt));
}

VideoPlayer SettingsWindow::thePlayerOfThisProgram(const QString &program) const
{
    // **The players found on this machine are already here**, so nothing
    // asks the disk again on the thread that draws (OR-5): what the looking
    // brought back is what the page knows about.
    for (const APlayerHere &one : m_found.players) {
        if (one.program == program)
            return one.asWeDriveIt;
    }

    // One the person browsed to themselves, which is not in that list: it
    // is recognised by what it is, so browsing to a player we know is told
    // that player's line (12.7.3.7). It was picked a moment ago in the
    // system's own dialog, which had just looked at it.
    return VideoPlayers::byProgram(program);
}

void SettingsWindow::chooseCustom()
{
    // **Our own picker, drawn at our size** (file_pickers.h), opening where
    // this machine keeps its programs.
    const QString chosen = FilePickers::askForAProgram(this, m_settings);
    if (chosen.isEmpty())
        return; // they thought better of it, and the old choice stays

    // **What Browse accepts** (13.5.1.3.1): a plain file this machine can
    // run. A folder, a document, a thing that cannot be run, or a shell is
    // refused the moment it is picked, with one line saying why, and the
    // old choice stays.
    const QFileInfo about(chosen);
    if (about.isDir()) {
        m_says->setText(tr("That is a folder, not a program."));
        return;
    }
    if (!about.isFile()) {
        m_says->setText(tr("That is not a program."));
        return;
    }
    if (!about.isExecutable()) {
        m_says->setText(tr("That file cannot be run."));
        return;
    }
    if (VideoPlayers::itIsAShell(chosen)) {
        // A shell would take the line of words apart a second time, which
        // 12.7.3.4 exists to prevent (13.5.1.3.1).
        m_says->setText(tr("A shell cannot be used as a player."));
        return;
    }

    m_customProgram = about.absoluteFilePath();
    m_customSays->setText(m_customProgram);
    m_says->clear();

    // **Custom is recognised by what it is** (12.7.3.7): browse to a player
    // we know and it is told that player's line.
    m_custom->setChecked(true);
    m_lineBelongsTo.clear();
    showTheLineOfTheChosenPlayer();
}

void SettingsWindow::writeTheVideosPage()
{

    // **Nothing is written about the player while the page cannot know
    // which one is chosen**, and the person's own choice is left exactly as
    // it was:
    //
    // 1. the looking has not come back yet, so there are no buttons to read
    //    and every answer would be "the associated one" — on a slow disk a
    //    person who pressed OK would have VLC quietly turned back into the
    //    associated player;
    // 2. Custom is ticked and nothing has been browsed to, so there is no
    //    program to write. Saying "the associated one" there would give
    //    them something they did not ask for (G-2).
    const bool customWithNothingInIt = m_custom != nullptr && m_custom->isChecked()
                                       && m_customProgram.isEmpty();
    const bool thePageKnowsWhichPlayer = m_found.itWasLookedFor && !customWithNothingInIt;

    // Restore defaults on this page puts every line back to what we know,
    // and the ones for players we never heard of are emptied (13.7). It
    // takes effect here, with OK, like every other change.
    if (m_everyLineBack)
        m_settings.forgetEveryLine();

    // Every line the person wrote, each kept by its player's whole path
    // (12.7.3.5), and then which player starts a video.
    for (auto one = m_linesWritten.constBegin(); one != m_linesWritten.constEnd(); ++one)
        m_settings.setTheLineFor(one.key(), one.value());

    if (!thePageKnowsWhichPlayer) {
        // **Restore defaults said the associated player**, and that is
        // known without any buttons to read: it is what 13.5 says this page
        // starts as. So it is written even here, where everything else
        // about the player is left alone (13.7).
        if (m_everyLineBack)
            m_settings.setThePlayerWanted(PlayerWanted());
        return;
    }

    PlayerWanted chosen = theChosenPlayer();
    const QString itsLine = whichLineBelongsTo(chosen);
    chosen.itHasALineOfItsOwn = m_settings.thereIsALineFor(itsLine);
    chosen.line = chosen.itHasALineOfItsOwn ? m_settings.theLineFor(itsLine) : QString();
    m_settings.setThePlayerWanted(chosen);
}

void SettingsWindow::putTheVideosPageBack()
{
    // The associated player, every line back to what we know, and the
    // closing off (13.5, 13.7). The lines of players we never heard of are
    // emptied, which is what "what we know" is for them (13.7).
    m_linesWritten.clear();
    m_lineBelongsTo.clear();
    m_everyLineBack = true;

    // **And the associated player is what this page starts as**, whether or
    // not there are buttons to tick yet: a page that came back from the
    // looking showing the old player while OK wrote the associated one
    // would be a page that lies to the person (13.7, G-2).
    m_theDefaultsWereAskedFor = true;
    if (m_theAssociatedOne != nullptr)
        m_theAssociatedOne->setChecked(true);
    m_customProgram.clear();
    if (m_customSays != nullptr)
        m_customSays->clear();
    showTheLineOfTheChosenPlayer();
}

// --- The File types page, on Windows alone ------------------------------

// --- The Thumbnails page (13.4) -----------------------------------------

QWidget *SettingsWindow::theThumbnailsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("the_thumbnails_page"));
    auto *oneUnderTheOther = new QVBoxLayout(page);
    auto *rows = new QFormLayout;

    // **Which of the four views the folder view shows** (9.0.1), one value
    // with the View menu's (9.3).
    m_folderShape = new QComboBox(page);
    m_folderShape->setObjectName(QStringLiteral("the_folder_view_shape"));
    anItem(m_folderShape, QT_TR_NOOP("Large icons"), int(FolderShape::LargeIcons));
    anItem(m_folderShape, QT_TR_NOOP("Medium icons"), int(FolderShape::MediumIcons));
    anItem(m_folderShape, QT_TR_NOOP("Small icons"), int(FolderShape::SmallIcons));
    anItem(m_folderShape, QT_TR_NOOP("Details"), int(FolderShape::Details));
    asWideAsItsWidestLine(m_folderShape);
    auto *shapeRow = new QHBoxLayout;
    shapeRow->addWidget(m_folderShape);
    shapeRow->addStretch(1);
    rows->addRow(aRowCalled(page, QT_TR_NOOP("Thumbnails")), shapeRow);

    // **How much disk the cache may use**: 128 MB to 2 GB (9.7.2).
    m_cacheMegabytes = new QSpinBox(page);
    m_cacheMegabytes->setObjectName(QStringLiteral("the_cache_size"));
    m_cacheMegabytes->setRange(Settings::kSmallestCacheMegabytes, Settings::kLargestCacheMegabytes);
    m_cacheMegabytes->setSingleStep(64);
    m_cacheMegabytes->setSuffix(QStringLiteral(" MB"));
    auto *cacheRow = new QHBoxLayout;
    cacheRow->addWidget(m_cacheMegabytes);
    cacheRow->addStretch(1);
    rows->addRow(aRowCalled(page, QT_TR_NOOP("Thumbnail cache size")), cacheRow);
    oneUnderTheOther->addLayout(rows);

    // **The size in pixels means opening every file** (9.0.4), and the
    // words say so, because it is the person's choice to make.
    m_showTheDimensions = new QCheckBox(page);
    said(m_showTheDimensions, QT_TR_NOOP("Show the Dimensions column in Details (reads every file)"));
    m_showTheDimensions->setObjectName(QStringLiteral("show_the_dimensions"));
    m_namesUnder = new QCheckBox(page);
    said(m_namesUnder, QT_TR_NOOP("Show the file name under each thumbnail"));
    m_namesUnder->setObjectName(QStringLiteral("names_under_the_thumbnails"));
    oneUnderTheOther->addWidget(m_showTheDimensions);
    oneUnderTheOther->addWidget(m_namesUnder);

    // **The button that empties the cache, saying how much it holds**
    // (9.7.5). Like Clear list, it is not a setting and does not wait for
    // OK (13.7.1).
    m_emptyTheCache = new QPushButton(page);
    m_emptyTheCache->setObjectName(QStringLiteral("empty_the_cache"));
    sayWhatTheCacheHolds(0, false);
    connect(m_emptyTheCache, &QPushButton::clicked, this, &SettingsWindow::emptyTheCache);
    auto *emptyRow = new QHBoxLayout;
    emptyRow->addWidget(m_emptyTheCache);
    emptyRow->addStretch(1);
    oneUnderTheOther->addLayout(emptyRow);

    oneUnderTheOther->addStretch(1);
    return page;
}

void SettingsWindow::showTheThumbnailsPage()
{
    const int shape = m_folderShape->findData(int(m_settings.folderShape()));
    m_folderShape->setCurrentIndex(shape < 0 ? 0 : shape);
    m_showTheDimensions->setChecked(m_settings.showTheDimensions());
    m_namesUnder->setChecked(m_settings.namesUnderTheThumbnails());
    m_cacheMegabytes->setValue(m_settings.thumbnailCacheMegabytes());
}

void SettingsWindow::writeTheThumbnailsPage()
{
    m_settings.setFolderShape(FolderShape(m_folderShape->currentData().toInt()));
    m_settings.setShowTheDimensions(m_showTheDimensions->isChecked());
    m_settings.setNamesUnderTheThumbnails(m_namesUnder->isChecked());
    m_settings.setThumbnailCacheMegabytes(m_cacheMegabytes->value());
}

void SettingsWindow::putTheThumbnailsPageBack()
{
    // What 13.4 says each one starts as.
    const int first = m_folderShape->findData(int(kFolderShapeToBeginWith));
    m_folderShape->setCurrentIndex(first < 0 ? 0 : first);
    m_showTheDimensions->setChecked(false);
    m_namesUnder->setChecked(true);
    m_cacheMegabytes->setValue(Settings::kCacheMegabytesToBeginWith);
}

void SettingsWindow::sayWhatTheCacheHolds(qint64 bytes, bool known)
{
    if (!known) {
        said(m_emptyTheCache, QT_TR_NOOP("Empty the cache"));
        return;
    }
    // With the amount in it; another language measures it again, so that
    // it is said again with the amount (13.3).
    m_emptyTheCache->setText(tr("Empty the cache (%1)")
                                 .arg(QLocale::c().formattedDataSize(bytes, 1, QLocale::DataSizeSIFormat)));
}

void SettingsWindow::takeTheThumbnailCache(ThumbnailCache *cache)
{
    m_cache = cache;
    measureTheCache();
}

void SettingsWindow::measureTheCache()
{
    if (m_cache == nullptr || m_cacheWork.isRunning())
        return;
    ThumbnailCache *cache = m_cache;
    QPointer<SettingsWindow> self(this);

    // Greyed while it is being measured, so that a click never does nothing
    // in silence (6.5.8).
    m_emptyTheCache->setEnabled(false);
    m_cacheWork = QtConcurrent::run([cache, self] {
        const ThumbnailCache::Measured measured = cache->measure();
        QMetaObject::invokeMethod(
            self.data(), [self, measured] {
                if (!self)
                    return;
                self->m_emptyTheCache->setEnabled(true);
                self->sayWhatTheCacheHolds(measured.bytes, true);
            },
            Qt::QueuedConnection);
    });
}

void SettingsWindow::emptyTheCache()
{
    if (m_cache == nullptr || m_cacheWork.isRunning())
        return;

    // **It happens the moment it is pressed, and says what it did**
    // (13.7.1). Only this program's own thumbnails are deleted, and a
    // folder that is not its own is left alone and said so (9.7.6).
    ThumbnailCache *cache = m_cache;
    QPointer<SettingsWindow> self(this);
    m_emptyTheCache->setEnabled(false);
    m_cacheWork = QtConcurrent::run([cache, self] {
        qint64 freed = 0;
        const ThumbnailCache::Emptied emptied = cache->empty(&freed);
        const ThumbnailCache::Measured measured = cache->measure();
        QMetaObject::invokeMethod(
            self.data(), [self, emptied, measured] {
                if (!self)
                    return;
                self->m_emptyTheCache->setEnabled(true);
                self->sayWhatTheCacheHolds(measured.bytes, true);
                switch (emptied) {
                case ThumbnailCache::Emptied::Emptied:
                    self->m_says->setText(tr("Thumbnail cache emptied."));
                    break;
                case ThumbnailCache::Emptied::NotThere:
                    self->m_says->setText(tr("The thumbnail cache is already empty."));
                    break;
                case ThumbnailCache::Emptied::NotOurs:
                    self->m_says->setText(tr("The thumbnail folder is not this program's own, so nothing "
                                             "in it was deleted."));
                    break;
                }
            },
            Qt::QueuedConnection);
    });
}

SettingsWindow::~SettingsWindow()
{
    // The cache is measured or emptied away from this thread; that work is
    // waited for, because it works on the cache the main window owns.
    m_cacheWork.waitForFinished();
}

QWidget *SettingsWindow::theFileTypesPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("the_file_types_page"));
    auto *oneUnderTheOther = new QVBoxLayout(page);

    // **Windows itself guards which program actually opens a type, and no
    // program may take that over** (13.6): this says so in one line, and
    // names where in Windows the person chooses it.
    auto *says = new QLabel(page);
    said(says, QT_TR_NOOP("Registers these types with Windows, so Chrono Viewer appears under "
                          "Open with. Which program actually opens a type is set in Windows, "
                          "under Settings > Apps > Default apps."));
    says->setTextFormat(Qt::PlainText);
    says->setWordWrap(true);
    oneUnderTheOther->addWidget(says);

    // **Four columns, read downwards**: the first column holds the first
    // few in order, the second the next few, and so on, so that a person
    // looking for `.png` runs their eye down a column as they would down a
    // list. One under the other they made a page taller than any monitor,
    // and a single column of twenty-odd short words is empty room to its
    // right.
    const QStringList endings = thePictureTypesOffered();
    const int howManyRows = (endings.size() + kTypeColumns - 1) / kTypeColumns;

    auto *inColumns = new QGridLayout;
    int where = 0;
    for (const QString &ending : endings) {
        auto *tick = new QCheckBox(QStringLiteral(".") + ending, page);
        tick->setObjectName(QStringLiteral("the_type_") + ending);
        tick->setChecked(true);
        if (howManyRows > 0)
            inColumns->addWidget(tick, where % howManyRows, where / howManyRows);
        m_fileTypes.append(tick);
        ++where;
    }
    for (int column = 0; column < kTypeColumns; ++column)
        inColumns->setColumnStretch(column, 1);
    oneUnderTheOther->addLayout(inColumns);

    m_register = new QPushButton(page);
    said(m_register, QT_TR_NOOP("Register the selected file types"));
    m_register->setObjectName(QStringLiteral("register_the_types"));
    m_registerSays = new QLabel(page);
    m_registerSays->setObjectName(QStringLiteral("what_registering_said"));
    m_registerSays->setTextFormat(Qt::PlainText);
    m_registerSays->setWordWrap(true);

    // **This button is not a setting and does not wait for OK** (13.7.1):
    // it happens the moment it is pressed, Cancel does not undo it, and it
    // says what it did.
    connect(m_register, &QPushButton::clicked, this, [this] {
        QStringList ticked;
        for (QCheckBox *one : m_fileTypes) {
            if (one->isChecked())
                ticked << one->text().mid(1);
        }
        if (ticked.isEmpty()) {
            m_registerSays->setText(tr("Nothing selected."));
            return;
        }

        QString why;
        if (registerTheseTypes(ticked, &why)) {
            m_registerSays->setText(tr("%n picture type(s) registered.", nullptr, ticked.size()));
            return;
        }
        m_registerSays->setText(why.isEmpty()
                                    ? tr("The types could not be registered.")
                                    : tr("The types could not be registered: %1").arg(why));
    });

    oneUnderTheOther->addWidget(m_register);
    oneUnderTheOther->addWidget(m_registerSays);
    oneUnderTheOther->addStretch(1);
    return page;
}

// --- OK, Cancel and Restore defaults ------------------------------------

void SettingsWindow::accept()
{
    // **OK keeps the changes of every page** (13.1.3), whichever page the
    // person happens to be standing on.
    writeTheGeneralPage();
    writeTheThumbnailsPage();
    m_settings.setSlideshow(m_slideshow->theSettingsNow());
    writeTheVideosPage();
    m_settings.setTheKeysTheyHaveSet(m_shortcuts->theKeysNow());

    emit theSettingsWereChanged();
    QDialog::accept();
}

void SettingsWindow::reject()
{
    // **Cancel throws the changes away** (13.1.3) — and the two that did
    // not wait for OK are put back to what they were when this window
    // opened (13.7.2).
    putTheThemeInUse(qobject_cast<QApplication *>(QCoreApplication::instance()), m_themeWhenOpened);
    putTheProgramScaleInUse(qobject_cast<QApplication *>(QCoreApplication::instance()), m_scaleWhenOpened);
    if (theLanguageInUse() != m_languageWhenOpened)
        switchToTheLanguage(m_languageWhenOpened);
    QDialog::reject();
}

void SettingsWindow::restoreTheDefaultsOfThePageShown()
{
    // **The page being shown, and no other**, and it says which page it did
    // (13.7).
    const int which = thePageShown();
    const QString words = (which >= 0 && which < m_pages->count()) ? m_pages->item(which)->text() : QString();

    switch (which) {
    case General:
        putTheGeneralPageBack();
        break;
    case Thumbnails:
        putTheThumbnailsPageBack();
        break;
    case Slideshow:
        m_slideshow->putEverythingBack();
        break;
    case Videos:
        putTheVideosPageBack();
        break;
    case KeyboardShortcuts:
        m_shortcuts->putEveryKeyBack();
        break;
    case FileTypes:
        for (QCheckBox *one : m_fileTypes)
            one->setChecked(true);
        break;
    default:
        return;
    }

    m_says->setText(tr("%1 restored to defaults. Press OK to keep.")
                        .arg(words));
}
