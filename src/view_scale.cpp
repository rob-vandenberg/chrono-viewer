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

#include "view_scale.h"

#include <QtGlobal>

// --- Version ------------------------------------------------------------
// view_scale.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// Two scales count as the same when they are this close. A thousandth is
// finer than any screen can show and coarser than the rounding of a
// multiplication, so a snap neither sticks nor is missed.
constexpr double kTheSameScale = 0.001;

bool theSame(double one, double other)
{
    return qAbs(one - other) < kTheSameScale;
}

// A scale the zoom passes on its way from one to the other.
bool passedOnTheWay(double from, double to, double mark)
{
    if (theSame(from, mark))
        return false; // it is already there; it does not pass it again
    return (from < mark && to >= mark) || (from > mark && to <= mark);
}

} // namespace

QString nameOfHowAPictureOpens(HowAPictureOpens how)
{
    switch (how) {
    case HowAPictureOpens::Fit:
        return QStringLiteral("fit");
    case HowAPictureOpens::ActualSize:
        return QStringLiteral("actual_size");
    case HowAPictureOpens::APercentage:
        return QStringLiteral("a_percentage");
    case HowAPictureOpens::KeepTheLastZoom:
        return QStringLiteral("keep_the_last_zoom");
    case HowAPictureOpens::FitNeverEnlarging:
        break;
    }
    return QStringLiteral("fit_never_enlarging");
}

HowAPictureOpens howAPictureOpensFromName(const QString &name, HowAPictureOpens fallback)
{
    if (name == QLatin1String("fit_never_enlarging"))
        return HowAPictureOpens::FitNeverEnlarging;
    if (name == QLatin1String("fit"))
        return HowAPictureOpens::Fit;
    if (name == QLatin1String("actual_size"))
        return HowAPictureOpens::ActualSize;
    if (name == QLatin1String("a_percentage"))
        return HowAPictureOpens::APercentage;
    if (name == QLatin1String("keep_the_last_zoom"))
        return HowAPictureOpens::KeepTheLastZoom;
    return fallback;
}

double theFillingScale(const QSize &picture, const QSize &room)
{
    if (picture.isEmpty() || room.isEmpty())
        return 1.0;

    const double across = double(room.width()) / double(picture.width());
    const double down = double(room.height()) / double(picture.height());
    return zoomHeldToItsLimits(qMin(across, down));
}

double theFittingScale(const QSize &picture, const QSize &room)
{
    // Shrunk if it is larger, its own size if it is smaller (7.1.1.3).
    return qMin(1.0, theFillingScale(picture, room));
}

double scaleAPictureOpensAt(HowAPictureOpens how,
                            double theirPercentage,
                            const QSize &picture,
                            const QSize &room,
                            double last)
{
    switch (how) {
    case HowAPictureOpens::Fit:
        return theFillingScale(picture, room);
    case HowAPictureOpens::ActualSize:
        return 1.0;
    case HowAPictureOpens::APercentage:
        return zoomHeldToItsLimits(theirPercentage / 100.0);
    case HowAPictureOpens::KeepTheLastZoom:
        // The first picture of a session has nothing to carry, and neither
        // has one opened after a picture that could not be read (7.1.0.5),
        // so the fitting scale stands in (7.1.1.4).
        return last > 0.0 ? zoomHeldToItsLimits(last) : theFittingScale(picture, room);
    case HowAPictureOpens::FitNeverEnlarging:
        break;
    }
    return theFittingScale(picture, room);
}

double zoomHeldToItsLimits(double zoom)
{
    return qBound(kSmallestZoom, zoom, kLargestZoom);
}

double zoomAStepFrom(double zoom, bool inwards, double step, double theFittingScaleIs)
{
    if (step <= 1.0)
        return zoomHeldToItsLimits(zoom);

    const double asked = inwards ? zoom * step : zoom / step;
    const double wanted = zoomHeldToItsLimits(asked);

    // Passing 100% either way snaps to it once (7.3.4); passing the fitting
    // scale snaps to it on the way out (7.3.5).
    //
    // The fitting scale is never above 100% — 7.1.1.3 shrinks a large
    // picture and leaves a small one at its own size — so on the way out
    // 100% is always the one met first, and asking for it first is all that
    // 7.3.6 needs: where the two are the same scale, which is every picture
    // smaller than the window, that is **one** snap and one stop, never two.
    if (passedOnTheWay(zoom, wanted, 1.0))
        return 1.0;
    if (!inwards && theFittingScaleIs > 0.0 && passedOnTheWay(zoom, wanted, theFittingScaleIs))
        return theFittingScaleIs;

    return wanted;
}
