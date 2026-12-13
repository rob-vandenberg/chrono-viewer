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
#include "data_size.h"

#include "appearance.h"
#include "c_message_box.h"
#include "file_pickers.h"
#include "file_types.h"
#include "language_switch.h"
#include "program_scale.h"
#include "remembered_window.h"
#include "scaled_sizes.h"
#include "settings.h"
#include "settings_page.h"
#include "shortcuts_page.h"
#include "slideshow_page.h"
#include "theme.h"
#include "thumbnail_cache.h"
#include "update_check.h"
#include "updater.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QResizeEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMetaObject>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QtConcurrent>

// --- Version ------------------------------------------------------------
// settings_window.cpp 2.0.79

// --- Version history ----------------------------------------------------
// v2.0.79: The Check Now answer asks for its height at the width it really has
// v2.0.78: Page Up and Page Down open the previous and the next page
// v2.0.76: Keyboard shortcuts scroll inside one whole frame; the Check Now answer belongs to one opening
// v2.0.75: Discard alone on the left of Unsaved changes; Apply lights only when a setting differs from what was saved
// v2.0.74: The window of application-requirements.md, after Chrono IP Scanner 1.5.152's: General's five groups,
//          the Pictures page, every page in framed groups, every change at once, OK, Apply, Cancel with its
//          warning, Restore Defaults that asks, 760 wide and as high as General, sizes kept at 100%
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

using namespace chrono_viewer;

namespace {

// Says a lasting text of this window in the language in use, and again
// whenever the language changes (8.4). Its words are marked with QT_TR_NOOP
// where they are written, and gathered under this window's name.
QString inTheLanguageInUse(const char *words)
{
    return QCoreApplication::translate("SettingsWindow", words);
}

void said(QLabel *label, const char *words)
{
    showTranslated(label, [label, words] { label->setText(inTheLanguageInUse(words)); });
}

void said(QAbstractButton *button, const char *words)
{
    showTranslated(button, [button, words] { button->setText(inTheLanguageInUse(words)); });
}

// One line of a dropdown, said the same way.
void anItem(QComboBox *box, const char *words, int value)
{
    box->addItem(QString(), value);
    const int index = box->count() - 1;
    showTranslated(box, [box, index, words] { box->setItemText(index, inTheLanguageInUse(words)); });
}

// A row of controls side by side, 6 pixels apart (gap E), with the room
// left over at its right.
QHBoxLayout *sideBySide(std::initializer_list<QWidget *> widgets)
{
    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(row, settings_spacing::kBetweenControls);
    for (QWidget *widget : widgets)
        row->addWidget(widget);
    row->addStretch(1);
    return row;
}

// A message a button of a group gives, inside that group.
// **The answer of Check Now asks for the height it needs at the width it
// really has.** Qt measures a wrapping text at a guessed, narrower width, and
// its smallest height at its narrowest, one word to a line: General asked for
// more height than it shows, and the window grew at the answer.
class AnswerAtItsWidth : public QLabel
{
public:
    bool hasHeightForWidth() const override { return false; }
    QSize sizeHint() const override { return atItsWidth(QLabel::sizeHint()); }
    QSize minimumSizeHint() const override { return atItsWidth(QLabel::minimumSizeHint()); }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QLabel::resizeEvent(event);
        if (event->size().width() != event->oldSize().width())
            updateGeometry();
    }

private:
    QSize atItsWidth(QSize size) const
    {
        if (!text().isEmpty())
            size.setHeight(QLabel::heightForWidth(width()));
        return size;
    }
};

QLabel *aMessage(const QString &name)
{
    auto *says = new QLabel;
    says->setObjectName(name);
    says->setTextFormat(Qt::PlainText);
    says->setWordWrap(true);
    return says;
}

// How many columns the types stand in on the File types page (13.6).
constexpr int kTypeColumns = 4;

// The window is 760 pixels wide at 100%, and as high as General needs
// (application-requirements.md 2.2 item 3).
constexpr int kWindowWidth = 760;
constexpr int kLanguageRows = 20;
constexpr double kUpdatesWider = 1.3;
constexpr int kScaleMarksEvery = 25;
constexpr int kSidebarNarrowest = 160;
constexpr int kAfterTheLongestName = 12;
constexpr double kAtMostOfTheMonitor = 0.9;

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
                               QWidget *parent,
                               Updater *updater)
    : QDialog(parent)
    , m_settings(settings)
    , m_updater(updater)
{
    setObjectName(QStringLiteral("the_settings_window"));
    // **A window, never a dialog box** (2.2): minimize, maximize and close.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
    m_filling = true;

    // **The sections as a plain list down the left** (3.2).
    m_pages = new QListWidget(this);
    m_pages->setObjectName(QStringLiteral("the_pages"));
    m_pages->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_pages->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_pageShown = new QStackedWidget(this);
    m_pageShown->setObjectName(QStringLiteral("the_page_shown"));

    m_general = theGeneralPage();
    addThePage(General, QT_TR_NOOP("General"), m_general);
    addThePage(Pictures, QT_TR_NOOP("Pictures"), thePicturesPage());
    addThePage(Thumbnails, QT_TR_NOOP("Thumbnails"), theThumbnailsPage());
    m_slideshow = new SlideshowPage;
    addThePage(Slideshow, QT_TR_NOOP("Slideshow"), m_slideshow);
    addThePage(Videos, QT_TR_NOOP("Videos"), theVideosPage());

    // **One list that scrolls inside one frame** (19.2 and its example): the
    // frame stands whole on all four sides with the scroll bar inside it, at
    // its right. The page itself never scrolls, so no frame is cut off.
    m_shortcuts = new ShortcutsPage(theWordsOfActions, m_settings.theKeysTheyHaveSet());
    auto *keys = new QScrollArea;
    keys->setObjectName(QStringLiteral("the_keys_page"));
    keys->setWidgetResizable(true);
    keys->setFrameShape(QFrame::StyledPanel);
    keys->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    keys->setWidget(m_shortcuts);
    addThePage(KeyboardShortcuts, QT_TR_NOOP("Keyboard shortcuts"), keys, ItScrollsItself);

    // On Linux the File types page is not there at all: the desktop settles
    // that itself (13.6).
    if (thereIsAFileTypesPage())
        addThePage(FileTypes, QT_TR_NOOP("File types"), theFileTypesPage());

    connect(m_pages, &QListWidget::currentRowChanged, m_pageShown, &QStackedWidget::setCurrentIndex);
    m_pages->setCurrentRow(0);

    // **Restore Defaults at the left; OK, Apply and Cancel at the right, in
    // the desktop's own order** (5.1), all under the page (3.3).
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel,
                                         this);
    buttons->setObjectName(QStringLiteral("the_buttons"));
    m_ok = buttons->button(QDialogButtonBox::Ok);
    m_apply = buttons->button(QDialogButtonBox::Apply);
    m_cancel = buttons->button(QDialogButtonBox::Cancel);
    m_restoreDefaults = new QPushButton(this);
    m_restoreDefaults->setObjectName(QStringLiteral("restore_defaults"));
    connect(m_ok, &QPushButton::clicked, this, &SettingsWindow::accept);
    connect(m_apply, &QPushButton::clicked, this, &SettingsWindow::apply);
    connect(m_cancel, &QPushButton::clicked, this, &SettingsWindow::cancel);
    connect(m_restoreDefaults, &QPushButton::clicked, this, &SettingsWindow::restoreTheDefaultsOfThePageShown);

    // **The spacing standard** (2.6, 3.3): 12 on all four sides, 18 between
    // the sidebar and the page, 24 above the buttons, 6 between two buttons.
    auto *bottom = new QHBoxLayout;
    bottom->setContentsMargins(0, 0, 0, 0);
    bottom->addWidget(m_restoreDefaults);
    bottom->addStretch(1);
    bottom->addWidget(buttons);
    auto *grid = new QGridLayout(this);
    setScaledMargins(grid, QMargins(12, 12, 12, 12));
    whenScaled(grid, [grid, bottom, buttons] {
        grid->setHorizontalSpacing(scaledSize(18));
        grid->setVerticalSpacing(scaledSize(24));
        bottom->setSpacing(scaledSize(6));
        if (buttons->layout() != nullptr)
            buttons->layout()->setSpacing(scaledSize(6));
    });
    grid->addWidget(m_pages, 0, 0);
    grid->addWidget(m_pageShown, 0, 1);
    grid->addLayout(bottom, 1, 1);
    grid->setRowStretch(0, 1);
    grid->setColumnStretch(1, 1);

    showTranslated(this, [this] {
        //: %1 is the program's name, never translated
        setWindowTitle(tr("%1 - Settings").arg(QStringLiteral("Chrono Viewer")));
        m_restoreDefaults->setText(tr("Restore Defaults"));
        fitTheSidebar();
    });

    // What Cancel puts back, and what General shows: every setting as it is
    // now, and the look in use.
    m_saved = m_settings.everySetting();
    if (Appearance *appearance = Appearance::inUse()) {
        m_themeSaved = appearance->theme();
        m_scaleSaved = appearance->scale();
        m_languageSaved = appearance->language();
    } else {
        m_themeSaved = m_settings.theme();
        m_scaleSaved = m_settings.programScale();
        m_languageSaved = m_settings.language();
    }

    showTheGeneralPage();
    showThePicturesPage();
    showTheThumbnailsPage();
    m_slideshow->showTheSettings(m_settings.slideshow());

    // **Every change takes effect at once** (5.2): every field of every page
    // is watched, and so are the pages that say it themselves.
    for (int index = 0; index < m_pageShown->count(); ++index)
        watch(m_pageShown->widget(index));
    connect(m_slideshow, &SlideshowPage::changed, this, &SettingsWindow::somethingChanged);
    connect(m_shortcuts, &ShortcutsPage::changed, this, &SettingsWindow::somethingChanged);

    // Enter never presses a button by itself (keyPressEvent).
    for (QPushButton *each : findChildren<QPushButton *>()) {
        each->setAutoDefault(false);
        each->setDefault(false);
    }

    m_filling = false;
    m_whatTheUnchangedPagesWrite = m_saved;
    learnWhatTheUnchangedPagesWrite();
    showApply();

    // **The first size: 760 wide at 100% and as high as General needs**
    // (2.2 item 3); after that the size and place the person left it at,
    // kept as at 100% (2.3).
    fitTheSidebar();
    layout()->activate();
    keepTheLeastHeight();
    resize(minimumSize());
    RememberedWindow::putItBack(this, m_settings, QLatin1String(RememberedWindow::kTheSettings));
    // **The least height follows a new scale before the size does**: queued
    // here, before the size is, it runs after the widgets have measured
    // themselves in the new scale and before the size is fitted to it, so a
    // smaller scale is never held back by the least height of the larger one.
    whenScaled(this, [this] { QMetaObject::invokeMethod(this, &SettingsWindow::keepTheLeastHeight, Qt::QueuedConnection); });
    setScaledWindowSize(this, QSizeF(size() * 100.0 / programScale()).toSize());
    m_general->installEventFilter(this);
    // Page Up and Page Down are seen wherever the focus is in this window.
    qApp->installEventFilter(this);
}

SettingsWindow::~SettingsWindow()
{
    // The cache is measured or emptied away from this thread; that work is
    // waited for, because it works on the cache the main window owns.
    m_cacheWork.waitForFinished();
}

void SettingsWindow::addThePage(Page which, const char *words, QWidget *page, Scrolling scrolling)
{
    m_pages->addItem(QString());
    const int row = m_pages->count() - 1;
    showTranslated(m_pages, [this, row, words] {
        if (QListWidgetItem *item = m_pages->item(row))
            item->setText(inTheLanguageInUse(words));
    });
    m_pageOfRow.append(which);
    m_pageShown->addWidget(scrolling == ItScrollsItself ? page : inSomethingThatScrolls(page));
}

void SettingsWindow::fitTheSidebar()
{
    // At least 160 pixels at 100%, wider when the longest name needs it,
    // with 12 pixels after that name (3.2 item 4).
    m_pages->setFixedWidth(qMax(scaledSize(kSidebarNarrowest),
                                m_pages->sizeHintForColumn(0) + 2 * m_pages->frameWidth()
                                    + scaledSize(kAfterTheLongestName)));
}

void SettingsWindow::keepTheLeastHeight()
{
    // **As high as General needs**, so that no scroll bar appears on it
    // (2.2 item 3): the window's edges, General's page, the room above the
    // buttons and the buttons. Never more than the screen holds.
    const auto *grid = qobject_cast<QGridLayout *>(layout());
    if (grid == nullptr || m_general == nullptr)
        return;
    const QMargins margins = grid->contentsMargins();
    const QLayoutItem *buttons = grid->itemAtPosition(1, 1);
    int height = margins.top() + m_general->sizeHint().height() + grid->verticalSpacing()
                 + (buttons != nullptr ? buttons->sizeHint().height() : 0) + margins.bottom();
    int width = scaledSize(kWindowWidth);
    if (const QScreen *screen = this->screen()) {
        const QSize room = screen->availableGeometry().size() * kAtMostOfTheMonitor;
        height = qMin(height, room.height());
        width = qMin(width, room.width());
    }
    setMinimumSize(width, height);
}

bool SettingsWindow::eventFilter(QObject *watched, QEvent *event)
{
    // A new font or language gives General another height: the least
    // height of the window follows it.
    if (watched == m_general && event->type() == QEvent::LayoutRequest)
        QMetaObject::invokeMethod(this, &SettingsWindow::keepTheLeastHeight, Qt::QueuedConnection);
    if (event->type() == QEvent::KeyPress && goesToAnotherPage(watched, static_cast<QKeyEvent *>(event)))
        return true;
    return QDialog::eventFilter(watched, event);
}

bool SettingsWindow::goesToAnotherPage(QObject *watched, const QKeyEvent *key)
{
    // **Page Up and Page Down open the previous and the next page** of the
    // sidebar, wherever the focus is in this window (13.1.6). A number box
    // and a dropdown keep them for their own use; a dropdown's open list and
    // the box that catches a new key are windows of their own and keep them
    // too. At the first and the last page nothing happens.
    if ((key->key() != Qt::Key_PageUp && key->key() != Qt::Key_PageDown) || key->modifiers() != Qt::NoModifier)
        return false;
    auto *widget = qobject_cast<QWidget *>(watched);
    if (widget == nullptr || widget->window() != this)
        return false;
    for (QWidget *inside = widget; inside != nullptr && inside != this; inside = inside->parentWidget()) {
        if (qobject_cast<QAbstractSpinBox *>(inside) != nullptr || qobject_cast<QComboBox *>(inside) != nullptr)
            return false;
    }
    const int row = m_pages->currentRow() + (key->key() == Qt::Key_PageDown ? 1 : -1);
    if (row >= 0 && row < m_pages->count())
        m_pages->setCurrentRow(row);
    return true;
}

void SettingsWindow::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);

    // **The program's own size has changed**: the sidebar, the dropdown of
    // updates and the mark beside a player are measured again.
    if (event->type() == QEvent::FontChange) {
        fitTheSidebar();
        fitTheUpdates();
        for (QLabel *mark : m_marksOnPlayers) {
            if (mark != nullptr)
                mark->setPixmap(theMarkForAPlayerWeCannotDrive());
        }
    }

    // **A language has been chosen** (8.1 item 5): what is worked out of the
    // words is worked out again.
    if (event->type() == QEvent::LanguageChange) {
        measureTheCache();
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
    }
}

void SettingsWindow::takeTheWordsOfActions(const QHash<QString, QString> &theWordsOfActions)
{
    if (m_shortcuts != nullptr)
        m_shortcuts->takeTheWordsOfActions(theWordsOfActions);
}

SettingsWindow::Page SettingsWindow::thePageShown() const
{
    return m_pageOfRow.value(m_pages->currentRow(), General);
}

void SettingsWindow::showThisPage(Page which)
{
    const qsizetype row = m_pageOfRow.indexOf(which);
    if (row >= 0)
        m_pages->setCurrentRow(int(row));
}

QStringList SettingsWindow::thePages() const
{
    QStringList words;
    for (int row = 0; row < m_pages->count(); ++row)
        words << m_pages->item(row)->text();
    return words;
}

// --- Every change at once ------------------------------------------------

void SettingsWindow::watch(QWidget *page)
{
    if (page == nullptr)
        return;
    // Unique: the Videos page is watched again each time its players are
    // made anew, and a field watched twice would write twice.
    for (QLineEdit *field : page->findChildren<QLineEdit *>())
        connect(field, &QLineEdit::textChanged, this, &SettingsWindow::somethingChanged, Qt::UniqueConnection);
    for (QAbstractButton *button : page->findChildren<QAbstractButton *>()) {
        if (button->isCheckable())
            connect(button, &QAbstractButton::toggled, this, &SettingsWindow::somethingChanged, Qt::UniqueConnection);
    }
    for (QComboBox *box : page->findChildren<QComboBox *>())
        connect(box, &QComboBox::currentIndexChanged, this, &SettingsWindow::somethingChanged, Qt::UniqueConnection);
    // A spin box's text is a line edit of its own, watched above; the scale
    // says itself when it is let go (showTheScale).
}

void SettingsWindow::somethingChanged()
{
    if (m_filling)
        return;
    // Written at once and put in use at once (5.2); only OK and Apply make it
    // what Cancel comes back to (5.3).
    writeEverything();
    emit theSettingsWereChanged();
    showApply();
}

void SettingsWindow::writeEverything()
{
    writeTheGeneralPage();
    writeThePicturesPage();
    writeTheThumbnailsPage();
    m_settings.setSlideshow(m_slideshow->theSettingsNow());
    writeTheVideosPage();
    m_settings.setTheKeysTheyHaveSet(m_shortcuts->theKeysNow());
}

void SettingsWindow::learnWhatTheUnchangedPagesWrite()
{
    // What the pages write while nothing has changed is listed, never
    // written: opening Settings leaves the file as it was. Only what was not
    // known yet is learnt, so a change already made is never taken for the
    // unchanged value; the Videos page writes its player only once the
    // players have been found (takeWhatWasFound).
    m_settings.startListing();
    writeEverything();
    const QHash<QString, QVariant> listed = m_settings.whatWasListed(m_saved);
    for (auto one = listed.constBegin(); one != listed.constEnd(); ++one) {
        if (!m_whatTheUnchangedPagesWrite.contains(one.key()))
            m_whatTheUnchangedPagesWrite.insert(one.key(), one.value());
    }
}

bool SettingsWindow::hasUnsavedChanges() const
{
    // **A setting that differs from what was saved**, and nothing else: a
    // setting never stored, now written at the value the page showed, is
    // the same setting (5.3 rule 2).
    const QHash<QString, QVariant> now = m_settings.everySetting();
    return now != m_saved && now != m_whatTheUnchangedPagesWrite;
}

void SettingsWindow::showApply()
{
    // **Greyed while nothing has changed** since the window opened or the
    // last Apply, and greyed again when every change is set back by hand
    // (5.3 rule 2).
    if (m_apply != nullptr)
        m_apply->setEnabled(hasUnsavedChanges());
}

// --- OK, Apply, Cancel and Restore Defaults ------------------------------

void SettingsWindow::apply()
{
    writeEverything();
    m_saved = m_settings.everySetting();
    m_whatTheUnchangedPagesWrite = m_saved;
    // What Cancel comes back to is the look shown, as when the window opened.
    if (Appearance *appearance = Appearance::inUse()) {
        m_themeSaved = appearance->theme();
        m_scaleSaved = appearance->scale();
        m_languageSaved = appearance->language();
    } else {
        m_themeSaved = m_settings.theme();
        m_scaleSaved = m_settings.programScale();
        m_languageSaved = m_settings.language();
    }
    emit theSettingsWereChanged();
    showApply();
}

void SettingsWindow::accept()
{
    apply();
    QDialog::accept();
}

void SettingsWindow::reject()
{
    // **Every unsaved change is undone**, the language, the theme and the
    // scale included, which show what they were at once (5.3).
    m_settings.putTheseBack(m_saved);
    if (Appearance *appearance = Appearance::inUse()) {
        appearance->setTheme(m_themeSaved);
        appearance->setScale(m_scaleSaved);
        appearance->setLanguage(m_languageSaved);
    }
    emit theSettingsWereChanged();
    QDialog::reject();
}

void SettingsWindow::cancel()
{
    if (!hasUnsavedChanges()) {
        reject();
        return;
    }
    // **The warning on Cancel, Esc and the close button** (5.3 rule 7):
    // Discard alone on the left, Save and Cancel on the right.
    CMessageBox ask(CMessageBox::Warning, tr("Unsaved changes"), tr("Save the changes you made in Settings?"),
                    CMessageBox::Save | CMessageBox::Cancel, this);
    ask.setObjectName(QStringLiteral("the_unsaved_changes"));
    // The reset role is the one Qt places on the left on every platform.
    QPushButton *discard = ask.addButton(tr("Discard"), CMessageBox::ResetRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.setEscapeButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == discard)
        reject();
    else if (ask.clickedButton() == ask.button(CMessageBox::Save))
        accept();
}

void SettingsWindow::closeEvent(QCloseEvent *event)
{
    // The title bar's close button is a click on Cancel, warning included
    // (5.3 rule 6). The close is turned down and Cancel runs once it is
    // over: run inside it, Discard or Save would only hide the window.
    if (!isVisible()) {
        QDialog::closeEvent(event);
        return;
    }
    event->ignore();
    QMetaObject::invokeMethod(this, &SettingsWindow::cancel, Qt::QueuedConnection);
}

void SettingsWindow::keyPressEvent(QKeyEvent *event)
{
    // **Enter never presses OK** (5.3 rule 5): on a button that has the
    // focus it presses that button, and nothing else.
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (auto *button = qobject_cast<QPushButton *>(focusWidget()); button != nullptr && button->isEnabled())
            button->click();
        event->accept();
        return;
    }
    // **Esc is a click on Cancel.**
    if (event->key() == Qt::Key_Escape && event->modifiers() == Qt::NoModifier) {
        event->accept();
        cancel();
        return;
    }
    QDialog::keyPressEvent(event);
}

void SettingsWindow::done(int result)
{
    // Remembered however it is closed, as at 100% (2.3).
    RememberedWindow::rememberIt(this, m_settings, QLatin1String(RememberedWindow::kTheSettings));
    QDialog::done(result);
}

void SettingsWindow::restoreTheDefaultsOfThePageShown()
{
    // **Asked first, the same in every program and every section** (5.3
    // rule 3); Cancel is the default, and nothing is said afterwards.
    CMessageBox ask(CMessageBox::Question, tr("Restore defaults"), tr("Restore the default values on this page?"),
                    CMessageBox::Cancel, this);
    ask.setObjectName(QStringLiteral("restore_the_defaults"));
    QPushButton *restore = ask.addButton(tr("Restore Defaults"), CMessageBox::AcceptRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.setEscapeButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() != restore)
        return;
    putTheDefaultsBack(thePageShown());
}

void SettingsWindow::putTheDefaultsBack(Page which)
{
    // **The page shown, and no other** (5.3 rule 1): every setting shows its
    // default at once, and Cancel still undoes it.
    m_filling = true;
    switch (which) {
    case General:
        putTheGeneralPageBack();
        break;
    case Pictures:
        putThePicturesPageBack();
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
    }
    m_filling = false;
    somethingChanged();
}

// --- General (application-requirements.md 7) -----------------------------

SettingsPage *SettingsWindow::theGeneralPage()
{
    auto *page = new SettingsPage;
    page->setObjectName(QStringLiteral("the_general_page"));

    // 1. Language (8.1): every language in its own name, the one in use
    // first, 20 before a scroll bar.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Language"));
    m_language = new QComboBox;
    m_language->setObjectName(QStringLiteral("the_language"));
    m_language->setMaxVisibleItems(kLanguageRows);
    m_language->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    page->rows()->addLayout(sideBySide({m_language}));
    connect(m_language, &QComboBox::currentIndexChanged, this, [this] {
        if (m_filling)
            return;
        if (Appearance *appearance = Appearance::inUse())
            appearance->setLanguage(m_language->currentData().toString());
    });

    // 2. Theme (9.1): three round buttons, one under another.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Theme"));
    m_light = new QRadioButton;
    m_dark = new QRadioButton;
    m_followTheSystem = new QRadioButton;
    said(m_light, QT_TR_NOOP("Light"));
    said(m_dark, QT_TR_NOOP("Dark"));
    said(m_followTheSystem, QT_TR_NOOP("Follow the system"));
    m_light->setObjectName(QStringLiteral("the_light_theme"));
    m_dark->setObjectName(QStringLiteral("the_dark_theme"));
    m_followTheSystem->setObjectName(QStringLiteral("follow_the_system"));
    for (QRadioButton *one : {m_light, m_dark, m_followTheSystem})
        page->rows()->addWidget(one);
    const auto chosen = [this](Theme theme) {
        if (m_filling)
            return;
        if (Appearance *appearance = Appearance::inUse())
            appearance->setTheme(theme);
    };
    connect(m_light, &QRadioButton::clicked, this, [chosen] { chosen(Theme::Light); });
    connect(m_dark, &QRadioButton::clicked, this, [chosen] { chosen(Theme::Dark); });
    connect(m_followTheSystem, &QRadioButton::clicked, this, [chosen] { chosen(Theme::System); });

    // 3. UI scaling (10.2): the slider takes the whole width, the percentage
    // 12 pixels to its right.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "UI scaling"));
    m_scale = new QSlider(Qt::Horizontal);
    m_scale->setObjectName(QStringLiteral("the_scale"));
    m_scale->setRange(smallestProgramScale, largestProgramScale);
    m_scale->setTickInterval(kScaleMarksEvery);
    m_scale->setTickPosition(QSlider::TicksAbove);
    m_scale->setSingleStep(programScaleStep);
    m_scale->setPageStep(programScaleStep);
    m_scaleSays = new QLabel;
    m_scaleSays->setObjectName(QStringLiteral("the_scale_says"));
    m_scaleSays->setTextFormat(Qt::PlainText);
    auto *scaleRow = new QHBoxLayout;
    scaleRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(scaleRow, settings_spacing::kSliderToPercentage);
    scaleRow->addWidget(m_scale, 1);
    scaleRow->addWidget(m_scaleSays);
    page->rows()->addLayout(scaleRow);
    // The widest percentage, so that the slider does not move as the number
    // changes.
    whenScaled(m_scaleSays, [this] {
        m_scaleSays->setMinimumWidth(m_scaleSays->fontMetrics().horizontalAdvance(tr("%1%").arg(largestProgramScale)));
    });
    connect(m_scale, &QSlider::valueChanged, this, &SettingsWindow::showTheScale);
    // **Nothing is scaled while the slider is dragged** (10.2 item 6).
    connect(m_scale, &QSlider::sliderReleased, this, &SettingsWindow::showTheScale);

    // 4. Check for updates (11.1): the dropdown 30% wider than its longest
    // item, Check Now to its right, and Check Now's answer to the right of
    // that, wrapping when long.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Check for updates"));
    m_howOften = new QComboBox;
    m_howOften->setObjectName(QStringLiteral("how_often_to_check"));
    m_howOften->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    anItem(m_howOften, QT_TR_NOOP("Daily"), int(HowOftenToCheck::Daily));
    anItem(m_howOften, QT_TR_NOOP("Weekly"), int(HowOftenToCheck::Weekly));
    anItem(m_howOften, QT_TR_NOOP("Monthly"), int(HowOftenToCheck::Monthly));
    anItem(m_howOften, QT_TR_NOOP("Quarterly"), int(HowOftenToCheck::Quarterly));
    anItem(m_howOften, QT_TR_NOOP("Never"), int(HowOftenToCheck::Never));
    m_checkNow = new QPushButton;
    m_checkNow->setObjectName(QStringLiteral("check_now"));
    said(m_checkNow, QT_TR_NOOP("Check Now"));
    m_updateAnswer = new AnswerAtItsWidth;
    m_updateAnswer->setObjectName(QStringLiteral("what_check_now_said"));
    m_updateAnswer->setTextFormat(Qt::PlainText);
    m_updateAnswer->setWordWrap(true);
    auto *updatesRow = new QHBoxLayout;
    updatesRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(updatesRow, settings_spacing::kBetweenControls);
    updatesRow->addWidget(m_howOften);
    updatesRow->addWidget(m_checkNow);
    updatesRow->addWidget(m_updateAnswer, 1);
    page->rows()->addLayout(updatesRow);
    showTranslated(m_howOften, [this] {
        QMetaObject::invokeMethod(this, &SettingsWindow::fitTheUpdates, Qt::QueuedConnection);
    });
    if (m_updater != nullptr) {
        connect(m_checkNow, &QPushButton::clicked, m_updater, &Updater::checkNow);
        connect(m_updater, &Updater::stateChanged, this, &SettingsWindow::showTheUpdateAnswer);
        // **The answer belongs to one opening of the window**: a new window
        // starts without the answer an earlier one showed, as in Chrono IP
        // Scanner. Only a copy that cannot update itself says so at once,
        // which is a fact and no answer.
        if (!m_updater->canUpdateItself())
            showTheUpdateAnswer();
        else
            m_checkNow->setEnabled(m_updater->state() != Updater::State::Checking);
    }

    // 5. Factory reset (12.1), always the last group of General.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Factory reset"));
    m_deleteAllSettings = new QPushButton;
    m_deleteAllSettings->setObjectName(QStringLiteral("delete_all_settings"));
    said(m_deleteAllSettings, QT_TR_NOOP("Delete All Settings"));
    connect(m_deleteAllSettings, &QPushButton::clicked, this, &SettingsWindow::askForTheFactoryReset);
    page->rows()->addLayout(sideBySide({m_deleteAllSettings}));
    return page;
}

void SettingsWindow::showTheLanguages()
{
    // **The language in use when Settings opens stands at the top**, then
    // the others in the order of their own names (8.1 item 3).
    const QSignalBlocker quiet(m_language);
    m_language->clear();
    const QList<Appearance::Language> languages = Appearance::languages();
    for (const Appearance::Language &language : languages) {
        if (language.code == m_languageSaved)
            m_language->addItem(language.name, language.code);
    }
    for (const Appearance::Language &language : languages) {
        if (language.code != m_languageSaved)
            m_language->addItem(language.name, language.code);
    }
}

void SettingsWindow::showTheScale()
{
    // **Steps of 5%** (10.2 item 4): a drag lands on the nearer step.
    if (const int valid = validProgramScale(m_scale->value()); valid != m_scale->value()) {
        m_scale->setValue(valid);
        return;
    }
    m_scaleSays->setText(tr("%1%").arg(m_scale->value()));
    if (m_filling || m_scale->isSliderDown())
        return;
    if (Appearance *appearance = Appearance::inUse())
        appearance->setScale(m_scale->value());
    else
        setProgramScale(m_scale->value());
    somethingChanged();
}

void SettingsWindow::fitTheUpdates()
{
    // 30% wider than its longest item needs, in the language in use (11.1
    // item 2).
    m_howOften->setFixedWidth(qRound(m_howOften->QComboBox::sizeHint().width() * kUpdatesWider));
}

void SettingsWindow::showTheUpdateAnswer()
{
    if (m_updater == nullptr)
        return;
    // A copy not installed from a package has no Check Now: it says so where
    // the answer stands.
    if (!m_updater->canUpdateItself()) {
        m_checkNow->setEnabled(false);
        m_updateAnswer->setText(Updater::notInstalledText());
        return;
    }
    using State = Updater::State;
    const State state = m_updater->state();
    m_checkNow->setEnabled(state != State::Checking);
    // A found update is offered in its own dialog box; the other answers
    // stand here (11.1 item 5).
    const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                     || state == State::NotInstalled;
    m_updateAnswer->setText(own ? m_updater->message() : QString());
}

void SettingsWindow::askForTheFactoryReset()
{
    // **The warning first** (12.1): Reset alone on the left, Cancel on the
    // right, in the words of every Chrono program.
    CMessageBox ask(CMessageBox::Warning, tr("Factory reset"),
                    tr("Every profile, template and setting will be deleted. Backup your data first if you want to "
                       "keep them. A factory reset cannot be undone."),
                    CMessageBox::Cancel, this);
    ask.setObjectName(QStringLiteral("the_factory_reset"));
    QPushButton *reset = ask.addButton(tr("Reset"), CMessageBox::ResetRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.setEscapeButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == reset)
        emit factoryResetRequested();
}

void SettingsWindow::showTheGeneralPage()
{
    showTheLanguages();
    m_language->setCurrentIndex(qMax(0, m_language->findData(m_languageSaved)));

    m_light->setChecked(m_themeSaved == Theme::Light);
    m_dark->setChecked(m_themeSaved == Theme::Dark);
    m_followTheSystem->setChecked(m_themeSaved == Theme::System);

    m_scale->setValue(m_scaleSaved);
    m_scaleSays->setText(tr("%1%").arg(m_scale->value()));

    m_howOften->setCurrentIndex(qMax(0, m_howOften->findData(int(m_settings.howOftenToCheck()))));
}

void SettingsWindow::writeTheGeneralPage()
{
    m_settings.setLanguage(m_language->currentData().toString());
    m_settings.setTheme(m_light->isChecked() ? Theme::Light
                                             : (m_dark->isChecked() ? Theme::Dark : Theme::System));
    m_settings.setProgramScale(m_scale->value());
    m_settings.setHowOftenToCheck(HowOftenToCheck(m_howOften->currentData().toInt()));
}

void SettingsWindow::putTheGeneralPageBack()
{
    // The computer's language when the program has it, Follow the system,
    // 100% and Daily (7.1), each shown at once.
    const QString language = Appearance::defaultLanguage(QLocale::system().name());
    m_language->setCurrentIndex(qMax(0, m_language->findData(language)));
    m_followTheSystem->setChecked(true);
    m_scale->setValue(100);
    m_scaleSays->setText(tr("%1%").arg(100));
    m_howOften->setCurrentIndex(qMax(0, m_howOften->findData(int(HowOftenToCheck::Daily))));
    if (Appearance *appearance = Appearance::inUse()) {
        appearance->setLanguage(language);
        appearance->setTheme(Theme::System);
        appearance->setScale(100);
    } else {
        setProgramScale(100);
    }
}

// --- Pictures: the settings of before 2.0.74 that are not General's -------

SettingsPage *SettingsWindow::thePicturesPage()
{
    auto *page = new SettingsPage;
    page->setObjectName(QStringLiteral("the_pictures_page"));

    // What a picture opens at (7.1), in the order the brief lists them.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Open pictures at"));
    m_picturesOpenAt = new QComboBox;
    m_picturesOpenAt->setObjectName(QStringLiteral("a_picture_opens_at"));
    m_picturesOpenAt->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    anItem(m_picturesOpenAt, QT_TR_NOOP("Fit to window, never enlarging"), int(HowAPictureOpens::FitNeverEnlarging));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Fit to window"), int(HowAPictureOpens::Fit));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Actual size"), int(HowAPictureOpens::ActualSize));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Custom percentage"), int(HowAPictureOpens::APercentage));
    anItem(m_picturesOpenAt, QT_TR_NOOP("Keep the previous zoom"), int(HowAPictureOpens::KeepTheLastZoom));
    m_theirPercentage = new QSpinBox;
    m_theirPercentage->setObjectName(QStringLiteral("their_own_percentage"));
    m_theirPercentage->setRange(int(kSmallestZoom * 100), int(kLargestZoom * 100));
    showTranslated(m_theirPercentage, [this] { m_theirPercentage->setSuffix(tr("%")); });
    // The percentage means something only under the one choice that asks
    // for it, so it is only alive there (G-2).
    connect(m_picturesOpenAt, &QComboBox::currentIndexChanged, this, [this] {
        m_theirPercentage->setEnabled(m_picturesOpenAt->currentData().toInt() == int(HowAPictureOpens::APercentage));
    });
    page->rows()->addLayout(sideBySide({m_picturesOpenAt, m_theirPercentage}));

    // Going through a folder.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Browsing"));
    m_stepByTheEdges = new QCheckBox;
    said(m_stepByTheEdges, QT_TR_NOOP("Show the navigation arrows"));
    m_stepByTheEdges->setObjectName(QStringLiteral("step_by_clicking_the_edges"));
    // **Go round at the ends** (8.5.4 as the owner changed it).
    m_loopImages = new QCheckBox;
    said(m_loopImages, QT_TR_NOOP("Loop images"));
    m_loopImages->setObjectName(QStringLiteral("loop_images"));
    m_theWheelZooms = new QCheckBox;
    said(m_theWheelZooms, QT_TR_NOOP("Mouse wheel zooms (off = Mouse wheel navigates)"));
    m_theWheelZooms->setObjectName(QStringLiteral("the_wheel_zooms"));
    for (QCheckBox *one : {m_stepByTheEdges, m_loopImages, m_theWheelZooms})
        page->rows()->addWidget(one);

    // The main window.
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Window"));
    m_rememberTheWindow = new QCheckBox;
    said(m_rememberTheWindow, QT_TR_NOOP("Remember the window's location and size"));
    m_rememberTheWindow->setObjectName(QStringLiteral("remember_the_window"));
    m_showTheStatusBar = new QCheckBox(theStatusBarSaysItsKey());
    m_showTheStatusBar->setObjectName(QStringLiteral("show_the_status_bar"));
    // **Escape, with nothing left to back out of, exits** — or not, as the
    // person says (10.1.1).
    m_escapeExits = new QCheckBox;
    said(m_escapeExits, QT_TR_NOOP("Use the Esc key to exit the program"));
    m_escapeExits->setObjectName(QStringLiteral("escape_exits_the_program"));
    for (QCheckBox *one : {m_rememberTheWindow, m_showTheStatusBar, m_escapeExits})
        page->rows()->addWidget(one);

    // **One sentence, with the number standing in it**: "Keep the last [10]
    // pictures in File > Recent". It is translated whole, and cut where the
    // number stands (16.7).
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Recent pictures"));
    m_keepTheRecent = new QCheckBox;
    m_keepTheRecent->setObjectName(QStringLiteral("keep_the_recent_pictures"));
    m_howManyRecent = new QSpinBox;
    m_howManyRecent->setObjectName(QStringLiteral("how_many_recent"));
    m_howManyRecent->setRange(Settings::kFewestRecentKept, Settings::kMostRecentKept);
    auto *theRest = new QLabel;
    theRest->setObjectName(QStringLiteral("the_rest_of_the_recent_line"));
    theRest->setTextFormat(Qt::PlainText);
    // The two halves the translations already have, the number between.
    said(m_keepTheRecent, QT_TR_NOOP("Keep the last"));
    said(theRest, QT_TR_NOOP("pictures in File > Recent"));
    // The number means nothing while the list is not kept at all (G-2).
    connect(m_keepTheRecent, &QCheckBox::toggled, this, [this, theRest](bool keeping) {
        m_howManyRecent->setEnabled(keeping);
        theRest->setEnabled(keeping);
    });
    m_emptyTheRecent = new QPushButton;
    said(m_emptyTheRecent, QT_TR_NOOP("Clear list"));
    m_emptyTheRecent->setObjectName(QStringLiteral("empty_the_recent"));
    m_recentSays = aMessage(QStringLiteral("what_clear_list_said"));
    // **This button is no setting and acts at once** (5.3 rule 1 B): Cancel
    // does not undo it, and it says what it did.
    connect(m_emptyTheRecent, &QPushButton::clicked, this, [this] {
        emit theRecentWasEmptied();
        m_recentSays->setText(tr("Recent list cleared."));
    });
    page->rows()->addLayout(sideBySide({m_keepTheRecent, m_howManyRecent, theRest}));
    page->rows()->addLayout(sideBySide({m_emptyTheRecent, m_recentSays}));
    return page;
}

QString SettingsWindow::theStatusBarSaysItsKey() const
{
    // **The key stands beside the setting**, and it is the key as this
    // person has set it.
    const TheKeysNow keys = theDefaultsWith(m_settings.theKeysTheyHaveSet());
    const QList<QKeySequence> its = theKeysFor(keys, QLatin1String(kActionStatusBar));
    if (its.isEmpty())
        return tr("Show the status bar");
    return tr("Show the status bar (%1)").arg(its.first().toString(QKeySequence::NativeText));
}

void SettingsWindow::showThePicturesPage()
{
    m_picturesOpenAt->setCurrentIndex(qMax(0, m_picturesOpenAt->findData(int(m_settings.howPicturesOpen()))));
    m_theirPercentage->setValue(m_settings.theirOwnPercentage());
    m_theirPercentage->setEnabled(m_settings.howPicturesOpen() == HowAPictureOpens::APercentage);
    m_stepByTheEdges->setChecked(m_settings.stepByClickingTheEdges());
    m_loopImages->setChecked(m_settings.loopImages());
    m_theWheelZooms->setChecked(m_settings.theWheelZooms());
    m_rememberTheWindow->setChecked(m_settings.rememberTheWindow());
    m_showTheStatusBar->setChecked(m_settings.showTheStatusBar());
    m_escapeExits->setChecked(m_settings.escapeExitsTheProgram());
    m_keepTheRecent->setChecked(m_settings.keepTheRecentPictures());
    m_howManyRecent->setValue(m_settings.howManyRecentAreKept());
    m_howManyRecent->setEnabled(m_settings.keepTheRecentPictures());
}

void SettingsWindow::writeThePicturesPage()
{
    m_settings.setHowPicturesOpen(HowAPictureOpens(m_picturesOpenAt->currentData().toInt()),
                                  m_theirPercentage->value());
    m_settings.setStepByClickingTheEdges(m_stepByTheEdges->isChecked());
    m_settings.setLoopImages(m_loopImages->isChecked());
    m_settings.setTheWheelZooms(m_theWheelZooms->isChecked());
    m_settings.setRememberTheWindow(m_rememberTheWindow->isChecked());
    m_settings.setShowTheStatusBar(m_showTheStatusBar->isChecked());
    m_settings.setEscapeExitsTheProgram(m_escapeExits->isChecked());
    m_settings.setKeepTheRecentPictures(m_keepTheRecent->isChecked());
    m_settings.setHowManyRecentAreKept(m_howManyRecent->value());
}

void SettingsWindow::putThePicturesPageBack()
{
    m_picturesOpenAt->setCurrentIndex(qMax(0, m_picturesOpenAt->findData(int(HowAPictureOpens::FitNeverEnlarging))));
    m_theirPercentage->setValue(100);
    m_theirPercentage->setEnabled(false);
    m_stepByTheEdges->setChecked(true);
    m_loopImages->setChecked(false);
    m_theWheelZooms->setChecked(true);
    m_rememberTheWindow->setChecked(true);
    m_showTheStatusBar->setChecked(true);
    m_escapeExits->setChecked(true);
    m_keepTheRecent->setChecked(true);
    m_howManyRecent->setValue(Settings::kRecentKeptToBeginWith);
    m_howManyRecent->setEnabled(true);
}

// --- Thumbnails (13.4) ----------------------------------------------------

SettingsPage *SettingsWindow::theThumbnailsPage()
{
    auto *page = new SettingsPage;
    page->setObjectName(QStringLiteral("the_thumbnails_page"));

    // **Which of the four views the folder view shows** (9.0.1), one value
    // with the View menu's (9.3).
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Folder view"));
    m_folderShape = new QComboBox;
    m_folderShape->setObjectName(QStringLiteral("the_folder_view_shape"));
    m_folderShape->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    anItem(m_folderShape, QT_TR_NOOP("Large icons"), int(FolderShape::LargeIcons));
    anItem(m_folderShape, QT_TR_NOOP("Medium icons"), int(FolderShape::MediumIcons));
    anItem(m_folderShape, QT_TR_NOOP("Small icons"), int(FolderShape::SmallIcons));
    anItem(m_folderShape, QT_TR_NOOP("Details"), int(FolderShape::Details));
    page->rows()->addLayout(sideBySide({m_folderShape}));
    m_namesUnder = new QCheckBox;
    said(m_namesUnder, QT_TR_NOOP("Show the file name under each thumbnail"));
    m_namesUnder->setObjectName(QStringLiteral("names_under_the_thumbnails"));
    // **The size in pixels means opening every file** (9.0.4), and the words
    // say so, because it is the person's choice to make.
    m_showTheDimensions = new QCheckBox;
    said(m_showTheDimensions, QT_TR_NOOP("Show the Dimensions column in Details (reads every file)"));
    m_showTheDimensions->setObjectName(QStringLiteral("show_the_dimensions"));
    page->rows()->addWidget(m_namesUnder);
    page->rows()->addWidget(m_showTheDimensions);

    // **How much disk the cache may use**: 128 MB to 2 GB (9.7.2), and the
    // button that empties it, saying how much it holds (9.7.5).
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Thumbnail cache size"));
    m_cacheMegabytes = new QSpinBox;
    m_cacheMegabytes->setObjectName(QStringLiteral("the_cache_size"));
    m_cacheMegabytes->setRange(Settings::kSmallestCacheMegabytes, Settings::kLargestCacheMegabytes);
    m_cacheMegabytes->setSingleStep(64);
    m_cacheMegabytes->setSuffix(QStringLiteral(" MB"));
    page->rows()->addLayout(sideBySide({m_cacheMegabytes}));
    m_emptyTheCache = new QPushButton;
    m_emptyTheCache->setObjectName(QStringLiteral("empty_the_cache"));
    m_cacheSays = aMessage(QStringLiteral("what_emptying_said"));
    sayWhatTheCacheHolds(0, false);
    connect(m_emptyTheCache, &QPushButton::clicked, this, &SettingsWindow::emptyTheCache);
    page->rows()->addLayout(sideBySide({m_emptyTheCache, m_cacheSays}));
    return page;
}

void SettingsWindow::showTheThumbnailsPage()
{
    m_folderShape->setCurrentIndex(qMax(0, m_folderShape->findData(int(m_settings.folderShape()))));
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
    m_folderShape->setCurrentIndex(qMax(0, m_folderShape->findData(int(kFolderShapeToBeginWith))));
    m_showTheDimensions->setChecked(false);
    m_namesUnder->setChecked(true);
    m_cacheMegabytes->setValue(Settings::kCacheMegabytesToBeginWith);
}

// --- Videos (13.5) ----------------------------------------------------------

SettingsPage *SettingsWindow::theVideosPage()
{
    auto *page = new SettingsPage;
    page->setObjectName(QStringLiteral("the_videos_page"));
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Video player"));
    auto *which = new QWidget;
    m_playersStandHere = new QVBoxLayout(which);
    m_playersStandHere->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(m_playersStandHere, settings_spacing::kBetweenControls);
    page->rows()->addWidget(which);

    // Finding out which players this machine has reads the disk and asks
    // the desktop, so it is done away from this thread (OR-5) and the page
    // says so until the answer is here.
    m_lookingForPlayers = new QLabel(which);
    said(m_lookingForPlayers, QT_TR_NOOP("Searching for players…"));
    m_lookingForPlayers->setObjectName(QStringLiteral("looking_for_the_players"));
    m_lookingForPlayers->setTextFormat(Qt::PlainText);
    m_playersStandHere->addWidget(m_lookingForPlayers);

    // **The line of words stands in the same group as the players**
    // (13.5.3): it belongs to whichever player is chosen above it.
    auto *line = new QWidget(which);
    m_theLineBlock = line;
    auto *lineUnder = new QVBoxLayout(line);
    lineUnder->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(lineUnder, settings_spacing::kBetweenControls);

    auto *lineIsCalled = new QLabel(line);
    said(lineIsCalled, QT_TR_NOOP("Command line"));
    lineIsCalled->setObjectName(QStringLiteral("the_line_is_called"));
    lineIsCalled->setTextFormat(Qt::PlainText);
    lineUnder->addWidget(lineIsCalled);

    m_line = new QLineEdit(line);
    m_line->setObjectName(QStringLiteral("the_line_of_words"));
    m_line->setMaxLength(kLongestLine);
    // **Until the players are here there is no player for a line to belong
    // to**, so the field cannot be written in (G-2).
    m_line->setEnabled(false);
    lineUnder->addWidget(m_line);

    // **Directly under it, a line that explains them** (13.5.3.2).
    m_lineExplained = new QLabel(theLineExplainedInWords(), line);
    m_lineExplained->setObjectName(QStringLiteral("the_line_explained"));
    m_lineExplained->setTextFormat(Qt::PlainText);
    m_lineExplained->setWordWrap(true);
    lineUnder->addWidget(m_lineExplained);

    // **Reset puts back the line we know** for whichever player is chosen
    // (13.5.3.3).
    m_resetTheLine = new QPushButton(line);
    said(m_resetTheLine, QT_TR_NOOP("Reset"));
    m_resetTheLine->setObjectName(QStringLiteral("reset_the_line"));
    m_resetTheLine->setEnabled(false);
    connect(m_resetTheLine, &QPushButton::clicked, this, [this] {
        const PlayerWanted chosen = theChosenPlayer();
        const VideoPlayer asWeDriveIt = chosen.theAssociatedOne ? m_found.theAssociatedOne
                                        : chosen.program.isEmpty() ? VideoPlayer()
                                                                   : thePlayerOfThisProgram(chosen.program);
        m_line->setText(theLineWeKnowFor(asWeDriveIt));
        keepTheLineOfTheChosenPlayer();
        somethingChanged();
    });
    auto *resetRow = new QHBoxLayout;
    resetRow->setContentsMargins(0, 0, 0, 0);
    resetRow->addStretch(1);
    resetRow->addWidget(m_resetTheLine);
    lineUnder->addLayout(resetRow);
    m_videosSay = aMessage(QStringLiteral("what_the_videos_page_says"));
    lineUnder->addWidget(m_videosSay);
    m_playersStandHere->addWidget(line);

    connect(m_line, &QLineEdit::textEdited, this, [this](const QString &) { keepTheLineOfTheChosenPlayer(); });
    return page;
}

void SettingsWindow::takeWhatWasFound(const TheVideosHere &found)
{
    m_found = found;
    const bool wasFilling = m_filling;
    m_filling = true;
    buildThePlayers();
    m_filling = wasFilling;
    if (!m_filling)
        learnWhatTheUnchangedPagesWrite();
    for (QPushButton *each : findChildren<QPushButton *>()) {
        each->setAutoDefault(false);
        each->setDefault(false);
    }
}

// --- File types, on Windows alone (13.6) -----------------------------------

SettingsPage *SettingsWindow::theFileTypesPage()
{
    auto *page = new SettingsPage;
    page->setObjectName(QStringLiteral("the_file_types_page"));
    page->addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "File types"));

    // **Windows itself guards which program actually opens a type** (13.6):
    // this says so in one line, and names where the person chooses it.
    auto *says = new QLabel;
    said(says, QT_TR_NOOP("Registers these types with Windows, so Chrono Viewer appears under "
                          "Open with. Which program actually opens a type is set in Windows, "
                          "under Settings > Apps > Default apps."));
    says->setTextFormat(Qt::PlainText);
    says->setWordWrap(true);
    page->rows()->addWidget(says);

    // **Four columns, read downwards.**
    const QStringList endings = thePictureTypesOffered();
    const int howManyRows = (int(endings.size()) + kTypeColumns - 1) / kTypeColumns;
    auto *inColumns = new QGridLayout;
    int where = 0;
    for (const QString &ending : endings) {
        auto *tick = new QCheckBox(QStringLiteral(".") + ending);
        tick->setObjectName(QStringLiteral("the_type_") + ending);
        tick->setChecked(true);
        if (howManyRows > 0)
            inColumns->addWidget(tick, where % howManyRows, where / howManyRows);
        m_fileTypes.append(tick);
        ++where;
    }
    for (int column = 0; column < kTypeColumns; ++column)
        inColumns->setColumnStretch(column, 1);
    page->rows()->addLayout(inColumns);

    m_register = new QPushButton;
    said(m_register, QT_TR_NOOP("Register the selected file types"));
    m_register->setObjectName(QStringLiteral("register_the_types"));
    m_registerSays = aMessage(QStringLiteral("what_registering_said"));
    // **This button is no setting and acts at once** (5.3 rule 1 B).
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
            m_registerSays->setText(tr("%n picture type(s) registered.", nullptr, int(ticked.size())));
            return;
        }
        m_registerSays->setText(why.isEmpty() ? tr("The types could not be registered.")
                                              : tr("The types could not be registered: %1").arg(why));
    });
    page->rows()->addLayout(sideBySide({m_register}));
    page->rows()->addWidget(m_registerSays);
    return page;
}

// --- The players (13.5.1) ---------------------------------------------------

QPixmap SettingsWindow::theMarkForAPlayerWeCannotDrive() const
{
    // **Drawn here, not taken from the desktop**, so it is the same mark on
    // both systems, and so no icon theme has to be there for it to appear. A
    // small circle with an i in it, in the theme's information colour, as
    // large as the words beside it and no larger, so it grows with the scale.
    const int across = qMax(12, fontMetrics().height());
    const qreal howFine = devicePixelRatioF();

    QPixmap mark(QSize(across, across) * howFine);
    mark.setDevicePixelRatio(howFine);
    mark.fill(Qt::transparent);

    QPainter painter(&mark);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // The information colour of the theme in use (application-requirements.md 9.2).
    painter.setPen(Qt::NoPen);
    painter.setBrush(themeColour(ThemeColour::IconInformation));
    painter.drawEllipse(QRectF(0.5, 0.5, across - 1.0, across - 1.0));

    QFont letter = font();
    letter.setPixelSize(qMax(7, int(across * 0.68)));
    letter.setBold(true);
    painter.setFont(letter);
    painter.setPen(themeColour(ThemeColour::IconOnColour));
    painter.drawText(QRect(0, 0, across, across), Qt::AlignCenter, QStringLiteral("i"));
    return mark;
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
        // circle holding an i after its name, and the note on hover.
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
    watch(m_playersStandHere->parentWidget());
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
    if (m_videosSay->text() == theBrowseIsWanted())
        m_videosSay->clear();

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
            m_videosSay->setText(theBrowseIsWanted());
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
        m_videosSay->setText(tr("That is a folder, not a program."));
        return;
    }
    if (!about.isFile()) {
        m_videosSay->setText(tr("That is not a program."));
        return;
    }
    if (!about.isExecutable()) {
        m_videosSay->setText(tr("That file cannot be run."));
        return;
    }
    if (VideoPlayers::itIsAShell(chosen)) {
        // A shell would take the line of words apart a second time, which
        // 12.7.3.4 exists to prevent (13.5.1.3.1).
        m_videosSay->setText(tr("A shell cannot be used as a player."));
        return;
    }

    m_customProgram = about.absoluteFilePath();
    m_customSays->setText(m_customProgram);
    m_videosSay->clear();

    // **Custom is recognised by what it is** (12.7.3.7): browse to a player
    // we know and it is told that player's line.
    m_custom->setChecked(true);
    m_lineBelongsTo.clear();
    showTheLineOfTheChosenPlayer();
    somethingChanged();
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

// --- The thumbnail cache (9.7) -----------------------------------------------

void SettingsWindow::sayWhatTheCacheHolds(qint64 bytes, bool known)
{
    if (!known) {
        m_emptyTheCache->setText(tr("Empty the cache"));
        return;
    }
    // With the amount in it; another language measures it again, so that
    // it is said again with the amount (13.3).
    m_emptyTheCache->setText(tr("Empty the cache (%1)")
                                 .arg(sizeInWords(bytes)));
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
                    self->m_cacheSays->setText(tr("Thumbnail cache emptied."));
                    break;
                case ThumbnailCache::Emptied::NotThere:
                    self->m_cacheSays->setText(tr("The thumbnail cache is already empty."));
                    break;
                case ThumbnailCache::Emptied::NotOurs:
                    self->m_cacheSays->setText(tr("The thumbnail folder is not this program's own, so nothing "
                                             "in it was deleted."));
                    break;
                }
            },
            Qt::QueuedConnection);
    });
}

