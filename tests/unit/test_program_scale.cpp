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

#include <QApplication>
#include <QLabel>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_program_scale.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class TestProgramScale : public QObject
{
    Q_OBJECT

private slots:
    void it_runs_from_fifty_to_four_hundred();
    void a_hundred_percent_is_the_size_the_desktop_itself_uses();
    void putting_the_same_scale_in_use_twice_does_not_scale_twice();
    void it_takes_effect_at_once_on_a_window_that_already_exists();
    void a_scale_beyond_the_ends_is_held_to_them();
};

void TestProgramScale::it_runs_from_fifty_to_four_hundred()
{
    // From 50% to 400%, in steps of 5%, with marks every 25% and a click on
    // the groove going 50% (6.9.1).
    QCOMPARE(kSmallestProgramScale, 50);
    QCOMPARE(kLargestProgramScale, 400);
    QCOMPARE(kProgramScaleStep, 5);
    QCOMPARE(kProgramScaleMarkEvery, 25);
    QCOMPARE(kProgramScalePageStep, 50);
    QCOMPARE(kProgramScaleToBeginWith, 100);
}

void TestProgramScale::a_scale_beyond_the_ends_is_held_to_them()
{
    // A settings file written by hand may say anything at all (13.8).
    QCOMPARE(programScaleHeldToItsLimits(0), 50);
    QCOMPARE(programScaleHeldToItsLimits(-300), 50);
    QCOMPARE(programScaleHeldToItsLimits(100000), 400);

    // Always a step of 5%: a value between two steps goes to the nearer one
    // (6.9.1), so a scale saved before the steps is read as a step.
    QCOMPARE(programScaleHeldToItsLimits(133), 135);
    QCOMPARE(programScaleHeldToItsLimits(137), 135);
    QCOMPARE(programScaleHeldToItsLimits(138), 140);
    QCOMPARE(programScaleHeldToItsLimits(175), 175);
}

void TestProgramScale::a_hundred_percent_is_the_size_the_desktop_itself_uses()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application != nullptr);

    const QFont desktops = application->font();
    putTheProgramScaleInUse(application, 100);
    QCOMPARE(application->font().pointSizeF(), desktops.pointSizeF());
    QCOMPARE(theProgramScaleInUse(), 100);
}

void TestProgramScale::putting_the_same_scale_in_use_twice_does_not_scale_twice()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application != nullptr);

    putTheProgramScaleInUse(application, 100);
    const qreal theDesktops = application->font().pointSizeF();
    QVERIFY(theDesktops > 0.0);

    putTheProgramScaleInUse(application, 200);
    const qreal twice = application->font().pointSizeF();
    QVERIFY(qFuzzyCompare(twice, theDesktops * 2.0));

    // Again, and it is still twice the desktop's own and not four times it.
    putTheProgramScaleInUse(application, 200);
    QVERIFY(qFuzzyCompare(application->font().pointSizeF(), theDesktops * 2.0));

    // And back, without the first value having been remembered by the
    // caller: 100% is always the desktop's own size (6.9.1).
    putTheProgramScaleInUse(application, 100);
    QVERIFY(qFuzzyCompare(application->font().pointSizeF(), theDesktops));
}

void TestProgramScale::it_takes_effect_at_once_on_a_window_that_already_exists()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application != nullptr);

    putTheProgramScaleInUse(application, 100);

    QLabel standing(QStringLiteral("Open picture…"));
    standing.show();
    const int atAHundred = standing.sizeHint().height();
    QVERIFY(atAHundred > 0);

    // **At once, on every window** (6.9.4): nothing is restarted and
    // nothing is reopened.
    putTheProgramScaleInUse(application, 300);
    QCoreApplication::processEvents();
    QVERIFY2(standing.sizeHint().height() > atAHundred,
             "the words of a window already on the screen did not grow with the scale");

    putTheProgramScaleInUse(application, 100);
}

QTEST_MAIN(TestProgramScale)

#include "test_program_scale.moc"
