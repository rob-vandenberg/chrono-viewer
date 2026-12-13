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

#include "folder_view.h"

#include "folder_model.h"
#include "pixel_sizes.h"
#include "program_scale.h"
#include "thumbnail_cache.h"
#include "thumbnail_maker.h"
#include "thumbnail_rows.h"

#include <QApplication>
#include <QEvent>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QScrollBar>
#include <QStackedLayout>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QTreeView>
#include <QWheelEvent>

#include <cmath>
#include <functional>

// --- Version ------------------------------------------------------------
// folder_view.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Scaled through the shared program_scale
// v1.0.2: Rows as tall as their pictures, on black or white blocks, the shapes read first
// v1.0.1: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.0: Initial release

namespace {

// The room around a thumbnail in its cell, at 100%.
constexpr int kRoomAround = 6;

// One notch of an ordinary mouse wheel, as Qt counts it.
constexpr int kOneNotch = 120;

// How soon the thumbnails are asked for after the view has moved, so that a
// scroll asks once and not at every pixel.
constexpr int kAskAfterMilliseconds = 30;

// The widths the columns of Details start with, at 100%.
constexpr int kNameWidth = 320;
constexpr int kDateWidth = 160;
constexpr int kTypeWidth = 70;
constexpr int kSizeWidth = 90;
constexpr int kDimensionsWidth = 120;

int atTheProgramsScale(int pixels)
{
    return qMax(1, int(std::lround(pixels * chrono_viewer::programScale() / 100.0)));
}

// **Only the keys of 9.4.5 that move the selection** are the grid's and the
// list's own: no modifier but the one that says a key is on the number pad.
bool aKeyThatMoves(const QKeyEvent *event, bool leftAndRightToo)
{
    if ((event->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier)
        return false;
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_Home:
    case Qt::Key_End:
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
        return true;
    case Qt::Key_Left:
    case Qt::Key_Right:
        return leftAndRightToo;
    default:
        break;
    }
    return false;
}

// A file as it is now: its path, size and moment of last change, so that what
// is kept about it is forgotten the moment it changes.
QString theFileAsItIs(const FolderEntry &entry)
{
    return entry.path + QLatin1Char('\x1f') + QString::number(entry.size) + QLatin1Char('\x1f')
           + QString::number(entry.changed.isValid() ? entry.changed.toMSecsSinceEpoch() : 0);
}

// **Enter opens** (9.4.2), both Enter keys, with nothing held. Ctrl+Enter is
// Play video's, here as everywhere (11, 12.11).
bool enterAlone(const QKeyEvent *event)
{
    const Qt::KeyboardModifiers held = event->modifiers() & ~Qt::KeypadModifier;
    return held == Qt::NoModifier && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter);
}

// **Enter is the view's own**, before any key of the window's can take it:
// a person who gave Enter to an action elsewhere still opens a picture with
// it here.
bool claimEnter(QEvent *event)
{
    if (event->type() != QEvent::ShortcutOverride)
        return false;
    auto *key = static_cast<QKeyEvent *>(event);
    if (!enterAlone(key))
        return false;
    key->accept();
    return true;
}

// The grid of the three icon views. Everything but the keys that move is
// handed on to the window, and typing a name does not jump anywhere: those
// keys belong to the picture (9.4.5).
class TheGrid : public ThumbnailRows
{
public:
    std::function<void()> open;

    explicit TheGrid(QWidget *parent)
        : ThumbnailRows(parent)
    {
    }

    void keyboardSearch(const QString &) override {}

protected:
    bool event(QEvent *event) override
    {
        if (claimEnter(event))
            return true;
        return ThumbnailRows::event(event);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (enterAlone(event)) {
            open();
            event->accept();
            return;
        }
        if (aKeyThatMoves(event, true)) {
            ThumbnailRows::keyPressEvent(event);
            return;
        }
        event->ignore();
    }
};

// The list of Details. **Left and Right do nothing**, since a row is the
// whole width (9.4.1).
class TheList : public QTreeView
{
public:
    std::function<void()> open;

    explicit TheList(QWidget *parent)
        : QTreeView(parent)
    {
    }

    void keyboardSearch(const QString &) override {}

protected:
    bool event(QEvent *event) override
    {
        if (claimEnter(event))
            return true;
        return QTreeView::event(event);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (enterAlone(event)) {
            open();
            event->accept();
            return;
        }
        if (aKeyThatMoves(event, false)) {
            QTreeView::keyPressEvent(event);
            return;
        }
        event->ignore();
    }
};

// **Draws a thumbnail in its square**: the thumbnail itself, a plain grey
// square while it is not made, or a grey square with a mark for a file that
// cannot be read (9.6), and the name under it in the icon views.
class TheSquares : public QStyledItemDelegate
{
public:
    int edge = kSmallIconsEdge;
    bool namesUnder = true;
    bool inDetails = false;

    explicit TheSquares(QObject *parent)
        : QStyledItemDelegate(parent)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const int room = atTheProgramsScale(kRoomAround) / (inDetails ? 3 : 1);
        if (inDetails) {
            const QSize words = QStyledItemDelegate::sizeHint(option, index);
            if (index.column() != FolderModel::NameColumn)
                return {words.width(), edge + 2 * room};
            return {edge + 3 * room + words.width(), edge + 2 * room};
        }
        const int line = namesUnder ? option.fontMetrics.height() + room : 0;
        return {edge + 2 * room, edge + 2 * room + line};
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        if (inDetails && index.column() != FolderModel::NameColumn) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }

        QStyleOptionViewItem plain = option;
        initStyleOption(&plain, index);
        const QString name = plain.text;
        plain.text.clear();
        plain.icon = QIcon();
        const QWidget *widget = option.widget;
        QStyle *style = widget ? widget->style() : QApplication::style();

        // The selection and the hover, as the system draws them.
        style->drawPrimitive(QStyle::PE_PanelItemViewItem, &plain, painter, widget);

        const int room = atTheProgramsScale(kRoomAround) / (inDetails ? 3 : 1);
        const QRect cell = option.rect;
        // In Details a square beside the name. In the icon views **the block
        // of the cell**: as wide as the square and as tall as its row's
        // pictures need, black on a dark theme and white on a light one, with
        // no border, and the name right under it (9.2.1).
        const int nameLine = namesUnder ? option.fontMetrics.height() + room : 0;
        const QRect square = inDetails ? QRect(cell.left() + room, cell.top() + room, edge, edge)
                                       : QRect(cell.left() + room, cell.top() + room, edge,
                                               qMax(1, cell.height() - 2 * room - nameLine));
        if (!inDetails) {
            const bool dark = option.palette.color(QPalette::Base).lightness() < 128;
            painter->fillRect(square, dark ? Qt::black : Qt::white);
        }

        // **The thumbnail stands at the bottom of its block**, right on its
        // name, centred from side to side (9.2.1); in Details in the middle
        // of its square.
        const auto placed = [&](QSizeF fits) {
            if (fits.width() > square.width() || fits.height() > square.height())
                fits.scale(square.width(), square.height(), Qt::KeepAspectRatio);
            const qreal top = inDetails ? square.top() + (square.height() - fits.height()) / 2.0
                                        : square.top() + square.height() - fits.height();
            return QRectF(square.left() + (square.width() - fits.width()) / 2.0, top, fits.width(), fits.height());
        };

        painter->save();
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        const QPixmap thumbnail = index.data(FolderModel::ThumbnailRole).value<QPixmap>();
        if (!thumbnail.isNull()) {
            // Fitted in, the right shape: a thumbnail made at another size
            // goes on being drawn until the new one is there (9.7.1.1).
            painter->drawPixmap(placed(thumbnail.deviceIndependentSize()), thumbnail,
                                QRectF(QPointF(0, 0), thumbnail.size()));
        } else {
            // **The grey of a thumbnail not made yet, in the picture's own
            // shape** where that is known (9.6, 9.2.1), so that the thumbnail
            // fills a space already the right size.
            QSizeF shape(edge, edge);
            if (const auto *grid = qobject_cast<const ThumbnailRows *>(option.widget); grid != nullptr && !inDetails) {
                const QSize known = grid->theShapeOf(index.row());
                if (known.isValid() && !known.isEmpty())
                    shape = QSizeF(known).scaled(edge, edge, Qt::KeepAspectRatio);
            }
            const QRect grey = inDetails ? square : placed(shape).toAlignedRect();
            painter->fillRect(grey, QColor(128, 128, 128, 110));
            if (index.data(FolderModel::CouldNotBeReadRole).toBool()) {
                // **A small mark** on the grey (9.6): a ring with a bar
                // through it, in the colour of the words.
                const int mark = qMax(8, edge / 4);
                const QRect ring(grey.center().x() - mark / 2, grey.center().y() - mark / 2, mark, mark);
                QPen pen(option.palette.color(QPalette::Text));
                pen.setWidthF(qMax(1.5, mark / 8.0));
                painter->setPen(pen);
                painter->setRenderHint(QPainter::Antialiasing, true);
                painter->drawEllipse(ring);
                painter->drawLine(ring.topRight() + QPoint(-mark / 6, mark / 6),
                                  ring.bottomLeft() + QPoint(mark / 6, -mark / 6));
            }
        }
        painter->restore();

        // The name: under the square in the icon views, beside it in
        // Details (9.2, 9.0.1.4).
        const bool chosen = option.state & QStyle::State_Selected;
        painter->save();
        painter->setPen(option.palette.color(chosen ? QPalette::HighlightedText : QPalette::Text));
        if (inDetails) {
            const QRect words(square.right() + 2 * room, cell.top(), cell.right() - square.right() - 2 * room,
                              cell.height());
            painter->drawText(words, Qt::AlignLeft | Qt::AlignVCenter,
                              option.fontMetrics.elidedText(name, Qt::ElideMiddle, words.width()));
        } else if (namesUnder) {
            const QRect words(cell.left() + room / 2, square.bottom() + room / 2, cell.width() - room,
                              option.fontMetrics.height() + room / 2);
            painter->drawText(words, Qt::AlignHCenter | Qt::AlignTop,
                              option.fontMetrics.elidedText(name, Qt::ElideMiddle, words.width()));
        }
        painter->restore();
    }
};

} // namespace

FolderView::FolderView(ThumbnailMaker *maker, QWidget *parent)
    : QWidget(parent)
    , m_maker(maker)
    , m_model(new FolderModel(this))
    , m_grid(new TheGrid(this))
    , m_details(new TheList(this))
    , m_line(new QLabel(this))
    , m_views(new QStackedLayout(this))
    , m_askSoon(new QTimer(this))
    , m_layOutSoon(new QTimer(this))
{
    setObjectName(QStringLiteral("the_folder_view"));

    // **Its own pointer**, so that the picture's hiding of the pointer in
    // full screen (10.4) never hides it here.
    setCursor(Qt::ArrowCursor);
    m_grid->setObjectName(QStringLiteral("the_grid_of_thumbnails"));
    m_details->setObjectName(QStringLiteral("the_details_list"));
    m_line->setObjectName(QStringLiteral("the_line_when_nothing_is_open"));

    auto *grid = static_cast<TheGrid *>(m_grid);
    auto *details = static_cast<TheList *>(m_details);
    grid->open = [this] { openTheSelected(); };
    details->open = [this] { openTheSelected(); };

    // --- The grid of the three icon views (9.0.1, 9.2) ---
    m_grid->setModel(m_model);
    m_grid->setSelectionMode(QAbstractItemView::SingleSelection);
    m_grid->setTheShapes([this](int row) { return theShapeOf(row); });
    m_grid->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_grid->setDragEnabled(false);
    m_grid->setItemDelegate(new TheSquares(m_grid));

    // --- Details (9.0.1.4) ---
    m_details->setModel(m_model);
    m_details->setSelectionModel(m_grid->selectionModel()); // one selection, whichever shape is shown
    m_details->setRootIsDecorated(false);
    m_details->setItemsExpandable(false);
    m_details->setUniformRowHeights(true);
    m_details->setAllColumnsShowFocus(true);
    m_details->setSelectionMode(QAbstractItemView::SingleSelection);
    m_details->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_details->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_details->setDragEnabled(false);
    m_details->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    auto *list = new TheSquares(m_details);
    list->inDetails = true;
    m_details->setItemDelegate(list);

    QHeaderView *headings = m_details->header();
    headings->setSectionsClickable(true);
    headings->setSortIndicatorShown(true);
    headings->setSectionsMovable(false);
    headings->setStretchLastSection(false);
    headings->resizeSection(FolderModel::NameColumn, atTheProgramsScale(kNameWidth));
    headings->resizeSection(FolderModel::DateModifiedColumn, atTheProgramsScale(kDateWidth));
    headings->resizeSection(FolderModel::TypeColumn, atTheProgramsScale(kTypeWidth));
    headings->resizeSection(FolderModel::SizeColumn, atTheProgramsScale(kSizeWidth));
    headings->resizeSection(FolderModel::DimensionsColumn, atTheProgramsScale(kDimensionsWidth));
    headings->setSectionHidden(FolderModel::DimensionsColumn, true);

    // **A click on a heading sorts by it** (9.0.2), and selects nothing
    // (9.4.7). Which way is the window's to decide, since it is the order
    // of the whole program.
    connect(headings, &QHeaderView::sectionClicked, this, [this](int column) {
        emit sortAsked(FolderModel::theOrderOf(column));
    });

    // --- The line of 5.5, while nothing is open (9.1.2) ---
    m_line->setAlignment(Qt::AlignCenter);
    m_line->setTextFormat(Qt::PlainText);
    m_line->setWordWrap(true);

    m_views->addWidget(m_grid);
    m_views->addWidget(m_details);
    m_views->addWidget(m_line);

    // A double-click on a picture opens it (9.4.2); on an empty part of the
    // view there is no picture, and nothing happens (9.4.7).
    for (QAbstractItemView *view : {static_cast<QAbstractItemView *>(m_grid),
                                    static_cast<QAbstractItemView *>(m_details)}) {
        connect(view, &QAbstractItemView::doubleClicked, this, [this](const QModelIndex &index) {
            if (index.isValid())
                emit openThis(m_model->pathAt(index.row()));
        });
        connect(view->verticalScrollBar(), &QScrollBar::valueChanged, this, &FolderView::askSoon);
        watch(view);
    }

    m_askSoon->setSingleShot(true);
    m_askSoon->setInterval(kAskAfterMilliseconds);
    connect(m_askSoon, &QTimer::timeout, this, &FolderView::askForTheThumbnails);
    connect(m_model, &QAbstractItemModel::modelReset, this, &FolderView::askSoon);

    if (m_maker != nullptr) {
        connect(m_maker, &ThumbnailMaker::made, this, &FolderView::onMade);
        connect(m_maker, &ThumbnailMaker::couldNotBeMade, this, &FolderView::onCouldNotBeMade);

        // **The shapes, read from the headers on a thread of their own**
        // (9.2.1), and the rows laid out again as they come, a few at a time
        // rather than at every one.
        m_shapes = new PixelSizes(this);
        connect(m_shapes, &PixelSizes::found, m_layOutSoon, qOverload<>(&QTimer::start));
    }
    m_layOutSoon->setSingleShot(true);
    m_layOutSoon->setInterval(kAskAfterMilliseconds);
    connect(m_layOutSoon, &QTimer::timeout, this, [this] {
        m_grid->layOutAgain();
        askSoon();
    });

    measureTheSizes();
    showTheRightView();
}

FolderView::~FolderView() = default;

void FolderView::watch(QAbstractItemView *view)
{
    view->installEventFilter(this);
    view->viewport()->installEventFilter(this);
}

bool FolderView::eventFilter(QObject *watched, QEvent *event)
{
    const bool aViewport = watched == m_grid->viewport() || watched == m_details->viewport();
    if (aViewport) {
        switch (event->type()) {
        case QEvent::Wheel: {
            auto *wheel = static_cast<QWheelEvent *>(event);
            if (wheel->modifiers() & Qt::ControlModifier) {
                // **Ctrl+wheel steps through the four views** (9.0.1).
                m_ctrlWheelTurned += wheel->angleDelta().y();
                while (qAbs(m_ctrlWheelTurned) >= kOneNotch) {
                    const bool towardsLarger = m_ctrlWheelTurned > 0;
                    m_ctrlWheelTurned += towardsLarger ? -kOneNotch : kOneNotch;
                    emit stepTheShape(towardsLarger);
                }
                wheel->accept();
                return true;
            }
            break;
        }
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick: {
            // **Only the left button does anything here**: a single click
            // selects and a double-click opens (9.4.3, 9.4.2). The back and
            // forward buttons do nothing (9.4.6), and the right one shows no
            // menu.
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() != Qt::LeftButton) {
                mouse->accept();
                return true;
            }
            break;
        }
        case QEvent::ContextMenu:
            event->accept();
            return true;
        case QEvent::Resize:
            askSoon();
            break;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void FolderView::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        // **The program's own size changed** (6.9): what is on the screen is
        // drawn at the new size at once, from what was made, and made again
        // at the new size behind it (9.7.1.1).
        measureTheSizes();
        askSoon();
    } else if (event->type() == QEvent::LanguageChange) {
        m_model->sayItAllAgain();
    }
}

void FolderView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    measureTheSizes();
    askSoon();
}

void FolderView::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    stopAsking();
}

void FolderView::mousePressEvent(QMouseEvent *event)
{
    event->accept();
}

void FolderView::mouseReleaseEvent(QMouseEvent *event)
{
    event->accept();
}

void FolderView::mouseDoubleClickEvent(QMouseEvent *event)
{
    event->accept();
}

void FolderView::mouseMoveEvent(QMouseEvent *event)
{
    event->accept();
}

void FolderView::wheelEvent(QWheelEvent *event)
{
    event->accept();
}

void FolderView::contextMenuEvent(QContextMenuEvent *event)
{
    // **No right-click menu in this view** (9.4.6).
    event->accept();
}

void FolderView::measureTheSizes()
{
    const int edgeAtOneHundred = theEdgeAtOneHundredOf(m_shape);
    const qreal ratio = devicePixelRatioF();
    m_edgeOnTheScreen = atTheProgramsScale(edgeAtOneHundred);
    m_realEdge = theRealEdgeFor(edgeAtOneHundred, chrono_viewer::programScale(), ratio);

    for (QAbstractItemView *view : {static_cast<QAbstractItemView *>(m_grid),
                                    static_cast<QAbstractItemView *>(m_details)}) {
        auto *squares = static_cast<TheSquares *>(view->itemDelegate());
        squares->edge = m_edgeOnTheScreen;
        squares->namesUnder = m_namesUnder;
    }

    // The cells of the grid, all one size so that twenty thousand pictures
    // lay out at once (9.2).
    const int room = atTheProgramsScale(kRoomAround);
    const int line = m_namesUnder ? fontMetrics().height() + room : 0;
    m_grid->setTheSizes(m_edgeOnTheScreen, room, line);
    m_details->doItemsLayout();
}

void FolderView::showTheRightView()
{
    if (m_nothingIsOpen) {
        m_views->setCurrentWidget(m_line);
        return;
    }
    m_views->setCurrentWidget(m_shape == FolderShape::Details ? static_cast<QWidget *>(m_details)
                                                              : static_cast<QWidget *>(m_grid));
}

void FolderView::takeTheFolder(const QList<FolderEntry> &entries, const QString &selectThis)
{
    // **A folder read again leaves the person where they were**: the
    // picture selected stays selected, and the view does not jump back to
    // it from wherever they have scrolled (8.7).
    const QString wasSelected = selected();
    const int wasScrolled = theViewShown()->verticalScrollBar()->value();
    m_model->takeTheEntries(entries);
    if (m_model->rowOf(wasSelected) >= 0) {
        select(wasSelected, false);
        theViewShown()->verticalScrollBar()->setValue(wasScrolled);
    } else if (!selectThis.isEmpty()) {
        select(selectThis);
    }
    askSoon();
}

void FolderView::setShape(FolderShape shape)
{
    const QString wasSelected = selected();
    m_shape = shape;
    measureTheSizes();
    showTheRightView();
    if (!wasSelected.isEmpty())
        select(wasSelected);
    if (isVisible())
        takeTheKeyboard();
    askSoon();
}

FolderShape FolderView::shape() const
{
    return m_shape;
}

void FolderView::setNamesUnderTheThumbnails(bool showing)
{
    if (m_namesUnder == showing)
        return;
    m_namesUnder = showing;
    measureTheSizes();
    askSoon();
}

void FolderView::setShowTheDimensions(bool showing)
{
    m_details->header()->setSectionHidden(FolderModel::DimensionsColumn, !showing);
}

void FolderView::takeTheSizes(const QHash<QString, QSize> &sizes, bool stillReading)
{
    m_model->takeTheSizes(sizes, stillReading);
}

void FolderView::showTheOrder(FolderSort sort, SortDirection direction)
{
    m_details->header()->setSortIndicator(FolderModel::theColumnOf(sort),
                                          direction == SortDirection::Descending ? Qt::DescendingOrder
                                                                                 : Qt::AscendingOrder);
}

void FolderView::setLineWhenNothingIsOpen(const QString &line)
{
    m_line->setText(line);
}

void FolderView::setNothingIsOpen(bool nothing)
{
    m_nothingIsOpen = nothing;
    showTheRightView();
}

void FolderView::setInFullScreen(bool inFullScreen)
{
    m_inFullScreen = inFullScreen;

    // **The same black background as full screen** (9.1.1); outside it the
    // window's own colours, which a palette with nothing set in it inherits.
    QPalette colours;
    if (inFullScreen) {
        colours = palette();
        for (QPalette::ColorRole role : {QPalette::Base, QPalette::Window, QPalette::AlternateBase})
            colours.setColor(role, Qt::black);
        for (QPalette::ColorRole role : {QPalette::Text, QPalette::WindowText})
            colours.setColor(role, QColor(230, 230, 230));
    }
    for (QWidget *one : {static_cast<QWidget *>(m_grid), static_cast<QWidget *>(m_details),
                         static_cast<QWidget *>(m_line)})
        one->setPalette(colours);
    m_line->setAutoFillBackground(inFullScreen);
}

QString FolderView::selected() const
{
    const QModelIndex current = m_grid->selectionModel()->currentIndex();
    if (!current.isValid())
        return {};
    return m_model->pathAt(current.row());
}

void FolderView::select(const QString &path, bool scrollIntoSight)
{
    const int row = m_model->rowOf(path);
    if (row < 0)
        return;
    const QModelIndex index = m_model->index(row, FolderModel::NameColumn);
    m_grid->selectionModel()->setCurrentIndex(index,
                                              QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    if (scrollIntoSight)
        theViewShown()->scrollTo(index, QAbstractItemView::PositionAtCenter);
    askSoon();
}

QByteArray FolderView::theColumns() const
{
    return m_details->header()->saveState();
}

void FolderView::putTheColumnsBack(const QByteArray &record)
{
    if (record.isEmpty())
        return;
    const bool dimensionsShown = !m_details->header()->isSectionHidden(FolderModel::DimensionsColumn);
    m_details->header()->restoreState(record);

    // Which columns show is the setting's to say (9.0.4), not the record's.
    m_details->header()->setSectionHidden(FolderModel::DimensionsColumn, !dimensionsShown);
    m_details->header()->setSortIndicatorShown(true);
    m_details->header()->setSectionsClickable(true);
}

void FolderView::takeTheKeyboard()
{
    theViewShown()->setFocus(Qt::OtherFocusReason);
}

void FolderView::stopAsking()
{
    m_askSoon->stop();
    m_layOutSoon->stop();
    if (m_maker != nullptr)
        m_maker->wantNothing();

    // Nor is any header read for it any more; the shapes found stay known.
    if (m_shapes != nullptr)
        m_shapes->stop();
}

QAbstractItemView *FolderView::theViewShown() const
{
    if (m_shape == FolderShape::Details)
        return m_details;
    return m_grid;
}

const FolderModel *FolderView::model() const
{
    return m_model;
}

int FolderView::theRealEdge() const
{
    return m_realEdge;
}

int FolderView::theEdgeOnTheScreen() const
{
    return m_edgeOnTheScreen;
}

bool FolderView::theLineIsShown() const
{
    return m_views->currentWidget() == m_line;
}

void FolderView::askSoon()
{
    if (isVisible() && !m_askSoon->isActive())
        m_askSoon->start();
}

QPair<int, int> FolderView::theRowsOnTheScreen() const
{
    const int rows = m_model->rowCount();
    if (rows == 0)
        return {-1, -1};

    if (m_shape == FolderShape::Details) {
        const QRect seen = m_details->viewport()->rect();
        const QModelIndex top = m_details->indexAt(QPoint(1, 1));
        const QModelIndex bottom = m_details->indexAt(QPoint(1, seen.height() - 1));
        const int first = top.isValid() ? top.row() : 0;
        const int last = bottom.isValid() ? bottom.row() : rows - 1;
        return {first, qMax(first, last)};
    }

    // The grid works out what can be seen from its own rows.
    return m_grid->theItemsOnTheScreen();
}

void FolderView::askForTheThumbnails()
{
    if (m_maker == nullptr || !isVisible() || m_nothingIsOpen)
        return;
    const QPair<int, int> onTheScreen = theRowsOnTheScreen();
    if (onTheScreen.first < 0) {
        m_maker->wantNothing();
        return;
    }

    // **Kept in memory near what is on the screen**, three screens either
    // way; the rest are in the cache on disk and come back from there.
    const int rows = m_model->rowCount();
    const int seen = onTheScreen.second - onTheScreen.first + 1;
    m_keptFrom = qMax(0, onTheScreen.first - 3 * seen);
    m_keptTo = qMin(rows - 1, onTheScreen.second + 3 * seen);
    m_model->forgetTheThumbnailsOutside(m_keptFrom, m_keptTo);

    // **What is on the screen first** (9.5), then outwards from it, a row
    // after and a row before, until the whole folder is asked for.
    const QList<FolderEntry> &entries = m_model->entries();
    QList<ThumbnailWanted> wanted;
    wanted.reserve(rows);
    const auto ask = [&](int row) {
        if (m_model->holdsAThumbnail(row, m_realEdge) || m_model->couldNotBeRead(row))
            return;
        const FolderEntry &entry = entries.at(row);

        // Beyond what is kept in memory a thumbnail is only put in the
        // cache, never handed back to be thrown away.
        const bool kept = row >= m_keptFrom && row <= m_keptTo;
        wanted.append({entry.path, entry.size, entry.changed, m_realEdge, kept});
    };
    for (int row = onTheScreen.first; row <= onTheScreen.second; ++row)
        ask(row);
    for (int away = 1; onTheScreen.second + away < rows || onTheScreen.first - away >= 0; ++away) {
        if (onTheScreen.second + away < rows)
            ask(onTheScreen.second + away);
        if (onTheScreen.first - away >= 0)
            ask(onTheScreen.first - away);
    }

    // **The shapes first** (9.2.1): every picture's width and height from
    // its header, in the same order, what is on the screen first, so that
    // each row has its height before its thumbnails arrive and nothing moves
    // when they do. Details needs no shapes.
    if (m_shapes != nullptr && m_shape != FolderShape::Details) {
        QList<FolderEntry> shapesWanted;
        const auto shapeOfRow = [&](int row) {
            if (!m_shapes->isKnown(entries.at(row)))
                shapesWanted.append(entries.at(row));
        };
        for (int row = onTheScreen.first; row <= onTheScreen.second; ++row)
            shapeOfRow(row);
        for (int away = 1; onTheScreen.second + away < rows || onTheScreen.first - away >= 0; ++away) {
            if (onTheScreen.second + away < rows)
                shapeOfRow(onTheScreen.second + away);
            if (onTheScreen.first - away >= 0)
                shapeOfRow(onTheScreen.first - away);
        }
        if (!shapesWanted.isEmpty())
            m_shapes->want(shapesWanted);
    }
    m_maker->want(wanted);
}

void FolderView::onMade(const QString &path, int realEdge, const QImage &thumbnail)
{
    // **A shape the header did not give is taken from the thumbnail**, which
    // has the picture's shape (9.2.1). It is kept for the file as it was, by
    // path, size and last change, so a picture replaced by one of another
    // shape gets its new one.
    if (const int at = m_model->rowOf(path); at >= 0 && !thumbnail.isNull()) {
        const QString file = theFileAsItIs(m_model->entries().at(at));
        if (m_shapesFromThumbnails.value(file) != thumbnail.size()) {
            m_shapesFromThumbnails.insert(file, thumbnail.size());
            if (!theShapeFromTheHeader(at).isValid())
                m_layOutSoon->start();
        }
    }
    if (realEdge != m_realEdge)
        return; // made for a size no longer shown
    const int row = m_model->rowOf(path);
    if (row < m_keptFrom || row > m_keptTo)
        return; // in the cache now, and far from the screen

    QPixmap drawn = QPixmap::fromImage(thumbnail);

    // Drawn at the size of its square in the pixels the desktop counts in,
    // whatever it was made at (9.7.1).
    if (m_edgeOnTheScreen > 0)
        drawn.setDevicePixelRatio(qreal(m_realEdge) / m_edgeOnTheScreen);
    m_model->takeTheThumbnail(row, drawn, realEdge);
}

void FolderView::onCouldNotBeMade(const QString &path, int realEdge)
{
    if (realEdge != m_realEdge)
        return;
    m_model->noThumbnailCanBeMade(m_model->rowOf(path));
}

void FolderView::openTheSelected()
{
    const QString path = selected();
    if (!path.isEmpty())
        emit openThis(path);
}

QSize FolderView::theShapeFromTheHeader(int row) const
{
    if (m_shapes == nullptr || row < 0 || row >= m_model->rowCount())
        return {};
    const FolderEntry &entry = m_model->entries().at(row);
    if (!m_shapes->isKnown(entry))
        return {};
    const QSize size = m_shapes->sizeOf(entry);
    return size.isEmpty() ? QSize() : size;
}

QSize FolderView::theShapeOf(int row) const
{
    // The header first; where it said nothing, the thumbnail; and nothing
    // while neither is known, which counts as square (9.2.1).
    const QSize fromTheHeader = theShapeFromTheHeader(row);
    if (fromTheHeader.isValid())
        return fromTheHeader;
    if (row < 0 || row >= m_model->rowCount())
        return {};
    return m_shapesFromThumbnails.value(theFileAsItIs(m_model->entries().at(row)));
}

const ThumbnailRows *FolderView::theGrid() const
{
    return m_grid;
}
