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

#include "thumbnail_strip.h"

#include "folder_model.h"
#include "folder_shape.h"
#include "program_scale.h"
#include "thumbnail_cache.h"
#include "thumbnail_maker.h"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QListView>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QWheelEvent>

#include <cmath>

// --- Version ------------------------------------------------------------
// thumbnail_strip.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Scaled through the shared program_scale
// v1.0.1: Placed before it appears; the marked picture kept in sight when the width or the size changes
// v1.0.0: Initial release

namespace {

// The room around a thumbnail in its cell, at 100%.
constexpr int kRoomAround = 4;

// One notch of an ordinary mouse wheel, as Qt counts it.
constexpr int kOneNotch = 120;

// How soon the thumbnails are asked for after the strip has moved, so that a
// scroll asks once and not at every pixel.
constexpr int kAskAfterMilliseconds = 30;

// **Half-transparent in full screen** (9.10.2.2): the picture is still seen
// through it.
constexpr int kSeeThroughInFullScreen = 160;

int atTheProgramsScale(int pixels)
{
    return qMax(1, int(std::lround(pixels * chrono_viewer::programScale() / 100.0)));
}

// **Draws one thumbnail in its square**: the thumbnail, a plain grey square
// while it is not made, or a grey square with a mark for a file that cannot
// be read (9.6). No name under it (9.10.4). The picture on the screen has
// its cell in the colour of a selection.
class TheSquares : public QStyledItemDelegate
{
public:
    int edge = kSmallIconsEdge;
    int room = kRoomAround;

    explicit TheSquares(QObject *parent)
        : QStyledItemDelegate(parent)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return {edge + 2 * room, edge + 2 * room};
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const QRect cell = option.rect;
        painter->save();
        if (option.state & QStyle::State_Selected)
            painter->fillRect(cell, option.palette.color(QPalette::Highlight));

        const QRect square(cell.left() + room, cell.top() + room, edge, edge);
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        const QPixmap thumbnail = index.data(FolderModel::ThumbnailRole).value<QPixmap>();
        if (!thumbnail.isNull()) {
            // Fitted into the square, the right shape.
            QSizeF fits = thumbnail.deviceIndependentSize();
            if (fits.width() > edge || fits.height() > edge)
                fits.scale(edge, edge, Qt::KeepAspectRatio);
            const QRectF where(square.left() + (edge - fits.width()) / 2.0,
                               square.top() + (edge - fits.height()) / 2.0,
                               fits.width(),
                               fits.height());
            painter->drawPixmap(where, thumbnail, QRectF(QPointF(0, 0), thumbnail.size()));
        } else {
            painter->fillRect(square, QColor(128, 128, 128, 110));
            if (index.data(FolderModel::CouldNotBeReadRole).toBool()) {
                // **A small mark** on the grey (9.6): a ring with a bar
                // through it.
                const int mark = qMax(8, edge / 4);
                const QRect ring(square.center().x() - mark / 2, square.center().y() - mark / 2, mark, mark);
                QPen pen(QColor(220, 220, 220));
                pen.setWidthF(qMax(1.5, mark / 8.0));
                painter->setPen(pen);
                painter->setRenderHint(QPainter::Antialiasing, true);
                painter->drawEllipse(ring);
                painter->drawLine(ring.topRight() + QPoint(-mark / 6, mark / 6),
                                  ring.bottomLeft() + QPoint(mark / 6, -mark / 6));
            }
        }
        painter->restore();
    }
};

} // namespace

ThumbnailStrip::ThumbnailStrip(ThumbnailMaker *maker, QWidget *parent)
    : QWidget(parent)
    , m_maker(maker)
    , m_model(new FolderModel(this))
    , m_row(new QListView(this))
    , m_askSoon(new QTimer(this))
{
    setObjectName(QStringLiteral("the_thumbnail_strip"));
    m_row->setObjectName(QStringLiteral("the_row_of_thumbnails"));

    // **It never takes the keyboard**: every key stays the picture's
    // (chapter 11).
    setFocusPolicy(Qt::NoFocus);
    m_row->setFocusPolicy(Qt::NoFocus);
    m_row->viewport()->setFocusPolicy(Qt::NoFocus);

    // Its own pointer, so that the picture's hiding of the pointer in full
    // screen (10.4) never hides it over the strip.
    setCursor(Qt::ArrowCursor);

    // --- One row, left to right (9.10.1) ---
    m_row->setModel(m_model);
    m_row->setViewMode(QListView::ListMode);
    m_row->setFlow(QListView::LeftToRight);
    m_row->setWrapping(false);
    m_row->setMovement(QListView::Static);
    m_row->setUniformItemSizes(true);
    m_row->setSpacing(0);
    m_row->setSelectionMode(QAbstractItemView::SingleSelection);
    m_row->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_row->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_row->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_row->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_row->setDragEnabled(false);

    // **The strip alone decides when it scrolls**: the list's own scrolling
    // to whatever becomes current would move it under a click, where it
    // must stay as it is (9.10.3).
    m_row->setAutoScroll(false);
    m_row->setFrameShape(QFrame::NoFrame);
    m_row->setItemDelegate(new TheSquares(m_row));

    // **The strip paints its own background** (see `paintEvent`), so that in
    // full screen the picture is seen through it.
    m_row->setAutoFillBackground(false);
    m_row->viewport()->setAutoFillBackground(false);

    auto *fills = new QHBoxLayout(this);
    fills->setContentsMargins(0, 0, 0, 0);
    fills->setSpacing(0);
    fills->addWidget(m_row);

    // The mouse is the strip's own business (9.10.3).
    m_row->viewport()->installEventFilter(this);

    m_askSoon->setSingleShot(true);
    m_askSoon->setInterval(kAskAfterMilliseconds);
    connect(m_askSoon, &QTimer::timeout, this, &ThumbnailStrip::askForTheThumbnails);
    connect(m_row->horizontalScrollBar(), &QScrollBar::valueChanged, this, &ThumbnailStrip::askSoon);
    connect(m_model, &QAbstractItemModel::modelReset, this, &ThumbnailStrip::askSoon);

    if (m_maker != nullptr) {
        connect(m_maker, &ThumbnailMaker::made, this, &ThumbnailStrip::onMade);
        connect(m_maker, &ThumbnailMaker::couldNotBeMade, this, &ThumbnailStrip::onCouldNotBeMade);
    }

    measureTheSizes();
}

ThumbnailStrip::~ThumbnailStrip() = default;

void ThumbnailStrip::measureTheSizes()
{
    m_edgeOnTheScreen = atTheProgramsScale(kSmallIconsEdge);
    m_realEdge = theRealEdgeFor(kSmallIconsEdge, chrono_viewer::programScale(), devicePixelRatioF());
    const int room = atTheProgramsScale(kRoomAround);
    m_cellEdge = m_edgeOnTheScreen + 2 * room;

    auto *squares = static_cast<TheSquares *>(m_row->itemDelegate());
    squares->edge = m_edgeOnTheScreen;
    squares->room = room;

    m_row->setGridSize(QSize(m_cellEdge, m_cellEdge));
    m_row->doItemsLayout();
    updateGeometry();
}

QSize ThumbnailStrip::sizeHint() const
{
    return {m_cellEdge * 8, m_cellEdge};
}

void ThumbnailStrip::takeTheFolder(const QList<FolderEntry> &entries, const QString &onTheScreen)
{
    // **A folder read again leaves the person where they were** (8.7): with
    // the same picture marked, the strip stays where they scrolled it, and
    // moves only as far as it must to keep that picture in sight. Another
    // picture, or another folder, is put in the middle.
    const bool theSameOne = !onTheScreen.isEmpty() && onTheScreen == marked();
    const int wasScrolled = m_row->horizontalScrollBar()->value();
    m_model->takeTheEntries(entries);
    m_openedByAClick.clear();
    if (theSameOne && m_model->rowOf(onTheScreen) >= 0 && isVisible()) {
        m_row->doItemsLayout();
        m_row->horizontalScrollBar()->setValue(wasScrolled);
        putTheMarkOn(onTheScreen, true, false);
    } else {
        putTheMarkOn(onTheScreen, true, true);
    }
    askSoon();
}

void ThumbnailStrip::markThis(const QString &path)
{
    // **A click on the strip leaves it as it is** (9.10.3): the picture is
    // already in sight where the person clicked it.
    const bool byAClick = !m_openedByAClick.isEmpty() && path == m_openedByAClick;
    m_openedByAClick.clear();
    putTheMarkOn(path, !byAClick, false);
}

void ThumbnailStrip::putTheMarkOn(const QString &path, bool scrollIntoSight, bool toTheMiddle)
{
    const int row = m_model->rowOf(path);
    if (row < 0) {
        m_row->selectionModel()->clear();
        return;
    }
    const QModelIndex index = m_model->index(row, FolderModel::NameColumn);
    m_row->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect);
    if (scrollIntoSight && isVisible())
        bringIntoSight(row, toTheMiddle);
}

void ThumbnailStrip::keepTheMarkInSight()
{
    const QModelIndex current = m_row->selectionModel()->currentIndex();
    if (!current.isValid() || !isVisible())
        return;
    bringIntoSight(current.row(), false);
}

void ThumbnailStrip::bringIntoSight(int which, bool toTheMiddle)
{
    // The cells are all one size, so where one stands is worked out, whole:
    // the list's own scrolling left the last column of a thumbnail at the
    // right edge out of sight.
    m_row->doItemsLayout();
    QScrollBar *bar = m_row->horizontalScrollBar();
    const int wide = m_row->viewport()->width();
    const int left = which * m_cellEdge;
    const int right = left + m_cellEdge;
    if (toTheMiddle)
        bar->setValue(left + m_cellEdge / 2 - wide / 2);
    else if (left < bar->value())
        bar->setValue(left);
    else if (right > bar->value() + wide)
        bar->setValue(right - wide);
}

QString ThumbnailStrip::marked() const
{
    const QModelIndex current = m_row->selectionModel()->currentIndex();
    if (!current.isValid() || !m_row->selectionModel()->isSelected(current))
        return {};
    return m_model->pathAt(current.row());
}

void ThumbnailStrip::setInFullScreen(bool inFullScreen)
{
    m_inFullScreen = inFullScreen;
    update();
}

bool ThumbnailStrip::inFullScreen() const
{
    return m_inFullScreen;
}

const FolderModel *ThumbnailStrip::model() const
{
    return m_model;
}

QListView *ThumbnailStrip::theRow() const
{
    return m_row;
}

int ThumbnailStrip::theRealEdge() const
{
    return m_realEdge;
}

int ThumbnailStrip::theEdgeOnTheScreen() const
{
    return m_edgeOnTheScreen;
}

void ThumbnailStrip::paintEvent(QPaintEvent *)
{
    // In a window, the window's own colour; in full screen, black that the
    // picture shows through (9.10.2).
    QPainter painter(this);
    QColor behind = m_inFullScreen ? QColor(Qt::black) : palette().color(QPalette::Window);
    if (m_inFullScreen)
        behind.setAlpha(kSeeThroughInFullScreen);
    painter.fillRect(rect(), behind);
}

bool ThumbnailStrip::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_row->viewport())
        return QWidget::eventFilter(watched, event);

    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            // The back and forward buttons are the window's (chapter 11);
            // the others do nothing here.
            mouse->ignore();
            return true;
        }
        m_pressed = true;
        m_dragging = false;
        m_afterADoubleClick = event->type() == QEvent::MouseButtonDblClick;
        m_pressedAt = mouse->position().toPoint();
        m_scrolledWhenPressed = m_row->horizontalScrollBar()->value();
        mouse->accept();
        return true;
    }
    case QEvent::MouseMove: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (m_pressed && (mouse->buttons() & Qt::LeftButton)) {
            const QPoint moved = mouse->position().toPoint() - m_pressedAt;
            // **Dragging scrolls it** (9.10.3), once the hand has really
            // moved: a click that trembles is still a click.
            if (!m_dragging && moved.manhattanLength() >= QApplication::startDragDistance())
                m_dragging = true;
            if (m_dragging)
                m_row->horizontalScrollBar()->setValue(m_scrolledWhenPressed - moved.x());
        }
        mouse->accept();
        return true;
    }
    case QEvent::MouseButtonRelease: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            mouse->ignore();
            return true;
        }
        // **A single click opens that picture** (9.10.3). The second click
        // of a double-click opens nothing more: the first already did.
        const bool aClick = m_pressed && !m_dragging && !m_afterADoubleClick;
        m_pressed = false;
        m_dragging = false;
        m_afterADoubleClick = false;
        if (aClick) {
            const QModelIndex index = m_row->indexAt(mouse->position().toPoint());
            if (index.isValid()) {
                const QString path = m_model->pathAt(index.row());
                m_openedByAClick = path;
                emit openThis(path);
            }
        }
        mouse->accept();
        return true;
    }
    case QEvent::Wheel: {
        // **The wheel scrolls it** (9.10.3), a thumbnail to a notch, either
        // way the wheel or the touchpad is turned.
        auto *wheel = static_cast<QWheelEvent *>(event);
        const QPoint pixels = wheel->pixelDelta();
        const QPoint angle = wheel->angleDelta();
        if (!pixels.isNull())
            scrollBy(-(qAbs(pixels.x()) > qAbs(pixels.y()) ? pixels.x() : pixels.y()));
        else
            scrollBy(-(qAbs(angle.x()) > qAbs(angle.y()) ? angle.x() : angle.y()) * m_cellEdge / kOneNotch);
        wheel->accept();
        return true;
    }
    case QEvent::ContextMenu:
        // No right-click menu on the strip: the menu is the picture's.
        event->accept();
        return true;
    case QEvent::Resize:
        // **The picture stays in sight** whatever changes the strip's
        // width: a window made narrower, full screen entered or left
        // (9.10.1).
        keepTheMarkInSight();
        askSoon();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void ThumbnailStrip::scrollBy(int pixels)
{
    QScrollBar *bar = m_row->horizontalScrollBar();
    bar->setValue(bar->value() + pixels);
}

void ThumbnailStrip::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        // **The program's own size changed** (6.9): the strip grows or
        // shrinks with it, what is on the screen is drawn at once from what
        // was made, and made again at the new size behind it (9.7.1.1).
        measureTheSizes();
        emit itsHeightChanged();
        keepTheMarkInSight();
        askSoon();
    }
}

void ThumbnailStrip::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    measureTheSizes();

    // **Turning it on starts the work** (9.10.5), with the picture on the
    // screen in the middle of it.
    const QModelIndex current = m_row->selectionModel()->currentIndex();
    if (current.isValid())
        bringIntoSight(current.row(), true);
    askSoon();
}

void ThumbnailStrip::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);

    // **Turning it off stops the work** (9.10.5); what was made stays in
    // the cache.
    stopAsking();
}

void ThumbnailStrip::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        event->accept();
    else
        event->ignore();
}

void ThumbnailStrip::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        event->accept();
    else
        event->ignore();
}

void ThumbnailStrip::mouseDoubleClickEvent(QMouseEvent *event)
{
    event->accept();
}

void ThumbnailStrip::mouseMoveEvent(QMouseEvent *event)
{
    event->accept();
}

void ThumbnailStrip::wheelEvent(QWheelEvent *event)
{
    event->accept();
}

void ThumbnailStrip::contextMenuEvent(QContextMenuEvent *event)
{
    event->accept();
}

void ThumbnailStrip::askSoon()
{
    if (isVisible() && !m_askSoon->isActive())
        m_askSoon->start();
}

void ThumbnailStrip::stopAsking()
{
    m_askSoon->stop();
    if (m_maker != nullptr)
        m_maker->wantNothing();
}

QPair<int, int> ThumbnailStrip::theOnesOnTheScreen() const
{
    const int count = m_model->rowCount();
    if (count == 0)
        return {-1, -1};
    if (m_cellEdge <= 0)
        return {0, count - 1};

    // The cells are all one size, so what can be seen is worked out rather
    // than searched for.
    const int scrolled = m_row->horizontalScrollBar()->value();
    const int wide = m_row->viewport()->width();
    const int first = qBound(0, scrolled / m_cellEdge, count - 1);
    const int last = qBound(first, (scrolled + wide) / m_cellEdge, count - 1);
    return {first, last};
}

void ThumbnailStrip::askForTheThumbnails()
{
    // **Nothing is read for it while it is off** (9.10.5).
    if (m_maker == nullptr || !isVisible())
        return;
    const QPair<int, int> onTheScreen = theOnesOnTheScreen();
    if (onTheScreen.first < 0) {
        m_maker->wantNothing();
        return;
    }

    // **Kept in memory near what is on the screen**, three screens either
    // way; the rest are in the cache on disk and come back from there.
    const int count = m_model->rowCount();
    const int seen = onTheScreen.second - onTheScreen.first + 1;
    m_keptFrom = qMax(0, onTheScreen.first - 3 * seen);
    m_keptTo = qMin(count - 1, onTheScreen.second + 3 * seen);
    m_model->forgetTheThumbnailsOutside(m_keptFrom, m_keptTo);

    // **What is on the screen first** (9.5, 9.10.6), then outwards from
    // it, one after and one before, until the whole folder is asked for.
    const QList<FolderEntry> &entries = m_model->entries();
    QList<ThumbnailWanted> wanted;
    wanted.reserve(count);
    const auto ask = [&](int at) {
        if (m_model->holdsAThumbnail(at, m_realEdge) || m_model->couldNotBeRead(at))
            return;
        const FolderEntry &entry = entries.at(at);

        // Beyond what is kept in memory a thumbnail is only put in the
        // cache, never handed back to be thrown away.
        const bool kept = at >= m_keptFrom && at <= m_keptTo;
        wanted.append({entry.path, entry.size, entry.changed, m_realEdge, kept});
    };
    for (int at = onTheScreen.first; at <= onTheScreen.second; ++at)
        ask(at);
    for (int away = 1; onTheScreen.second + away < count || onTheScreen.first - away >= 0; ++away) {
        if (onTheScreen.second + away < count)
            ask(onTheScreen.second + away);
        if (onTheScreen.first - away >= 0)
            ask(onTheScreen.first - away);
    }
    m_maker->want(wanted);
}

void ThumbnailStrip::onMade(const QString &path, int realEdge, const QImage &thumbnail)
{
    if (realEdge != m_realEdge)
        return; // made for a size no longer shown
    const int at = m_model->rowOf(path);
    if (at < m_keptFrom || at > m_keptTo)
        return; // in the cache now, and far from the screen

    // Drawn at the size of its square in the pixels the desktop counts in,
    // whatever it was made at (9.7.1).
    QPixmap drawn = QPixmap::fromImage(thumbnail);
    if (m_edgeOnTheScreen > 0)
        drawn.setDevicePixelRatio(qreal(m_realEdge) / m_edgeOnTheScreen);
    m_model->takeTheThumbnail(at, drawn, realEdge);
}

void ThumbnailStrip::onCouldNotBeMade(const QString &path, int realEdge)
{
    if (realEdge != m_realEdge)
        return;
    m_model->noThumbnailCanBeMade(m_model->rowOf(path));
}
