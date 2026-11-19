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

#include "picture_details.h"

#include <QRandomGenerator>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_picture_details.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// **A block of camera details, built here byte by byte**, in either order of
// bytes, so that every kind of file can be given the same one.
class ABlock
{
public:
    struct Entry
    {
        quint16 tag;
        quint16 type;
        quint32 count;
        QByteArray value; // already in the block's order of bytes
    };

    explicit ABlock(bool little)
        : m_little(little)
    {
    }

    QByteArray n16(quint16 number) const
    {
        QByteArray two(2, '\0');
        two[m_little ? 0 : 1] = char(number & 0xFF);
        two[m_little ? 1 : 0] = char(number >> 8);
        return two;
    }

    QByteArray n32(quint32 number) const
    {
        QByteArray four(4, '\0');
        for (int at = 0; at < 4; ++at)
            four[m_little ? at : 3 - at] = char((number >> (8 * at)) & 0xFF);
        return four;
    }

    Entry text(quint16 tag, const QByteArray &words) const
    {
        return {tag, 2, quint32(words.size() + 1), words + '\0'};
    }

    Entry fractions(quint16 tag, const QList<QPair<quint32, quint32>> &them) const
    {
        QByteArray value;
        for (const auto &one : them)
            value += n32(one.first) + n32(one.second);
        return {tag, 5, quint32(them.size()), value};
    }

    Entry small(quint16 tag, quint16 number) const
    {
        return {tag, 3, 1, n16(number)};
    }

    Entry pointer(quint16 tag) const
    {
        return {tag, 4, 1, n32(0)}; // filled in when the block is put together
    }

    // The whole block: IFD0, then the EXIF directory, then the GPS one,
    // each followed by the values too big to stand in their entry.
    QByteArray build(const QList<Entry> &first, const QList<Entry> &exif, const QList<Entry> &gps) const
    {
        QByteArray block = (m_little ? QByteArray("II") : QByteArray("MM")) + n16(42) + n32(8);
        const auto sizeOf = [](const QList<Entry> &entries) {
            int size = 2 + 12 * int(entries.size()) + 4;
            for (const Entry &one : entries) {
                if (one.value.size() > 4)
                    size += int(one.value.size());
            }
            return size;
        };
        const quint32 firstAt = 8;
        const quint32 exifAt = firstAt + quint32(sizeOf(first));
        const quint32 gpsAt = exifAt + quint32(sizeOf(exif));
        const auto put = [&](QList<Entry> entries, quint32 at) {
            QByteArray directory = n16(quint16(entries.size()));
            QByteArray values;
            const quint32 valuesAt = at + 2 + 12 * quint32(entries.size()) + 4;
            for (Entry &one : entries) {
                if (one.tag == 0x8769)
                    one.value = n32(exifAt);
                if (one.tag == 0x8825)
                    one.value = n32(gpsAt);
                directory += n16(one.tag) + n16(one.type) + n32(one.count);
                if (one.value.size() <= 4) {
                    directory += one.value + QByteArray(4 - int(one.value.size()), '\0');
                } else {
                    directory += n32(valuesAt + quint32(values.size()));
                    values += one.value;
                }
            }
            return directory + n32(0) + values;
        };
        block += put(first, firstAt);
        block += put(exif, exifAt);
        block += put(gps, gpsAt);
        return block;
    }

private:
    bool m_little;
};

QByteArray theBlock(bool little = true)
{
    const ABlock b(little);
    return b.build({b.text(0x010F, "Canon"), b.text(0x0110, "Canon EOS R5"), b.pointer(0x8769), b.pointer(0x8825)},
                   {b.fractions(0x829A, {{1, 250}}), b.fractions(0x829D, {{40, 10}}), b.small(0x8827, 400),
                    b.text(0x9003, "2024:06:01 14:23:05"), b.fractions(0x920A, {{50, 1}}),
                    b.text(0xA434, "RF24-105mm F4 L IS USM")},
                   {b.text(0x0001, "N"), b.fractions(0x0002, {{52, 1}, {22, 1}, {1272, 100}}), b.text(0x0003, "E"),
                    b.fractions(0x0004, {{4, 1}, {53, 1}, {4272, 100}})});
}

QByteArray big16(int number)
{
    return QByteArray(1, char((number >> 8) & 0xFF)) + char(number & 0xFF);
}

QByteArray big32(quint32 number)
{
    return big16(int(number >> 16)) + big16(int(number & 0xFFFF));
}

QByteArray little32(quint32 number)
{
    QByteArray four(4, '\0');
    for (int at = 0; at < 4; ++at)
        four[at] = char((number >> (8 * at)) & 0xFF);
    return four;
}

QByteArray aJpeg(const QByteArray &block)
{
    const QByteArray app1 = QByteArray("Exif\0\0", 6) + block;
    return QByteArray("\xFF\xD8", 2) + QByteArray("\xFF\xE0", 2) + big16(4) + "JF" // a segment before it
           + QByteArray("\xFF\xE1", 2) + big16(int(app1.size()) + 2) + app1 + QByteArray("\xFF\xD9", 2);
}

QByteArray aPng(const QByteArray &block)
{
    const auto chunk = [](const QByteArray &kind, const QByteArray &data) {
        return big32(quint32(data.size())) + kind + data + big32(0);
    };
    return QByteArray("\x89PNG\r\n\x1a\n", 8) + chunk("IHDR", QByteArray(13, '\0')) + chunk("eXIf", block)
           + chunk("IEND", QByteArray());
}

QByteArray aWebP(const QByteArray &block)
{
    QByteArray chunks = "VP8 " + little32(4) + "abcd" + "EXIF" + little32(quint32(block.size())) + block;
    if (block.size() % 2)
        chunks += '\0';
    return "RIFF" + little32(quint32(chunks.size() + 4)) + "WEBP" + chunks;
}

QByteArray aBox(const QByteArray &kind, const QByteArray &content)
{
    return big32(quint32(content.size() + 8)) + kind + content;
}

QByteArray aHeic(const QByteArray &block)
{
    const QByteArray item = big32(6) + QByteArray("Exif\0\0", 6) + block;
    const QByteArray infe = aBox("infe", QByteArray("\x02\0\0\0", 4) + big16(1) + big16(0) + "Exif");
    const QByteArray iinf = aBox("iinf", QByteArray(4, '\0') + big16(1) + infe);
    const QByteArray ftyp = aBox("ftyp", QByteArray("heic") + big32(0) + "mif1");
    // The location box is written last, once its own size and the meta box's
    // are known, so that it can say where the item lies.
    const auto iloc = [](quint32 offset, quint32 length) {
        return aBox("iloc", QByteArray(4, '\0') + QByteArray("\x44\x00", 2) + big16(1) + big16(1) + big16(0)
                                + big16(1) + big32(offset) + big32(length));
    };
    const int metaSize = 8 + 4 + int(iinf.size()) + int(iloc(0, 0).size());
    const quint32 itemAt = quint32(ftyp.size() + metaSize + 8);
    const QByteArray meta = aBox("meta", QByteArray(4, '\0') + iinf + iloc(itemAt, quint32(item.size())));
    return ftyp + meta + aBox("mdat", item);
}

} // namespace

class TestPictureDetails : public QObject
{
    Q_OBJECT

private slots:
    void every_kind_of_picture_gives_the_same_details_data();
    void every_kind_of_picture_gives_the_same_details();
    void the_line_reads_as_a_person_would_say_it();
    void a_field_the_picture_does_not_carry_is_left_out();
    void numbers_no_camera_writes_are_left_out();
    void a_picture_with_nothing_behind_it_gives_nothing();
    void a_damaged_block_never_harms_the_viewer();
    void a_file_on_disk_is_read_and_a_folder_is_not();
};

void TestPictureDetails::every_kind_of_picture_gives_the_same_details_data()
{
    QTest::addColumn<QByteArray>("file");
    QTest::newRow("JPEG") << aJpeg(theBlock());
    QTest::newRow("JPEG, bytes the other way round") << aJpeg(theBlock(false));
    QTest::newRow("PNG") << aPng(theBlock());
    QTest::newRow("WebP") << aWebP(theBlock());
    QTest::newRow("TIFF") << theBlock();
    QTest::newRow("TIFF, bytes the other way round") << theBlock(false);
    QTest::newRow("HEIC") << aHeic(theBlock());
}

void TestPictureDetails::every_kind_of_picture_gives_the_same_details()
{
    // **JPEG, TIFF, PNG, WebP and HEIC** (10.7.8.3), each with the block
    // where its own kind keeps it.
    QFETCH(QByteArray, file);
    const PictureDetails details = readThePictureDetailsIn(file);
    QCOMPARE(details.make, QStringLiteral("Canon"));
    QCOMPARE(details.model, QStringLiteral("Canon EOS R5"));
    QCOMPARE(details.lens, QStringLiteral("RF24-105mm F4 L IS USM"));
    QCOMPARE(details.focalLength, 50.0);
    QCOMPARE(details.fNumber, 4.0);
    QCOMPARE(details.exposure, 1.0 / 250.0);
    QCOMPARE(details.iso, 400);
    QCOMPARE(details.taken, QStringLiteral("2024:06:01 14:23:05"));
    QVERIFY(details.hasLocation);
    QVERIFY(qAbs(details.latitude - 52.370200) < 1e-5);
    QVERIFY(qAbs(details.longitude - 4.895200) < 1e-5);
}

void TestPictureDetails::the_line_reads_as_a_person_would_say_it()
{
    // **One line, separated by " · "** (10.7.8.3); the maker's name is said
    // once, where the model already carries it.
    QCOMPARE(theDetailsInOneLine(readThePictureDetailsIn(aJpeg(theBlock()))),
             QStringLiteral("Canon EOS R5 · RF24-105mm F4 L IS USM · 50 mm · f/4 · 1/250 s · ISO 400 · "
                            "2024-06-01 14:23 · 52.3702° N, 4.8952° E"));

    PictureDetails other;
    other.make = QStringLiteral("NIKON CORPORATION");
    other.model = QStringLiteral("NIKON D850");
    other.fNumber = 2.8;
    other.exposure = 2.5;
    other.hasLocation = true;
    other.latitude = -33.8568;
    other.longitude = -151.2153;
    QCOMPARE(theDetailsInOneLine(other), QStringLiteral("NIKON D850 · f/2.8 · 2.5 s · 33.8568° S, 151.2153° W"));

    PictureDetails phone;
    phone.make = QStringLiteral("Google");
    phone.model = QStringLiteral("Pixel 8");
    QCOMPARE(theDetailsInOneLine(phone), QStringLiteral("Google Pixel 8"));
}

void TestPictureDetails::a_field_the_picture_does_not_carry_is_left_out()
{
    const ABlock b(true);
    const QByteArray block = b.build({b.text(0x0110, "X100V"), b.pointer(0x8769)}, {b.small(0x8827, 160)}, {});
    const PictureDetails details = readThePictureDetailsIn(aJpeg(block));
    QCOMPARE(theDetailsInOneLine(details), QStringLiteral("X100V · ISO 160"));
    QVERIFY(!details.hasLocation);
}

void TestPictureDetails::numbers_no_camera_writes_are_left_out()
{
    // A fraction over nothing, a latitude past the pole, and a location of
    // exactly nothing, which is what a camera without a fix writes.
    const ABlock b(true);
    const QByteArray block =
        b.build({b.pointer(0x8769), b.pointer(0x8825)},
                {b.fractions(0x829D, {{28, 0}}), b.fractions(0x829A, {{0, 1}}), b.text(0x9003, "not a date at all")},
                {b.text(0x0001, "N"), b.fractions(0x0002, {{95, 1}, {0, 1}, {0, 1}}), b.text(0x0003, "E"),
                 b.fractions(0x0004, {{4, 1}, {0, 1}, {0, 1}})});
    const PictureDetails details = readThePictureDetailsIn(aJpeg(block));
    QCOMPARE(details.fNumber, 0.0);
    QCOMPARE(details.exposure, 0.0);
    QVERIFY(details.taken.isEmpty());
    QVERIFY(!details.hasLocation);

    const QByteArray nowhere = b.build({b.pointer(0x8825)}, {},
                                       {b.text(0x0001, "N"), b.fractions(0x0002, {{0, 1}, {0, 1}, {0, 1}}),
                                        b.text(0x0003, "E"), b.fractions(0x0004, {{0, 1}, {0, 1}, {0, 1}})});
    QVERIFY(!readThePictureDetailsIn(aJpeg(nowhere)).hasLocation);
    QVERIFY(theDetailsInOneLine(readThePictureDetailsIn(aJpeg(nowhere))).isEmpty());
}

void TestPictureDetails::a_picture_with_nothing_behind_it_gives_nothing()
{
    QVERIFY(readThePictureDetailsIn(QByteArray()).isEmpty());
    QVERIFY(readThePictureDetailsIn(QByteArray("\xFF\xD8\xFF\xD9", 4)).isEmpty());
    QVERIFY(readThePictureDetailsIn(QByteArray("GIF89a and nothing else")).isEmpty());
    QVERIFY(readThePictureDetailsIn(aPng(QByteArray())).isEmpty());
}

void TestPictureDetails::a_damaged_block_never_harms_the_viewer()
{
    // **Every number in it is hostile** (10.7.8.3, chapter 14): every file
    // cut short at every length, and the same files with bytes changed at
    // random — the same random every run, so that a failure can be found
    // again. None of it may crash, hang or read outside the file.
    const QList<QByteArray> files{aJpeg(theBlock()), aPng(theBlock()), aWebP(theBlock()), theBlock(false),
                                  aHeic(theBlock())};
    for (const QByteArray &file : files) {
        for (int length = 0; length < file.size(); ++length)
            readThePictureDetailsIn(file.left(length));
    }

    QRandomGenerator random(20261119);
    for (int round = 0; round < 3000; ++round) {
        QByteArray file = files.at(round % files.size());
        const int changes = 1 + int(random.bounded(8));
        for (int change = 0; change < changes; ++change)
            file[int(random.bounded(quint32(file.size())))] = char(random.bounded(256));
        const PictureDetails details = readThePictureDetailsIn(file);
        QVERIFY(details.make.size() <= 256 && details.model.size() <= 256 && details.lens.size() <= 256);
    }

    // A directory that claims more entries than any file holds, and one that
    // points at itself.
    QByteArray huge = theBlock();
    huge[8] = char(0xFF);
    huge[9] = char(0xFF);
    // What it does hold is still read; the rest is walked no further than
    // the file goes.
    QCOMPARE(readThePictureDetailsIn(huge).make, QStringLiteral("Canon"));
    const ABlock b(true);
    QByteArray itself = b.build({b.pointer(0x8769)}, {b.pointer(0x8769)}, {});
    QVERIFY(readThePictureDetailsIn(itself).make.isEmpty());
}

void TestPictureDetails::a_file_on_disk_is_read_and_a_folder_is_not()
{
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString path = folder.filePath(QStringLiteral("a.jpg"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(aJpeg(theBlock()));
    file.close();
    QCOMPARE(readThePictureDetails(path).iso, 400);
    QVERIFY(readThePictureDetails(folder.path()).isEmpty());
    QVERIFY(readThePictureDetails(folder.filePath(QStringLiteral("not there.jpg"))).isEmpty());
}

QTEST_GUILESS_MAIN(TestPictureDetails)

#include "test_picture_details.moc"
