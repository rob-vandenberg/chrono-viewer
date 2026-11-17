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

#include "video_player.h"

#include <QString>
#include <QVector>

// --- Version ------------------------------------------------------------
// players_here.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: Players found through .avi, .mp4, .mpg and .mkv, in every place Windows keeps them; never .ts
// v1.0.0: Initial release

// **Every program on this machine that opens a video**, the same ones the
// file manager offers under Open with.
//
// It is not the same question as "which players do we know how to drive".
// The settings page lists them all, by the owner's word of 17 November
// 2026, and marks the ones we cannot tell a moment to: those start the
// video at its beginning, which the person is told in so many words rather
// than left to discover.
struct APlayerHere
{
    QString name;     // what the person sees, for example "VLC media player"
    QString program;  // the whole path of the program on this machine

    // Whether this program is one of the players whose switch for starting
    // at a moment we know (12.7.3). Where it is not, the video starts at
    // the beginning unless the person writes a line of words themselves.
    bool weCanTellItAMoment = false;

    // **The player as the table of 12.7.3 holds it**, carried here so that
    // the page never has to ask the disk again to find out how to drive it
    // (OR-5). Its `moment` is empty for a player we do not know.
    VideoPlayer asWeDriveIt;
};

// **It touches the disk and asks the desktop**, so it is never called on
// the thread that draws (OR-5). The answer is in the order a person would
// expect: the ones we can drive first, then the rest, each lot by name.
QVector<APlayerHere> everyPlayerOnThisMachine();

// The endings this looks for, in one place, so a test can ask the same
// question. They are what a machine calls a video, not what we can play.
QStringList theVideoEndingsWeLookFor();
