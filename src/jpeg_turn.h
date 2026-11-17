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

#include <QByteArray>

// --- Version ------------------------------------------------------------
// jpeg_turn.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **A JPEG is turned without loss** (7.12.6): not encoded again, but its 8 by
// 8 blocks moved about and each turned within itself, which is exact. This is
// the only thing the JPEG library is in the program for (3.2.1.1). The code
// is our own, written from the format and the library's own interface: the
// library reads and writes the blocks, and the turning is done here.

enum class JpegTurn
{
    Done,
    NotWholeBlocks, // the sides are not whole blocks: it cannot be exact (7.12.6.1)
    NotAJpeg,       // the bytes could not be read as a JPEG
};

// Turns the picture so that it stands as the person sees it: first upright
// by its EXIF orientation (1 to 8, 4.7), then the given quarter turns to the
// right. Everything the file carries is kept — the colour profile, the EXIF —
// but the orientation is set to upright and the small copy of the picture the
// EXIF may hold is dropped (7.12.6.0, 7.12.6.3).
JpegTurn turnTheJpeg(const QByteArray &jpeg, int quarterTurnsRight, QByteArray &turned);

// The EXIF orientation of a JPEG, 1 to 8, and 1 when it carries none.
int exifOrientationOf(const QByteArray &jpeg);

// The EXIF block of a JPEG (an APP1 that starts with "Exif"), the
// orientation set to upright and the small copy of the picture dropped; an
// empty answer when there is none or it cannot be read.
QByteArray uprightExifOf(const QByteArray &jpeg);

// The same JPEG with this EXIF block put in, right after the start of the
// file and any JFIF block, in place of any EXIF block it had. Used when a
// picture had to be encoded again and the encoder wrote no EXIF of its own.
QByteArray withThisExif(const QByteArray &jpeg, const QByteArray &exif);
