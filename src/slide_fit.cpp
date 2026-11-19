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

#include "slide_fit.h"

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// slide_fit.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: An Intelligent slide with bars above and below stands in the middle
// v1.0.0: Initial release

namespace {

// To the nearest tenth of a percent, which is where the two decisions of
// Intelligent are made (10.7.9.4): rounding anywhere earlier would move the
// answer by as much as the step it is compared with.
double toATenthOfAPercent(double value)
{
    return std::round(value * 1000.0) / 1000.0;
}

QRectF centred(const QSizeF &size, const QSizeF &screen)
{
    return QRectF((screen.width() - size.width()) / 2.0, (screen.height() - size.height()) / 2.0, size.width(),
                  size.height());
}

} // namespace

QRectF whereTheSlideStands(const QSizeF &picture, const QSizeF &screen, const SlideFit &fit)
{
    if (picture.isEmpty() || screen.isEmpty())
        return QRectF();
    const double pictureWide = picture.width();
    const double pictureHigh = picture.height();
    const double screenWide = screen.width();
    const double screenHigh = screen.height();
    const double contain = std::min(screenWide / pictureWide, screenHigh / pictureHigh);

    switch (fit.mode) {
    case FitMode::Fill:
        return QRectF(QPointF(0.0, 0.0), screen);
    case FitMode::Cover: {
        const double cover = std::max(screenWide / pictureWide, screenHigh / pictureHigh);
        return centred(QSizeF(pictureWide * cover, pictureHigh * cover), screen);
    }
    case FitMode::Contain:
        return centred(QSizeF(pictureWide * contain, pictureHigh * contain), screen);
    case FitMode::Intelligent:
        break;
    }

    // **Intelligent** (10.7.9.4). How far apart the two shapes are, as one
    // number of at least 1.
    const double pictureShape = pictureWide / pictureHigh;
    const double screenShape = screenWide / screenHigh;
    const double apart = std::max(screenShape / pictureShape, pictureShape / screenShape);

    double zoom = 1.0;
    double stretch = 1.0;
    if (toATenthOfAPercent(apart) > 1.0) {
        const double zoomAtMost = 1.0 + std::max(0, fit.maxZoom) / 100.0;
        const double stretchAtMost = 1.0 + std::max(0, fit.maxStretch) / 100.0;

        // Least distortion is the even split; where that stretches too
        // far, the stretch goes to its limit and the zoom makes up only
        // what is still missing.
        const double even = std::sqrt(apart);
        if (even <= stretchAtMost) {
            zoom = even;
            stretch = even;
        } else {
            stretch = stretchAtMost;
            zoom = std::min(apart / stretch, zoomAtMost);
        }

        // A bar wider than the person allows means it cannot be done well,
        // and the picture is simply contained.
        const double gapLeft = toATenthOfAPercent(std::max(0.0, 1.0 - zoom * stretch / apart));
        if (gapLeft > std::max(0, fit.maxGap) / 100.0) {
            zoom = 1.0;
            stretch = 1.0;
        }
    }

    double wide = pictureWide * contain * zoom;
    double high = pictureHigh * contain * zoom;
    if (pictureShape < screenShape)
        wide *= stretch; // the width was the short side
    else if (pictureShape > screenShape)
        high *= stretch;

    // **Centred across, and anchored down where it is cut off**: the point
    // that far down the picture stands that far down the screen. A picture
    // that leaves bars above and below stands in the middle, with equal
    // bars, by the owner's word of 19 November 2026.
    if (high <= screenHigh)
        return QRectF((screenWide - wide) / 2.0, (screenHigh - high) / 2.0, wide, high);
    const double anchor = std::clamp(fit.anchor, 0, 100) / 100.0;
    return QRectF((screenWide - wide) / 2.0, anchor * (screenHigh - high), wide, high);
}
