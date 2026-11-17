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

#include "window_geometry.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_window_geometry.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

ScreenInfo screen(const QString &name, const QRect &area, bool primary)
{
    ScreenInfo info;
    info.name = name;
    info.availableGeometry = area;
    info.primary = primary;
    return info;
}

QList<ScreenInfo> twoScreens()
{
    return {screen(QStringLiteral("main"), QRect(0, 0, 2560, 1400), true),
            screen(QStringLiteral("second"), QRect(2560, 0, 1920, 1080), false)};
}

} // namespace

class TestWindowGeometry : public QObject
{
    Q_OBJECT

private slots:
    void a_first_start_is_1200_by_800_in_the_middle_of_the_monitor_the_mouse_is_on();
    void a_first_start_on_a_small_monitor_is_four_fifths_of_it();
    void a_first_start_without_a_monitor_under_the_mouse_uses_the_primary_one();
    void a_remembered_window_comes_back_where_it_was();
    void a_remembered_window_hanging_off_the_edge_is_pulled_inside();
    void a_remembered_window_larger_than_its_monitor_is_shrunk();
    void a_window_whose_monitor_is_gone_opens_on_the_primary_one_at_the_same_size();
    void nothing_remembered_gives_nothing_back();
};

void TestWindowGeometry::a_first_start_is_1200_by_800_in_the_middle_of_the_monitor_the_mouse_is_on()
{
    const QRect where = geometryForFirstStart(twoScreens(), QStringLiteral("second"));

    QCOMPARE(where.size(), QSize(1200, 800));
    QCOMPARE(where.center(), QRect(2560, 0, 1920, 1080).center());
}

void TestWindowGeometry::a_first_start_on_a_small_monitor_is_four_fifths_of_it()
{
    const QList<ScreenInfo> screens = {
        screen(QStringLiteral("small"), QRect(0, 0, 1000, 700), true)};

    const QRect where = geometryForFirstStart(screens, QStringLiteral("small"));

    QCOMPARE(where.size(), QSize(800, 560));
    QVERIFY(QRect(0, 0, 1000, 700).contains(where));
}

void TestWindowGeometry::a_first_start_without_a_monitor_under_the_mouse_uses_the_primary_one()
{
    const QRect where = geometryForFirstStart(twoScreens(), QString());

    QCOMPARE(where.size(), QSize(1200, 800));
    QCOMPARE(where.center(), QRect(0, 0, 2560, 1400).center());
}

void TestWindowGeometry::a_remembered_window_comes_back_where_it_was()
{
    const QRect remembered(2700, 100, 900, 600);

    const QRect where = geometryForRestore(remembered, QStringLiteral("second"), twoScreens());

    QCOMPARE(where, remembered);
}

void TestWindowGeometry::a_remembered_window_hanging_off_the_edge_is_pulled_inside()
{
    const QRect remembered(2400, 1300, 800, 600); // half off the main monitor

    const QRect where = geometryForRestore(remembered, QStringLiteral("main"), twoScreens());

    QCOMPARE(where.size(), remembered.size());
    QVERIFY(QRect(0, 0, 2560, 1400).contains(where));
}

void TestWindowGeometry::a_remembered_window_larger_than_its_monitor_is_shrunk()
{
    const QList<ScreenInfo> screens = {
        screen(QStringLiteral("small"), QRect(0, 0, 800, 600), true)};
    const QRect remembered(0, 0, 2000, 1500);

    const QRect where = geometryForRestore(remembered, QStringLiteral("small"), screens);

    QCOMPARE(where, QRect(0, 0, 800, 600));
}

void TestWindowGeometry::a_window_whose_monitor_is_gone_opens_on_the_primary_one_at_the_same_size()
{
    const QRect remembered(2700, 100, 900, 600);
    const QList<ScreenInfo> screens = {
        screen(QStringLiteral("main"), QRect(0, 0, 2560, 1400), true)};

    const QRect where = geometryForRestore(remembered, QStringLiteral("second"), screens);

    QCOMPARE(where.size(), remembered.size());
    QVERIFY(QRect(0, 0, 2560, 1400).contains(where));
}

void TestWindowGeometry::nothing_remembered_gives_nothing_back()
{
    QVERIFY(!geometryForRestore(QRect(), QStringLiteral("main"), twoScreens()).isValid());
    QVERIFY(!geometryForRestore(QRect(0, 0, 0, 0), QStringLiteral("main"), twoScreens()).isValid());
}

QTEST_APPLESS_MAIN(TestWindowGeometry)

#include "test_window_geometry.moc"
