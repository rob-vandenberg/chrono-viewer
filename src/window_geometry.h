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

#include <QList>
#include <QRect>
#include <QString>

// --- Version ------------------------------------------------------------
// window_geometry.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// One monitor, as this program needs to know it. The geometry is the room a
// window may have on it, in the desktop's own pixels (6.6.1.1).
struct ScreenInfo
{
    QString name;
    QRect availableGeometry;
    bool primary = false;
};

// Where the window goes on a first start, or with nothing remembered:
// 1200 x 800, or four fifths of the monitor if that is smaller, in the
// middle of the monitor the mouse is on (6.6.1).
QRect geometryForFirstStart(const QList<ScreenInfo> &screens, const QString &screenUnderMouse);

// Where a remembered window goes. The same monitor if it is still there,
// pulled inside its edges if it would hang off; the primary monitor at the
// same size if that monitor is gone (6.6). An invalid rectangle comes back
// when nothing usable was remembered, and the caller then asks
// geometryForFirstStart.
QRect geometryForRestore(const QRect &remembered,
                         const QString &rememberedScreen,
                         const QList<ScreenInfo> &screens);
