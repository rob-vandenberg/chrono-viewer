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

#include "image_limits.h"

#include <QFile>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_image_limits.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class TestImageLimits : public QObject
{
    Q_OBJECT

private slots:
    void the_room_is_four_bytes_a_pixel();
    void a_file_holding_more_than_eight_bits_a_colour_takes_eight();
    void a_size_that_is_not_knowable_is_refused();
    void a_picture_over_two_gigabytes_is_refused();
    void a_picture_over_half_of_what_is_free_is_refused();
    void an_ordinary_scan_is_allowed();
    void a_machine_that_does_not_say_still_has_the_two_gigabyte_rule();
    void this_machine_says_how_much_is_free();
};

void TestImageLimits::the_room_is_four_bytes_a_pixel()
{
    QCOMPARE(roomForPicture(1000, 1000, 32), quint64(4000000));
}

void TestImageLimits::a_file_holding_more_than_eight_bits_a_colour_takes_eight()
{
    QCOMPARE(roomForPicture(1000, 1000, 64), quint64(8000000));
}

void TestImageLimits::a_size_that_is_not_knowable_is_refused()
{
    QCOMPARE(roomForPicture(0, 1000, 32), quint64(0));
    QCOMPARE(roomForPicture(-1, -1, 32), quint64(0));
    QVERIFY(!pictureIsSmallEnough(0, 0, 32, 16ULL * 1024 * 1024 * 1024));
}

void TestImageLimits::a_picture_over_two_gigabytes_is_refused()
{
    // 40000 x 40000 at four bytes a pixel is 6.4 GB.
    QVERIFY(!pictureIsSmallEnough(40000, 40000, 32, 64ULL * 1024 * 1024 * 1024));
    // Just over the line, with memory to spare.
    QVERIFY(!pictureIsSmallEnough(32768, 16385, 32, 64ULL * 1024 * 1024 * 1024));
}

void TestImageLimits::a_picture_over_half_of_what_is_free_is_refused()
{
    // 10000 x 10000 is 400 MB; the machine has 500 MB free.
    QVERIFY(!pictureIsSmallEnough(10000, 10000, 32, 500ULL * 1024 * 1024));
}

void TestImageLimits::an_ordinary_scan_is_allowed()
{
    // A 100-megapixel scan is about 400 MB and opens on any ordinary
    // machine (14.3.1.1).
    QVERIFY(pictureIsSmallEnough(11547, 8660, 32, 4ULL * 1024 * 1024 * 1024));
}

void TestImageLimits::a_machine_that_does_not_say_still_has_the_two_gigabyte_rule()
{
    QVERIFY(pictureIsSmallEnough(10000, 10000, 32, 0));
    QVERIFY(!pictureIsSmallEnough(40000, 40000, 32, 0));
}

void TestImageLimits::this_machine_says_how_much_is_free()
{
    if (!QFile::exists(QStringLiteral("/proc/meminfo")))
        QSKIP("This machine does not have /proc/meminfo");

    QVERIFY(availableMemoryBytes() > 0);
}

QTEST_APPLESS_MAIN(TestImageLimits)

#include "test_image_limits.moc"
