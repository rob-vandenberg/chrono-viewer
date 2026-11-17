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

#include "window_geometry.h"

// --- Version ------------------------------------------------------------
// window_geometry.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

constexpr int kFirstStartWidth = 1200;
constexpr int kFirstStartHeight = 800;

int indexOfScreen(const QList<ScreenInfo> &screens, const QString &name)
{
    if (name.isEmpty())
        return -1;
    for (int i = 0; i < screens.size(); ++i) {
        if (screens.at(i).name == name)
            return i;
    }
    return -1;
}

int indexOfPrimaryScreen(const QList<ScreenInfo> &screens)
{
    for (int i = 0; i < screens.size(); ++i) {
        if (screens.at(i).primary)
            return i;
    }
    return screens.isEmpty() ? -1 : 0;
}

// Never larger than the monitor, and never hanging off its edges.
QRect pulledInside(const QRect &rect, const QRect &area)
{
    if (!area.isValid() || area.isEmpty())
        return rect;

    QRect result = rect;
    result.setWidth(qMin(result.width(), area.width()));
    result.setHeight(qMin(result.height(), area.height()));

    int x = result.x();
    int y = result.y();
    x = qMin(x, area.right() - result.width() + 1);
    x = qMax(x, area.left());
    y = qMin(y, area.bottom() - result.height() + 1);
    y = qMax(y, area.top());
    result.moveTo(x, y);
    return result;
}

QRect centredOn(const QSize &size, const QRect &area)
{
    QRect result(QPoint(0, 0), size);
    result.moveCenter(area.center());
    return pulledInside(result, area);
}

} // namespace

QRect geometryForFirstStart(const QList<ScreenInfo> &screens, const QString &screenUnderMouse)
{
    if (screens.isEmpty())
        return QRect(0, 0, kFirstStartWidth, kFirstStartHeight);

    int index = indexOfScreen(screens, screenUnderMouse);
    if (index < 0)
        index = indexOfPrimaryScreen(screens);

    const QRect area = screens.at(index).availableGeometry;
    if (!area.isValid() || area.isEmpty())
        return QRect(0, 0, kFirstStartWidth, kFirstStartHeight);

    const int width = qMin(kFirstStartWidth, (area.width() * 4) / 5);
    const int height = qMin(kFirstStartHeight, (area.height() * 4) / 5);
    return centredOn(QSize(qMax(width, 1), qMax(height, 1)), area);
}

QRect geometryForRestore(const QRect &remembered,
                         const QString &rememberedScreen,
                         const QList<ScreenInfo> &screens)
{
    if (!remembered.isValid() || remembered.isEmpty())
        return QRect();
    if (screens.isEmpty())
        return remembered;

    const int index = indexOfScreen(screens, rememberedScreen);
    if (index >= 0)
        return pulledInside(remembered, screens.at(index).availableGeometry);

    // The monitor it was left on is no longer there: the primary one, at the
    // same size, pulled inside its edges if it would hang off (6.6).
    const int primary = indexOfPrimaryScreen(screens);
    if (primary < 0)
        return remembered;
    return pulledInside(remembered, screens.at(primary).availableGeometry);
}
