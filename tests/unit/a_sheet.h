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
#include <QDir>
#include <QFile>
#include <QImage>
#include <QString>

// --- Version ------------------------------------------------------------
// a_sheet.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **A thumbnail sheet for the tests to use.**
//
// This file and the reader itself are the only places that may hold the
// names the block carries (OR-7), and it holds them packed, as a sheet
// does. It stands here rather than in one test file so that the tests
// which need a sheet — the reader's own, and the window's — share one copy
// and the names stay in one place.

namespace ASheet {

// A sheet of three thumbnails, made by the writer of Chrono Thumbnails:
// four bytes standing for the picture, and behind them the whole block.
const char *kSheetBase64 =
    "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"
    "RC0=";

// The block alone, unpacked from the text above.
inline QByteArray theBytes()
{
    return QByteArray::fromBase64(QByteArray(kSheetBase64));
}

// **A real picture with the block behind its end**, which is what a person
// actually has: a picture of some size, and the block after it. Gives the
// whole path, or nothing where it could not be written.
inline QString aPictureCarryingOne(const QString &folder, const QString &name)
{
    if (!QDir().mkpath(folder))
        return QString();

    const QString path = folder + QLatin1Char('/') + name;

    QImage picture(32, 24, QImage::Format_RGB32);
    picture.fill(Qt::darkCyan);
    if (!picture.save(path, "PNG"))
        return QString();

    QFile file(path);
    if (!file.open(QIODevice::Append))
        return QString();
    if (file.write(theBytes()) != theBytes().size())
        return QString();
    file.close();
    return path;
}

} // namespace ASheet
