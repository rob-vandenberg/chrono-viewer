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

#include "edge_bands.h"
#include "slide_fit.h"
#include "view_scale.h"

#include <QImage>
#include <QPoint>
#include <QPointF>
#include <QString>
#include <QElapsedTimer>
#include <QWidget>

// --- Version ------------------------------------------------------------
// image_view.h 1.0.11

// --- Version history ----------------------------------------------------
// v1.0.11: The slideshow's background color and its four fit modes
// v1.0.10: The bands stop above what lies over the bottom of the picture: the strip in full screen
// v1.0.9: The fade is measured by the clock, not counted in steps
// v1.0.8: The fade is a third of a second, and the pointer can be told it moved from outside
// v1.0.7: An arrow with nowhere to go is not drawn and there is no band there; the fade is a third of a second
// v1.0.6: Full screen: the picture on black, the pointer that hides, and the double-click
// v1.0.5: The picture as the person sees it, for the clipboard, and the empty line read back
// v1.0.4: Reset goes to the fitting scale where the setting carries the zoom
// v1.0.3: Zoom, panning and turning the picture a quarter at a time
// v1.0.2: A double-click in a band never steps; a second click leaves the first to act
// v1.0.1: The left and right edges that step through the folder (7.11)
// v1.0.0: Initial release

class QTimer;

// The picture and the view (chapter 7): what a picture is shown at, zoom,
// panning, turning it a quarter at a time, and the two edges that step
// through the folder (7.11).
// **How far along the fade of 7.11.4.2 is**, from how many milliseconds
// have really passed since it began: 0 at the start, 1 when it is over.
// It is a length of time and not a number of steps, so that the fade takes
// the same time on a fast machine and a slow one.
//
// Here as a thing of its own, with no state behind it, so that what the
// drawing uses is what a test can ask.
qreal howFarAlongAFadeIs(qint64 millisecondsSoFar);

// How long that is.
int howLongAFadeTakes();

class ImageView : public QWidget
{
    Q_OBJECT

public:
    explicit ImageView(QWidget *parent = nullptr);

    // A new picture. It opens at what the setting of 7.1 says, and pan and
    // any turn are never carried over from the one before (7.8).
    void showImage(const QImage &image);
    void clear();

    // The one line in the middle of an empty window (5.5).
    void setLineWhenEmpty(const QString &line);
    QString lineWhenEmpty() const;

    // What a picture opens at (7.1), and the percentage for the choice that
    // asks for one. Remembered in the settings (13.3).
    void setHowPicturesOpen(HowAPictureOpens how, int theirPercentage);

    // The zoom, where 1.0 is one pixel of the picture on one real pixel of
    // the screen (7.2.1), and the whole percentage the status bar shows
    // (6.3.4).
    double zoom() const;
    int zoomAsAPercentage() const;

    // The scale at which the picture just fits (7.1.1.3).
    double fittingScale() const;

    // Zoom in and out: the first press of a key is a step of 1.5 and every
    // repeat of a held key a smaller one (7.3.1, 7.3.2).
    void zoomIn(bool aSmallerStep = false);
    void zoomOut(bool aSmallerStep = false);

    void actualSize();  // Ctrl+1: 100% (7.1.1)
    void fitToWindow(); // Ctrl+2: enlarging a small picture (7.1.1.2)
    void reset();       // Ctrl+0: what 7.1 says, and no turn (7.1.1.1)

    // Turning what is on the screen, a quarter at a time (7.10). It changes
    // no file at all.
    void turnRight();
    void turnLeft();
    int quarterTurns() const;

    // Ctrl with an arrow key pans by a tenth of the window (7.4.2).
    void panLeft();
    void panRight();
    void panUp();
    void panDown();

    bool canBePanned() const;
    QPointF panNow() const;

    // The size of the picture being shown, or nothing where there is none.
    QSize pictureSize() const;

    // The picture as it stands on the screen: the right way up, turned as
    // the person turned it, at its own size and not as it is zoomed
    // (6.5.9.3). Nothing where there is no picture.
    QImage pictureAsTheySeeIt() const;

    // All of this is turned off in one place (13.3, 7.11.9); then the edges
    // are ordinary picture.
    void setEdgesStep(bool on);
    bool edgesStep() const;

    // Whether the wheel zooms, or goes to the next and previous picture
    // (13.3). Ctrl+wheel does whichever the wheel is not doing.
    void setTheWheelZooms(bool it);
    bool theWheelZooms() const;

    // Whether there is anywhere to go. A band with nowhere to go is faded
    // and does nothing, and a click on it says why (7.11.4).
    void setWhereOneCanGo(bool back, bool forward);

    // Where it believes one can go, which is what decides whether an arrow
    // is drawn at all and whether that part of the picture is a band.
    // **The pointer has moved**, told from outside: a widget of the
    // window's standing over this one — the mark of 12.11.2 — takes the
    // movement that happens over it, and without this the pointer would
    // hide itself under the person's hand and not come back (10.4).
    void thePointerMoved();

    bool oneCanGoBack() const { return m_canGoBack; }
    bool oneCanGoForward() const { return m_canGoForward; }

    // A click that is waiting out the double-click time is dropped: the
    // picture changed, a key was pressed, the window was resized, a dialog
    // opened (7.11.6.1).
    void dropAWaitingClick();

    // Where the bands lie now, for the tests.
    EdgeBands bandsNow() const;

    // **What lies over the bottom of the picture** in full screen: the strip
    // (9.10.2.2). The bands stop above it (7.11.3.2), so a click on the
    // strip is never a step and the round button stands in the middle of
    // what is left.
    void setRoomTakenAtTheBottom(int pixels);

    // Full screen (chapter 10): the picture stands on black (10.2), and the
    // mouse pointer hides itself after two seconds without movement and
    // comes back at the first movement (10.4). The round button of 7.11.1
    // goes with the pointer and comes back with it.
    void setFullScreen(bool on);
    bool fullScreenNow() const;

    // **The slideshow's own way of filling the screen** (10.7.9): while it is
    // set, the picture stands as the fit mode says, on its background color,
    // until the person zooms, pans or turns it by hand; Reset and the next
    // picture put it back to the fit.
    void setTheSlideFit(const SlideFit &fit);
    void clearTheSlideFit();
    bool theSlideFitHolds() const;
    QRectF whereThePictureStandsNow() const;
    bool thePointerIsHidden() const;

    // The point of the picture under a point of this widget, in the pixels
    // of the picture as the view was given it: the zoom, the pan and the
    // quarter turns the person made are all undone (12.4.1.1). **The EXIF
    // orientation is not**, because the reader has already shown the
    // picture the right way up (4.7) and the view never sees the file: the
    // sheet of chapter 12 undoes that last step itself.
    QPointF pointInThePicture(const QPointF &inTheView) const;
    bool pointIsInThePicture(const QPointF &inThePicture) const;

signals:
    // A double-click that no band claimed, with the point it was made at
    // (12.2.1). On an ordinary picture the window answers it by entering or
    // leaving full screen (12.2.2); on a sheet, chapter 12 looks for the
    // thumbnail first.
    void doubleClicked(const QPointF &inThePicture);

    // A click in a live band, or the wheel where it steps instead of
    // zooming (13.3).
    void stepBack();
    void stepForward();

    // A click in a faded band does what the key does: nothing, with the
    // status bar saying why (7.11.4).

    // The zoom has changed, so that the status bar can say it (6.3.4).
    void zoomChanged(int percentage);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    enum class Side
    {
        None,
        Back,
        Forward
    };

    // What the picture is standing at, which is what 7.9 and 7.10.4 need to
    // know when the room or the turn changes.
    enum class StandingAt
    {
        TheFittingScale,
        TheFillingScale,
        AZoomOfItsOwn
    };

    QSize pictureAsTurned() const;
    QSize roomInRealPixels() const;
    void putItAtWhatTheSettingSays(bool carryTheLastZoom = true);
    void afterTurning();
    void setZoom(double zoom, StandingAt standing, const QPointF &aboutThisPoint = QPointF());
    void aStep(bool inwards, bool aSmallerStep, const QPointF &aboutThisPoint);
    void holdThePanInside();
    void panBy(double across, double down);

    Side sideAt(const QPoint &where) const;
    void aimAt(Side side);
    void stepFade();
    void actOnTheWaitingClick();
    void drawBandButton(class QPainter &painter, const QRect &band, bool back, qreal howVisible);

    QImage m_image;
    QString m_lineWhenEmpty;

    HowAPictureOpens m_howPicturesOpen = HowAPictureOpens::FitNeverEnlarging;
    int m_theirPercentage = 100;
    double m_zoom = 1.0;
    double m_theLastZoom = 0.0;
    QPointF m_pan;
    int m_quarterTurns = 0;
    StandingAt m_standingAt = StandingAt::TheFittingScale;

    bool m_edgesStep = true;
    int m_roomTakenAtTheBottom = 0;
    bool m_theWheelZooms = true;
    bool m_canGoBack = false;
    bool m_canGoForward = false;
    double m_wheelSoFar = 0.0;

    Side m_pointerIn = Side::None;
    qreal m_backVisible = 0.0;
    qreal m_forwardVisible = 0.0;

    // **The fade is measured by the clock** (7.11.4.2): where each button
    // stood when the pointer last entered or left a band, and the moment
    // that happened. How visible they are now follows from how much time
    // has really passed, so the fade takes the same length of time on any
    // machine however long the drawing takes.
    qreal m_fadingFromBack = 0.0;
    qreal m_fadingFromForward = 0.0;
    QElapsedTimer m_fadeBegan;
    QTimer *m_fade = nullptr;

    Side m_pressedIn = Side::None;
    QPoint m_pressedAt;
    QPoint m_draggedFrom;
    bool m_pressMoved = false;
    bool m_panning = false;
    Side m_waitingClick = Side::None;
    QTimer *m_waiting = nullptr;

    // The slideshow's fit: whether it is set, and whether it still holds for
    // the picture on the screen.
    void leaveTheSlideFit();
    bool m_slideFitIsSet = false;
    bool m_slideFitHolds = false;
    SlideFit m_slideFit;

    // Full screen, and the pointer that hides itself there (10.2, 10.4).
    bool m_fullScreen = false;
    bool m_pointerHidden = false;
    QTimer *m_pointerStill = nullptr;
};
