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

#include <QSize>
#include <QString>

// --- Version ------------------------------------------------------------
// view_scale.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// The arithmetic of the view: what scale a picture is shown at, and what one
// step of the zoom does. None of it touches a screen or a picture, so all of
// it can be held to the brief on its own.
//
// Everywhere here a scale of 1.0 means **one pixel of the picture on one
// real pixel of the screen** — the real pixels, not the larger ones a
// high-DPI screen pretends to have (7.2.1). The room a picture has is
// therefore given in real pixels too.

// Zoom runs from 1% to 1600%; beyond either end nothing happens (7.2).
constexpr double kSmallestZoom = 0.01;
constexpr double kLargestZoom = 16.0;

// Zoom in multiplies by this, zoom out divides by it (7.3.1).
constexpr double kAStep = 1.5;

// While a key stays down, and for one notch of the wheel, every step is a
// smaller one, so that holding the key zooms smoothly instead of jumping
// (7.3.2, 7.3.3.1).
constexpr double kASmallerStep = 1.1;

// What a picture opens at: the person's choice (7.1), remembered (13.3).
enum class HowAPictureOpens
{
    FitNeverEnlarging, // a larger picture shrunk to fit, a smaller one at its own size
    Fit,               // as large as the window allows, enlarging a small picture
    ActualSize,        // 100%
    APercentage,       // a percentage of the person's own
    KeepTheLastZoom    // the zoom carries from one picture to the next
};

// The words these are kept under in the settings. A machine reads them, so
// they are deliberately not translatable (16.7.4).
QString nameOfHowAPictureOpens(HowAPictureOpens how);
HowAPictureOpens howAPictureOpensFromName(const QString &name,
                                          HowAPictureOpens fallback
                                          = HowAPictureOpens::FitNeverEnlarging);

// **The fitting scale**: the scale at which the picture just fits the room —
// shrunk if it is larger, its own size if it is smaller. It does not change
// with the setting of 7.1, and it is what the snaps of 7.3.5 catch
// (7.1.1.3).
double theFittingScale(const QSize &picture, const QSize &room);

// Fit to window as a command of its own, which **enlarges** a small picture
// to fill the window, up to the limit of 7.2 (7.1.1.2).
double theFillingScale(const QSize &picture, const QSize &room);

// What this picture opens at, under each of the five choices (7.1). `last`
// is the scale the picture before it stood at, used only by
// KeepTheLastZoom; where there was none, the fitting scale stands in,
// because that is the only thing it could sensibly mean (7.1.1.4).
double scaleAPictureOpensAt(HowAPictureOpens how,
                            double theirPercentage,
                            const QSize &picture,
                            const QSize &room,
                            double last = 0.0);

// Nothing beyond the two ends of 7.2.
double zoomHeldToItsLimits(double zoom);

// One step of the zoom, with the snaps of 7.3.4 to 7.3.6.
//
// Passing 100% on the way in or out snaps to exactly 100% once, so that
// actual size is easy to land on. Passing the fitting scale on the way out
// snaps to it once, for the same reason. Where the two are the same — every
// picture smaller than the window — it is **one** snap and one stop, never
// two.
double zoomAStepFrom(double zoom, bool inwards, double step, double theFittingScaleIs);
