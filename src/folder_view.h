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

#include "folder_order.h"
#include "folder_shape.h"

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QSize>
#include <QString>
#include <QWidget>

// --- Version ------------------------------------------------------------
// folder_view.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Rows as tall as their pictures, on black or white blocks, the shapes read first
// v1.0.1: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.0: Initial release

class FolderModel;
class QAbstractItemView;
class QLabel;
class QStackedLayout;
class QTimer;
class QTreeView;
class PixelSizes;
class ThumbnailMaker;
class ThumbnailRows;

// **The folder view** (chapter 9): the pictures of the folder being browsed,
// filling the window in place of the picture, in one of four shapes — a grid
// of large, medium or small thumbnails, or the list called Details.
//
// It answers only the keys of 9.4.5 that are its own: the arrows, Home, End,
// Page up and Page down move the selection, and Enter opens the picture
// selected. Every other key goes on to the window, which knows what the
// others do while the folder view is open. A single click selects, a
// double-click opens, Ctrl+wheel steps through the four shapes, the plain
// wheel scrolls, and nothing else of the mouse does anything here (9.4.6,
// 9.4.7).
//
// The thumbnails are asked for **what is on the screen first** (9.5), and
// asked again whenever that changes; a picture whose thumbnail is not made
// yet is a grey square, and one that cannot be read a grey square with a
// mark (9.6).
class FolderView : public QWidget
{
    Q_OBJECT

public:
    FolderView(ThumbnailMaker *maker, QWidget *parent = nullptr);
    ~FolderView() override;

    // The pictures of the folder, in the order being used (8.2). The
    // picture selected stays selected where it is still there; otherwise
    // `selectThis` is.
    void takeTheFolder(const QList<FolderEntry> &entries, const QString &selectThis);

    void setShape(FolderShape shape);
    FolderShape shape() const;

    void setNamesUnderTheThumbnails(bool showing);
    void setShowTheDimensions(bool showing);

    // The sizes in pixels known so far, for the Dimensions column.
    void takeTheSizes(const QHash<QString, QSize> &sizes, bool stillReading);

    // Which heading shows the order, and which way (9.0.2).
    void showTheOrder(FolderSort sort, SortDirection direction);

    // The line of 5.5, shown in the middle while no folder is open at all
    // (9.1.2).
    void setLineWhenNothingIsOpen(const QString &line);
    void setNothingIsOpen(bool nothing);

    // On the black of full screen, or in the window's own colours (9.1.1).
    void setInFullScreen(bool inFullScreen);

    // The picture selected, and selecting one, scrolled into sight (9.4.4).
    QString selected() const;
    void select(const QString &path, bool scrollIntoSight = true);

    // The widths of the columns of Details, as the view's own record of
    // them (9.0.3).
    QByteArray theColumns() const;
    void putTheColumnsBack(const QByteArray &record);

    // The view now on the screen takes the keyboard.
    void takeTheKeyboard();

    // Nothing more is made for it while it is not on the screen.
    void stopAsking();

    // For the tests.
    QAbstractItemView *theViewShown() const;
    const ThumbnailRows *theGrid() const;
    const FolderModel *model() const;
    int theRealEdge() const;
    int theEdgeOnTheScreen() const;
    bool theLineIsShown() const;

signals:
    // Enter, or a double-click on a picture (9.4.2).
    void openThis(const QString &path);

    // A click on a heading of Details (9.0.2).
    void sortAsked(FolderSort sort);

    // One step of Ctrl+wheel (9.0.1).
    void stepTheShape(bool towardsLarger);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

    // **Nothing of the mouse goes through it** to the picture underneath:
    // a wheel the grid has no more room to scroll, or a click on its edge,
    // must not zoom or move the picture behind it.
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void measureTheSizes();
    void showTheRightView();
    void askSoon();
    void askForTheThumbnails();
    void onMade(const QString &path, int realEdge, const QImage &thumbnail);
    void onCouldNotBeMade(const QString &path, int realEdge);
    void openTheSelected();
    void watch(QAbstractItemView *view);

    QSize theShapeFromTheHeader(int row) const;
    QSize theShapeOf(int row) const;

    // The rows that can be seen now, first and last, or -1 and -1.
    QPair<int, int> theRowsOnTheScreen() const;

    ThumbnailMaker *m_maker;
    FolderModel *m_model;
    ThumbnailRows *m_grid;
    QTreeView *m_details;
    QLabel *m_line;
    QStackedLayout *m_views;
    QTimer *m_askSoon;
    QTimer *m_layOutSoon;

    // The shapes of the pictures, from their headers and, where a header
    // said nothing, from their thumbnails (9.2.1).
    PixelSizes *m_shapes = nullptr;
    QHash<QString, QSize> m_shapesFromThumbnails;

    FolderShape m_shape = kFolderShapeToBeginWith;
    bool m_namesUnder = true;
    bool m_nothingIsOpen = false;
    bool m_inFullScreen = false;

    // The size thumbnails are made at now, in real pixels (9.7.1), and the
    // size they are drawn at, in the pixels the desktop counts in.
    int m_realEdge = 0;
    int m_edgeOnTheScreen = 0;

    // The rows whose thumbnails are held, around what is on the screen.
    int m_keptFrom = 0;
    int m_keptTo = -1;

    // What Ctrl+wheel has turned and not yet stepped, so that a touchpad's
    // many small turns step as one notch of a wheel does.
    int m_ctrlWheelTurned = 0;
};
