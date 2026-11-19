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

#include "message_line.h"

#include "display_text.h"

#include <QEvent>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>

// --- Version ------------------------------------------------------------
// message_line.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The line stands above the strip in full screen
// v1.0.1: A message that offers something to open, which stands until the person moves on
// v1.0.0: Initial release

namespace {

// Room around the words, and how the fade is done: ten steps of a
// twenty-fifth of a second each, so that a message leaves the screen the
// way 10.3.1 says and not with a jump.
constexpr int kRoomAround = 8;
constexpr int kFadeStepMilliseconds = 40;
constexpr qreal kFadeStep = 0.1;

// The busy mark of 7.7: three dots at mid-height, the same mark the status
// bar shows.
QString theBusyMark()
{
    return QStringLiteral("⋯");
}

} // namespace

MessageLine::MessageLine(QWidget *overThePicture)
    : QWidget(overThePicture)
    , m_stands(new QTimer(this))
    , m_fades(new QTimer(this))
{
    // A click or a double-click over the words belongs to the picture
    // underneath: this line is something being said, never something to
    // aim at (7.11.3.2).
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    hide();

    // Names a machine reads, so that a test can hold the eight seconds and
    // the fade without waiting them out (16.7.4, OR-11).
    m_stands->setObjectName(QStringLiteral("it_stands"));
    m_fades->setObjectName(QStringLiteral("it_fades"));

    m_stands->setSingleShot(true);
    m_stands->setInterval(kHowLongAMessageStands);
    connect(m_stands, &QTimer::timeout, this, [this] {
        m_fades->start();
    });

    m_fades->setInterval(kFadeStepMilliseconds);
    connect(m_fades, &QTimer::timeout, this, &MessageLine::fadeAStep);

    if (overThePicture) {
        overThePicture->installEventFilter(this);
        putItselfAtTheBottom();
    }
}

void MessageLine::say(const QString &words)
{
    // A new message replaces the one before it; they never pile up (14.1.3)
    // — including the one that offered something to open (16.8.5), which is
    // what "until the person does something else" means.
    m_offering = false;
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setCursor(Qt::ArrowCursor);
    m_words = textForDisplay(words);
    m_howVisible = 1.0;
    m_fades->stop();
    if (!m_words.isEmpty())
        m_stands->start();
    else
        m_stands->stop();
    putItselfAtTheBottom();
    showOrHide();
    update();
}

void MessageLine::sayAndOffer(const QString &words)
{
    // It does not fade: it waits there until the person does something
    // else, which is whatever says something next (16.8.5).
    m_words = textForDisplay(words);
    m_offering = !m_words.isEmpty();
    m_howVisible = 1.0;
    m_fades->stop();
    m_stands->stop();

    // **Only while such a message stands does this line take the mouse.**
    // At every other moment a click over the words belongs to the picture
    // underneath (7.11.3.2).
    setAttribute(Qt::WA_TransparentForMouseEvents, !m_offering);
    setCursor(m_offering ? Qt::PointingHandCursor : Qt::ArrowCursor);
    putItselfAtTheBottom();
    showOrHide();
    update();
}

bool MessageLine::somethingIsOffered() const
{
    return m_offering && !m_words.isEmpty();
}

void MessageLine::mousePressEvent(QMouseEvent *event)
{
    if (!somethingIsOffered()) {
        event->ignore();
        return;
    }
    event->accept();
    emit theOfferWasClicked();
}

void MessageLine::clearIt()
{
    m_words.clear();
    m_offering = false;
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setCursor(Qt::ArrowCursor);
    m_howVisible = 1.0;
    m_stands->stop();
    m_fades->stop();
    showOrHide();
    update();
}

QString MessageLine::wordsNow() const
{
    return m_words;
}

void MessageLine::showTheBusyMark(bool being)
{
    if (m_busy == being)
        return;
    m_busy = being;
    putItselfAtTheBottom();
    showOrHide();
    update();
}

bool MessageLine::theBusyMarkIsShown() const
{
    return m_busy;
}

qreal MessageLine::howVisible() const
{
    return m_howVisible;
}

void MessageLine::fadeAStep()
{
    m_howVisible -= kFadeStep;
    if (m_howVisible <= 0.0) {
        m_fades->stop();
        // Faded is gone: the words are no longer being said, so nothing
        // claims they are.
        m_words.clear();
        m_howVisible = 1.0;
        showOrHide();
    }
    update();
}

void MessageLine::showOrHide()
{
    // With nothing to say, the line is not there at all: it never stands
    // empty over the picture.
    setVisible(!m_words.isEmpty() || m_busy);
}

void MessageLine::putItselfAtTheBottom()
{
    QWidget *over = parentWidget();
    if (!over)
        return;

    const int high = fontMetrics().height() + 2 * kRoomAround;
    setGeometry(0, over->height() - m_roomTakenBelow - high, over->width(), high);
}

void MessageLine::setRoomTakenBelow(int pixels)
{
    if (m_roomTakenBelow == pixels)
        return;
    m_roomTakenBelow = pixels;
    putItselfAtTheBottom();
}

bool MessageLine::eventFilter(QObject *watched, QEvent *event)
{
    // The room the picture has changes without the window changing size:
    // the menu bar and the status bar come and go (10.3, 6.4). So the line
    // follows the widget it stands over rather than the window.
    if (watched == parentWidget() && event->type() == QEvent::Resize)
        putItselfAtTheBottom();
    return QWidget::eventFilter(watched, event);
}

void MessageLine::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setOpacity(m_howVisible);

    // Its colours come from the same place as everything else in the
    // program (6.7.7), so the words read in either theme and over a picture
    // of any colour. Half-transparent, so that the picture is still there
    // behind them.
    QColor behind = palette().color(QPalette::Window);
    behind.setAlpha(220);
    painter.fillRect(rect(), behind);

    painter.setPen(palette().color(QPalette::WindowText));

    const QRect room = rect().adjusted(kRoomAround, 0, -kRoomAround, 0);

    // The busy mark keeps its own room at the right, and the words are cut
    // with an ellipsis where they would otherwise run under it or off the
    // picture: a message that is silently cut in half says less than one
    // that shows it was cut (14.10).
    int forTheWords = room.width();
    if (m_busy) {
        const int forTheMark = fontMetrics().horizontalAdvance(theBusyMark()) + kRoomAround;
        forTheWords -= forTheMark;
        painter.drawText(room, Qt::AlignRight | Qt::AlignVCenter, theBusyMark());
    }

    if (!m_words.isEmpty() && forTheWords > 0) {
        const QString fits = fontMetrics().elidedText(m_words, Qt::ElideRight, forTheWords);
        painter.drawText(QRect(room.left(), room.top(), forTheWords, room.height()),
                         Qt::AlignLeft | Qt::AlignVCenter, fits);
    }
}
