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

#include <QString>
#include <QWidget>

// --- Version ------------------------------------------------------------
// message_line.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The line stands above the strip in full screen
// v1.0.1: A message that offers something to open, which stands until the person moves on
// v1.0.0: Initial release

class QTimer;

// How long a message stands before it fades (14.1.1). **Written once
// here**, because the status bar and this line say the same thing for the
// same eight seconds (10.3.1).
constexpr int kHowLongAMessageStands = 8000;

// The line of text over the picture (10.3.1).
//
// Whenever the status bar is not on the screen — in full screen, and
// equally in an ordinary window whose status bar the person turned off with
// Ctrl+I — everything that would have been said there is said here instead,
// at the bottom of the picture, for the same eight seconds, and then fades.
// **A person is never left without the message.** The busy mark of 7.7
// appears here too.
//
// It keeps itself across the bottom of the widget it is given, so nothing
// else has to put it anywhere, and it is transparent to the mouse: a click
// or a double-click over it reaches the picture underneath.
class MessageLine : public QWidget
{
    Q_OBJECT

public:
    explicit MessageLine(QWidget *overThePicture);

    // Shown as plain text and cut, because the words came from somebody
    // else — a file's name, a path out of a sheet, what the system said
    // (14.10).
    void say(const QString &words);

    // **A message with something to open behind it** (16.8.5): a newer
    // version that was found. It stands until the person does something
    // else rather than fading after eight seconds, it never takes the
    // keyboard, and a click on it opens what it offers. While such a
    // message stands, and only then, this line takes the mouse.
    void sayAndOffer(const QString &words);

    bool somethingIsOffered() const;

    // Nothing to say: the line is not there at all.
    void clearIt();

    QString wordsNow() const;

    // The small busy mark of 7.7, which stands here while the status bar is
    // not on the screen.
    void showTheBusyMark(bool being);
    bool theBusyMarkIsShown() const;

    // How visible it is at this moment, which is one while it stands and
    // falls to nothing as it fades.
    qreal howVisible() const;

    // **What lies over the bottom of the picture** in full screen: the strip
    // (9.10.2.2). The line stands above it, never under it, so a message is
    // never hidden by it.
    void setRoomTakenBelow(int pixels);

signals:
    // The person clicked the message that offered something (16.8.5).
    void theOfferWasClicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void putItselfAtTheBottom();
    void showOrHide();
    void fadeAStep();

    QString m_words;
    int m_roomTakenBelow = 0;
    bool m_busy = false;
    bool m_offering = false;
    qreal m_howVisible = 1.0;
    QTimer *m_stands = nullptr;
    QTimer *m_fades = nullptr;
};
