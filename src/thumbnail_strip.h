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

#include <QList>
#include <QPoint>
#include <QString>
#include <QWidget>

// --- Version ------------------------------------------------------------
// thumbnail_strip.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The marked picture kept in sight when the width or the size changes
// v1.0.0: Initial release

class FolderModel;
class QListView;
class QTimer;
class ThumbnailMaker;

// **The strip under the picture** (9.10): one row of thumbnails of the
// folder being browsed, 64 pixels at 100% and growing with the program's
// size, with no names, in the order of the whole program (9.10.4). The
// picture being shown is marked, and kept in sight (9.10.1).
//
// **It answers no key** (chapter 11): it never takes the keyboard. Of the
// mouse, a single click opens a picture, and the wheel and dragging scroll
// it (9.10.3); nothing of the mouse goes through it to the picture, so a
// click on it never starts a video and a double-click on it never enters or
// leaves full screen (9.9). The back and forward buttons of a mouse go on to
// the window, as they do everywhere.
//
// **Nothing is read for it while it is not on the screen** (9.10.5): it
// asks its maker for thumbnails only while it is shown, what is on the
// screen first (9.10.6), and asks for nothing the moment it is hidden.
class ThumbnailStrip : public QWidget
{
    Q_OBJECT

public:
    explicit ThumbnailStrip(ThumbnailMaker *maker, QWidget *parent = nullptr);
    ~ThumbnailStrip() override;

    // The pictures of the folder, in the order being used (8.2), and the
    // one on the screen, which is marked and scrolled into sight. An empty
    // list leaves the strip empty, saying nothing (9.10.2.4).
    void takeTheFolder(const QList<FolderEntry> &entries, const QString &onTheScreen);

    // Another picture is on the screen: it is marked, and the strip scrolls
    // only as far as it must to keep it in sight — not at all when it was
    // opened by a click on the strip itself (9.10.3).
    void markThis(const QString &path);
    QString marked() const;

    // In full screen it lies half-transparent over the picture (9.10.2.2);
    // in a window it stands on the window's own colour.
    void setInFullScreen(bool inFullScreen);
    bool inFullScreen() const;

    // How tall it is, for the window that places it.
    QSize sizeHint() const override;

    // For the tests.
    const FolderModel *model() const;
    QListView *theRow() const;
    int theRealEdge() const;
    int theEdgeOnTheScreen() const;

signals:
    // A single click on a thumbnail (9.10.3).
    void openThis(const QString &path);

    // Its height changed with the program's size (6.9), so the window
    // places it again.
    void itsHeightChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

    // **Nothing of the mouse goes through it** to the picture underneath,
    // but the back and forward buttons, which are the window's (chapter 11).
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void measureTheSizes();
    void askSoon();
    void askForTheThumbnails();
    void stopAsking();
    void onMade(const QString &path, int realEdge, const QImage &thumbnail);
    void onCouldNotBeMade(const QString &path, int realEdge);
    void scrollBy(int pixels);
    void putTheMarkOn(const QString &path, bool scrollIntoSight, bool toTheMiddle);

    // Scrolls only as far as it must to show the marked picture again, after
    // the strip's width or the size of its thumbnails changed (9.10.1).
    void keepTheMarkInSight();

    // Scrolls so that one thumbnail is wholly seen, in the middle or only as
    // far as it must.
    void bringIntoSight(int which, bool toTheMiddle);

    // The thumbnails that can be seen now, first and last, or -1 and -1.
    QPair<int, int> theOnesOnTheScreen() const;

    ThumbnailMaker *m_maker;
    FolderModel *m_model;
    QListView *m_row;
    QTimer *m_askSoon;

    bool m_inFullScreen = false;

    // The size thumbnails are made at, in real pixels (9.7.1), and the size
    // they are drawn at, in the pixels the desktop counts in.
    int m_realEdge = 0;
    int m_edgeOnTheScreen = 0;
    int m_cellEdge = 0;

    // The thumbnails held, around what is on the screen.
    int m_keptFrom = 0;
    int m_keptTo = -1;

    // **The picture opened by a click on the strip**, which is already in
    // sight where the person clicked it: the strip stays as it is (9.10.3).
    QString m_openedByAClick;

    // Dragging scrolls it: where the press was, and where the strip stood.
    bool m_pressed = false;
    bool m_dragging = false;
    bool m_afterADoubleClick = false;
    QPoint m_pressedAt;
    int m_scrolledWhenPressed = 0;
};
