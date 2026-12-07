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
#include <QLabel>
#include <QPushButton>
#include <QStringList>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>

// --- Version ------------------------------------------------------------
// about_box.cpp 1.2.68

// --- Version history ----------------------------------------------------
// v1.2.68: Initial release: the About box of the owner's Chrono Vault, with the update of Chrono IP Scanner

namespace {

// The whole window at 100%, title bar and frame included (16.5).
constexpr int kFirstWidth = 555;
constexpr int kFirstHeight = 440;

// The icon, and the room between it and the three lines beside it, at 100%.
constexpr int kIconSize = 64;
constexpr int kBesideTheIcon = 16;

// The name and version stand this much larger than the words around them.
constexpr double kNameLarger = 1.4;

// The three lines beside the icon, together exactly as tall as the icon
// (16.5): the name at its top, the link at its bottom, the copyright in the
// middle between the middles of those two. Only when the lines need more
// room than the icon do they keep their own height.
class IconHighLines : public QWidget
{
public:
    IconHighLines(QLabel *icon, QLabel *name, QLabel *copyright, QLabel *link)
        : m_icon(icon)
        , m_name(name)
        , m_copyright(copyright)
        , m_link(link)
    {
        for (QLabel *label : {name, copyright, link})
            label->setParent(this);
    }

    QSize sizeHint() const override
    {
        const QSize name = m_name->sizeHint();
        const QSize copyright = m_copyright->sizeHint();
        const QSize link = m_link->sizeHint();
        const int width = std::max({name.width(), copyright.width(), link.width()});
        const int height = std::max(m_icon->minimumHeight(), name.height() + copyright.height() + link.height());
        return QSize(width, height);
    }

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    bool event(QEvent *event) override
    {
        // A line that changed its size — a new scale, font or language —
        // asks for the lines to be laid out again.
        if (event->type() == QEvent::LayoutRequest) {
            updateGeometry();
            placeLines();
        }
        return QWidget::event(event);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        placeLines();
    }

private:
    void placeLines()
    {
        const int nameHeight = m_name->sizeHint().height();
        const int copyrightHeight = m_copyright->sizeHint().height();
        const int linkHeight = m_link->sizeHint().height();
        const int linkTop = height() - linkHeight;
        const double middle = (nameHeight / 2.0 + linkTop + linkHeight / 2.0) / 2.0;
        m_name->setGeometry(0, 0, width(), nameHeight);
        m_copyright->setGeometry(0, qRound(middle - copyrightHeight / 2.0), width(), copyrightHeight);
        m_link->setGeometry(0, linkTop, width(), linkHeight);
    }

    QLabel *m_icon;
    QLabel *m_name;
    QLabel *m_copyright;
    QLabel *m_link;
};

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
    , m_top(new QHBoxLayout)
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
    auto *lines = new IconHighLines(m_icon, m_name, m_copyright, m_link);
    m_top->addWidget(m_icon, 0, Qt::AlignTop);
    m_top->addWidget(lines, 1, Qt::AlignTop);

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
    layout->addLayout(m_top);
    layout->addWidget(m_licence, 1);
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
    const QString first = tr("Chrono Viewer %1: GNU Affero General Public License, version 3")
                              .arg(QCoreApplication::applicationVersion());
    return QStringLiteral("<p><b>%1</b></p>").arg(first.toHtmlEscaped()) + paragraphs.join(QString());
}

void AboutBox::measureAgain()
{
    // **The icon is 64 pixels at 100%**, and like the room beside it, as
    // large as the program draws itself (6.9).
    const int side = scaledByTheProgram(kIconSize);
    m_icon->setFixedSize(side, side);
    m_icon->setPixmap(QIcon(QStringLiteral(":/chrono-viewer.svg")).pixmap(QSize(side, side), devicePixelRatioF()));
    m_top->setSpacing(scaledByTheProgram(kBesideTheIcon));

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
