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

#include "program_scale.h"
#include "remembered_window.h"
#include "said_again.h"
#include "scaled_style.h"
#include "update_check.h"
#include "updater.h"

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
// about_box.cpp 1.2.69

// --- Version history ----------------------------------------------------
// v1.2.69: Measured by what shows: the text 16 pixels beside the icon, the three lines exactly as tall as the
//          icon, 16 pixels down to the licence; the licence field holds only the licence file
// v1.2.68: Initial release: the About box of the owner's Chrono Vault, with the update of Chrono IP Scanner

namespace {

// The whole window at 100%, title bar and frame included (16.5).
constexpr int kFirstWidth = 555;
constexpr int kFirstHeight = 440;

// The icon, and the room between what shows of it and of the three lines
// beside it, at 100%.
constexpr int kIconSize = 64;
constexpr int kBesideTheIcon = 16;

// The room between the icon with its lines and the licence, at 100%.
constexpr int kAboveTheLicence = 16;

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

// The title bar and border the desktop draws around a window. **Where the
// desktop says how large they are only once the window is on screen** —
// Linux — the window it was opened from is asked instead: the desktop draws
// the same around both.
QSize theFrameAround(const QWidget *window)
{
    const auto frameOf = [](const QWidget *one) {
        const QWindow *native = one != nullptr ? one->windowHandle() : nullptr;
        const QMargins around = native != nullptr ? native->frameMargins() : QMargins();
        return QSize(around.left() + around.right(), around.top() + around.bottom());
    };
    QSize frame = frameOf(window);
    if (frame.isNull() && window->parentWidget() != nullptr)
        frame = frameOf(window->parentWidget()->window());
    return frame;
}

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
    , m_licence(new QTextEdit)
    , m_check(new QPushButton)
    , m_answer(new QLabel)
    , m_close(new QPushButton)
    , m_scaleDrawnAt(theProgramScaleInUse())
{
    setObjectName(QStringLiteral("the_about_box"));
    // A window with its own frame buttons, as every window that can be
    // resized; it shuts nothing else out.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
    SaidAgain::say(this, "MainWindow", QT_TRANSLATE_NOOP("MainWindow", "About Chrono Viewer"),
                   SaidAgain::Where::WindowTitle);

    m_icon->setObjectName(QStringLiteral("the_about_icon"));
    m_name->setObjectName(QStringLiteral("the_about_name"));
    m_copyright->setObjectName(QStringLiteral("the_about_copyright"));
    m_link->setObjectName(QStringLiteral("the_about_link"));
    m_licence->setObjectName(QStringLiteral("the_about_licence"));
    m_check->setObjectName(QStringLiteral("check_for_update"));
    m_answer->setObjectName(QStringLiteral("what_the_check_said"));
    m_close->setObjectName(QStringLiteral("close_the_about_box"));

    // The name and version are the program's own and never translated.
    m_name->setText(QStringLiteral("Chrono Viewer %1").arg(QCoreApplication::applicationVersion()));
    m_name->setTextFormat(Qt::PlainText);
    m_copyright->setTextFormat(Qt::PlainText);
    SaidAgain::say(m_copyright, "AboutBox", QT_TR_NOOP("Copyright © 2026 Rob Vandenberg"));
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

    m_licence->setReadOnly(true);
    m_licence->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_licence->setHtml(licenceText());

    SaidAgain::say(m_check, "MainWindow", QT_TRANSLATE_NOOP("MainWindow", "Check for update"));
    SaidAgain::say(m_close, "MainWindow", QT_TRANSLATE_NOOP("MainWindow", "Close"));
    m_close->setDefault(true);
    connect(m_close, &QPushButton::clicked, this, &QDialog::accept);

    // It always checks, even when the setting says Never (16.8.3).
    connect(m_check, &QPushButton::clicked, &m_updater, &Updater::checkNow);
    connect(&m_updater, &Updater::stateChanged, this, &AboutBox::showAnswer);
    m_answer->setTextFormat(Qt::PlainText);
    m_answer->setWordWrap(true);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_check);
    buttons->addWidget(m_answer, 1);
    buttons->addWidget(m_close);

    auto *layout = new QVBoxLayout(this);
    // The icon with its lines, then the licence, the room between them their own.
    m_upper->setContentsMargins(0, 0, 0, 0);
    m_upper->addWidget(m_top);
    m_upper->addWidget(m_licence, 1);
    layout->addLayout(m_upper, 1);
    layout->addLayout(buttons);

    measureAgain();
    showAnswer();

    // **It first opens at 555 by 440 for the whole window at 100%, which is
    // also its least size** (16.5), grown with the program's own size (6.9).
    // What is set here is the window inside its frame, so the title bar and
    // border the desktop draws are taken off.
    setMinimumSize(theLeastSize());
    resize(theLeastSize());

    // Where it was left, at the size it was left (6.6.1.1).
    RememberedWindow::putItBack(this, m_settings, QLatin1String(RememberedWindow::kTheAboutBox));
}

QSize AboutBox::firstSizeAtAHundred()
{
    return QSize(kFirstWidth, kFirstHeight);
}

QSize AboutBox::theLeastSize() const
{
    // **Only the inside scales**: the title bar and the border are the
    // desktop's, drawn at its own size whatever this program's scale.
    const QSize inside = (firstSizeAtAHundred() - theFrameAround(this)) * theProgramScaleInUse() / 100;
    return inside.expandedTo(QSize(1, 1));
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
    const int side = scaledByTheProgram(kIconSize);
    m_icon->setFixedSize(side, side);
    m_icon->setPixmap(QIcon(QStringLiteral(":/chrono-viewer.svg")).pixmap(QSize(side, side), devicePixelRatioF()));
    m_top->setRoomBeside(scaledByTheProgram(kBesideTheIcon));
    m_upper->setSpacing(scaledByTheProgram(kAboveTheLicence));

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
    const int percent = theProgramScaleInUse();
    if (percent == m_scaleDrawnAt || m_scaleDrawnAt <= 0)
        return;
    const QSize scaled = (QSizeF(size()) * percent / m_scaleDrawnAt).toSize();
    m_scaleDrawnAt = percent;
    setMinimumSize(theLeastSize());
    resize(scaled.expandedTo(theLeastSize()));
}

void AboutBox::showAnswer()
{
    using State = Updater::State;
    const State state = m_updater.state();
    m_check->setEnabled(state != State::Checking);
    // A found update is offered in its own box; this box shows the other
    // answers itself (16.8.9).
    const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                     || state == State::NotInstalled;
    m_answer->setText(own ? m_updater.message() : QString());
}

void AboutBox::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    // The text takes the keyboard as the box opens, so the keys scroll it at
    // once.
    m_licence->setFocus();
}

void AboutBox::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);

    // **The program's own size has changed** (6.9.4): the icon, the name and
    // the window itself follow it, once every part has its new font.
    if (event->type() == QEvent::FontChange) {
        measureAgain();
        QMetaObject::invokeMethod(this, &AboutBox::scaleWithTheProgram, Qt::QueuedConnection);
    }

    // **A language has been chosen** (13.3): every word is said again in it.
    if (event->type() == QEvent::LanguageChange) {
        SaidAgain::sayEverythingAgain(this);
        m_licence->setHtml(licenceText());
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
