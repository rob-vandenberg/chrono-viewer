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

#include "edge_bands.h"

// --- Version ------------------------------------------------------------
// edge_bands.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

EdgeBands edgeBandsFor(const QSize &area, qreal scale)
{
    EdgeBands bands;
    if (area.width() <= 0 || area.height() <= 0)
        return bands;

    const qreal howLarge = scale > 0 ? scale : 1.0;
    const int narrowest = qRound(kNarrowestBand * howLarge);
    const int widest = qRound(kWidestBand * howLarge);

    int width = area.width() / 8;
    width = qMax(width, narrowest);
    width = qMin(width, widest);

    // Where the two would meet or overlap there are none at all (7.11.3.1).
    if (area.width() <= 2 * width)
        return bands;

    bands.left = QRect(0, 0, width, area.height());
    bands.right = QRect(area.width() - width, 0, width, area.height());
    return bands;
}
