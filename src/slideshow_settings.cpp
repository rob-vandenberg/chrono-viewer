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

#include "slideshow_settings.h"

#include <QFont>

#include <array>
#include <utility>

// --- Version ------------------------------------------------------------
// slideshow_settings.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The slideshow's background color and its four fit modes
// v1.0.0: Initial release

namespace {

constexpr std::array<std::pair<Corner, const char *>, 6> kCorners{{
    {Corner::TopLeft, "top_left"},
    {Corner::TopCenter, "top_center"},
    {Corner::TopRight, "top_right"},
    {Corner::BottomLeft, "bottom_left"},
    {Corner::BottomCenter, "bottom_center"},
    {Corner::BottomRight, "bottom_right"},
}};

constexpr std::array<std::pair<Transition, const char *>, 12> kTransitions{{
    {Transition::None, "none"},
    {Transition::Random, "random"},
    {Transition::Fade, "fade"},
    {Transition::FadeThroughBlack, "fade_through_black"},
    {Transition::Push, "push"},
    {Transition::SlideOver, "slide_over"},
    {Transition::Wipe, "wipe"},
    {Transition::ZoomIn, "zoom_in"},
    {Transition::ZoomOut, "zoom_out"},
    {Transition::Dissolve, "dissolve"},
    {Transition::Circle, "circle"},
    {Transition::Blinds, "blinds"},
}};

constexpr std::array<std::pair<FitMode, const char *>, 4> kFitModes{{
    {FitMode::Cover, "cover"},
    {FitMode::Contain, "contain"},
    {FitMode::Fill, "fill"},
    {FitMode::Intelligent, "intelligent"},
}};

} // namespace

QString nameOfFitMode(FitMode mode)
{
    for (const auto &one : kFitModes) {
        if (one.first == mode)
            return QLatin1String(one.second);
    }
    return QString();
}

bool fitModeFromName(const QString &name, FitMode *mode)
{
    for (const auto &one : kFitModes) {
        if (name == QLatin1String(one.second)) {
            *mode = one.first;
            return true;
        }
    }
    return false;
}

const QList<Transition> &everyTransition()
{
    static const QList<Transition> every = [] {
        QList<Transition> all;
        for (const auto &one : kTransitions)
            all.append(one.first);
        return all;
    }();
    return every;
}

const QList<Transition> &theTransitionsRandomChoosesFrom()
{
    static const QList<Transition> ten = [] {
        QList<Transition> some;
        for (const auto &one : kTransitions) {
            if (one.first != Transition::None && one.first != Transition::Random)
                some.append(one.first);
        }
        return some;
    }();
    return ten;
}

const QList<int> &theWeightsOffered()
{
    static const QList<int> weights{QFont::Light, QFont::Normal, QFont::Medium,
                                    QFont::DemiBold, QFont::Bold, QFont::Black};
    return weights;
}

QString nameOfCorner(Corner corner)
{
    for (const auto &one : kCorners) {
        if (one.first == corner)
            return QLatin1String(one.second);
    }
    return QString();
}

bool cornerFromName(const QString &name, Corner *corner)
{
    for (const auto &one : kCorners) {
        if (name == QLatin1String(one.second)) {
            *corner = one.first;
            return true;
        }
    }
    return false;
}

QString nameOfTransition(Transition transition)
{
    for (const auto &one : kTransitions) {
        if (one.first == transition)
            return QLatin1String(one.second);
    }
    return QString();
}

bool transitionFromName(const QString &name, Transition *transition)
{
    for (const auto &one : kTransitions) {
        if (name == QLatin1String(one.second)) {
            *transition = one.first;
            return true;
        }
    }
    return false;
}
