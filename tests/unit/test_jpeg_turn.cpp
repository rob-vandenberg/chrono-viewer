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

#include "jpeg_turn.h"

#include <QBuffer>
#include <QColorSpace>
#include <QFile>
#include <QImage>
#include <QImageWriter>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTransform>

// --- Version ------------------------------------------------------------
// test_jpeg_turn.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

QImage aPicture(int width, int height)
{
    QImage picture(width, height, QImage::Format_RGB32);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x)
            picture.setPixel(x, y, qRgb((x * 255) / width, (y * 255) / height, ((x + y) * 13) % 256));
    }
    return picture;
}

QByteArray asJpeg(const QImage &picture)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    QImageWriter writer(&buffer, "jpeg");
    writer.setQuality(90);
    writer.write(picture);
    return bytes;
}

// The largest difference in any colour between two pictures of one size.
int theLargestDifference(const QImage &one, const QImage &other)
{
    if (one.size() != other.size())
        return 256;
    int largest = 0;
    for (int y = 0; y < one.height(); ++y) {
        for (int x = 0; x < one.width(); ++x) {
            const QRgb a = one.pixel(x, y);
            const QRgb b = other.pixel(x, y);
            largest = qMax(largest, qMax(qAbs(qRed(a) - qRed(b)), qMax(qAbs(qGreen(a) - qGreen(b)), qAbs(qBlue(a) - qBlue(b)))));
        }
    }
    return largest;
}

// An EXIF block saying "turn a quarter to the right to stand upright", with
// a small copy of the picture behind it, in the little-end byte order.
QByteArray anExifTurnedRightWithACopy()
{
    QByteArray tiff("II*\0", 4);
    auto put = [&tiff](quint32 value, int size) {
        for (int i = 0; i < size; ++i)
            tiff.append(char((value >> (8 * i)) & 0xFF));
    };
    put(8, 4);                       // the first directory
    put(1, 2);                       // one entry
    put(0x0112, 2); put(3, 2); put(1, 4); put(6, 2); put(0, 2); // orientation 6
    put(26, 4);                      // the second directory
    put(2, 2);                       // two entries
    put(0x0201, 2); put(4, 2); put(1, 4); put(56, 4); // where the copy is
    put(0x0202, 2); put(4, 2); put(1, 4); put(9, 4);  // how long it is
    put(0, 4);
    tiff.append("THUMBDATA");
    return QByteArray("Exif\0\0", 6) + tiff;
}

} // namespace

class TestJpegTurn : public QObject
{
    Q_OBJECT

private slots:
    void every_quarter_turn_is_the_picture_turned()
    {
        // **The same picture, turned** (7.12.6, 18.4.3): read back, it is the
        // original turned, but for the last bit of rounding of the decoder.
        const QByteArray jpeg = asJpeg(aPicture(64, 48));
        const QImage original = QImage::fromData(jpeg);
        QVERIFY(!original.isNull());
        for (int turns = 1; turns <= 3; ++turns) {
            QByteArray turned;
            QCOMPARE(turnTheJpeg(jpeg, turns, turned), JpegTurn::Done);
            const QImage read = QImage::fromData(turned);
            const QImage expected = original.transformed(QTransform().rotate(90.0 * turns));
            QCOMPARE(read.size(), expected.size());
            QVERIFY2(theLargestDifference(read, expected) <= 3,
                     qPrintable(QStringLiteral("turn %1 differs by %2").arg(turns).arg(theLargestDifference(read, expected))));
        }
    }

    void it_is_the_same_as_the_standard_tool_turns_it()
    {
        // **Pixel for pixel the same as the standard tool** (18.4.3). The
        // tool is in the builder image of a release; a machine without it
        // cannot make this comparison.
        const QString tool = QStandardPaths::findExecutable(QStringLiteral("jpegtran"));
        if (tool.isEmpty())
            QSKIP("The standard tool, jpegtran, is not on this machine.");
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const QByteArray jpeg = asJpeg(aPicture(64, 48));
        QFile in(folder.filePath(QStringLiteral("in.jpg")));
        QVERIFY(in.open(QIODevice::WriteOnly));
        in.write(jpeg);
        in.close();
        QProcess run;
        run.start(tool, {QStringLiteral("-rotate"), QStringLiteral("90"), QStringLiteral("-copy"), QStringLiteral("all"),
                         QStringLiteral("-outfile"), folder.filePath(QStringLiteral("out.jpg")), in.fileName()});
        QVERIFY(run.waitForFinished(10000));
        QByteArray ours;
        QCOMPARE(turnTheJpeg(jpeg, 1, ours), JpegTurn::Done);
        const QImage theirs(folder.filePath(QStringLiteral("out.jpg")));
        QCOMPARE(theLargestDifference(QImage::fromData(ours), theirs), 0);
    }

    void sides_that_are_not_whole_blocks_are_not_turned()
    {
        QByteArray turned;
        QCOMPARE(turnTheJpeg(asJpeg(aPicture(60, 44)), 1, turned), JpegTurn::NotWholeBlocks);
        QVERIFY(turned.isEmpty());
    }

    void something_that_is_no_jpeg_is_not_turned()
    {
        QByteArray turned;
        QCOMPARE(turnTheJpeg(QByteArray("not a picture at all"), 1, turned), JpegTurn::NotAJpeg);
    }

    void the_orientation_is_made_upright_and_the_copy_dropped()
    {
        // **Not turned twice** (7.12.6.3): a picture whose EXIF says "turn a
        // quarter to the right" comes out turned in its pixels, with the
        // EXIF saying upright, and the small copy of itself gone.
        const QByteArray jpeg = withThisExif(asJpeg(aPicture(64, 48)), anExifTurnedRightWithACopy());
        QCOMPARE(exifOrientationOf(jpeg), 6);
        QByteArray turned;
        QCOMPARE(turnTheJpeg(jpeg, 0, turned), JpegTurn::Done);
        QCOMPARE(exifOrientationOf(turned), 1);
        QCOMPARE(QImage::fromData(turned).size(), QSize(48, 64));
        QVERIFY(!turned.contains("THUMBDATA"));
        QVERIFY(turned.contains(QByteArray("Exif\0\0", 6)));
    }

    void the_colour_profile_stays()
    {
        QImage picture = aPicture(64, 48);
        picture.setColorSpace(QColorSpace(QColorSpace::DisplayP3));
        QByteArray turned;
        QCOMPARE(turnTheJpeg(asJpeg(picture), 1, turned), JpegTurn::Done);
        QCOMPARE(QImage::fromData(turned).colorSpace(), QColorSpace(QColorSpace::DisplayP3));
    }
};

QTEST_MAIN(TestJpegTurn)
#include "test_jpeg_turn.moc"
