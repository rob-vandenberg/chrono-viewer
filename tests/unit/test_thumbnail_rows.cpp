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

#include "thumbnail_rows.h"

#include <QElapsedTimer>
#include <QKeyEvent>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_thumbnail_rows.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

constexpr int kEdge = 256;
constexpr int kRoom = 6;
constexpr int kCell = kEdge + 2 * kRoom;

// A grid of `count` pictures, four to a row (the viewport is four cells
// wide), every shape given by `shapes` and square where it gives none.
struct AGrid
{
    QStandardItemModel model;
    QHash<int, QSize> shapes;
    ThumbnailRows rows;

    explicit AGrid(int count)
    {
        model.setRowCount(count);
        model.setColumnCount(1);
        rows.setTheShapes([this](int item) { return shapes.value(item); });
        rows.setModel(&model);
        rows.setTheSizes(kEdge, kRoom, 20);
        rows.resize(4 * kCell + rows.verticalScrollBar()->sizeHint().width() + 4, 700);
        rows.show();
        rows.layOutAgain();
    }
};

void press(QWidget *to, int key)
{
    QTest::keyClick(to, Qt::Key(key));
}

} // namespace

class TestThumbnailRows : public QObject
{
    Q_OBJECT

private slots:
    void a_row_is_as_tall_as_its_tallest_picture_within_its_limits();
    void each_row_has_its_own_height();
    void the_top_row_on_the_screen_stays_where_it_is();
    void the_keys_move_through_rows_of_their_own_height();
    void twenty_thousand_pictures_lay_out_and_scroll();
};

void TestThumbnailRows::a_row_is_as_tall_as_its_tallest_picture_within_its_limits()
{
    // **No lower than a 21:9 picture filling the cell's width, no taller
    // than the square** (9.2.1): 256 × 9 ÷ 21 = 109.7, so 110.
    QCOMPARE(ThumbnailRows::theLowestFor(256), 110);
    QCOMPARE(ThumbnailRows::theLowestFor(128), 55);
    QCOMPARE(ThumbnailRows::theLowestFor(64), 28);
    QCOMPARE(ThumbnailRows::theHeightOfAPicture(QSize(1920, 1080), 256), 144);
    QCOMPARE(ThumbnailRows::theHeightOfAPicture(QSize(1080, 1920), 256), 256);
    QCOMPARE(ThumbnailRows::theHeightOfAPicture(QSize(), 256), 256);
    QCOMPARE(ThumbnailRows::theHeightOfAPicture(QSize(1000, 1), 256), 1);
}

void TestThumbnailRows::each_row_has_its_own_height()
{
    AGrid grid(12);
    QCOMPARE(grid.rows.howManyInARow(), 4);

    // Row 0: all 16:9. Row 1: 16:9 with one portrait. Row 2: thin lines.
    for (int item = 0; item < 4; ++item)
        grid.shapes.insert(item, QSize(1920, 1080));
    for (int item = 4; item < 8; ++item)
        grid.shapes.insert(item, QSize(1920, 1080));
    grid.shapes.insert(6, QSize(1080, 1920));
    for (int item = 8; item < 12; ++item)
        grid.shapes.insert(item, QSize(2000, 10));
    grid.rows.layOutAgain();

    QCOMPARE(grid.rows.theHeightOfTheRowOf(0), 144);
    QCOMPARE(grid.rows.theHeightOfTheRowOf(5), 256);
    QCOMPARE(grid.rows.theHeightOfTheRowOf(9), 110);

    // The block of a cell is as tall as its row's pictures, and the cells
    // follow each other without a gap: room, block, room, name.
    QCOMPARE(grid.rows.theBlockOf(0).height(), 144);
    QCOMPARE(grid.rows.visualRect(grid.model.index(4, 0)).top(), 6 + 144 + 6 + 20);
    QCOMPARE(grid.rows.indexAt(grid.rows.visualRect(grid.model.index(6, 0)).center()).row(), 6);
}

void TestThumbnailRows::the_top_row_on_the_screen_stays_where_it_is()
{
    // **Rows above the screen change height, and what is on the screen does
    // not move** (9.2.1).
    AGrid grid(40);
    grid.rows.scrollTo(grid.model.index(20, 0), QAbstractItemView::PositionAtTop);
    QCOMPARE(grid.rows.visualRect(grid.model.index(20, 0)).top(), 0);

    for (int item = 0; item < 20; ++item)
        grid.shapes.insert(item, QSize(1920, 1080));
    grid.rows.layOutAgain();
    QCOMPARE(grid.rows.visualRect(grid.model.index(20, 0)).top(), 0);
}

void TestThumbnailRows::the_keys_move_through_rows_of_their_own_height()
{
    AGrid grid(10);
    grid.rows.setCurrentIndex(grid.model.index(1, 0));
    press(&grid.rows, Qt::Key_Down);
    QCOMPARE(grid.rows.currentIndex().row(), 5);
    press(&grid.rows, Qt::Key_Right);
    QCOMPARE(grid.rows.currentIndex().row(), 6);

    // Down into a last row too short for this column goes to its last
    // picture; further down stays.
    press(&grid.rows, Qt::Key_Down);
    QCOMPARE(grid.rows.currentIndex().row(), 9);
    press(&grid.rows, Qt::Key_Down);
    QCOMPARE(grid.rows.currentIndex().row(), 9);
    press(&grid.rows, Qt::Key_Home);
    QCOMPARE(grid.rows.currentIndex().row(), 0);
    press(&grid.rows, Qt::Key_Up);
    QCOMPARE(grid.rows.currentIndex().row(), 0);
    press(&grid.rows, Qt::Key_End);
    QCOMPARE(grid.rows.currentIndex().row(), 9);
}

void TestThumbnailRows::twenty_thousand_pictures_lay_out_and_scroll()
{
    // **Twenty thousand pictures lay out at once** (15.5): every row worked
    // out, the last one reached, and what is there found. How long it took is
    // said, never compared (OR-11).
    AGrid grid(20000);
    for (int item = 0; item < 20000; ++item)
        grid.shapes.insert(item, item % 3 == 0 ? QSize(1080, 1920) : QSize(1920, 1080));
    QElapsedTimer clock;
    clock.start();
    grid.rows.layOutAgain();
    const qint64 layingOut = clock.nsecsElapsed();
    grid.rows.scrollTo(grid.model.index(19999, 0), QAbstractItemView::PositionAtBottom);
    const QRect last = grid.rows.visualRect(grid.model.index(19999, 0));
    QCOMPARE(grid.rows.indexAt(last.center()).row(), 19999);
    const QPair<int, int> seen = grid.rows.theItemsOnTheScreen();
    QVERIFY(seen.first <= 19999 && seen.second == 19999);
    qInfo("Laying out twenty thousand pictures took %.2f milliseconds.", layingOut / 1e6);
}

QTEST_MAIN(TestThumbnailRows)

#include "test_thumbnail_rows.moc"
