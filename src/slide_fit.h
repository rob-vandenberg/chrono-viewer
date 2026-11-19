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

#include <QColor>
#include <QRectF>
#include <QSizeF>

// --- Version ------------------------------------------------------------
// slide_fit.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **How a picture of the slideshow fills the screen** (10.7.9): the four
// modes of the owner's own slideshow card, one for one.
enum class FitMode
{
    Cover,
    Contain,
    Fill,
    Intelligent
};

// The mode, Intelligent's four numbers as percentages, and the color of
// whatever the picture leaves uncovered.
struct SlideFit
{
    static constexpr int kMostZoom = 100;
    static constexpr int kMostStretch = 100;
    static constexpr int kMostGap = 50;

    FitMode mode = FitMode::Contain;
    int maxZoom = 40;
    int maxStretch = 20;
    int maxGap = 0;
    int anchor = 33; // from the top: 50 is the middle
    QColor background = Qt::black;

    bool operator==(const SlideFit &other) const = default;
};

// **Where a picture of this size stands in a screen of that size**, in the
// screen's own units. It may reach past the screen's edges: what lies
// outside is cut off. Nothing where either size is empty.
QRectF whereTheSlideStands(const QSizeF &picture, const QSizeF &screen, const SlideFit &fit);
