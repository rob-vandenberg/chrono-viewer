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
#include <QSignalSpy>
#include <QTimer>
#include <QWheelEvent>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_image_view.cpp 1.0.6

// --- Version history ----------------------------------------------------
// v1.0.6: The fade is a length of time and not a number of steps
// v1.0.5: Movement over something standing on the view keeps the pointer
// v1.0.4: A click where there is nowhere to go does nothing at all
// v1.0.3: A double-click in an edge band is handed up too (7.11.6, 19.17)
// v1.0.2: Full screen: the black, the pointer, the button and the double-click
// v1.0.1: Zoom, panning, turning and the wheel
// v1.0.0: Initial release

// The clicks on the left and right edges of the picture (7.11). The events
// are sent by hand, in the order a machine really sends them, because that
// order is the whole of what 7.11.6 is about: a press, a release, and then
// for a double-click a second press that Qt marks as the double-click.
class TestImageView : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void a_click_in_the_right_edge_steps_forward();
    void a_click_in_the_left_edge_steps_back();
    void a_double_click_in_an_edge_never_steps();
    void a_second_click_elsewhere_leaves_the_first_to_act();
    void a_click_where_there_is_nowhere_to_go_does_nothing_at_all();
    void a_click_in_the_middle_does_nothing();
    void a_press_that_moves_is_not_a_click();
    void nothing_steps_when_the_edges_are_turned_off();
    void a_waiting_click_can_be_dropped();

    void a_picture_opens_at_what_the_setting_says();
    void keeping_the_last_zoom_carries_it_to_the_next_picture();
    void a_step_of_the_zoom_and_its_limits();
    void the_zoom_snaps_to_a_hundred_percent_once();
    void actual_size_fit_and_reset();
    void a_picture_smaller_than_the_window_cannot_be_panned();
    void a_larger_picture_pans_and_is_held_inside();
    void turning_a_quarter_at_a_time();
    void a_turned_picture_that_stood_at_a_fit_is_fitted_again();
    void a_turn_and_the_pan_are_never_carried_to_the_next_picture();
    void the_wheel_zooms_or_steps_as_the_setting_says();
    void reset_goes_to_the_fit_where_the_setting_carries_the_zoom();
    void the_window_resized_refits_a_fit_and_re_centres_the_rest();
    void the_point_under_the_pointer_stays_under_the_pointer();
    void a_key_zoom_holds_the_middle_of_the_window_still();
    void turning_while_zoomed_in_keeps_the_zoom_and_re_centres();
    void the_wheel_turned_the_other_way_starts_again();

    // Full screen, and the double-click the window answers (chapter 10,
    // 12.2).
    void a_double_click_no_band_claimed_is_handed_up_with_its_point();
    void the_point_in_the_picture_undoes_the_zoom_the_pan_and_the_turns();
    void full_screen_drops_a_waiting_click();
    void the_fade_is_a_length_of_time_and_not_a_number_of_steps();
    void in_full_screen_the_pointer_hides_and_comes_back();
    void movement_over_something_standing_on_the_view_keeps_the_pointer();
    void in_full_screen_the_picture_stands_on_black();
    void the_button_goes_with_the_pointer_and_comes_back_with_it();

private:
    void press(const QPoint &where);
    void release(const QPoint &where);
    void doubleClick(const QPoint &where);
    void moveTo(const QPoint &where);
    void wheel(const QPoint &where, int turned, Qt::KeyboardModifiers with);
    QPoint inTheRightEdge() const;
    QPoint inTheLeftEdge() const;
    QPoint inTheMiddle() const;
    void waitOutTheDoubleClickTime();

    ImageView *m_view = nullptr;
};

void TestImageView::init()
{
    m_view = new ImageView;
    m_view->resize(800, 600);
    // Shown, because a widget that was never shown is sent no resize event,
    // and 7.9 is about what happens when the room changes.
    m_view->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_view));
    m_view->setEdgesStep(true);
    m_view->setWhereOneCanGo(true, true);
}

void TestImageView::cleanup()
{
    // A test leaves nothing behind (OR-11).
    delete m_view;
    m_view = nullptr;
}

void TestImageView::press(const QPoint &where)
{
    QMouseEvent event(QEvent::MouseButtonPress,
                      QPointF(where),
                      QPointF(where),
                      Qt::LeftButton,
                      Qt::LeftButton,
                      Qt::NoModifier);
    QCoreApplication::sendEvent(m_view, &event);
}

void TestImageView::release(const QPoint &where)
{
    QMouseEvent event(QEvent::MouseButtonRelease,
                      QPointF(where),
                      QPointF(where),
                      Qt::LeftButton,
                      Qt::NoButton,
                      Qt::NoModifier);
    QCoreApplication::sendEvent(m_view, &event);
}

void TestImageView::doubleClick(const QPoint &where)
{
    QMouseEvent event(QEvent::MouseButtonDblClick,
                      QPointF(where),
                      QPointF(where),
                      Qt::LeftButton,
                      Qt::LeftButton,
                      Qt::NoModifier);
    QCoreApplication::sendEvent(m_view, &event);
}

void TestImageView::moveTo(const QPoint &where)
{
    QMouseEvent event(QEvent::MouseMove,
                      QPointF(where),
                      QPointF(where),
                      Qt::NoButton,
                      Qt::LeftButton,
                      Qt::NoModifier);
    QCoreApplication::sendEvent(m_view, &event);
}

void TestImageView::wheel(const QPoint &where, int turned, Qt::KeyboardModifiers with)
{
    QWheelEvent event(QPointF(where),
                      QPointF(where),
                      QPoint(),
                      QPoint(0, turned),
                      Qt::NoButton,
                      with,
                      Qt::NoScrollPhase,
                      false);
    QCoreApplication::sendEvent(m_view, &event);
}

QPoint TestImageView::inTheRightEdge() const
{
    const EdgeBands bands = edgeBandsFor(m_view->size());
    return bands.right.center();
}

QPoint TestImageView::inTheLeftEdge() const
{
    const EdgeBands bands = edgeBandsFor(m_view->size());
    return bands.left.center();
}

QPoint TestImageView::inTheMiddle() const
{
    return QPoint(m_view->width() / 2, m_view->height() / 2);
}

void TestImageView::waitOutTheDoubleClickTime()
{
    // The click acts on its release once the machine's own double-click time
    // has passed with no second click (7.11.6). Waiting longer than that can
    // only make a missing step show up, never a wrong one.
    QTest::qWait(QApplication::doubleClickInterval() + 250);
}

void TestImageView::a_click_in_the_right_edge_steps_forward()
{
    QSignalSpy forward(m_view, &ImageView::stepForward);
    QSignalSpy back(m_view, &ImageView::stepBack);

    const QPoint where = inTheRightEdge();
    press(where);
    release(where);

    // It has not stepped yet: it is waiting out the double-click time.
    QCOMPARE(forward.count(), 0);

    QTRY_COMPARE(forward.count(), 1);
    QCOMPARE(back.count(), 0);
}

void TestImageView::a_click_in_the_left_edge_steps_back()
{
    QSignalSpy forward(m_view, &ImageView::stepForward);
    QSignalSpy back(m_view, &ImageView::stepBack);

    const QPoint where = inTheLeftEdge();
    press(where);
    release(where);

    QTRY_COMPARE(back.count(), 1);
    QCOMPARE(forward.count(), 0);
}

void TestImageView::a_double_click_in_an_edge_never_steps()
{
    QSignalSpy forward(m_view, &ImageView::stepForward);
    QSignalSpy back(m_view, &ImageView::stepBack);

    // What a machine really sends for a double-click: press, release, then a
    // second press marked as the double-click, then its release.
    const QPoint where = inTheRightEdge();
    press(where);
    release(where);
    doubleClick(where);
    release(where);

    waitOutTheDoubleClickTime();

    // A double-click near the edge of a sheet starts the video and must not
    // also move the folder (7.11.6, 19.17).
    QCOMPARE(forward.count(), 0);
    QCOMPARE(back.count(), 0);
}

void TestImageView::a_second_click_elsewhere_leaves_the_first_to_act()
{
    QSignalSpy forward(m_view, &ImageView::stepForward);
    QSignalSpy back(m_view, &ImageView::stepBack);

    // A second click the machine does not call a double-click — this one is
    // in the other band, far away — leaves the first to act as it was going
    // to, and is then itself an ordinary click (7.11.6.2).
    const QPoint first = inTheRightEdge();
    press(first);
    release(first);

    const QPoint second = inTheLeftEdge();
    press(second);
    release(second);

    QCOMPARE(forward.count(), 1); // the first acted when the second arrived
    QTRY_COMPARE(back.count(), 1);
}

void TestImageView::a_click_where_there_is_nowhere_to_go_does_nothing_at_all()
{
    m_view->setWhereOneCanGo(false, true); // at the first picture

    QSignalSpy back(m_view, &ImageView::stepBack);
    QSignalSpy forward(m_view, &ImageView::stepForward);
    QSignalSpy doubleClicked(m_view, &ImageView::doubleClicked);

    const QPoint where = inTheLeftEdge();
    press(where);
    release(where);

    waitOutTheDoubleClickTime();

    // **There is no band on that side at all**: the arrow is not drawn and
    // the click does what a click anywhere else on a picture does, which is
    // nothing. Nothing is said either, because nothing was refused.
    QCOMPARE(back.count(), 0);
    QCOMPARE(forward.count(), 0);
    QCOMPARE(doubleClicked.count(), 0);
}

void TestImageView::a_click_in_the_middle_does_nothing()
{
    QSignalSpy forward(m_view, &ImageView::stepForward);
    QSignalSpy back(m_view, &ImageView::stepBack);

    const QPoint where = inTheMiddle();
    press(where);
    release(where);

    waitOutTheDoubleClickTime();

    QCOMPARE(forward.count(), 0);
    QCOMPARE(back.count(), 0);
}

void TestImageView::a_press_that_moves_is_not_a_click()
{
    QSignalSpy forward(m_view, &ImageView::stepForward);

    // A press that moves further than the machine's own figure for the start
    // of a drag is never a step (7.11.5).
    const QPoint where = inTheRightEdge();
    press(where);
    moveTo(where + QPoint(QApplication::startDragDistance() + 20, 0));
    release(where + QPoint(QApplication::startDragDistance() + 20, 0));

    waitOutTheDoubleClickTime();

    QCOMPARE(forward.count(), 0);
}

void TestImageView::nothing_steps_when_the_edges_are_turned_off()
{
    // All of this is turned off in one place, and then the edges are
    // ordinary picture (7.11.9, 13.3).
    m_view->setEdgesStep(false);
    QVERIFY(!m_view->bandsNow().areThere());

    QSignalSpy forward(m_view, &ImageView::stepForward);
    const QPoint where = QPoint(m_view->width() - 20, m_view->height() / 2);
    press(where);
    release(where);

    waitOutTheDoubleClickTime();

    QCOMPARE(forward.count(), 0);
}

void TestImageView::a_waiting_click_can_be_dropped()
{
    QSignalSpy forward(m_view, &ImageView::stepForward);

    const QPoint where = inTheRightEdge();
    press(where);
    release(where);

    // The picture changed, a key was pressed, a dialog opened (7.11.6.1).
    m_view->dropAWaitingClick();

    waitOutTheDoubleClickTime();

    QCOMPARE(forward.count(), 0);
}

namespace {

QImage aPictureOf(int across, int down)
{
    QImage made(across, down, QImage::Format_RGB32);
    made.fill(Qt::darkGreen);
    return made;
}

} // namespace

void TestImageView::a_picture_opens_at_what_the_setting_says()
{
    // The room is 800 by 600, so a 1600 by 1200 picture fits at a half.
    m_view->setHowPicturesOpen(HowAPictureOpens::FitNeverEnlarging, 100);
    m_view->showImage(aPictureOf(1600, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 50);

    // A smaller picture is left at its own size by that choice (7.1.0.1).
    m_view->showImage(aPictureOf(80, 60));
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    // Fit to window enlarges it instead (7.1.0.2).
    m_view->setHowPicturesOpen(HowAPictureOpens::Fit, 100);
    m_view->showImage(aPictureOf(80, 60));
    QCOMPARE(m_view->zoomAsAPercentage(), 1000);

    // Actual size, whatever the window (7.1.0.3).
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(1600, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    // A percentage of your own (7.1.0.4).
    m_view->setHowPicturesOpen(HowAPictureOpens::APercentage, 300);
    m_view->showImage(aPictureOf(1600, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 300);
}

void TestImageView::keeping_the_last_zoom_carries_it_to_the_next_picture()
{
    // The zoom and nothing else carries from one picture to the next, so
    // that two pictures can be compared at the same magnification (7.1.0.5).
    m_view->setHowPicturesOpen(HowAPictureOpens::KeepTheLastZoom, 100);

    // The first picture of a session has nothing to carry, so it opens at
    // the fitting scale (7.1.1.4).
    m_view->showImage(aPictureOf(1600, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 50);

    m_view->actualSize();
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    m_view->showImage(aPictureOf(400, 300));
    QCOMPARE(m_view->zoomAsAPercentage(), 100);
}

void TestImageView::a_step_of_the_zoom_and_its_limits()
{
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(400, 300));

    // Zoom in multiplies by 1.5 (7.3.1).
    m_view->zoomIn();
    QCOMPARE(m_view->zoomAsAPercentage(), 150);
    m_view->zoomOut();
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    // A held key takes smaller steps (7.3.2).
    m_view->zoomIn(true);
    QCOMPARE(m_view->zoomAsAPercentage(), 110);

    // Beyond either end nothing happens (7.2).
    for (int i = 0; i < 40; ++i)
        m_view->zoomIn();
    QCOMPARE(m_view->zoomAsAPercentage(), 1600);
    for (int i = 0; i < 80; ++i)
        m_view->zoomOut();
    QCOMPARE(m_view->zoomAsAPercentage(), 1);
}

void TestImageView::the_zoom_snaps_to_a_hundred_percent_once()
{
    // Passing 100% on the way in snaps to exactly 100% once, so that actual
    // size is easy to land on (7.3.4).
    m_view->setHowPicturesOpen(HowAPictureOpens::APercentage, 80);
    m_view->showImage(aPictureOf(400, 300));
    QCOMPARE(m_view->zoomAsAPercentage(), 80);

    m_view->zoomIn();
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    // And the next step goes past it.
    m_view->zoomIn();
    QCOMPARE(m_view->zoomAsAPercentage(), 150);
}

void TestImageView::actual_size_fit_and_reset()
{
    m_view->setHowPicturesOpen(HowAPictureOpens::FitNeverEnlarging, 100);
    m_view->showImage(aPictureOf(1600, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 50);

    m_view->actualSize(); // Ctrl+1
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    m_view->fitToWindow(); // Ctrl+2
    QCOMPARE(m_view->zoomAsAPercentage(), 50);

    m_view->zoomIn();
    QCOMPARE(m_view->zoomAsAPercentage(), 75);

    // Reset puts it back to what the setting says a picture opens at
    // (7.1.1.1).
    m_view->reset();
    QCOMPARE(m_view->zoomAsAPercentage(), 50);
}

void TestImageView::a_picture_smaller_than_the_window_cannot_be_panned()
{
    // A picture smaller than the window is always centred and cannot be
    // moved (7.4.3).
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(80, 60));

    QVERIFY(!m_view->canBePanned());
    m_view->panLeft();
    QCOMPARE(m_view->panNow(), QPointF());
}

void TestImageView::a_larger_picture_pans_and_is_held_inside()
{
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(2000, 1500));

    QVERIFY(m_view->canBePanned());
    m_view->panLeft();
    QVERIFY(m_view->panNow().x() > 0);

    // However far it is pushed, the picture's own edges never come inside
    // the window: there is no gap beside a picture that fills the room.
    for (int i = 0; i < 40; ++i)
        m_view->panLeft();
    QCOMPARE(m_view->panNow().x(), (2000 - 800) / 2.0);
}

void TestImageView::turning_a_quarter_at_a_time()
{
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(400, 300));

    QCOMPARE(m_view->quarterTurns(), 0);
    m_view->turnRight();
    QCOMPARE(m_view->quarterTurns(), 1);
    m_view->turnRight();
    m_view->turnRight();
    m_view->turnRight();
    QCOMPARE(m_view->quarterTurns(), 0);

    m_view->turnLeft();
    QCOMPARE(m_view->quarterTurns(), 3);

    // Reset undoes the turn at once (7.10.3).
    m_view->reset();
    QCOMPARE(m_view->quarterTurns(), 0);
}

void TestImageView::a_turned_picture_that_stood_at_a_fit_is_fitted_again()
{
    // A tall picture turned sideways must not hang off the window (7.10.4).
    // The room is 800 by 600: a 300 by 1200 picture fits at a half, and
    // turned on its side (1200 by 300) it fits at two thirds.
    m_view->setHowPicturesOpen(HowAPictureOpens::FitNeverEnlarging, 100);
    m_view->showImage(aPictureOf(300, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 50);

    m_view->turnRight();
    QCOMPARE(m_view->zoomAsAPercentage(), 67);

    // One standing at a zoom of its own keeps it: a person looking closely
    // does not want the magnification changed under them (7.10.4).
    m_view->actualSize();
    QCOMPARE(m_view->zoomAsAPercentage(), 100);
    m_view->turnRight();
    QCOMPARE(m_view->zoomAsAPercentage(), 100);
}

void TestImageView::a_turn_and_the_pan_are_never_carried_to_the_next_picture()
{
    // Pan is never carried over from one picture to the next, and neither is
    // a turn: every picture starts unturned and centred (7.8).
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(2000, 1500));
    m_view->panLeft();
    m_view->turnRight();
    QVERIFY(m_view->quarterTurns() != 0);

    m_view->showImage(aPictureOf(2000, 1500));
    QCOMPARE(m_view->quarterTurns(), 0);
    QCOMPARE(m_view->panNow(), QPointF());
}

void TestImageView::the_wheel_zooms_or_steps_as_the_setting_says()
{
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(400, 300));

    QSignalSpy forward(m_view, &ImageView::stepForward);
    QSignalSpy back(m_view, &ImageView::stepBack);

    // The wheel zooms, one notch a smaller step (7.3.3, 7.3.3.1).
    m_view->setTheWheelZooms(true);
    wheel(inTheMiddle(), 120, Qt::NoModifier);
    QCOMPARE(m_view->zoomAsAPercentage(), 110);
    QCOMPARE(forward.count(), 0);

    // Ctrl+wheel then does the other thing: the next and previous picture.
    wheel(inTheMiddle(), -120, Qt::ControlModifier);
    QCOMPARE(forward.count(), 1);
    QCOMPARE(m_view->zoomAsAPercentage(), 110);

    // Set the other way round, the plain wheel steps (13.3, 19.5).
    m_view->setTheWheelZooms(false);
    wheel(inTheMiddle(), 120, Qt::NoModifier);
    QCOMPARE(back.count(), 1);

    // And a touchpad's part-notches are added up until a notch has come in
    // (7.3.3.1).
    m_view->setTheWheelZooms(true);
    const int was = m_view->zoomAsAPercentage();
    wheel(inTheMiddle(), 40, Qt::NoModifier);
    wheel(inTheMiddle(), 40, Qt::NoModifier);
    QCOMPARE(m_view->zoomAsAPercentage(), was);
    wheel(inTheMiddle(), 40, Qt::NoModifier);
    QVERIFY(m_view->zoomAsAPercentage() > was);
}

void TestImageView::reset_goes_to_the_fit_where_the_setting_carries_the_zoom()
{
    // With "keep what the last picture was at", Reset goes to the fitting
    // scale, because there is nothing else it could sensibly mean (7.1.1.4).
    m_view->setHowPicturesOpen(HowAPictureOpens::KeepTheLastZoom, 100);
    m_view->showImage(aPictureOf(1600, 1200));
    m_view->actualSize();
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    // The next picture carries that zoom, which is what the setting is for.
    m_view->showImage(aPictureOf(1600, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 100);

    // But Reset does not: it goes to the fit.
    m_view->reset();
    QCOMPARE(m_view->zoomAsAPercentage(), 50);

    // And it is standing at that fit, so the window changing refits it
    // (7.9) rather than keeping 50% of a window that is no longer there.
    m_view->resize(400, 300);
    QCOMPARE(m_view->zoomAsAPercentage(), 25);
}

void TestImageView::the_window_resized_refits_a_fit_and_re_centres_the_rest()
{
    // A picture that stood at a fit is fitted again for the new size (7.9).
    m_view->setHowPicturesOpen(HowAPictureOpens::FitNeverEnlarging, 100);
    m_view->showImage(aPictureOf(1600, 1200));
    QCOMPARE(m_view->zoomAsAPercentage(), 50);

    m_view->resize(400, 300);
    QCOMPARE(m_view->zoomAsAPercentage(), 25);

    // One at a zoom of its own keeps that zoom and is re-centred (7.9).
    m_view->resize(800, 600);
    m_view->actualSize();
    m_view->panLeft();
    QVERIFY(m_view->panNow().x() > 0);

    m_view->resize(700, 500);
    QCOMPARE(m_view->zoomAsAPercentage(), 100);
    QCOMPARE(m_view->panNow(), QPointF());
}

void TestImageView::the_point_under_the_pointer_stays_under_the_pointer()
{
    // The wheel zooms around the mouse pointer: the point of the picture
    // under the pointer stays under the pointer (7.3.3).
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(4000, 3000));

    const QPoint pointer(600, 200);

    // Where that point of the picture is, measured from the middle of the
    // room, before and after the zoom: it must be the same point of the
    // picture, so its distance from the middle grows with the zoom.
    const auto thePointOfThePicture = [this](const QPoint &where) {
        const QPointF fromTheMiddle = QPointF(where)
                                      - QPointF(m_view->width() / 2.0, m_view->height() / 2.0);
        return (fromTheMiddle - m_view->panNow()) / m_view->zoom();
    };

    const QPointF was = thePointOfThePicture(pointer);
    wheel(pointer, 120, Qt::NoModifier);
    QVERIFY(m_view->zoomAsAPercentage() > 100);
    const QPointF now = thePointOfThePicture(pointer);

    QVERIFY(qAbs(was.x() - now.x()) < 1.0);
    QVERIFY(qAbs(was.y() - now.y()) < 1.0);
}

void TestImageView::a_key_zoom_holds_the_middle_of_the_window_still()
{
    // The wheel zooms around the pointer (7.3.3); a key has no pointer to
    // zoom around, so it holds the middle of the window, and what the person
    // is looking at stays where it is.
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(4000, 3000));
    m_view->panLeft();
    m_view->panUp();
    QVERIFY(m_view->panNow().x() > 0);

    const auto thePointOfThePicture = [this](const QPoint &where) {
        const QPointF fromTheMiddle = QPointF(where)
                                      - QPointF(m_view->width() / 2.0, m_view->height() / 2.0);
        return (fromTheMiddle - m_view->panNow()) / m_view->zoom();
    };

    const QPointF was = thePointOfThePicture(inTheMiddle());
    m_view->zoomIn();
    QVERIFY(m_view->zoomAsAPercentage() > 100);
    const QPointF now = thePointOfThePicture(inTheMiddle());

    QVERIFY(qAbs(was.x() - now.x()) < 1.0);
    QVERIFY(qAbs(was.y() - now.y()) < 1.0);
}

void TestImageView::turning_while_zoomed_in_keeps_the_zoom_and_re_centres()
{
    // A picture standing at a zoom of its own keeps that zoom when it is
    // turned, and is re-centred: a person looking closely at something does
    // not want the magnification changed under them (7.10.4).
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(2000, 1500));
    m_view->panLeft();
    QVERIFY(m_view->panNow().x() > 0);

    m_view->turnRight();

    QCOMPARE(m_view->zoomAsAPercentage(), 100);
    QCOMPARE(m_view->panNow(), QPointF());
    QCOMPARE(m_view->quarterTurns(), 1);
}

void TestImageView::the_wheel_turned_the_other_way_starts_again()
{
    // Part-notches are added up until a notch's worth has come in (7.3.3.1),
    // and turning the wheel the other way starts that again rather than
    // cancelling out against what came before.
    m_view->setHowPicturesOpen(HowAPictureOpens::ActualSize, 100);
    m_view->showImage(aPictureOf(400, 300));

    wheel(inTheMiddle(), 80, Qt::NoModifier);
    QCOMPARE(m_view->zoomAsAPercentage(), 100); // not a whole notch yet

    wheel(inTheMiddle(), -80, Qt::NoModifier);
    QCOMPARE(m_view->zoomAsAPercentage(), 100); // the other way: start again

    wheel(inTheMiddle(), -80, Qt::NoModifier);
    QVERIFY(m_view->zoomAsAPercentage() < 100); // now a notch has come in
}

void TestImageView::a_double_click_no_band_claimed_is_handed_up_with_its_point()
{
    // A double-click in the middle belongs to no band, so it is handed up
    // with the point it was made at (12.2). A double-click in a band is
    // not: that is `a_double_click_in_an_edge_never_steps`.
    m_view->showImage(aPictureOf(400, 300));
    m_view->actualSize();

    QSignalSpy doubleClicks(m_view, &ImageView::doubleClicked);

    const QPoint middle = inTheMiddle();
    press(middle);
    release(middle);
    doubleClick(middle);

    QCOMPARE(doubleClicks.count(), 1);
    const QPointF where = doubleClicks.at(0).at(0).toPointF();

    // The middle of the window is the middle of the picture, at 100% with
    // no pan and no turn.
    QCOMPARE(qRound(where.x()), 200);
    QCOMPARE(qRound(where.y()), 150);
    QVERIFY(m_view->pointIsInThePicture(where));

    // **And a double-click in a band is handed up too.** That is the whole
    // reason a click in a band waits out the double-click time: 7.11.6 and
    // 19.17 say it is what lets a double-click near the edge of a sheet
    // still start the video. What the band swallows is the *step*, never the
    // double-click.
    doubleClicks.clear();
    const QPoint edge = inTheRightEdge();
    press(edge);
    release(edge);
    doubleClick(edge);
    // Whether that point is on the picture at all is another question and
    // the window's: a band can lie beyond the picture's own edge, and a
    // point outside the picture is no thumbnail and falls through to the
    // full-screen toggle (12.4.3).
    QCOMPARE(doubleClicks.count(), 1);
}

void TestImageView::the_point_in_the_picture_undoes_the_zoom_the_pan_and_the_turns()
{
    // The point is given in the picture's own pixels, whatever the zoom,
    // the pan and the turning are (12.4.1): zoom, pan, full screen and the
    // turning make no difference to which thumbnail is hit, and the hit
    // test of chapter 12 rests on exactly this.
    m_view->showImage(aPictureOf(400, 300));
    m_view->actualSize();

    const QPoint middle = inTheMiddle();

    // At 100%, a point 50 right and 30 down of the middle is 50 and 30 from
    // the middle of the picture.
    QPointF where = m_view->pointInThePicture(middle + QPoint(50, 30));
    QCOMPARE(qRound(where.x()), 250);
    QCOMPARE(qRound(where.y()), 180);

    // Zoomed in, the same point of the window is nearer the middle of the
    // picture.
    m_view->zoomIn(false); // a step of 1.5
    where = m_view->pointInThePicture(middle + QPoint(75, 45));
    QCOMPARE(qRound(where.x()), 250);
    QCOMPARE(qRound(where.y()), 180);

    // Panned, the point moves with the picture and not with the window. A
    // picture smaller than the window cannot be panned at all (7.4.3), so
    // this part needs a larger one.
    m_view->showImage(aPictureOf(1600, 1200));
    m_view->actualSize();
    QVERIFY(m_view->canBePanned());
    const QPointF before = m_view->pointInThePicture(middle);
    m_view->panRight();
    const QPointF after = m_view->pointInThePicture(middle);
    QVERIFY(!qFuzzyCompare(before.x() + 1.0, after.x() + 1.0));

    m_view->showImage(aPictureOf(400, 300));

    // A quarter turn to the right, and the point is undone through it: the
    // top left of the window is then the bottom left pixel of the picture.
    m_view->reset();
    m_view->actualSize();
    m_view->turnRight();
    where = m_view->pointInThePicture(middle + QPoint(0, -50));
    QCOMPARE(qRound(where.x()), 150);
    QCOMPARE(qRound(where.y()), 150);

    // A point outside the picture is outside it, which is no hit (12.4.3).
    m_view->reset();
    m_view->actualSize();
    QVERIFY(!m_view->pointIsInThePicture(m_view->pointInThePicture(QPointF(0, 0))));
}

void TestImageView::full_screen_drops_a_waiting_click()
{
    // Entering or leaving full screen drops a click that was waiting out
    // the double-click time (7.11.6.1).
    QSignalSpy forward(m_view, &ImageView::stepForward);

    const QPoint where = inTheRightEdge();
    press(where);
    release(where);
    m_view->setFullScreen(true);
    waitOutTheDoubleClickTime();
    QCOMPARE(forward.count(), 0);

    press(where);
    release(where);
    m_view->setFullScreen(false);
    waitOutTheDoubleClickTime();
    QCOMPARE(forward.count(), 0);
}

void TestImageView::movement_over_something_standing_on_the_view_keeps_the_pointer()
{
    // **A widget of the window's standing over this one takes the movement
    // that happens over it** — the mark of 12.11.2 sits in the top right
    // corner of the picture — and the pointer would then hide itself under
    // the person's hand and not come back (10.4). It is told from outside
    // instead.
    m_view->showImage(aPictureOf(400, 300));

    QTimer *still = m_view->findChild<QTimer *>(QStringLiteral("the_pointer_is_still"));
    QVERIFY(still);

    m_view->setFullScreen(true);
    still->stop();
    QMetaObject::invokeMethod(still, "timeout");
    QVERIFY(m_view->thePointerIsHidden());

    m_view->thePointerMoved();
    QVERIFY2(!m_view->thePointerIsHidden(), "the pointer did not come back");
    QVERIFY(m_view->cursor().shape() != Qt::BlankCursor);
    QVERIFY2(still->isActive(), "the two seconds did not begin again");

    // In a window there is nothing to bring back, and nothing is started.
    m_view->setFullScreen(false);
    still->stop();
    m_view->thePointerMoved();
    QVERIFY(!still->isActive());
}

void TestImageView::the_fade_is_a_length_of_time_and_not_a_number_of_steps()
{
    // **A third of a second, measured by the clock** (7.11.4.2). It used
    // to move by a fixed step at every tick of a timer, which makes it a
    // fixed number of steps: on a machine where each step takes longer
    // than the timer asked for — a large picture, a busy screen — the fade
    // dragged on, and the owner saw it do exactly that.
    //
    // The clock is not waited on here (OR-11). The fade is asked how far
    // along it would be at a given moment, which is what the drawing uses.
    QCOMPARE(howLongAFadeTakes(), 333);

    QCOMPARE(howFarAlongAFadeIs(0), 0.0);
    QVERIFY(qAbs(howFarAlongAFadeIs(howLongAFadeTakes() / 2) - 0.5) < 0.01);
    QCOMPARE(howFarAlongAFadeIs(howLongAFadeTakes()), 1.0);

    // However long the machine takes over a step, the fade is over when
    // its time is up and never later.
    QCOMPARE(howFarAlongAFadeIs(5000), 1.0);

    // And a moment that is no moment at all is the beginning of it.
    QCOMPARE(howFarAlongAFadeIs(-1), 0.0);
}

void TestImageView::in_full_screen_the_pointer_hides_and_comes_back()
{
    // **The pointer hides after two seconds without movement and comes
    // back at the first movement** (10.4), and it really is the pointer
    // that goes, not a flag of ours. The two seconds are not waited out —
    // a test that slept for them would depend on timing (OR-11) — so the
    // timer is asked what it is and then made to fire.
    m_view->showImage(aPictureOf(400, 300));

    QTimer *still = m_view->findChild<QTimer *>(QStringLiteral("the_pointer_is_still"));
    QVERIFY(still);
    QVERIFY(still->isSingleShot());
    QCOMPARE(still->interval(), 2000);

    // In a window it never hides, whatever happens: the timer is not even
    // running, and a firing changes nothing.
    QVERIFY(!still->isActive());
    QMetaObject::invokeMethod(still, "timeout");
    QVERIFY(!m_view->thePointerIsHidden());
    QVERIFY(m_view->cursor().shape() != Qt::BlankCursor);

    m_view->setFullScreen(true);
    QVERIFY(m_view->fullScreenNow());
    QVERIFY(still->isActive());
    QVERIFY(!m_view->thePointerIsHidden());

    // Two seconds without movement, and the pointer is gone. Firing the
    // timer by hand leaves the real one armed, so it is stopped here:
    // otherwise "the two seconds begin again" below would read the timer
    // that was never stopped and would pass whatever the program did.
    QMetaObject::invokeMethod(still, "timeout");
    still->stop();
    QVERIFY(m_view->thePointerIsHidden());
    QCOMPARE(m_view->cursor().shape(), Qt::BlankCursor);

    // The first movement brings it back, and the two seconds begin again.
    moveTo(inTheMiddle());
    QVERIFY(!m_view->thePointerIsHidden());
    QVERIFY(m_view->cursor().shape() != Qt::BlankCursor);
    QVERIFY(still->isActive());

    // And leaving full screen gives the pointer back whatever happens: a
    // window with no pointer in it could not be used at all. The timer is
    // deliberately left armed here, so that "it is stopped afterwards"
    // asks something.
    QMetaObject::invokeMethod(still, "timeout");
    QVERIFY(m_view->thePointerIsHidden());
    m_view->setFullScreen(false);
    QVERIFY(!m_view->thePointerIsHidden());
    QCOMPARE(m_view->cursor().shape(), Qt::ArrowCursor);
    QVERIFY(!still->isActive());
}

void TestImageView::in_full_screen_the_picture_stands_on_black()
{
    // Full screen shows the picture on a black background, whatever the
    // theme (10.2), and in a window the area around the picture is the
    // window's own background colour (7.6).
    m_view->showImage(aPictureOf(40, 30));
    m_view->actualSize();

    const QPoint corner(2, 2);
    const QColor inAWindow = m_view->grab().toImage().pixelColor(corner);
    QCOMPARE(inAWindow, m_view->palette().color(QPalette::Window));

    m_view->setFullScreen(true);
    const QColor inFullScreen = m_view->grab().toImage().pixelColor(corner);
    QCOMPARE(inFullScreen, QColor(Qt::black));

    // And the picture itself is still drawn, in the middle of it.
    const QColor middle = m_view->grab().toImage().pixelColor(inTheMiddle());
    QCOMPARE(middle, QColor(Qt::darkGreen));

    m_view->setFullScreen(false);
    QCOMPARE(m_view->grab().toImage().pixelColor(corner),
             m_view->palette().color(QPalette::Window));
}

void TestImageView::the_button_goes_with_the_pointer_and_comes_back_with_it()
{
    // In full screen the pointer hides itself after two seconds, and **the
    // round button of the edge goes with it and comes back with it**
    // (7.11.1, 10.4). What is on the screen is what this asks.
    m_view->showImage(aPictureOf(400, 300));
    m_view->setFullScreen(true);

    const QPoint inTheBand = inTheLeftEdge();

    QTimer *still = m_view->findChild<QTimer *>(QStringLiteral("the_pointer_is_still"));
    QVERIFY(still);

    // The pointer in the edge brings the button up; it fades in, so the
    // event loop is let turn until it is there. The two seconds are
    // stopped while that happens, so that this test never races them: the
    // hiding below is asked for by hand.
    moveTo(inTheBand);
    still->stop();
    QTRY_VERIFY(m_view->grab().toImage().pixelColor(inTheBand) != QColor(Qt::black));

    // Two seconds without movement: the pointer goes, and so does the
    // button, leaving the black of 10.2 behind it.
    QMetaObject::invokeMethod(still, "timeout");
    QVERIFY(m_view->thePointerIsHidden());
    QCOMPARE(m_view->grab().toImage().pixelColor(inTheBand), QColor(Qt::black));

    // And the first movement brings both back.
    moveTo(inTheBand);
    still->stop();
    QVERIFY(!m_view->thePointerIsHidden());
    QTRY_VERIFY(m_view->grab().toImage().pixelColor(inTheBand) != QColor(Qt::black));

    m_view->setFullScreen(false);
}

QTEST_MAIN(TestImageView)

#include "test_image_view.moc"
