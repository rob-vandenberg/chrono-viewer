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

#include "program_scale.h"

#include <QDataStream>
#include <QIODevice>
#include <QSizeF>

#include "settings.h"

#include <QByteArray>
#include <QRect>
#include <QScreen>
#include <QWidget>

// --- Version ------------------------------------------------------------
// remembered_window.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The size kept as at 100%, with the maximized or full-screen state; the old format still read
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

namespace {

// What a window kept from 2.0.74 on starts with: its place, and its size as
// it is at 100%, so it opens at the right size at every scale
// (application-requirements.md 2.3 item 6). Anything else is a size kept by
// an older version, whole, at the scale of then.
const QByteArray kAtFullScale = QByteArrayLiteral("chrono-viewer-window-at-100");

} // namespace

void putItBack(QWidget *window, const Settings &settings, const QString &name)
{
    if (!window)
        return;

    const QByteArray remembered = settings.theGeometryOf(name);
    if (remembered.isEmpty())
        return;

    if (remembered.startsWith(kAtFullScale)) {
        QDataStream reading(remembered.mid(kAtFullScale.size()));
        QPoint place;
        QSizeF atFullScale;
        reading >> place >> atFullScale;
        if (reading.status() != QDataStream::Ok || atFullScale.isEmpty())
            return;
        // Maximized or full screen, as it was left; its normal size under it.
        int state = 0;
        if (!reading.atEnd())
            reading >> state;
        window->resize((atFullScale * chrono_viewer::programScale() / 100.0).toSize());
        window->move(place);
        holdItToTheMonitor(window);
        const Qt::WindowStates leftAs = Qt::WindowStates(state) & (Qt::WindowMaximized | Qt::WindowFullScreen);
        if (reading.status() == QDataStream::Ok && leftAs != Qt::WindowNoState)
            window->setWindowState(window->windowState() | leftAs);
        return;
    } else if (!window->restoreGeometry(remembered)) {
        return;
    }

    holdItToTheMonitor(window);
}

void rememberIt(const QWidget *window, Settings &settings, const QString &name)
{
    if (!window)
        return;
    QByteArray kept = kAtFullScale;
    QDataStream writing(&kept, QIODevice::Append);
    // A maximized or full-screen window keeps its normal place and size, and
    // the state it was left in, as the format before 2.0.74 did.
    const bool notNormal = window->windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen);
    // The place is the frame's, as move() takes it; the normal geometry is
    // the inside's, so the frame's offset is added back to it.
    const QPoint frame = window->pos() - window->geometry().topLeft();
    const QRect normal = notNormal && window->normalGeometry().isValid()
                             ? window->normalGeometry().translated(frame)
                             : QRect(window->pos(), window->size());
    writing << normal.topLeft() << QSizeF(normal.size()) * 100.0 / chrono_viewer::programScale()
            << int(window->windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen));
    settings.setTheGeometryOf(name, kept);
}

} // namespace RememberedWindow
