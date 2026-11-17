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

#include <QWidget>

// --- Version ------------------------------------------------------------
// video_mark.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The smallest size is the class's own, and the comment says how tall it is in the bar
// v1.0.1: Four times as large over the picture, and a button standing on the status bar
// v1.0.0: Initial release

// **The mark that says this picture carries a video.**
//
// It stands in two places and is the same thing in both: at the right of
// the status bar, reversed — black on white in the dark theme, white on
// black in the light one — and, whenever the status bar is not on the
// screen, in the top right corner of the picture itself, see-through so
// that it never hides what is under it.
//
// **It is drawn here**, not taken from the desktop's icons, so that it is
// the same on both systems and needs no icon theme to be there. In the
// status bar it is as tall as the bar; over the picture it is four times
// a line of words. Both grow with the program's own size (6.9).
//
// A click on it plays the video from its beginning, as the key does.
class VideoMark : public QWidget
{
    Q_OBJECT

public:
    explicit VideoMark(QWidget *parent = nullptr);

    // The smallest it is ever drawn, so that it stays a picture of
    // something.
    static constexpr int kSmallestMark = 8;

    // Over the picture it is see-through and has no plate behind it; in
    // the status bar it is a solid reversed plate.
    void setItIsOverThePicture(bool over);

    QSize sizeHint() const override;

signals:
    void clicked();

    // The pointer has moved over this mark. It stands over the picture,
    // which hides the pointer after two seconds of stillness (10.4), and a
    // widget takes the movement that happens over it: without this the
    // pointer would go out under the person's hand and not come back.
    void thePointerMovedOverIt();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    bool m_overThePicture = false;
    bool m_theReleaseAfterADoubleClick = false;
};
