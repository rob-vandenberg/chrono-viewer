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

#include <QMetaType>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// start_request.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A path arriving from outside is made whole and absolute
// v1.0.0: Initial release

// What a start, or a hand-over, asks for. Working this out touches no disk
// at all: whether the path is there, whether it is a plain file and whether
// it is a picture are all answered away from the window's thread, by the
// one that reads it (1.4.2, 15.6). The first path decides, as 5.3 says.
struct StartRequest
{
    QString path;        // the picture to ask for, empty when nothing was given
    int othersLeft = 0;  // how many of the given paths were left (5.3)
};

StartRequest requestFromPaths(const QStringList &paths);

// A path as it arrives from outside — the command line, a dropped file, a
// hand-over from a second start, a remembered picture — made whole and
// absolute, with `.` and `..` resolved away.
//
// **The program never holds a relative path.** A folder listing holds whole
// paths, so a picture opened as `./holiday.jpg` would be two spellings of
// one file and would never match its own entry; the folder would then say
// it does not list the picture the person is looking at.
//
// The working directory this is resolved against comes from the operating
// system, which answers it from memory and touches no disk, so it is safe on
// the thread that draws the window (1.4.2). It is **not** the other kind of
// resolving, which asks the file system about every part of the path and
// follows symbolic links: that one can block, and it answers nothing at all
// for a file that is not there.
QString theWholePath(const QString &given);

Q_DECLARE_METATYPE(StartRequest)
