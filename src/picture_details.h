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
#include <QString>

// --- Version ------------------------------------------------------------
// picture_details.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **The camera details a picture carries** (10.7.8.3): what the slideshow
// shows over the picture. A field the picture does not carry stays empty or
// zero, and is left out of the line.
struct PictureDetails
{
    QString make;
    QString model;
    QString lens;
    double focalLength = 0.0;   // millimetres
    double fNumber = 0.0;
    double exposure = 0.0;      // seconds
    int iso = 0;
    QString taken;              // as the picture writes it: YYYY:MM:DD HH:MM:SS
    bool hasLocation = false;
    double latitude = 0.0;      // north is positive
    double longitude = 0.0;     // east is positive

    bool isEmpty() const;
};

// **Reads the details of the picture at this path**, from JPEG, TIFF, PNG,
// WebP and HEIC (10.7.8.3). It touches the disk, so it is never called on the
// window's thread (4.2). **Every number in the file is hostile input**
// (chapter 14): each is checked before it is used, nothing is read outside
// the file or the block it belongs to, and a file that is damaged, or of
// another kind, gives an empty answer. It never throws and never crashes.
PictureDetails readThePictureDetails(const QString &path);

// The same, for the bytes of a whole file already in hand: what the tests
// give it.
PictureDetails readThePictureDetailsIn(const QByteArray &file);

// The details as one line, the fields separated by " · " (10.7.8.3): camera,
// lens, focal length, f-number, shutter speed, ISO, the date taken and the
// place as coordinates. Empty where the picture carries nothing.
QString theDetailsInOneLine(const PictureDetails &details);
