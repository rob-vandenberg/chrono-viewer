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

#include "about_box.h"

#include "about_box_parts.h"

#include "program_scale.h"
#include "remembered_window.h"
#include "language_switch.h"
#include "scaled_style.h"
#include "update_check.h"
#include "updater.h"

#include <QApplication>
#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QPushButton>
#include <QStringList>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// about_box.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: 640 by 480, the licence field 580 by 286, the answer 320 wide, a minimize button, Check for Update
// v1.2.71: A copy not installed from a package has no Check for update, and says so where the button was; the
//          answer stands centred on the row of buttons, never making it taller
// v1.2.70: As the application requirements 6 say: 18 around and beside, an 80-pixel icon, the licence field of
//          629 by 302 with its scroll bar beside it, 24 above buttons of 36, 689 by 496, 11 points, its own colours
// v1.2.69: Measured by what shows: the text 16 pixels beside the icon, the three lines exactly as tall as the
//          icon, 16 pixels down to the licence; the licence field holds only the licence file
// v1.2.68: Initial release: the About box of the owner's Chrono Vault, with the update of Chrono IP Scanner

namespace {

// **Every size of the About box at 100%**, from the application
// requirements 6.1 (16.5); each grows with UI scaling.
// The window's content, without the desktop's title bar and frame: its first
// size and its least size, the sum of the parts below.
constexpr int kFirstWidth = 640;
constexpr int kFirstHeight = 480;
constexpr int kOuterMargin = 18;
// The icon, and the room between what shows of it and of the three lines
// beside it.
constexpr int kIconSize = 80;
constexpr int kBesideTheIcon = 18;
// The room between the icon with its lines and the licence field.
constexpr int kAboveTheLicence = 18;
// The licence's text box, its one-pixel border included; the room between
// the border and the text; the gap before the scroll bar, and its width.
constexpr int kLicenceBoxWidth = 580;
constexpr int kLicenceBoxHeight = 286;
constexpr int kInsideTheBox = 12;
constexpr int kBeforeTheScrollBar = 6;
constexpr int kScrollBarWidth = 18;
// The room between the licence field and the buttons, and the buttons.
constexpr int kAboveTheButtons = 24;
constexpr int kButtonHeight = 36;
constexpr int kCheckWidth = 150;
constexpr int kCloseWidth = 100;
// The check's answer: this far after its button, in a room this wide.
constexpr int kBeforeTheAnswer = 16;
constexpr int kAnswerWidth = 320;
// The size of every word of the box, in points.
constexpr double kPointsOfTheWords = 11.0;

// The name and version stand this much larger than the words around them.
constexpr double kNameLarger = 1.4;

// The part of a widget that shows, in its own coordinates: the widget drawn
// alone on a transparent picture at its size, and every pixel that is not
// fully transparent. What a person sees is where the distances are measured
// from, never the empty room a label or a picture keeps around itself.
QRect visiblePart(QWidget *part)
{
    const qreal ratio = std::max<qreal>(1.0, part->devicePixelRatioF());
    QImage image((QSizeF(part->size()) * ratio).toSize(), QImage::Format_ARGB32_Premultiplied);
    if (image.isNull())
        return QRect();
    image.setDevicePixelRatio(ratio);
    image.fill(Qt::transparent);
    part->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    int left = image.width(), top = image.height(), right = -1, bottom = -1;
    for (int y = 0; y < image.height(); ++y) {
        const auto *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(row[x]) == 0)
                continue;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    }
    if (right < 0)
        return QRect();
    return QRect(QPoint(int(std::floor(left / ratio)), int(std::floor(top / ratio))),
                 QPoint(int(std::ceil((right + 1) / ratio)) - 1, int(std::ceil((bottom + 1) / ratio)) - 1));
}

} // namespace

// The icon with the three lines beside it (16.5), measured by what shows:
// the text starts exactly the room beside the icon after the icon's last
// column; the name's first row is level with the icon's first row and the
// link's last row, its underline, with the icon's last; the copyright stands
// in the middle between those two. This widget is exactly as tall as the
// icon that shows, so the room below it is the room below the icon. Only
// when the lines need more room than the icon do they keep their own height.
class AboutBoxTop : public QWidget
{
public:
    AboutBoxTop(QLabel *icon, QLabel *name, QLabel *copyright, QLabel *link)
        : m_icon(icon)
        , m_name(name)
        , m_copyright(copyright)
        , m_link(link)
    {
        for (QLabel *label : {icon, name, copyright, link})
            label->setParent(this);
    }

    void setRoomBeside(int room)
    {
        m_roomBeside = room;
        measure();
        updateGeometry();
        placeEverything();
    }

    QSize sizeHint() const override { return places().size; }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    bool event(QEvent *event) override
    {
        // A part that changed its size — a new scale, font or language —
        // asks for everything to be measured and placed again.
        // A line's font may be settled only when the box is shown: then too.
        if (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Show) {
            measure();
            updateGeometry();
            placeEverything();
        }
        return QWidget::event(event);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        measure();
        placeEverything();
    }

private:
    struct Places
    {
        QRect icon, name, copyright, link;
        QSize size;
    };

    // What shows of each part, measured again only when a part changed:
    // drawing a part to measure it may ask for the layout again, so a
    // measurement under way is never started a second time.
    void measure()
    {
        if (m_measuring)
            return;
        m_measuring = true;
        for (QLabel *part : {m_icon, m_name, m_copyright, m_link}) {
            if (part->width() < part->sizeHint().width() || part->height() != part->sizeHint().height())
                part->resize(std::max(part->width(), part->sizeHint().width()), part->sizeHint().height());
        }
        m_iconShows = visiblePart(m_icon);
        m_nameShows = visiblePart(m_name);
        m_copyrightShows = visiblePart(m_copyright);
        m_linkShows = visiblePart(m_link);
        m_measuring = false;
    }

    Places places() const
    {
        QLabel *const lines[] = {m_name, m_copyright, m_link};
        const QRect &icon = m_iconShows;
        const QRect &name = m_nameShows;
        const QRect &copyright = m_copyrightShows;
        const QRect &link = m_linkShows;
        const auto sizeOf = [](const QLabel *part) { return part->sizeHint().expandedTo(part->minimumSize()); };
        Places places;
        if (icon.isEmpty() || name.isEmpty() || copyright.isEmpty() || link.isEmpty()) {
            // Nothing to measure yet: one under the other, as the labels ask.
            places.icon = QRect(QPoint(0, 0), sizeOf(m_icon));
            int y = 0;
            const int x = places.icon.width() + m_roomBeside;
            for (QLabel *line : lines) {
                (line == m_name ? places.name : line == m_copyright ? places.copyright : places.link) =
                    QRect(QPoint(x, y), sizeOf(line));
                y += sizeOf(line).height();
            }
            places.size = QSize(x + std::max({sizeOf(m_name).width(), sizeOf(m_copyright).width(),
                                              sizeOf(m_link).width()}),
                                std::max(places.icon.height(), y));
            return places;
        }

        // The widget's first row is the icon's first row that shows.
        places.icon = QRect(QPoint(0, -icon.top()), sizeOf(m_icon));
        const int textLeft = icon.right() + 1 + m_roomBeside;
        const int x = textLeft - std::min({name.left(), copyright.left(), link.left()});
        const int iconBottom = icon.height() - 1;
        int nameTop = -name.top();
        int linkTop = iconBottom - link.bottom();
        int copyrightTop = qRound(((nameTop + (name.top() + name.bottom()) / 2.0)
                                   + (linkTop + (link.top() + link.bottom()) / 2.0)) / 2.0
                                  - (copyright.top() + copyright.bottom()) / 2.0);
        int height = icon.height();
        if (name.height() + copyright.height() + link.height() > icon.height()) {
            // Too tall for the icon: one under the other, each by what shows.
            copyrightTop = nameTop + name.bottom() + 1 - copyright.top();
            linkTop = copyrightTop + copyright.bottom() + 1 - link.top();
            height = linkTop + link.bottom() + 1;
        }
        places.name = QRect(QPoint(x, nameTop), sizeOf(m_name));
        places.copyright = QRect(QPoint(x, copyrightTop), sizeOf(m_copyright));
        places.link = QRect(QPoint(x, linkTop), sizeOf(m_link));
        places.size = QSize(x + std::max({sizeOf(m_name).width(), sizeOf(m_copyright).width(),
                                          sizeOf(m_link).width()}),
                            height);
        return places;
    }

    void placeEverything()
    {
        const Places where = places();
        m_icon->setGeometry(where.icon);
        // A line is as wide as there is room for, so a longer translation
        // shows whole as far as the window goes.
        const auto widened = [this](QRect place) {
            place.setWidth(std::max(place.width(), width() - place.left()));
            return place;
        };
        m_name->setGeometry(widened(where.name));
        m_copyright->setGeometry(widened(where.copyright));
        m_link->setGeometry(widened(where.link));
    }

    QLabel *m_icon;
    QLabel *m_name;
    QLabel *m_copyright;
    QLabel *m_link;
    int m_roomBeside = 16;
    QRect m_iconShows;
    QRect m_nameShows;
    QRect m_copyrightShows;
    QRect m_linkShows;
    bool m_measuring = false;
};

namespace {

} // namespace

AboutBox::AboutBox(Settings &settings, Updater &updater, QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_updater(updater)
    , m_upper(new QVBoxLayout)
    , m_icon(new QLabel)
    , m_name(new QLabel)
    , m_copyright(new QLabel)
    , m_link(new QLabel)
    , m_field(new LicenceField)
    , m_check(new AboutButton)
    , m_answer(new QLabel)
    , m_close(new AboutButton)
    , m_scaleDrawnAt(chrono_viewer::programScale())
{
    setObjectName(QStringLiteral("the_about_box"));
    // A window with its own frame buttons, as every window that can be
    // resized; it shuts nothing else out.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
    chrono_viewer::showTranslated(this, [this] { setWindowTitle(QCoreApplication::translate("MainWindow", "About Chrono Viewer")); });

    m_icon->setObjectName(QStringLiteral("the_about_icon"));
    m_name->setObjectName(QStringLiteral("the_about_name"));
    m_copyright->setObjectName(QStringLiteral("the_about_copyright"));
    m_link->setObjectName(QStringLiteral("the_about_link"));
    m_field->text()->setObjectName(QStringLiteral("the_about_licence"));
    m_check->setObjectName(QStringLiteral("check_for_update"));
    m_answer->setObjectName(QStringLiteral("what_the_check_said"));
    m_close->setObjectName(QStringLiteral("close_the_about_box"));

    // The name and version are the program's own and never translated.
    m_name->setText(QStringLiteral("Chrono Viewer %1").arg(QCoreApplication::applicationVersion()));
    m_name->setTextFormat(Qt::PlainText);
    m_copyright->setTextFormat(Qt::PlainText);
    chrono_viewer::showTranslated(this, [this] { m_copyright->setText(QCoreApplication::translate("AboutBox", "Copyright © 2026 Rob Vandenberg")); });
    // The program's own page, which opens in the browser (3.5.1).
    m_link->setTextFormat(Qt::RichText);
    m_link->setText(QStringLiteral("<a href=\"%1\">%1</a>").arg(kTheRepositoryPage.toString()));
    m_link->setOpenExternalLinks(true);
    m_link->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    for (QLabel *line : {m_name, m_copyright, m_link}) {
        line->setContentsMargins(0, 0, 0, 0);
        line->setMargin(0);
    }
    m_top = new AboutBoxTop(m_icon, m_name, m_copyright, m_link);

    // Selected by the mouse; the keys scroll it (LicenceField).
    m_field->text()->setReadOnly(true);
    m_field->text()->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_field->text()->setHtml(licenceText());

    chrono_viewer::showTranslated(this, [this] {
        m_check->setText(QCoreApplication::translate("MainWindow", "Check for Update"));
        m_close->setText(QCoreApplication::translate("MainWindow", "Close"));
    });
    m_close->setDefault(true);
    connect(m_close, &QPushButton::clicked, this, &QDialog::accept);

    // It always checks, even when the setting says Never (16.8.3).
    connect(m_check, &QPushButton::clicked, &m_updater, &Updater::checkNow);
    connect(&m_updater, &Updater::stateChanged, this, &AboutBox::showAnswer);
    m_answer->setTextFormat(Qt::PlainText);
    m_answer->setWordWrap(true);

    // Check for update and its answer at the bottom left, Close at the
    // bottom right; the room between them is the window's to give.
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(0);
    buttons->addWidget(m_check, 0, Qt::AlignTop);
    buttons->addStretch(1);
    buttons->addWidget(m_close, 0, Qt::AlignTop);

    // **The answer stands centred on the row of buttons**, outside the
    // layout: two or three lines of it never make the row taller than its 36
    // pixels, nor take room from the licence field. It follows Close, which
    // the layout always places.
    m_answer->setParent(this);
    m_close->installEventFilter(this);

    // The icon with its lines, then the licence field, which takes all the
    // room the window has beyond its least size; the buttons below.
    m_outer = new QVBoxLayout(this);
    m_upper->setContentsMargins(0, 0, 0, 0);
    m_upper->addWidget(m_top);
    m_upper->addWidget(m_field, 1);
    m_outer->addLayout(m_upper, 1);
    m_outer->addLayout(buttons);

    takeTheLookOfTheBox();
    measureAgain();
    showAnswer();

    // **Its content first opens at 689 by 496 at 100%, which is also its
    // least size** (16.5), grown with the program's own size (6.9).
    setMinimumSize(theLeastSize());
    resize(theLeastSize());

    // Where it was left, at the size it was left (6.6.1.1).
    RememberedWindow::putItBack(this, m_settings, QLatin1String(RememberedWindow::kTheAboutBox));
}

QTextEdit *AboutBox::licenceField() const
{
    return m_field->text();
}

QWidget *AboutBox::licenceBox() const
{
    return m_field->box();
}

QScrollBar *AboutBox::licenceScrollBar() const
{
    return m_field->scrollBar();
}

QPushButton *AboutBox::checkButton() const
{
    return m_check;
}

QPushButton *AboutBox::closeButton() const
{
    return m_close;
}

QSize AboutBox::firstSizeAtAHundred()
{
    return QSize(kFirstWidth, kFirstHeight);
}

QSize AboutBox::theLeastSize() const
{
    // The content alone: the title bar and the border are the desktop's.
    return QSize(chrono_viewer::scaledSize(kFirstWidth), chrono_viewer::scaledSize(kFirstHeight));
}

QString AboutBox::licenceText() const
{
    QFile file(QStringLiteral(":/LICENSE"));
    const QString text = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    // The file breaks every line; each paragraph flows here, so it wraps
    // with the window.
    QStringList paragraphs;
    QStringList lines;
    const auto endTheParagraph = [&paragraphs, &lines] {
        if (!lines.isEmpty()) {
            paragraphs.append(QStringLiteral("<p>%1</p>").arg(lines.join(QLatin1Char(' ')).toHtmlEscaped()));
            lines.clear();
        }
    };
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        if (line.trimmed().isEmpty()) {
            endTheParagraph();
            continue;
        }
        lines.append(line.trimmed());
    }
    endTheParagraph();
    // Only the licence file itself, nothing of the program's own above it.
    return paragraphs.join(QString());
}

void AboutBox::measureAgain()
{
    // **The icon is 64 pixels at 100%**, and like the room beside it, as
    // large as the program draws itself (6.9).
    const int side = chrono_viewer::scaledSize(kIconSize);
    m_icon->setFixedSize(side, side);
    m_icon->setPixmap(QIcon(QStringLiteral(":/chrono-viewer.svg")).pixmap(QSize(side, side), devicePixelRatioF()));
    m_top->setRoomBeside(chrono_viewer::scaledSize(kBesideTheIcon));
    m_upper->setSpacing(chrono_viewer::scaledSize(kAboveTheLicence));
    const int margin = chrono_viewer::scaledSize(kOuterMargin);
    m_outer->setContentsMargins(margin, margin, margin, margin);
    m_outer->setSpacing(chrono_viewer::scaledSize(kAboveTheButtons));
    m_field->setSizes(QSize(chrono_viewer::scaledSize(kLicenceBoxWidth), chrono_viewer::scaledSize(kLicenceBoxHeight)),
                      chrono_viewer::scaledSize(kInsideTheBox), chrono_viewer::scaledSize(kBeforeTheScrollBar),
                      chrono_viewer::scaledSize(kScrollBarWidth));
    m_check->setFixedSize(chrono_viewer::scaledSize(kCheckWidth), chrono_viewer::scaledSize(kButtonHeight));
    m_close->setFixedSize(chrono_viewer::scaledSize(kCloseWidth), chrono_viewer::scaledSize(kButtonHeight));
    // The answer starts its room after the button and wraps within its width.
    const int beforeTheAnswer = chrono_viewer::scaledSize(kBeforeTheAnswer);
    m_answer->setContentsMargins(beforeTheAnswer, 0, 0, 0);
    m_answer->setFixedWidth(beforeTheAnswer + chrono_viewer::scaledSize(kAnswerWidth));
    // Where the answer stands and how wide it is, for the copy in use.
    showAnswer();

    // The name and version in bold, larger than the words around them.
    QFont larger = font();
    larger.setBold(true);
    if (larger.pointSizeF() > 0.0)
        larger.setPointSizeF(larger.pointSizeF() * kNameLarger);
    else if (larger.pixelSize() > 0)
        larger.setPixelSize(qRound(larger.pixelSize() * kNameLarger));
    m_name->setFont(larger);
}

void AboutBox::scaleWithTheProgram()
{
    // **A change of UI scaling scales the window's own size**: from 100% to
    // 150% the window the person has is one and a half times as large, and
    // never smaller than its least size at the new scale.
    const int percent = chrono_viewer::programScale();
    if (percent == m_scaleDrawnAt || m_scaleDrawnAt <= 0)
        return;
    const QSize scaled = (QSizeF(size()) * percent / m_scaleDrawnAt).toSize();
    m_scaleDrawnAt = percent;
    setMinimumSize(theLeastSize());
    resize(scaled.expandedTo(theLeastSize()));
}

void AboutBox::takeTheLookOfTheBox()
{
    // **Every word at 11 points**, grown with the program's own size, and
    // the box's own colours in both themes (16.5).
    QFont words = QApplication::font();
    words.setPointSizeF(kPointsOfTheWords * chrono_viewer::programScale() / 100.0);
    if (font() != words)
        setFont(words);
    const AboutColours colours = AboutColours::ofTheThemeInUse();
    QPalette palette = QApplication::palette();
    for (const auto group : {QPalette::Active, QPalette::Inactive}) {
        palette.setColor(group, QPalette::Window, colours.window);
        palette.setColor(group, QPalette::WindowText, colours.text);
        palette.setColor(group, QPalette::Text, colours.text);
        palette.setColor(group, QPalette::ButtonText, colours.buttonText);
        palette.setColor(group, QPalette::Link, colours.link);
        palette.setColor(group, QPalette::Highlight, colours.selectedBackground);
        palette.setColor(group, QPalette::HighlightedText, colours.selectedText);
    }
    setPalette(palette);
    m_field->setColours(colours);
    m_check->setColours(colours);
    m_close->setColours(colours);
}

void AboutBox::showAnswer()
{
    using State = Updater::State;
    const State state = m_updater.state();
    // **A copy not installed from a package has no Check for update**: it
    // says so at once, where the button would stand (16.5.3, 16.8.9).
    if (!m_updater.canUpdateItself()) {
        m_check->hide();
        m_answer->setContentsMargins(0, 0, 0, 0);
        m_answer->setFixedWidth(chrono_viewer::scaledSize(kCheckWidth + kBeforeTheAnswer + kAnswerWidth));
        m_answer->setText(Updater::notInstalledText());
        placeTheAnswer();
        return;
    }
    // An installed copy: the button, and its answer the gap after it.
    m_check->show();
    const int beforeTheAnswer = chrono_viewer::scaledSize(kBeforeTheAnswer);
    m_answer->setContentsMargins(beforeTheAnswer, 0, 0, 0);
    m_answer->setFixedWidth(beforeTheAnswer + chrono_viewer::scaledSize(kAnswerWidth));
    m_check->setEnabled(state != State::Checking);
    // A found update is offered in its own box; this box shows the other
    // answers itself (16.8.9).
    const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                     || state == State::NotInstalled;
    m_answer->setText(own ? m_updater.message() : QString());
    placeTheAnswer();
}

void AboutBox::placeTheAnswer()
{
    // After the button when there is one, else at the left margin; as tall
    // as its lines, its middle on the middle of the row.
    if (m_outer == nullptr)
        return;
    const int left = m_check->isHidden() ? m_outer->contentsMargins().left() : m_check->geometry().right() + 1;
    const int width = m_answer->width();
    const int height = m_answer->heightForWidth(width);
    const int middle = m_close->geometry().center().y();
    m_answer->setGeometry(left, middle - height / 2, width, height);
}

bool AboutBox::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_close && (event->type() == QEvent::Move || event->type() == QEvent::Resize))
        placeTheAnswer();
    return QDialog::eventFilter(watched, event);
}

void AboutBox::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    // The text takes the keyboard as the box opens, so the keys scroll it at
    // once.
    m_field->text()->setFocus();
}

void AboutBox::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);

    // **A new scale or theme**: the box's own size of words and its own
    // colours follow it (16.5).
    if (event->type() == QEvent::ApplicationFontChange || event->type() == QEvent::ApplicationPaletteChange)
        takeTheLookOfTheBox();

    // **The program's own size has changed** (6.9.4): the icon, the name and
    // the window itself follow it, once every part has its new font.
    if (event->type() == QEvent::FontChange) {
        measureAgain();
        QMetaObject::invokeMethod(this, &AboutBox::scaleWithTheProgram, Qt::QueuedConnection);
    }

    // **A language has been chosen** (13.3): every word is said again in it.
    if (event->type() == QEvent::LanguageChange) {
        m_field->text()->setHtml(licenceText());
        showAnswer();
    }
}

void AboutBox::done(int result)
{
    // Remembered however it is closed — Close, Escape or the window's own
    // cross — before the window goes.
    RememberedWindow::rememberIt(this, m_settings, QLatin1String(RememberedWindow::kTheAboutBox));
    QDialog::done(result);
}
