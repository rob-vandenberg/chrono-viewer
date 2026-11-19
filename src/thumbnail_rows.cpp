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

#include <QPaintEvent>
#include <QPainter>
#include <QScrollBar>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// thumbnail_rows.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

ThumbnailRows::ThumbnailRows(QWidget *parent)
    : QAbstractItemView(parent)
{
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
}

void ThumbnailRows::setModel(QAbstractItemModel *model)
{
    QAbstractItemView::setModel(model);
    if (model == nullptr)
        return;
    connect(model, &QAbstractItemModel::modelReset, this, &ThumbnailRows::layOutAgain);
    connect(model, &QAbstractItemModel::layoutChanged, this, [this] { layOutAgain(); });
    connect(model, &QAbstractItemModel::rowsInserted, this, &ThumbnailRows::layOutAgain);
    connect(model, &QAbstractItemModel::rowsRemoved, this, &ThumbnailRows::layOutAgain);
    layOutAgain();
}

void ThumbnailRows::setTheShapes(std::function<QSize(int)> shapeOf)
{
    m_shapeOf = std::move(shapeOf);
}

void ThumbnailRows::setTheSizes(int edge, int room, int nameLine)
{
    m_edge = qMax(1, edge);
    m_room = qMax(0, room);
    m_nameLine = qMax(0, nameLine);
    layOutAgain();
}

int ThumbnailRows::theLowestFor(int edge)
{
    // **A 21:9 picture filling the cell's width** is the lowest a row may
    // be (9.2.1): a row of thin lines must still be a row one can see.
    return qMax(1, int(std::ceil(edge * 9.0 / 21.0)));
}

int ThumbnailRows::theHeightOfAPicture(const QSize &shape, int edge)
{
    // A thumbnail fits in a square of this edge: a wide picture fills its
    // width and is lower; a tall or square one fills its height. A shape not
    // known yet counts as square.
    if (!shape.isValid() || shape.isEmpty() || shape.height() >= shape.width())
        return edge;
    return qMax(1, int(std::lround(double(edge) * shape.height() / shape.width())));
}

int ThumbnailRows::theCellWidth() const
{
    return m_edge + 2 * m_room;
}

int ThumbnailRows::howManyInARow() const
{
    return m_across;
}

QSize ThumbnailRows::theShapeOf(int item) const
{
    return m_shapeOf ? m_shapeOf(item) : QSize();
}

void ThumbnailRows::addUpTheRows()
{
    const int count = model() != nullptr ? model()->rowCount(rootIndex()) : 0;
    m_across = qMax(1, viewport()->width() / theCellWidth());
    const int rows = (count + m_across - 1) / m_across;
    const int lowest = theLowestFor(m_edge);

    m_pictureHeights.resize(rows);
    m_tops.resize(rows + 1);
    int top = 0;
    for (int row = 0; row < rows; ++row) {
        // **As tall as its tallest picture needs**, within the limits.
        int tallest = lowest;
        const int first = row * m_across;
        const int last = qMin(count, first + m_across);
        for (int item = first; item < last && tallest < m_edge; ++item)
            tallest = qMax(tallest, theHeightOfAPicture(theShapeOf(item), m_edge));
        m_pictureHeights[row] = qMin(tallest, m_edge);
        m_tops[row] = top;
        top += theCellHeightOfRow(row);
    }
    m_tops[rows] = top;
}

int ThumbnailRows::theCellHeightOfRow(int row) const
{
    return m_room + m_pictureHeights.value(row, m_edge) + m_room + m_nameLine;
}

void ThumbnailRows::layOutAgain()
{
    // **The row at the top of the screen stays where it is** while the rows
    // around it change height, so nothing the person looks at moves. It is
    // held by its first picture, which also survives a change of how many
    // fit in a row.
    int firstOnTop = -1;
    int intoIt = 0;
    const int offset = verticalScrollBar()->value();
    if (offset > 0 && m_tops.size() > 1) {
        const int row = theRowAt(offset);
        firstOnTop = row * m_across;
        intoIt = offset - m_tops.value(row);
    }

    addUpTheRows();
    updateGeometries();

    if (firstOnTop >= 0 && !m_pictureHeights.isEmpty()) {
        const int row = qMin(firstOnTop / m_across, int(m_pictureHeights.size()) - 1);
        verticalScrollBar()->setValue(m_tops[row] + qMin(intoIt, theCellHeightOfRow(row) - 1));
    }
    viewport()->update();
}

int ThumbnailRows::theRowAt(int y) const
{
    // The first row whose bottom lies below `y`.
    if (m_tops.size() < 2)
        return 0;
    const auto past = std::upper_bound(m_tops.constBegin(), m_tops.constEnd(), y);
    const int row = int(past - m_tops.constBegin()) - 1;
    return qBound(0, row, int(m_tops.size()) - 2);
}

QRect ThumbnailRows::theCellOf(int item) const
{
    if (item < 0 || m_across <= 0)
        return {};
    const int row = item / m_across;
    if (row >= m_pictureHeights.size())
        return {};
    const int column = item % m_across;
    return QRect(column * theCellWidth(), m_tops[row], theCellWidth(), theCellHeightOfRow(row));
}

int ThumbnailRows::theHeightOfTheRowOf(int item) const
{
    if (m_across <= 0)
        return 0;
    return m_pictureHeights.value(item / m_across, 0);
}

QRect ThumbnailRows::theBlockOf(int item) const
{
    const QRect cell = visualRect(model() != nullptr ? model()->index(item, 0, rootIndex()) : QModelIndex());
    if (cell.isEmpty())
        return {};
    return QRect(cell.left() + m_room, cell.top() + m_room, m_edge, theHeightOfTheRowOf(item));
}

QPair<int, int> ThumbnailRows::theItemsOnTheScreen() const
{
    const int count = model() != nullptr ? model()->rowCount(rootIndex()) : 0;
    if (count == 0 || m_pictureHeights.isEmpty())
        return {-1, -1};
    const int offset = verticalOffset();
    const int firstRow = theRowAt(offset);
    const int lastRow = theRowAt(offset + qMax(0, viewport()->height() - 1));
    return {qMin(firstRow * m_across, count - 1), qMin((lastRow + 1) * m_across - 1, count - 1)};
}

QRect ThumbnailRows::visualRect(const QModelIndex &index) const
{
    if (!index.isValid())
        return {};
    return theCellOf(index.row()).translated(0, -verticalOffset());
}

QModelIndex ThumbnailRows::indexAt(const QPoint &point) const
{
    if (model() == nullptr || m_pictureHeights.isEmpty())
        return {};
    const int y = point.y() + verticalOffset();
    if (y < 0 || y >= m_tops.last() || point.x() < 0)
        return {};
    const int column = point.x() / theCellWidth();
    if (column >= m_across)
        return {};
    const int item = theRowAt(y) * m_across + column;
    if (item >= model()->rowCount(rootIndex()))
        return {};
    return model()->index(item, 0, rootIndex());
}

void ThumbnailRows::scrollTo(const QModelIndex &index, ScrollHint hint)
{
    const QRect cell = theCellOf(index.row());
    if (!index.isValid() || cell.isEmpty())
        return;
    QScrollBar *bar = verticalScrollBar();
    const int high = viewport()->height();
    switch (hint) {
    case PositionAtTop:
        bar->setValue(cell.top());
        break;
    case PositionAtBottom:
        bar->setValue(cell.bottom() + 1 - high);
        break;
    case PositionAtCenter:
        bar->setValue(cell.top() + cell.height() / 2 - high / 2);
        break;
    case EnsureVisible:
        if (cell.top() < bar->value())
            bar->setValue(cell.top());
        else if (cell.bottom() + 1 > bar->value() + high)
            bar->setValue(cell.bottom() + 1 - high);
        break;
    }
}

QModelIndex ThumbnailRows::moveCursor(CursorAction cursorAction, Qt::KeyboardModifiers)
{
    const int count = model() != nullptr ? model()->rowCount(rootIndex()) : 0;
    if (count == 0)
        return {};
    const QModelIndex current = currentIndex();
    if (!current.isValid())
        return model()->index(0, 0, rootIndex());

    int item = current.row();
    const auto aScreenAway = [this, item](int direction) {
        // **Page up and Page down move by one screenful of rows** (9.4.1),
        // in the same column.
        const QRect cell = theCellOf(item);
        const int row = theRowAt(cell.top() + direction * viewport()->height());
        return row * m_across + item % m_across;
    };
    switch (cursorAction) {
    case MoveLeft:
    case MovePrevious:
        item -= 1;
        break;
    case MoveRight:
    case MoveNext:
        item += 1;
        break;
    case MoveUp:
        item -= m_across;
        break;
    case MoveDown:
        item += m_across;
        break;
    case MoveHome:
        item = 0;
        break;
    case MoveEnd:
        item = count - 1;
        break;
    case MovePageUp:
        item = aScreenAway(-1);
        break;
    case MovePageDown:
        item = aScreenAway(1);
        break;
    }
    if (item < 0) {
        // Up from the first row stays; Page up there goes to the first.
        item = cursorAction == MovePageUp ? current.row() % m_across : current.row();
    }
    if (item >= count) {
        // Down into a last row too short for this column goes to its last
        // picture, as any grid does; past the end it stays.
        const int lastRow = (count - 1) / m_across;
        item = (current.row() / m_across < lastRow) ? count - 1 : current.row();
    }
    return model()->index(item, 0, rootIndex());
}

int ThumbnailRows::horizontalOffset() const
{
    return 0;
}

int ThumbnailRows::verticalOffset() const
{
    return verticalScrollBar()->value();
}

bool ThumbnailRows::isIndexHidden(const QModelIndex &) const
{
    return false;
}

void ThumbnailRows::setSelection(const QRect &rect, QItemSelectionModel::SelectionFlags command)
{
    if (model() == nullptr || selectionModel() == nullptr)
        return;
    QItemSelection chosen;
    const QRect inTheWhole = rect.normalized().translated(0, verticalOffset());
    const int count = model()->rowCount(rootIndex());
    const int firstRow = theRowAt(inTheWhole.top());
    const int lastRow = theRowAt(inTheWhole.bottom());
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = 0; column < m_across; ++column) {
            const int item = row * m_across + column;
            if (item >= count)
                break;
            if (theCellOf(item).intersects(inTheWhole)) {
                const QModelIndex index = model()->index(item, 0, rootIndex());
                chosen.select(index, index);
            }
        }
    }
    selectionModel()->select(chosen, command);
}

QRegion ThumbnailRows::visualRegionForSelection(const QItemSelection &selection) const
{
    QRegion region;
    for (const QItemSelectionRange &range : selection) {
        for (int item = range.top(); item <= range.bottom(); ++item)
            region += visualRect(model()->index(item, 0, rootIndex()));
    }
    return region;
}

void ThumbnailRows::updateGeometries()
{
    const int whole = m_tops.isEmpty() ? 0 : m_tops.last();
    const int high = viewport()->height();
    verticalScrollBar()->setRange(0, qMax(0, whole - high));
    verticalScrollBar()->setPageStep(high);
    verticalScrollBar()->setSingleStep(qMax(1, (m_edge + 2 * m_room) / 3));
    horizontalScrollBar()->setRange(0, 0);
    QAbstractItemView::updateGeometries();
}

void ThumbnailRows::resizeEvent(QResizeEvent *event)
{
    QAbstractItemView::resizeEvent(event);
    layOutAgain();
}

void ThumbnailRows::paintEvent(QPaintEvent *event)
{
    if (model() == nullptr || m_pictureHeights.isEmpty())
        return;
    QPainter painter(viewport());
    const int count = model()->rowCount(rootIndex());
    const int offset = verticalOffset();
    const int firstRow = theRowAt(offset + event->rect().top());
    const int lastRow = theRowAt(offset + event->rect().bottom());
    const QModelIndex current = currentIndex();

    // Only what is on the screen is drawn.
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = 0; column < m_across; ++column) {
            const int item = row * m_across + column;
            if (item >= count)
                break;
            const QModelIndex index = model()->index(item, 0, rootIndex());
            QStyleOptionViewItem option;
            initViewItemOption(&option);
            option.rect = visualRect(index);
            if (selectionModel() != nullptr && selectionModel()->isSelected(index))
                option.state |= QStyle::State_Selected;
            if (index == current && hasFocus())
                option.state |= QStyle::State_HasFocus;
            itemDelegateForIndex(index)->paint(&painter, option, index);
        }
    }
}
