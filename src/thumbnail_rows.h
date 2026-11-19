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

#include <QAbstractItemView>
#include <QPair>
#include <QSize>
#include <QVector>

#include <functional>

// --- Version ------------------------------------------------------------
// thumbnail_rows.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **The grid of the three icon views** (9.2): cells all of one width, as
// many to a row as the width allows, and **each row only as tall as its
// tallest picture needs** — never lower than a 21:9 picture filling the
// cell's width, never taller than the square (9.2.1).
//
// Where each cell stands is worked out, not measured: a row's height comes
// from the shapes of its pictures, which the view is told, and the tops of
// the rows are one list added up once per layout. Twenty thousand pictures
// lay out at once, as with cells all of one size.
//
// A picture whose shape is not known yet counts as square. When rows above
// the screen change height, **the row at the top of the screen stays where
// it is**, so nothing the person is looking at moves.
class ThumbnailRows : public QAbstractItemView
{
    Q_OBJECT

public:
    explicit ThumbnailRows(QWidget *parent = nullptr);

    // The shape of the picture in a row of the model, or an empty size
    // while it is not known.
    void setTheShapes(std::function<QSize(int)> shapeOf);

    // The size of the square a thumbnail fits in, the room around it, and
    // the height of the name under it (nothing when names are off), all in
    // the pixels the desktop counts in.
    void setTheSizes(int edge, int room, int nameLine);

    // The shapes, the sizes or the width changed: the rows are laid out
    // again, the top row on the screen kept where it is.
    void layOutAgain();

    // The cells that can be seen now, first and last, or -1 and -1.
    QPair<int, int> theItemsOnTheScreen() const;

    // How tall the picture part of a row is, and where the block of a cell
    // stands, in the viewport: for drawing and for the tests.
    int theHeightOfTheRowOf(int item) const;
    QRect theBlockOf(int item) const;
    QSize theShapeOf(int item) const;
    int howManyInARow() const;

    // The lowest a row's picture part may be, for a cell of this edge: a
    // 21:9 picture filling the cell's width (9.2.1).
    static int theLowestFor(int edge);

    // How tall the picture part is for a picture of this shape in a square
    // of this edge, before the row's limits.
    static int theHeightOfAPicture(const QSize &shape, int edge);

    QRect visualRect(const QModelIndex &index) const override;
    void scrollTo(const QModelIndex &index, ScrollHint hint = EnsureVisible) override;
    QModelIndex indexAt(const QPoint &point) const override;

    void setModel(QAbstractItemModel *model) override;

protected:
    QModelIndex moveCursor(CursorAction cursorAction, Qt::KeyboardModifiers modifiers) override;
    int horizontalOffset() const override;
    int verticalOffset() const override;
    bool isIndexHidden(const QModelIndex &index) const override;
    void setSelection(const QRect &rect, QItemSelectionModel::SelectionFlags command) override;
    QRegion visualRegionForSelection(const QItemSelection &selection) const override;
    void updateGeometries() override;

    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    int theCellWidth() const;
    int theCellHeightOfRow(int row) const;
    int theRowAt(int y) const;
    QRect theCellOf(int item) const;
    void addUpTheRows();

    std::function<QSize(int)> m_shapeOf;
    int m_edge = 64;
    int m_room = 6;
    int m_nameLine = 0;
    int m_across = 1;

    // The height of each row's picture part, and the top of each row in the
    // whole length of the grid, with one more at the end: the whole length.
    QVector<int> m_pictureHeights;
    QVector<int> m_tops;
};
