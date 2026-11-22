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

// --- Version ------------------------------------------------------------
// program_scale.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: Steps of 5%, marks every 25%, and a click on the groove still 50%
// v1.0.0: Initial release

class QApplication;

// **How large the program draws itself** (6.9): the person's own choice,
// from 50% to 400%, with 100% meaning the size the desktop itself uses. A
// machine already scaling everything by 150% is therefore followed at 100%
// here, and nothing is doubled (6.9.1).
constexpr int kSmallestProgramScale = 50;
constexpr int kLargestProgramScale = 400;

// **The slider goes in steps of 5%**, and shows a mark every 25% (6.9.1),
// by the owner's word of 22 November 2026. A click on the groove goes 50%.
constexpr int kProgramScaleStep = 5;
constexpr int kProgramScaleMarkEvery = 25;
constexpr int kProgramScalePageStep = 50;

// What a machine that has never run this program starts with.
constexpr int kProgramScaleToBeginWith = 100;

// Nothing beyond the two ends of 6.9.1, and always a step of 5%: a value
// between two steps goes to the nearer one (133% is 135%).
int programScaleHeldToItsLimits(int percent);

// Puts a scale in use, at once, on every window of the program (6.9.4).
//
// **What scales is the size of the program's own words and controls**, and
// what never scales is the picture (6.9.3): the picture is drawn in the real
// pixels of the screen, which this does not touch, so "actual size" stays
// true and a double-click still lands where the person clicked.
//
// Underneath it is the size of the program's font: Qt lays menus, bars,
// buttons and dialogs out from the font's own metrics, so a font a half
// larger makes all of them a half larger, with no window reopened and
// nothing restarted. **The desktop's own size is remembered on the first
// call** and every later call works from that, so putting 150% in use twice
// does not make 225%.
void putTheProgramScaleInUse(QApplication *application, int percent);

// The scale that is in use now, as a percentage. For the window, which must
// measure some of its own places again when it changes (6.9.3.1).
int theProgramScaleInUse();
