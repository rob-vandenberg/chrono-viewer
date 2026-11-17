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


#include "remembered_window.h"

#include "settings.h"

#include <QByteArray>
#include <QRect>
#include <QScreen>
#include <QWidget>

// --- Version ------------------------------------------------------------
// remembered_window.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// A window is never put back larger than the monitor it lands on, nor
// anywhere it cannot be reached. Qt's own restoring already knows which
// monitor it was on; this is what is left: a screen that has since become
// smaller, or a program drawn larger than it was.
void holdItToTheMonitor(QWidget *window)
{
    const QScreen *screen = window->screen();
    if (!screen)
        return;

    const QRect room = screen->availableGeometry();
    QRect where = window->frameGeometry();

    where.setWidth(qMin(where.width(), room.width()));
    where.setHeight(qMin(where.height(), room.height()));

    if (where.right() > room.right())
        where.moveRight(room.right());
    if (where.bottom() > room.bottom())
        where.moveBottom(room.bottom());
    if (where.left() < room.left())
        where.moveLeft(room.left());
    if (where.top() < room.top())
        where.moveTop(room.top());

    if (where == window->frameGeometry())
        return;

    // The frame is what was measured, and what is set is the window inside
    // it, so the difference between the two is taken off.
    const QRect inside = window->geometry();
    const QRect frame = window->frameGeometry();
    const int atTheLeft = inside.left() - frame.left();
    const int atTheTop = inside.top() - frame.top();
    const int acrossTheFrame = frame.width() - inside.width();
    const int downTheFrame = frame.height() - inside.height();

    window->setGeometry(where.left() + atTheLeft,
                        where.top() + atTheTop,
                        qMax(1, where.width() - acrossTheFrame),
                        qMax(1, where.height() - downTheFrame));
}

} // namespace

namespace RememberedWindow {

void putItBack(QWidget *window, const Settings &settings, const QString &name)
{
    if (!window)
        return;

    const QByteArray remembered = settings.theGeometryOf(name);
    if (remembered.isEmpty())
        return;

    if (!window->restoreGeometry(remembered))
        return;

    holdItToTheMonitor(window);
}

void rememberIt(const QWidget *window, Settings &settings, const QString &name)
{
    if (!window)
        return;
    settings.setTheGeometryOf(name, window->saveGeometry());
}

} // namespace RememberedWindow
