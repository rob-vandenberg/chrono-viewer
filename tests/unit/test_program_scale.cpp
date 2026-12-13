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

#include "program_scale.h"
#include "scaled_sizes.h"
#include "scaled_style.h"

#include <QApplication>
#include <QLabel>
#include <QStyleFactory>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_program_scale.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The scale copied from Chrono IP Scanner: 50% to 200% in steps of 5%, and every window follows it
// v1.0.0: Initial release

using namespace chrono_viewer;

class TestProgramScale : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void it_runs_from_fifty_to_two_hundred_in_steps_of_five();
    void a_size_at_full_scale_follows_the_scale();
    void it_takes_effect_at_once_on_a_window_that_already_exists();
    void a_window_keeps_its_size_as_at_a_hundred();
    void cleanup();
};

void TestProgramScale::initTestCase()
{
    QApplication::setStyle(new ScaledStyle(QStyleFactory::create(QStringLiteral("Fusion"))));
}

void TestProgramScale::cleanup()
{
    setProgramScale(100);
}

void TestProgramScale::it_runs_from_fifty_to_two_hundred_in_steps_of_five()
{
    // application-requirements.md 10.2 items 2 and 4.
    QCOMPARE(smallestProgramScale, 50);
    QCOMPARE(largestProgramScale, 200);
    QCOMPARE(programScaleStep, 5);
    QCOMPARE(validProgramScale(10), 50);
    QCOMPARE(validProgramScale(400), 200);
    QCOMPARE(validProgramScale(102), 100);
    QCOMPARE(validProgramScale(103), 105);
    for (int percent = 50; percent <= 200; percent += 5)
        QCOMPARE(validProgramScale(percent), percent);
}

void TestProgramScale::a_size_at_full_scale_follows_the_scale()
{
    setProgramScale(150);
    QCOMPARE(programScale(), 150);
    QCOMPARE(scaledSize(12), 18);
    setProgramScale(50);
    QCOMPARE(scaledSize(12), 6);
    // Something is never drawn as nothing.
    QCOMPARE(scaledSize(1), 1);
}

void TestProgramScale::it_takes_effect_at_once_on_a_window_that_already_exists()
{
    QLabel standing(QStringLiteral("Open picture…"));
    standing.show();
    const int atAHundred = standing.sizeHint().height();
    QVERIFY(atAHundred > 0);

    // **At once, on every window** (10.1): nothing is restarted or reopened.
    setProgramScale(200);
    QCoreApplication::processEvents();
    QVERIFY2(standing.sizeHint().height() > atAHundred,
             "the words of a window already on the screen did not grow with the scale");
}

void TestProgramScale::a_window_keeps_its_size_as_at_a_hundred()
{
    // A window's size is kept as at 100% and given again at every scale
    // (application-requirements.md 2.3 items 5 and 6).
    QWidget window;
    setScaledWindowSize(&window, QSize(400, 300));
    QCOMPARE(window.size(), QSize(400, 300));
    setProgramScale(150);
    QCOMPARE(window.size(), QSize(600, 450));
    setProgramScale(100);
    QCOMPARE(window.size(), QSize(400, 300));
}

QTEST_MAIN(TestProgramScale)

#include "test_program_scale.moc"
