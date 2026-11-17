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

#include "edge_bands.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_edge_bands.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class TestEdgeBands : public QObject
{
    Q_OBJECT

private slots:
    void a_band_is_an_eighth_of_the_width_and_the_whole_height();
    void a_band_is_never_narrower_than_sixty();
    void a_band_is_never_wider_than_a_hundred_and_sixty();
    void where_the_two_would_meet_there_are_none_at_all();
    void they_grow_with_how_large_the_program_draws_itself();
    void a_picture_area_of_nothing_has_none();
};

void TestEdgeBands::a_band_is_an_eighth_of_the_width_and_the_whole_height()
{
    const EdgeBands bands = edgeBandsFor(QSize(800, 600));

    QVERIFY(bands.areThere());
    QCOMPARE(bands.left, QRect(0, 0, 100, 600));
    QCOMPARE(bands.right, QRect(700, 0, 100, 600));
}

void TestEdgeBands::a_band_is_never_narrower_than_sixty()
{
    // An eighth of 400 is 50, which is narrower than a person can aim at.
    const EdgeBands bands = edgeBandsFor(QSize(400, 300));

    QVERIFY(bands.areThere());
    QCOMPARE(bands.left.width(), kNarrowestBand);
    QCOMPARE(bands.right.width(), kNarrowestBand);
    QCOMPARE(bands.right.right(), 399);
}

void TestEdgeBands::a_band_is_never_wider_than_a_hundred_and_sixty()
{
    // An eighth of 3840 is 480, which would be a third of the screen.
    const EdgeBands bands = edgeBandsFor(QSize(3840, 2160));

    QCOMPARE(bands.left.width(), kWidestBand);
    QCOMPARE(bands.right.width(), kWidestBand);
}

void TestEdgeBands::where_the_two_would_meet_there_are_none_at_all()
{
    // A picture area no wider than twice a band has no bands: the window is
    // simply too small for them (7.11.3.1).
    QVERIFY(!edgeBandsFor(QSize(120, 400)).areThere());
    QVERIFY(!edgeBandsFor(QSize(60, 400)).areThere());
    QVERIFY(edgeBandsFor(QSize(121, 400)).areThere());
}

void TestEdgeBands::they_grow_with_how_large_the_program_draws_itself()
{
    const EdgeBands at100 = edgeBandsFor(QSize(800, 600), 1.0);
    const EdgeBands at200 = edgeBandsFor(QSize(800, 600), 2.0);

    // At 200% the narrowest and widest a band may be are both doubled, so
    // the eighth of 800 is held to a floor of 120 rather than 60 (7.11.3).
    QCOMPARE(at100.left.width(), 100);
    QCOMPARE(at200.left.width(), 120);
}

void TestEdgeBands::a_picture_area_of_nothing_has_none()
{
    QVERIFY(!edgeBandsFor(QSize(0, 0)).areThere());
    QVERIFY(!edgeBandsFor(QSize(800, 0)).areThere());
}

QTEST_APPLESS_MAIN(TestEdgeBands)

#include "test_edge_bands.moc"
