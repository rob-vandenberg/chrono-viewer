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
#include <QPointF>
#include <QRect>
#include <QString>
#include <QVector>

// --- Version ------------------------------------------------------------
// sheet_block.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The video, not the film
// v1.0.0: Carried over from the owner's own code (12.5), renamed and relicensed

/**
 * One thumbnail of a sheet: where it stands in the picture, and the moment of the video it was taken from.
 * The rectangle is in the pixels of the sheet itself, never in the pixels of the window.
 */
class SheetFrame
{
public:
    QRect place; // where this thumbnail stands in the picture
    double seconds = 0.0; // its moment in the video, in seconds from the start
};

/**
 * What the block behind a sheet says. A picture that carries no block, or a damaged one, gives an empty one:
 * reading never fails and never raises (OR-4).
 */
class SheetData
{
public:
    QString video; // the path of the video, as the machine that made the sheet wrote it
    QVector<SheetFrame> frames;

    bool isEmpty() const
    {
        return frames.isEmpty();
    }

    /**
     * The thumbnail standing under a point of the picture, or -1 when the point is on none of them.
     * The point is in the pixels of the picture, so the caller undoes its own zoom and pan first.
     */
    int frameAt(const QPointF &inPicture) const;
};

/**
 * Reads the block a thumbnail sheet carries behind its picture.
 *
 * The picture itself is never read: the block stands after the picture's own end marker, so only the last
 * bytes of the file are touched and showing a picture never waits for this (OR-5).
 */
class SheetBlock
{
public:
    /** What the sheet in this file says, or an empty answer for any file that is not one. */
    static SheetData read(const QString &filePath);

    /** The same, for bytes already in hand. Used by the tests. */
    static SheetData readBytes(const QByteArray &fileBytes);
};
