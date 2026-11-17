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

#include <QString>

// --- Version ------------------------------------------------------------
// save_turn.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **Save the rotation** (7.12): the one thing in the program that writes to a
// picture, and only the one being shown, only when the person asks. It reads
// and writes a disk, so it runs away from the window's thread (OR-5).

// What to do with a JPEG whose sides are not whole blocks (7.12.6.1): ask, or
// the answer the person gave, which holds for the rest of the run.
enum class WhenNotWhole
{
    Ask,
    EncodeAgain,
    LeaveIt,
};

struct SaveTurnAnswer
{
    enum class Kind
    {
        Saved,       // the file now holds the picture as the screen shows it
        Refused,     // nothing was written; why says the reason
        AskFirst,    // a JPEG that cannot be turned exactly: the person decides
        LeftAsItWas, // the person chose to leave such a JPEG as it is
    };
    Kind kind = Kind::Refused;
    QString why;
};

// Whether a picture of this kind can be saved turned at all: a format the
// program can write (7.12.6.2). Asked by the file's name alone, so it touches
// no disk.
bool aTurnCanBeSavedInto(const QString &path);

// Saves the picture at this path turned by so many quarter turns to the
// right, on top of how it stands upright (its EXIF orientation).
SaveTurnAnswer saveTheTurn(const QString &path, int quarterTurnsRight, WhenNotWhole whenNotWhole);
