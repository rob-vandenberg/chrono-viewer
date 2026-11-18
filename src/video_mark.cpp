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


#include "video_mark.h"

#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>

// --- Version ------------------------------------------------------------
// video_mark.cpp 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: Its words are said again the moment another language is chosen
// v1.0.3: The button fills its widget; in the status bar that is the bar's whole height
// v1.0.2: A comment that named a setting which no longer exists
// v1.0.1: Four times as large over the picture, and a button standing on the status bar
// v1.0.0: Initial release

namespace {

// How large the mark is against the height of the words beside it, and the
// smallest it is ever drawn so that it stays a picture of something.
//
// **Over the picture it is four times the size it is in the status bar**,
// by the owner's word of 17 November 2026: a mark the size of the words
// was lost on a picture that fills a monitor. In the status bar it is held
// to the height of the bar, which is the height of its words.
constexpr qreal kPartOfTheWords = 1.0;
constexpr qreal kOverThePictureIsThisMuchLarger = 4.0;

// How much of what is under it shows through, over the picture (10.3.1).
constexpr qreal kOverThePicture = 0.55;

} // namespace

VideoMark::VideoMark(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("the_video_mark"));

    // A hand says it can be clicked. **Over the picture it has none of its
    // own** and takes whatever the picture has, so that the pointer still
    // hides itself after two seconds in full screen (10.4): a cursor of its
    // own would have kept the pointer on the screen wherever this little
    // mark happened to be.
    setCursor(Qt::PointingHandCursor);

    // Movement is wanted with no button held, so that the pointer of 10.4
    // can be kept alive while it rests here.
    setMouseTracking(true);
    setToolTip(tr("This picture carries a video. Click to play it from the start."));
}

void VideoMark::setItIsOverThePicture(bool over)
{
    if (m_overThePicture == over)
        return;
    m_overThePicture = over;
    if (over)
        unsetCursor();
    else
        setCursor(Qt::PointingHandCursor);
    update();
}

QSize VideoMark::sizeHint() const
{
    qreal howLarge = fontMetrics().height() * kPartOfTheWords;
    if (m_overThePicture)
        howLarge *= kOverThePictureIsThisMuchLarger;

    const int across = qMax(kSmallestMark, int(howLarge));
    return QSize(across, across);
}

void VideoMark::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);

    // The program's own size has changed (6.9.4), so the mark is as tall as
    // the words are now, and the room it takes is worked out again.
    if (event->type() == QEvent::FontChange) {
        updateGeometry();
        update();
    }

    // A language has been chosen (13.3): its words are said again in it.
    if (event->type() == QEvent::LanguageChange)
        setToolTip(tr("This picture carries a video. Click to play it from the start."));
}

void VideoMark::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    // The button fills its widget. In the status bar the room around it
    // is the bar's own — a pixel above and below, and the bar's spacing
    // beside it — so it stands on the bar as tall as the bar allows
    // (12.11.2).
    const int across = qMin(width(), height());
    if (across < kSmallestMark)
        return;

    QRect plate(0, 0, across, across);
    plate.moveCenter(rect().center());

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (m_overThePicture) {
        // Over a picture there is no window colour under it: the plate is
        // black, the mark on it white, and the whole thing lets the
        // picture through.
        painter.setOpacity(kOverThePicture);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0));
        painter.drawRoundedRect(plate, across * 0.14, across * 0.14);
        painter.setBrush(QColor(255, 255, 255));
    } else {
        // **A button standing on the status bar**, not a piece of the bar
        // itself: the face a button has in this theme, an edge drawn round
        // it, and room on every side. A plate of the words' own colour,
        // flush with the end of the bar, read as the bar's own edge.
        painter.setPen(QPen(palette().color(QPalette::Mid), 1));
        painter.setBrush(palette().color(QPalette::Button));
        const QRectF face = QRectF(plate).adjusted(0.5, 0.5, -0.5, -0.5);
        painter.drawRoundedRect(face, across * 0.18, across * 0.18);

        // The picture of a video on it, in the colour the words of a
        // button have, so it reads in both themes without either being
        // named here (6.7).
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette().color(QPalette::ButtonText));
    }

    // A screen with a triangle in it: the plainest picture of a video there
    // is, and it stays readable at the smallest size the words ever are.
    QRectF screen(plate.left() + across * 0.18,
                  plate.top() + across * 0.25,
                  across * 0.64,
                  across * 0.50);
    painter.drawRoundedRect(screen, across * 0.07, across * 0.07);

    const QColor ofTheTriangle = m_overThePicture ? QColor(0, 0, 0)
                                                  : palette().color(QPalette::Button);
    painter.setBrush(ofTheTriangle);
    QPolygonF triangle;
    triangle << QPointF(screen.left() + screen.width() * 0.30, screen.top() + screen.height() * 0.24)
             << QPointF(screen.left() + screen.width() * 0.30, screen.bottom() - screen.height() * 0.24)
             << QPointF(screen.right() - screen.width() * 0.26, screen.center().y());
    painter.drawPolygon(triangle);
}

void VideoMark::mouseMoveEvent(QMouseEvent *event)
{
    emit thePointerMovedOverIt();
    QWidget::mouseMoveEvent(event);
}

void VideoMark::mousePressEvent(QMouseEvent *event)
{
    // **The press is the mark's own too**, not only the release. Left to
    // Qt's own handling it would be ignored and passed to the picture
    // under it, which would take it as the start of a pan or of a click in
    // an edge band (12.11.2.1).
    if (event->button() == Qt::LeftButton) {
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void VideoMark::mouseDoubleClickEvent(QMouseEvent *event)
{
    // **And so is a second click in quick succession.** Ignored here it
    // reached the picture as a double-click and entered full screen, or
    // started a video at whatever thumbnail happened to be under the mark
    // — from two clicks the person made on the mark itself.
    //
    // **It plays nothing more, though.** A double-click arrives as press,
    // release, double-click, release, and the first release has already
    // said so: playing again here, and again on the release after it,
    // would start the video two or three times, and the person would be
    // looking at three players.
    if (event->button() == Qt::LeftButton) {
        m_theReleaseAfterADoubleClick = true;
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void VideoMark::mouseReleaseEvent(QMouseEvent *event)
{
    // **A click on the mark plays the video**, and goes no further: over
    // the picture it must never also be read as a click on the picture
    // under it (7.11) or as the first half of a double-click (12.2).
    if (event->button() == Qt::LeftButton && m_theReleaseAfterADoubleClick) {
        m_theReleaseAfterADoubleClick = false;
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton && rect().contains(event->position().toPoint())) {
        event->accept();
        emit clicked();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}
