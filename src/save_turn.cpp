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

#include "save_turn.h"

#include "jpeg_turn.h"
#include "sheet_block.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QImageWriter>
#include <QSaveFile>
#include <QTransform>

// --- Version ------------------------------------------------------------
// save_turn.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

SaveTurnAnswer refused(const QString &why)
{
    return {SaveTurnAnswer::Kind::Refused, why};
}

bool isAJpeg(const QByteArray &format)
{
    return format == "jpeg" || format == "jpg";
}

// **The original is never put at risk** (7.12.3): the turned picture is
// written to a new file beside it, and only when it has been written whole is
// it put in the original's place, in one move. QSaveFile is exactly that.
SaveTurnAnswer writeInPlace(const QString &path, const QByteArray &bytes)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return refused(QCoreApplication::translate("SaveTurn", "The rotation could not be saved: %1").arg(file.errorString()));
    return {SaveTurnAnswer::Kind::Saved, {}};
}

QByteArray encoded(const QImage &picture, const QByteArray &format, int quality)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    QImageWriter writer(&buffer, format);
    writer.setQuality(quality);
    return writer.write(picture) ? bytes : QByteArray();
}

} // namespace

bool aTurnCanBeSavedInto(const QString &path)
{
    const QByteArray suffix = QFileInfo(path).suffix().toLower().toLatin1();
    return !suffix.isEmpty() && QImageWriter::supportedImageFormats().contains(suffix);
}

SaveTurnAnswer saveTheTurn(const QString &path, int quarterTurnsRight, WhenNotWhole whenNotWhole)
{
    // **What is refused, with the reason and nothing changed** (7.12.4).
    const QFileInfo file(path);
    if (file.isSymLink())
        return refused(QCoreApplication::translate("SaveTurn", "This picture is a link, which is never followed: nothing was saved."));
    if (!file.isWritable())
        return refused(QCoreApplication::translate("SaveTurn", "This picture is not yours to write: nothing was saved."));
    if (!QFileInfo(file.absolutePath()).isWritable())
        return refused(QCoreApplication::translate("SaveTurn", "This folder is not yours to write in: nothing was saved."));
    if (!aTurnCanBeSavedInto(path))
        return refused(QCoreApplication::translate("SaveTurn", "Pictures of this kind cannot be written: nothing was saved."));

    // **A thumbnail sheet is never saved over** (7.12.4.1).
    if (!SheetBlock::read(path).isEmpty())
        return refused(QCoreApplication::translate("SaveTurn", "This is a thumbnail sheet. Saving it turned would throw away what makes the "
                          "double-click work."));

    QImageReader reader(path);
    const QByteArray format = reader.format();
    if (reader.imageCount() > 1)
        return refused(QCoreApplication::translate("SaveTurn", "This file holds more than one picture, and only one could be saved: nothing was saved."));

    QFile original(path);
    if (!original.open(QIODevice::ReadOnly))
        return refused(QCoreApplication::translate("SaveTurn", "The rotation could not be saved: %1").arg(original.errorString()));
    const QByteArray bytes = original.readAll();
    original.close();

    if (isAJpeg(format)) {
        QByteArray turned;
        const JpegTurn answer = turnTheJpeg(bytes, quarterTurnsRight, turned);
        if (answer == JpegTurn::Done)
            return writeInPlace(path, turned);
        if (answer == JpegTurn::NotAJpeg)
            return refused(QCoreApplication::translate("SaveTurn", "This picture could not be read to turn it: nothing was saved."));

        // **Where it cannot be exact, it is not done quietly** (7.12.6.1).
        if (whenNotWhole == WhenNotWhole::Ask)
            return {SaveTurnAnswer::Kind::AskFirst, {}};
        if (whenNotWhole == WhenNotWhole::LeaveIt)
            return {SaveTurnAnswer::Kind::LeftAsItWas, {}};
    }

    // **Every other format is written again, turned** (7.12.6.2), and a JPEG
    // that cannot be turned exactly is encoded again at the highest quality
    // when the person chose that. The picture is read upright, so its own
    // orientation is in the pixels and never applied twice.
    QImageReader upright(path);
    upright.setAutoTransform(true);
    const QImage read = upright.read();
    if (read.isNull())
        return refused(QCoreApplication::translate("SaveTurn", "This picture could not be read to turn it: nothing was saved."));
    QImage picture = read.transformed(QTransform().rotate(90.0 * quarterTurnsRight));

    // **A turn is not an excuse to strip a picture** (7.12.6.0): the text a
    // PNG holds goes with it, and the colour profile stays in the picture.
    for (const QString &key : read.textKeys())
        picture.setText(key, read.text(key));

    // **The highest quality only where quality means loss**: a JPEG encoded
    // again, and a WebP, where Qt's highest is lossless. Every other format
    // keeps its own default: for a PNG the highest "quality" would mean no
    // compression at all, and the file would grow for nothing (7.12.6.2).
    const int quality = isAJpeg(format) || format == "webp" ? 100 : -1;
    QByteArray written = encoded(picture, format, quality);
    if (written.isEmpty())
        return refused(QCoreApplication::translate("SaveTurn", "Pictures of this kind cannot be written: nothing was saved."));
    if (isAJpeg(format))
        written = withThisExif(written, uprightExifOf(bytes)); // the EXIF goes with it (7.12.6.0)
    return writeInPlace(path, written);
}
