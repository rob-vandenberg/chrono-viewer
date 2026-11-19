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

#include "slide_fit.h"

#include <QColor>
#include <QList>
#include <QString>

// --- Version ------------------------------------------------------------
// slideshow_settings.h 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.2: The slideshow's background color and its four fit modes
// v1.0.1: The largest font size is 144 points
// v1.0.0: Initial release

// **The six places a text of the slideshow can stand** (10.7.8).
enum class Corner
{
    TopLeft,
    TopCenter,
    TopRight,
    BottomLeft,
    BottomCenter,
    BottomRight
};

// **The change from one picture to the next** (10.7.7), in the order the
// Slideshow page lists them.
enum class Transition
{
    None,
    Random,
    Fade,
    FadeThroughBlack,
    Push,
    SlideOver,
    Wipe,
    ZoomIn,
    ZoomOut,
    Dissolve,
    Circle,
    Blinds
};

// Every transition, in the page's order, and the ten that Random chooses
// among: every one but None and Random itself.
const QList<Transition> &everyTransition();
const QList<Transition> &theTransitionsRandomChoosesFrom();

// **How one text over the picture looks** (10.7.8): whether it is shown,
// where, and in what letters. The shadow and the outline are black.
struct TextLook
{
    bool shown = false;
    Corner corner = Corner::TopRight;
    QString typeface; // empty: the program's own
    QColor colour = Qt::white;
    int pointSize = 16;
    int weight = 400; // QFont::Normal
    bool shadow = true;
    bool outline = false;
    int opacity = 100; // percent, the shadow and the outline with it

    bool operator==(const TextLook &other) const = default;
};

// **The Slideshow page** (13.4.1), whole.
struct SlideshowSettings
{
    static constexpr int kFewestSeconds = 1;
    static constexpr int kMostSeconds = 600;
    static constexpr int kShortestTransition = 100;  // milliseconds
    static constexpr int kLongestTransition = 3000;
    static constexpr int kSmallestPoints = 6;
    static constexpr int kLargestPoints = 144;

    int seconds = 5;
    bool loop = true;
    Transition transition = Transition::Fade;
    int transitionMilliseconds = 500;
    bool startInFullScreen = true;
    bool keepTheScreenAwake = true;

    // **How the picture fills the screen, and the color around it**
    // (10.7.9), by the owner's word of 19 November 2026.
    SlideFit fit;

    // How strongly the pause mark is drawn, in percent (10.7.2).
    int pauseMarkOpacity = 100;

    TextLook countdown = theLookToBeginWith(Corner::TopRight);
    TextLook fileName = theLookToBeginWith(Corner::BottomLeft);
    TextLook details = theLookToBeginWith(Corner::BottomRight);

    static TextLook theLookToBeginWith(Corner corner)
    {
        TextLook look;
        look.corner = corner;
        return look;
    }

    bool operator==(const SlideshowSettings &other) const = default;
};

// The weights the page offers, as QFont weights.
const QList<int> &theWeightsOffered();

// Names a machine reads, for the settings file. Deliberately not translatable
// (16.7.4). A name that is not known gives nothing, and the caller keeps what
// it starts as (13.8).
QString nameOfCorner(Corner corner);
bool cornerFromName(const QString &name, Corner *corner);
QString nameOfTransition(Transition transition);
bool transitionFromName(const QString &name, Transition *transition);
QString nameOfFitMode(FitMode mode);
bool fitModeFromName(const QString &name, FitMode *mode);
