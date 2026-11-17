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

#include <QRect>
#include <QSize>

// --- Version ------------------------------------------------------------
// edge_bands.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// The person can step through the folder by clicking the left or right edge
// of the picture (7.11). This works out where those two bands lie.
//
// A band is the full height of the picture area and one eighth of its width,
// never less than 60 and never more than 160 of the desktop's own pixels at
// a scale of 100%, growing with the scale (7.11.3). It is the area's edge
// and not the picture's: a picture smaller than the window is centred with
// background either side, and the band lies over both (7.11.3.1).
struct EdgeBands
{
    QRect left;   // empty when there are none
    QRect right;  // empty when there are none

    bool areThere() const { return !left.isEmpty() && !right.isEmpty(); }
};

constexpr int kNarrowestBand = 60;
constexpr int kWidestBand = 160;

// `area` is the picture area: the window without its menu bar, its status
// bar and its strip. `scale` is how large the program draws itself (6.9),
// where 1.0 is 100%.
//
// Where the two bands would meet or overlap — a picture area no wider than
// twice a band — there are no bands at all, and the window is simply too
// small for them (7.11.3.1).
EdgeBands edgeBandsFor(const QSize &area, qreal scale = 1.0);
