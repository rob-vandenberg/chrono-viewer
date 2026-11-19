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

#include "image_view.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QTimer>
#include <QTransform>
#include <QWheelEvent>

// --- Version ------------------------------------------------------------
// image_view.cpp 1.0.13

// --- Version history ----------------------------------------------------
// v1.0.13: The picture holds the keyboard focus, so the menu bar never keeps Escape
// v1.0.12: The slideshow's background color and its four fit modes
// v1.0.11: The bands stop above what lies over the bottom of the picture: the strip in full screen
// v1.0.10: The fade is measured by the clock, not counted in steps
// v1.0.9: The fade is a third of a second, and the pointer can be told it moved from outside
// v1.0.8: An arrow with nowhere to go is not drawn and there is no band there; the fade is a third of a second
// v1.0.7: A double-click in an edge band is still a double-click, and reaches the sheet (7.11.6)
// v1.0.6: Full screen: the picture on black, the pointer that hides, and the double-click
// v1.0.5: The picture as the person sees it, for the clipboard, and the empty line read back
// v1.0.4: Reset goes to the fitting scale where the setting carries the zoom
// v1.0.3: Zoom, panning and turning the picture a quarter at a time
// v1.0.2: A double-click in a band never steps; a second click leaves the first to act
// v1.0.1: The left and right edges that step through the folder (7.11)
// v1.0.0: Initial release

namespace {

// The button fades in as the pointer enters the edge and out as it leaves
// (7.11.1). **A third of a second either way, measured by the clock.**
//
// It used to move by a fixed step at every tick of a timer, which makes the
// fade a fixed number of **steps** and not a fixed length of **time**: a
// timer fires no faster than the event loop lets it, and every step redraws
// the picture, so on a real screen with a large picture each step takes
// longer than it asked for and the fade drags. **How far along it is now
// comes from how much time has really passed**, so a third of a second is a
// third of a second on any machine, whatever the drawing costs.
constexpr int kFadeMilliseconds = 16;
constexpr int kHowLongTheFadeTakes = 333;

// How large the round button is, against the width of the band.
constexpr qreal kButtonPartOfBand = 0.62;
constexpr int kButtonLargest = 72;

// How visible a button is at its most. **A dead end is not drawn at all**,
// by the owner's word of 17 November 2026, which replaces the faded button
// 7.11.4 used to ask for: there is no band there either, so a click in that
// part of the picture does nothing, as it does anywhere else on a picture.
constexpr qreal kButtonAtMost = 0.55;

// In full screen the pointer hides itself after this long without movement,
// and comes back at the first movement (10.4).
constexpr int kPointerHidesAfter = 2000;

// Above this the picture is drawn with hard pixel edges, so that looking
// closely at a picture shows the pixels rather than a blur (7.5).
constexpr double kHardPixelsAbove = 2.0;

// Ctrl with an arrow key pans by a tenth of the window (7.4.2).
constexpr double kAPanStep = 0.1;

// One notch of a wheel, as Qt counts them.
constexpr double kANotch = 120.0;

} // namespace

ImageView::ImageView(QWidget *parent)
    : QWidget(parent)
    , m_fade(new QTimer(this))
    , m_waiting(new QTimer(this))
    , m_pointerStill(new QTimer(this))
{
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Window);
    setMouseTracking(true);

    // **The picture holds the keyboard focus** (10.7.3). With nothing in the
    // window that takes the focus, the menu bar ended up with it after a
    // menu or a picker closed, and the menu bar keeps Escape for itself: the
    // window's own Escape never came.
    setFocusPolicy(Qt::StrongFocus);

    m_fade->setInterval(kFadeMilliseconds);
    connect(m_fade, &QTimer::timeout, this, &ImageView::stepFade);

    m_waiting->setSingleShot(true);
    connect(m_waiting, &QTimer::timeout, this, &ImageView::actOnTheWaitingClick);

    // In full screen alone: two seconds without the pointer moving and it
    // is gone, with the round button of 7.11.1 (10.4).
    m_pointerStill->setObjectName(QStringLiteral("the_pointer_is_still"));
    m_pointerStill->setSingleShot(true);
    m_pointerStill->setInterval(kPointerHidesAfter);
    connect(m_pointerStill, &QTimer::timeout, this, [this] {
        if (!m_fullScreen || m_pointerHidden)
            return;
        m_pointerHidden = true;
        setCursor(Qt::BlankCursor);
        update();
    });
}

void ImageView::setFullScreen(bool on)
{
    if (m_fullScreen == on)
        return;
    m_fullScreen = on;

    // Leaving full screen gives the pointer back whatever happens: a
    // program that left somebody without a pointer in a window would be
    // unusable.
    if (!on) {
        m_pointerStill->stop();
        if (m_pointerHidden) {
            m_pointerHidden = false;
            unsetCursor();
        }
    } else {
        m_pointerStill->start();
    }

    // Entering or leaving changes the room and may change the picture under
    // the pointer, so a click that was waiting out the double-click time is
    // dropped (7.11.6.1).
    dropAWaitingClick();
    update();
}

bool ImageView::fullScreenNow() const
{
    return m_fullScreen;
}

bool ImageView::thePointerIsHidden() const
{
    return m_pointerHidden;
}

QPointF ImageView::pointInThePicture(const QPointF &inTheView) const
{
    if (m_image.isNull())
        return QPointF();

    // **Under the slideshow's fit** the picture stands in one rectangle,
    // stretched or not, and the way back is the same rectangle.
    if (m_slideFitHolds) {
        const QRectF there = whereThePictureStandsNow();
        if (there.isEmpty())
            return QPointF();
        return QPointF((inTheView.x() - there.left()) * m_image.width() / there.width(),
                       (inTheView.y() - there.top()) * m_image.height() / there.height());
    }

    // The picture is drawn from the middle of the room outwards, turned and
    // then scaled (see `paintEvent`), so the way back is the same three
    // steps in the other order.
    QPointF where = inTheView
                    - QPointF(width() / 2.0 + m_pan.x(), height() / 2.0 + m_pan.y());

    // A quarter turn to the right takes (x, y) to (-y, x), so the way back
    // takes (x, y) to (y, -x), as many times as the person turned it
    // (7.10.5).
    for (int turn = 0; turn < m_quarterTurns; ++turn)
        where = QPointF(where.y(), -where.x());

    const qreal howLarge = m_zoom / devicePixelRatioF();
    if (qFuzzyIsNull(howLarge))
        return QPointF();
    where /= howLarge;

    return where + QPointF(m_image.width() / 2.0, m_image.height() / 2.0);
}

bool ImageView::pointIsInThePicture(const QPointF &inThePicture) const
{
    if (m_image.isNull())
        return false;
    return inThePicture.x() >= 0.0 && inThePicture.y() >= 0.0
           && inThePicture.x() < m_image.width() && inThePicture.y() < m_image.height();
}

QSize ImageView::pictureSize() const
{
    return m_image.isNull() ? QSize() : m_image.size();
}

QImage ImageView::pictureAsTheySeeIt() const
{
    if (m_image.isNull())
        return QImage();
    if (m_quarterTurns % 4 == 0)
        return m_image;

    // The same quarter turns the screen shows, applied to the picture
    // itself. The zoom is deliberately left out: it is at its own size
    // (6.5.9.3).
    QTransform turn;
    turn.rotate(90.0 * (m_quarterTurns % 4));
    return m_image.transformed(turn, Qt::SmoothTransformation);
}

QSize ImageView::pictureAsTurned() const
{
    if (m_image.isNull())
        return QSize();
    const bool onItsSide = m_quarterTurns % 2 != 0;
    return onItsSide ? QSize(m_image.height(), m_image.width()) : m_image.size();
}

QSize ImageView::roomInRealPixels() const
{
    // The room is counted in the real pixels of the screen, because that is
    // what 100% is measured in (7.2.1).
    const qreal ratio = devicePixelRatioF();
    return QSize(qRound(width() * ratio), qRound(height() * ratio));
}

double ImageView::zoom() const
{
    return m_zoom;
}

int ImageView::zoomAsAPercentage() const
{
    // **Under the slideshow's fit the status bar says the size the picture
    // is shown at** (6.3.4, 10.7.9): across, where Fill or Intelligent
    // stretches one way more than the other.
    if (m_slideFitHolds && !m_image.isNull()) {
        const QRectF there = whereThePictureStandsNow();
        return qRound(there.width() / m_image.width() * devicePixelRatioF() * 100.0);
    }
    return qRound(m_zoom * 100.0);
}

double ImageView::fittingScale() const
{
    return theFittingScale(pictureAsTurned(), roomInRealPixels());
}

int ImageView::quarterTurns() const
{
    return m_quarterTurns;
}

QPointF ImageView::panNow() const
{
    return m_pan;
}

void ImageView::setLineWhenEmpty(const QString &line)
{
    m_lineWhenEmpty = line;
    update();
}

QString ImageView::lineWhenEmpty() const
{
    return m_lineWhenEmpty;
}

void ImageView::setHowPicturesOpen(HowAPictureOpens how, int theirPercentage)
{
    m_howPicturesOpen = how;
    m_theirPercentage = theirPercentage;
}

void ImageView::showImage(const QImage &image)
{
    // The zoom carries from one picture to the next only where the setting
    // says so (7.1.0.5); pan and any turn never do (7.8).
    if (!m_image.isNull())
        m_theLastZoom = m_zoom;

    m_image = image;
    m_quarterTurns = 0;
    m_pan = QPointF();
    m_slideFitHolds = m_slideFitIsSet;
    putItAtWhatTheSettingSays();
}

void ImageView::setTheSlideFit(const SlideFit &fit)
{
    m_slideFit = fit;
    m_slideFitIsSet = true;
    m_slideFitHolds = true;
    m_quarterTurns = 0;
    m_pan = QPointF();
    putItAtWhatTheSettingSays(false);
    update();
}

void ImageView::clearTheSlideFit()
{
    if (!m_slideFitIsSet)
        return;
    m_slideFitIsSet = false;
    m_slideFitHolds = false;
    m_pan = QPointF();
    putItAtWhatTheSettingSays(false);
    update();
}

bool ImageView::theSlideFitHolds() const
{
    return m_slideFitHolds;
}

QRectF ImageView::whereThePictureStandsNow() const
{
    if (m_image.isNull())
        return QRectF();
    if (m_slideFitHolds)
        return whereTheSlideStands(QSizeF(m_image.size()), QSizeF(size()), m_slideFit);
    const QSizeF shown = QSizeF(pictureAsTurned()) * (m_zoom / devicePixelRatioF());
    return QRectF(QPointF(width() / 2.0 + m_pan.x() - shown.width() / 2.0,
                          height() / 2.0 + m_pan.y() - shown.height() / 2.0),
                  shown);
}

void ImageView::leaveTheSlideFit()
{
    // **A zoom, a pan or a turn by hand starts from where the picture
    // stands**, at the size it is shown, not from where it would have stood
    // without the slideshow.
    if (!m_slideFitHolds)
        return;
    const QRectF there = whereThePictureStandsNow();
    m_slideFitHolds = false;
    if (there.isEmpty())
        return;
    m_zoom = there.width() / m_image.width() * devicePixelRatioF();
    m_standingAt = StandingAt::AZoomOfItsOwn;
    m_pan = there.center() - QPointF(width() / 2.0, height() / 2.0);
    holdThePanInside();
}

void ImageView::clear()
{
    m_image = QImage();
    m_quarterTurns = 0;
    m_pan = QPointF();
    update();
}

void ImageView::putItAtWhatTheSettingSays(bool carryTheLastZoom)
{
    // Reset does not carry the zoom of the picture before: with "keep what
    // the last picture was at" it goes to the fitting scale, because there
    // is nothing else it could sensibly mean (7.1.1.4).
    const double carried = carryTheLastZoom ? m_theLastZoom : 0.0;

    const double scale = scaleAPictureOpensAt(m_howPicturesOpen,
                                              m_theirPercentage,
                                              pictureAsTurned(),
                                              roomInRealPixels(),
                                              carried);

    StandingAt standing = StandingAt::AZoomOfItsOwn;
    if (m_howPicturesOpen == HowAPictureOpens::FitNeverEnlarging)
        standing = StandingAt::TheFittingScale;
    else if (m_howPicturesOpen == HowAPictureOpens::Fit)
        standing = StandingAt::TheFillingScale;
    else if (m_howPicturesOpen == HowAPictureOpens::KeepTheLastZoom && carried <= 0.0)
        standing = StandingAt::TheFittingScale;

    m_pan = QPointF();
    setZoom(scale, standing);
}

void ImageView::setZoom(double zoom, StandingAt standing, const QPointF &aboutThisPoint)
{
    const double was = m_zoom;
    const double now = zoomHeldToItsLimits(zoom);
    m_standingAt = standing;

    if (!aboutThisPoint.isNull() && was > 0.0 && !m_image.isNull()) {
        // The point of the picture under the pointer stays under the pointer
        // (7.3.3). The pan is measured from the middle of the room, so the
        // point's distance from that middle grows with the zoom.
        const QPointF fromTheMiddle = aboutThisPoint - QPointF(width() / 2.0, height() / 2.0);
        const QPointF onThePicture = fromTheMiddle - m_pan;
        m_pan = fromTheMiddle - onThePicture * (now / was);
    }

    m_zoom = now;
    holdThePanInside();
    update();
    emit zoomChanged(zoomAsAPercentage());
}

void ImageView::aStep(bool inwards, bool aSmallerStep, const QPointF &aboutThisPoint)
{
    if (m_image.isNull())
        return;
    leaveTheSlideFit();

    const double step = aSmallerStep ? kASmallerStep : kAStep;
    const double now = zoomAStepFrom(m_zoom, inwards, step, fittingScale());
    if (qFuzzyCompare(now, m_zoom))
        return; // beyond either end nothing happens (7.2)

    setZoom(now, StandingAt::AZoomOfItsOwn, aboutThisPoint);
}

void ImageView::zoomIn(bool aSmallerStep)
{
    // A key zooms about the middle of the window, as the wheel zooms about
    // the pointer (7.3.3): what the person is looking at stays where it is.
    aStep(true, aSmallerStep, QPointF(width() / 2.0, height() / 2.0));
}

void ImageView::zoomOut(bool aSmallerStep)
{
    aStep(false, aSmallerStep, QPointF(width() / 2.0, height() / 2.0));
}

void ImageView::actualSize()
{
    if (m_image.isNull())
        return;
    m_slideFitHolds = false;
    m_pan = QPointF();
    setZoom(1.0, StandingAt::AZoomOfItsOwn);
}

void ImageView::fitToWindow()
{
    if (m_image.isNull())
        return;
    m_slideFitHolds = false;
    m_pan = QPointF();
    setZoom(theFillingScale(pictureAsTurned(), roomInRealPixels()), StandingAt::TheFillingScale);
}

void ImageView::reset()
{
    if (m_image.isNull())
        return;

    // Reset puts the picture back to what the setting of 7.1 says a picture
    // opens at, and undoes any turn (7.1.1.1, 7.10.3). In a slideshow that is
    // its fit (10.7.9).
    m_quarterTurns = 0;
    m_slideFitHolds = m_slideFitIsSet;
    putItAtWhatTheSettingSays(false);
}

void ImageView::afterTurning()
{
    // A picture that stood at a fit is fitted again, so that a tall picture
    // turned sideways does not hang off the window. One that stood at a zoom
    // of its own keeps that zoom and is re-centred: a person looking closely
    // at something does not want the magnification changed under them
    // (7.10.4).
    m_slideFitHolds = false;
    m_pan = QPointF();
    switch (m_standingAt) {
    case StandingAt::TheFittingScale:
        setZoom(fittingScale(), StandingAt::TheFittingScale);
        break;
    case StandingAt::TheFillingScale:
        setZoom(theFillingScale(pictureAsTurned(), roomInRealPixels()),
                StandingAt::TheFillingScale);
        break;
    case StandingAt::AZoomOfItsOwn:
        setZoom(m_zoom, StandingAt::AZoomOfItsOwn);
        break;
    }
}

void ImageView::turnRight()
{
    if (m_image.isNull())
        return;
    m_quarterTurns = (m_quarterTurns + 1) % 4;
    afterTurning();
}

void ImageView::turnLeft()
{
    if (m_image.isNull())
        return;
    m_quarterTurns = (m_quarterTurns + 3) % 4;
    afterTurning();
}

bool ImageView::canBePanned() const
{
    if (m_image.isNull())
        return false;

    const QSize turned = pictureAsTurned();
    const qreal ratio = devicePixelRatioF();
    const double wide = turned.width() * m_zoom / ratio;
    const double high = turned.height() * m_zoom / ratio;
    return wide > width() + 0.5 || high > height() + 0.5;
}

void ImageView::holdThePanInside()
{
    if (m_image.isNull()) {
        m_pan = QPointF();
        return;
    }

    const QSize turned = pictureAsTurned();
    const qreal ratio = devicePixelRatioF();
    const double wide = turned.width() * m_zoom / ratio;
    const double high = turned.height() * m_zoom / ratio;

    // A picture smaller than the window is always centred and cannot be
    // moved (7.4.3). A larger one is held so that its own edges never come
    // inside the window: the background is for a picture that does not fill
    // the room, not for a gap beside one that does (7.6).
    const double acrossAtMost = qMax(0.0, (wide - width()) / 2.0);
    const double downAtMost = qMax(0.0, (high - height()) / 2.0);
    m_pan.setX(qBound(-acrossAtMost, m_pan.x(), acrossAtMost));
    m_pan.setY(qBound(-downAtMost, m_pan.y(), downAtMost));
}

void ImageView::panBy(double across, double down)
{
    leaveTheSlideFit();
    if (!canBePanned())
        return;
    m_pan += QPointF(across, down);
    holdThePanInside();
    update();
}

void ImageView::panLeft()
{
    panBy(width() * kAPanStep, 0);
}

void ImageView::panRight()
{
    panBy(-width() * kAPanStep, 0);
}

void ImageView::panUp()
{
    panBy(0, height() * kAPanStep);
}

void ImageView::panDown()
{
    panBy(0, -height() * kAPanStep);
}

void ImageView::setEdgesStep(bool on)
{
    if (m_edgesStep == on)
        return;
    m_edgesStep = on;
    if (!on) {
        dropAWaitingClick();
        m_pointerIn = Side::None;
        m_backVisible = 0.0;
        m_forwardVisible = 0.0;
        m_fade->stop();
    }
    update();
}

bool ImageView::edgesStep() const
{
    return m_edgesStep;
}

void ImageView::setTheWheelZooms(bool it)
{
    m_theWheelZooms = it;
}

bool ImageView::theWheelZooms() const
{
    return m_theWheelZooms;
}

void ImageView::setWhereOneCanGo(bool back, bool forward)
{
    if (m_canGoBack == back && m_canGoForward == forward)
        return;
    m_canGoBack = back;
    m_canGoForward = forward;
    // After a step, the band under the pointer stays as it is and only its
    // faded state is worked out again, so that somebody stepping through a
    // folder by clicking does not see the button flicker under their hand
    // (7.11.8).
    update();
}

EdgeBands ImageView::bandsNow() const
{
    if (!m_edgesStep)
        return EdgeBands();
    return edgeBandsFor(QSize(width(), qMax(0, height() - m_roomTakenAtTheBottom)));
}

void ImageView::setRoomTakenAtTheBottom(int pixels)
{
    if (m_roomTakenAtTheBottom == pixels)
        return;
    m_roomTakenAtTheBottom = pixels;
    update();
}

ImageView::Side ImageView::sideAt(const QPoint &where) const
{
    const EdgeBands bands = bandsNow();
    if (!bands.areThere())
        return Side::None;

    // **A side with nowhere to go has no band**: the first picture of a
    // folder has no band on the left, the last none on the right, and a
    // folder of one picture has neither. The arrow is not drawn there, and
    // what is not drawn cannot be clicked, so that part of the window is
    // ordinary picture again.
    if (m_canGoBack && bands.left.contains(where))
        return Side::Back;
    if (m_canGoForward && bands.right.contains(where))
        return Side::Forward;
    return Side::None;
}

qreal howFarAlongAFadeIs(qint64 millisecondsSoFar)
{
    if (millisecondsSoFar <= 0)
        return 0.0;
    if (millisecondsSoFar >= kHowLongTheFadeTakes)
        return 1.0;
    return qreal(millisecondsSoFar) / qreal(kHowLongTheFadeTakes);
}

int howLongAFadeTakes()
{
    return kHowLongTheFadeTakes;
}

void ImageView::aimAt(Side side)
{
    if (m_pointerIn == side)
        return;
    m_pointerIn = side;

    // **Where it was at this moment is where it fades from.** A pointer
    // that comes back before the fade is over does not start from nothing,
    // so the button never jumps.
    m_fadingFromBack = m_backVisible;
    m_fadingFromForward = m_forwardVisible;
    m_fadeBegan.start();

    if (!m_fade->isActive())
        m_fade->start();
}

void ImageView::stepFade()
{
    const qreal backWanted = m_pointerIn == Side::Back ? 1.0 : 0.0;
    const qreal forwardWanted = m_pointerIn == Side::Forward ? 1.0 : 0.0;

    // **How far along it is comes from the clock**, not from how many
    // times this has been called.
    const qint64 soFar = m_fadeBegan.isValid() ? m_fadeBegan.elapsed() : kHowLongTheFadeTakes;
    const qreal howFar = howFarAlongAFadeIs(soFar);

    const auto partOfTheWay = [howFar](qreal from, qreal wanted) {
        return from + (wanted - from) * howFar;
    };

    m_backVisible = partOfTheWay(m_fadingFromBack, backWanted);
    m_forwardVisible = partOfTheWay(m_fadingFromForward, forwardWanted);

    if (howFar >= 1.0) {
        m_backVisible = backWanted;
        m_forwardVisible = forwardWanted;
        m_fade->stop();
    }

    update();
}

void ImageView::dropAWaitingClick()
{
    m_waiting->stop();
    m_waitingClick = Side::None;
}

void ImageView::actOnTheWaitingClick()
{
    const Side side = m_waitingClick;
    m_waitingClick = Side::None;
    if (side == Side::None)
        return;

    // A band only exists where there is somewhere to go, so a click that
    // got this far always steps. Should the folder have changed under the
    // person between the click and this moment, the step itself finds
    // nothing to do and says so, as the key does.
    const bool back = side == Side::Back;
    if (back)
        emit stepBack();
    else
        emit stepForward();
}

void ImageView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    m_pressedIn = m_edgesStep ? sideAt(event->position().toPoint()) : Side::None;
    m_pressedAt = event->position().toPoint();
    m_draggedFrom = m_pressedAt;
    m_pressMoved = false;
    m_panning = false;
    QWidget::mousePressEvent(event);
}

void ImageView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    const Side pressedIn = m_pressedIn;
    m_pressedIn = Side::None;
    const bool wasPanning = m_panning;
    m_panning = false;

    // A press that moved further than the machine's own figure for the start
    // of a drag is a pan and never a step (7.11.5, 7.4.1).
    if (!m_edgesStep || m_pressMoved || wasPanning || pressedIn == Side::None) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    // A second click the machine does not call a double-click leaves the
    // first to act as it was going to, and is then itself an ordinary click
    // (7.11.6.2).
    if (m_waitingClick != Side::None)
        actOnTheWaitingClick();

    // It acts on its release, once the machine's own double-click time has
    // passed with no second click. That is how a single click is told from a
    // double one, and it is what lets a double-click near the edge of a
    // sheet still start the video (7.11.6).
    m_waitingClick = pressedIn;
    m_waiting->start(QApplication::doubleClickInterval());
    QWidget::mouseReleaseEvent(event);
}

void ImageView::mouseDoubleClickEvent(QMouseEvent *event)
{
    // The second press is what makes it a double-click, so the click that
    // was waiting is dropped and nothing steps (7.11.6).
    dropAWaitingClick();

    const Side side = sideAt(event->position().toPoint());
    if (m_edgesStep && side != Side::None) {
        // And nothing of this double-click may become a step either. Qt's
        // own handling of a double-click sends it on as another press, which
        // would arm the wait again and step a double-click time later — so a
        // double-click in a band is answered here and goes no further as a
        // step.
        //
        // **It is still a double-click, though**, and that is the whole
        // point of the waiting: 7.11.6 and 19.17 say in so many words that
        // this is what lets a double-click near the edge of a sheet start
        // the video. So it is handed up like any other (12.2).
        m_pressedIn = Side::None;
        m_pressMoved = false;
        if (event->button() == Qt::LeftButton)
            emit doubleClicked(pointInThePicture(event->position()));
        event->accept();
        return;
    }

    // A double-click no band claimed is the one of 12.2: the point is given
    // in the picture's own pixels, and what to do with it is the window's
    // (12.2.2, chapter 12).
    if (event->button() == Qt::LeftButton) {
        m_pressedIn = Side::None;
        m_pressMoved = false;
        emit doubleClicked(pointInThePicture(event->position()));
        event->accept();
        return;
    }

    QWidget::mouseDoubleClickEvent(event);
}

void ImageView::thePointerMoved()
{
    // The same two lines the movement over this view itself does (10.4),
    // in the one place that says what "the pointer moved" means.
    if (!m_fullScreen)
        return;
    if (m_pointerHidden) {
        m_pointerHidden = false;
        unsetCursor();
        update();
    }
    m_pointerStill->start();
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint where = event->position().toPoint();

    // The pointer comes back at the first movement, and the two seconds
    // begin again (10.4).
    thePointerMoved();

    if (m_edgesStep)
        aimAt(sideAt(where));

    if (event->buttons() & Qt::LeftButton) {
        if (!m_pressMoved
            && (where - m_pressedAt).manhattanLength() > QApplication::startDragDistance()) {
            m_pressMoved = true;
            m_panning = canBePanned();
        }

        // Dragging with the left button held moves the picture, when it is
        // larger than the window (7.4.1). On a picture that cannot be panned
        // a press that moves that far is simply nothing (7.11.5).
        if (m_panning) {
            m_pan += QPointF(where - m_draggedFrom);
            holdThePanInside();
            update();
        }
        m_draggedFrom = where;
    }

    QWidget::mouseMoveEvent(event);
}

void ImageView::wheelEvent(QWheelEvent *event)
{
    const bool theOtherThing = event->modifiers() & Qt::ControlModifier;
    const bool zooming = m_theWheelZooms != theOtherThing;
    const double turned = event->angleDelta().y();

    if (turned == 0.0) {
        QWidget::wheelEvent(event);
        return;
    }

    // A wheel is not a click, and a click that was waiting is dropped
    // (7.11.6.1).
    dropAWaitingClick();

    if (!zooming) {
        // The wheel goes to the next and previous picture (13.3).
        m_wheelSoFar = 0.0;
        if (turned > 0)
            emit stepBack();
        else
            emit stepForward();
        event->accept();
        return;
    }

    if (m_image.isNull()) {
        QWidget::wheelEvent(event);
        return;
    }

    // A wheel or a touchpad that reports less than a whole notch is added up
    // until a notch's worth has come in, and then one step is taken: a
    // touchpad must not zoom in jumps (7.3.3.1).
    if ((m_wheelSoFar > 0) != (turned > 0))
        m_wheelSoFar = 0.0;
    m_wheelSoFar += turned;

    const QPointF where = event->position();
    while (qAbs(m_wheelSoFar) >= kANotch) {
        const bool inwards = m_wheelSoFar > 0;
        m_wheelSoFar -= inwards ? kANotch : -kANotch;
        // One notch is a smaller step, so that zooming by wheel is smooth
        // (7.3.3.1), and it zooms around the pointer (7.3.3).
        aStep(inwards, true, where);
    }

    event->accept();
}

void ImageView::leaveEvent(QEvent *event)
{
    aimAt(Side::None);
    QWidget::leaveEvent(event);
}

void ImageView::resizeEvent(QResizeEvent *event)
{
    // The window being resized drops a click that was waiting (7.11.6.1).
    dropAWaitingClick();

    // If the picture stood at a fit, that same fit is worked out again for
    // the new size; one at a zoom of its own keeps that zoom and is
    // re-centred (7.9).
    if (!m_image.isNull()) {
        m_pan = QPointF();
        switch (m_standingAt) {
        case StandingAt::TheFittingScale:
            setZoom(fittingScale(), StandingAt::TheFittingScale);
            break;
        case StandingAt::TheFillingScale:
            setZoom(theFillingScale(pictureAsTurned(), roomInRealPixels()),
                    StandingAt::TheFillingScale);
            break;
        case StandingAt::AZoomOfItsOwn:
            holdThePanInside();
            break;
        }
    }

    QWidget::resizeEvent(event);
}

void ImageView::drawBandButton(QPainter &painter, const QRect &band, bool back, qreal howVisible)
{
    if (howVisible <= 0.0)
        return;

    if (!(back ? m_canGoBack : m_canGoForward))
        return;
    const qreal most = kButtonAtMost;

    int across = qRound(band.width() * kButtonPartOfBand);
    across = qMin(across, kButtonLargest);
    across = qMin(across, band.height() - 8);
    if (across < 16)
        return;

    QRect button(0, 0, across, across);
    button.moveCenter(band.center());

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(howVisible * most);

    // The colours come from the same place as everything else, so the three
    // themes of 6.7 will carry them without a stylesheet of our own (6.7.7).
    QColor round = palette().color(QPalette::WindowText);
    round.setAlpha(170);
    painter.setPen(Qt::NoPen);
    painter.setBrush(round);
    painter.drawEllipse(button);

    // A triangle pointing out of the picture (7.11.1).
    const qreal middleY = button.center().y();
    const qreal tall = across * 0.26;
    const qreal wide = across * 0.20;
    const qreal middleX = button.center().x();
    QPainterPath triangle;
    if (back) {
        triangle.moveTo(middleX - wide, middleY);
        triangle.lineTo(middleX + wide * 0.7, middleY - tall);
        triangle.lineTo(middleX + wide * 0.7, middleY + tall);
    } else {
        triangle.moveTo(middleX + wide, middleY);
        triangle.lineTo(middleX - wide * 0.7, middleY - tall);
        triangle.lineTo(middleX - wide * 0.7, middleY + tall);
    }
    triangle.closeSubpath();
    painter.setBrush(palette().color(QPalette::Window));
    painter.drawPath(triangle);
    painter.restore();
}

void ImageView::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);

    // The area around the picture is the window's own background colour,
    // following the theme (7.6) — and in full screen it is black, whatever
    // the theme (10.2).
    // **A slideshow has a background color of its own** (10.7.9), in a
    // window and in full screen alike.
    if (m_slideFitIsSet)
        painter.fillRect(event->rect(), m_slideFit.background);
    else if (m_fullScreen)
        painter.fillRect(event->rect(), Qt::black);
    else
        painter.fillRect(event->rect(), palette().window());

    if (m_image.isNull()) {
        if (!m_lineWhenEmpty.isEmpty()) {
            painter.setPen(m_fullScreen ? QColor(Qt::white)
                                        : palette().color(QPalette::WindowText));
            painter.drawText(rect(), Qt::AlignCenter, m_lineWhenEmpty);
        }
    } else if (m_slideFitHolds) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(whereThePictureStandsNow(), m_image);
    } else {
        const qreal ratio = devicePixelRatioF();

        // Smoothly when it is shown smaller than its own size and between
        // 100% and 200%; with hard pixel edges above that, so that looking
        // closely at a picture shows the pixels rather than a blur (7.5).
        painter.setRenderHint(QPainter::SmoothPixmapTransform, m_zoom <= kHardPixelsAbove);

        painter.translate(width() / 2.0 + m_pan.x(), height() / 2.0 + m_pan.y());
        painter.rotate(90.0 * m_quarterTurns);
        const qreal howLarge = m_zoom / ratio;
        painter.scale(howLarge, howLarge);
        painter.drawImage(QPointF(-m_image.width() / 2.0, -m_image.height() / 2.0), m_image);
        painter.resetTransform();
    }

    // In full screen the pointer hides itself after two seconds, and the
    // button goes with it and comes back with it (7.11.1, 10.4).
    if (m_fullScreen && m_pointerHidden)
        return;

    const EdgeBands bands = bandsNow();
    if (!bands.areThere())
        return;
    drawBandButton(painter, bands.left, true, m_backVisible);
    drawBandButton(painter, bands.right, false, m_forwardVisible);
}
