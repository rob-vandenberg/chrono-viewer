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

#include "view_scale.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_view_scale.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class TestViewScale : public QObject
{
    Q_OBJECT

private slots:
    void the_fitting_scale_shrinks_a_large_picture_and_leaves_a_small_one_alone();
    void fit_to_window_enlarges_a_small_picture();
    void the_five_things_a_picture_can_open_at();
    void keeping_the_last_zoom_falls_back_to_the_fit_where_there_was_none();
    void the_zoom_goes_no_further_than_one_percent_and_sixteen_hundred();
    void a_step_multiplies_by_one_and_a_half();
    void a_held_key_takes_smaller_steps();
    void passing_a_hundred_percent_snaps_to_it_once();
    void passing_the_fitting_scale_on_the_way_out_snaps_to_it();
    void where_the_two_snaps_meet_there_is_only_one();
    void the_fitting_scale_does_not_catch_on_the_way_in();
    void the_words_the_settings_keep_the_choices_under();
};

void TestViewScale::the_fitting_scale_shrinks_a_large_picture_and_leaves_a_small_one_alone()
{
    // Shrunk if it is larger, its own size if it is smaller (7.1.1.3).
    QCOMPARE(theFittingScale(QSize(2000, 1000), QSize(1000, 1000)), 0.5);
    QCOMPARE(theFittingScale(QSize(100, 100), QSize(1000, 1000)), 1.0);

    // The side that runs out first decides.
    QCOMPARE(theFittingScale(QSize(1000, 4000), QSize(1000, 1000)), 0.25);
}

void TestViewScale::fit_to_window_enlarges_a_small_picture()
{
    // Fit to window as a command of its own makes the picture as large as
    // the window allows (7.1.1.2).
    QCOMPARE(theFillingScale(QSize(100, 100), QSize(1000, 1000)), 10.0);
    QCOMPARE(theFillingScale(QSize(2000, 1000), QSize(1000, 1000)), 0.5);
}

void TestViewScale::the_five_things_a_picture_can_open_at()
{
    const QSize large(2000, 1000);
    const QSize small(100, 100);
    const QSize room(1000, 1000);

    // Fit to window, never enlarging: what a machine that has never run this
    // program starts with (7.1.0.1, 19.2).
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::FitNeverEnlarging, 0, large, room), 0.5);
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::FitNeverEnlarging, 0, small, room), 1.0);

    // Fit to window: a small picture enlarged to fill it (7.1.0.2).
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::Fit, 0, small, room), 10.0);

    // Actual size, whatever that means for the window (7.1.0.3).
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::ActualSize, 0, large, room), 1.0);

    // A percentage of your own (7.1.0.4).
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::APercentage, 300, large, room), 3.0);
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::APercentage, 25, large, room), 0.25);

    // Keep what the last picture was at, so two pictures can be compared at
    // the same magnification (7.1.0.5).
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::KeepTheLastZoom, 0, large, room, 2.5), 2.5);
}

void TestViewScale::keeping_the_last_zoom_falls_back_to_the_fit_where_there_was_none()
{
    // The first picture of a session, and one opened after a picture that
    // could not be read, have nothing to carry (7.1.0.5, 7.1.1.4).
    const QSize large(2000, 1000);
    const QSize room(1000, 1000);
    QCOMPARE(scaleAPictureOpensAt(HowAPictureOpens::KeepTheLastZoom, 0, large, room, 0.0), 0.5);
}

void TestViewScale::the_zoom_goes_no_further_than_one_percent_and_sixteen_hundred()
{
    // Zoom runs from 1% to 1600%; beyond either end nothing happens (7.2).
    QCOMPARE(zoomHeldToItsLimits(50.0), kLargestZoom);
    QCOMPARE(zoomHeldToItsLimits(0.0001), kSmallestZoom);
    QCOMPARE(zoomHeldToItsLimits(1.0), 1.0);

    // A step at either end goes no further.
    QCOMPARE(zoomAStepFrom(kLargestZoom, true, kAStep, 0.5), kLargestZoom);
    QCOMPARE(zoomAStepFrom(kSmallestZoom, false, kAStep, 0.0), kSmallestZoom);
}

void TestViewScale::a_step_multiplies_by_one_and_a_half()
{
    // Zoom in multiplies by 1.5, zoom out divides by it (7.3.1). Nothing is
    // snapped to here: 2.0 to 3.0 passes neither 100% nor the fit.
    QCOMPARE(zoomAStepFrom(2.0, true, kAStep, 0.5), 3.0);
    QCOMPARE(zoomAStepFrom(3.0, false, kAStep, 0.5), 2.0);
}

void TestViewScale::a_held_key_takes_smaller_steps()
{
    // The first press is a step of 1.5; while the key stays down every
    // repeat is a smaller step, so that holding it zooms smoothly instead of
    // jumping (7.3.2), and one notch of the wheel is the same (7.3.3.1).
    QCOMPARE(zoomAStepFrom(2.0, true, kASmallerStep, 0.5), 2.2);
    QVERIFY(kASmallerStep < kAStep);
}

void TestViewScale::passing_a_hundred_percent_snaps_to_it_once()
{
    // Passing 100% on the way in or out snaps to exactly 100% once, so that
    // actual size is easy to land on (7.3.4).
    QCOMPARE(zoomAStepFrom(0.8, true, kAStep, 0.2), 1.0);
    QCOMPARE(zoomAStepFrom(1.2, false, kAStep, 0.2), 1.0);

    // And once it is there, the next step goes past it.
    QCOMPARE(zoomAStepFrom(1.0, true, kAStep, 0.2), 1.5);
}

void TestViewScale::passing_the_fitting_scale_on_the_way_out_snaps_to_it()
{
    // Passing the fit-to-window scale on the way out snaps to it once
    // (7.3.5).
    const double theFit = 0.4;
    QCOMPARE(zoomAStepFrom(0.5, false, kAStep, theFit), theFit);

    // And once it is there, the next step goes past it.
    QCOMPARE(zoomAStepFrom(theFit, false, kAStep, theFit), theFit / kAStep);
}

void TestViewScale::where_the_two_snaps_meet_there_is_only_one()
{
    // Every picture smaller than the window has its fitting scale at 100%,
    // and then it is one snap and one stop, never two (7.3.6).
    const double theFit = 1.0;

    QCOMPARE(zoomAStepFrom(1.2, false, kAStep, theFit), 1.0);
    // The step after it goes past, rather than stopping at the same scale a
    // second time.
    QCOMPARE(zoomAStepFrom(1.0, false, kAStep, theFit), 1.0 / kAStep);
}

void TestViewScale::the_fitting_scale_does_not_catch_on_the_way_in()
{
    // Only on the way out (7.3.5): zooming in from below the fit goes
    // straight past it.
    const double theFit = 0.5;
    QCOMPARE(zoomAStepFrom(0.4, true, kAStep, theFit), 0.6);
}

void TestViewScale::the_words_the_settings_keep_the_choices_under()
{
    for (const HowAPictureOpens how : {HowAPictureOpens::FitNeverEnlarging,
                                       HowAPictureOpens::Fit,
                                       HowAPictureOpens::ActualSize,
                                       HowAPictureOpens::APercentage,
                                       HowAPictureOpens::KeepTheLastZoom}) {
        QCOMPARE(howAPictureOpensFromName(nameOfHowAPictureOpens(how)), how);
    }

    // Anything else falls back, so a damaged or newer settings file never
    // leaves the view with no answer at all (13.8).
    QCOMPARE(howAPictureOpensFromName(QStringLiteral("by moonlight")),
             HowAPictureOpens::FitNeverEnlarging);
}

QTEST_APPLESS_MAIN(TestViewScale)

#include "test_view_scale.moc"
