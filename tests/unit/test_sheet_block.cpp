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


#include "a_sheet.h"
#include "sheet_block.h"

#include <QByteArray>
#include <QDir>
#include <QTemporaryFile>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_sheet_block.cpp 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: The sheet for the tests moved to a_sheet.h, shared with the window's tests
// v1.0.3: The video, not the film
// v1.0.2: A sheet cut short is no sheet, which is an answer worth checking
// v1.0.1: This project's own: a block behind a real picture, and every damage there can be
// v1.0.0: Carried over with the reader and ported to Qt Test (18.2.1)

// The tests of the carried-over reader (12.5.1), ported from the framework they were written for to Qt's
// own, which this project uses (18.2.1): each test is a slot and each comparison is Qt's, and **what they
// feed in and what they expect is unchanged to the byte** — the sheets they build, the ways they damage
// one, and the numbers they check.
//
// This file and the reader itself are the only two places that may hold the names the block carries
// (OR-7).

namespace
{
// A sheet of three thumbnails, made by the writer of Chrono Thumbnails: four bytes standing for the picture,
// and behind them the whole block. This is the one test that may hold what the block holds (OR-7), and it holds
// it packed, as a sheet does.

QByteArray sheet()
{
    return ASheet::theBytes();
}
} // namespace

class TestSheetBlock : public QObject
{
    Q_OBJECT

private slots:
    void reads_the_video_and_every_thumbnail();
    void an_ordinary_picture_carries_nothing();
    void a_damaged_block_gives_nothing();
    void finds_the_thumbnail_under_a_point();
    void records_inside_records_cannot_run_the_stack_out();
    void a_file_that_is_no_sheet_gives_nothing();
    void reads_a_sheet_from_a_file();
    void reads_only_the_thumbnails_the_sheet_says_it_has();
    void a_rectangle_out_of_a_file_stays_within_what_a_picture_can_be();
    void a_file_whose_figures_lie_gives_nothing();

    // Beyond the port: this project's own tests of the carried reader.
    void a_sheet_behind_a_real_picture_is_read();
    void no_damage_anywhere_in_a_sheet_breaks_the_reader();
};

void TestSheetBlock::reads_the_video_and_every_thumbnail()
{
    const SheetData data = SheetBlock::readBytes(sheet());

    QCOMPARE(data.frames.size(), 3);
    QCOMPARE(data.video, QStringLiteral("/films/birthday.mp4"));

    QCOMPARE(data.frames.at(0).place, QRect(10, 20, 160, 90));
    QCOMPARE(data.frames.at(0).seconds, 1.5);
    QCOMPARE(data.frames.at(1).place, QRect(180, 20, 160, 90));
    QCOMPARE(data.frames.at(1).seconds, 62.25);
    QCOMPARE(data.frames.at(2).place, QRect(10, 120, 160, 90));
    QCOMPARE(data.frames.at(2).seconds, 123.0);
}

void TestSheetBlock::an_ordinary_picture_carries_nothing()
{
    QVERIFY(SheetBlock::readBytes(QByteArray("\xff\xd8\xff\xd9", 4)).isEmpty());
    QVERIFY(SheetBlock::readBytes(QByteArray()).isEmpty());
    QVERIFY(SheetBlock::readBytes(QByteArray("-VTXEND-")).isEmpty());
}

void TestSheetBlock::a_damaged_block_gives_nothing()
{
    const QByteArray whole = sheet();

    // the end of the file is gone
    QVERIFY(SheetBlock::readBytes(whole.left(whole.size() - 10)).isEmpty());

    // the figures say the block is longer than the file
    QByteArray lying = whole;
    const int marker = lying.lastIndexOf("-VTXLEN-") + 8;
    const int digits = lying.size() - 8 - marker;
    lying.replace(marker, digits, QByteArray(digits, '9'));
    QVERIFY(SheetBlock::readBytes(lying).isEmpty());

    // the block says it unpacks to more than any sheet ever holds
    QByteArray huge = whole;
    const int body = huge.indexOf("-VTXBGN-") + 8;
    huge[body] = char(0xFF);
    huge[body + 1] = char(0xFF);
    huge[body + 2] = char(0xFF);
    huge[body + 3] = char(0x7F);
    QVERIFY(SheetBlock::readBytes(huge).isEmpty());

    // what is packed is rubbish
    QByteArray rubbish = whole;
    for (int at = body + 40; at < body + 60 && at < rubbish.size(); ++at)
        rubbish[at] = char(at);
    QVERIFY(SheetBlock::readBytes(rubbish).isEmpty());

    // the markers are there but there is nothing between them
    QVERIFY(SheetBlock::readBytes(QByteArray("-VTXBGN--VTXLEN-0-VTXEND-")).isEmpty());
}

void TestSheetBlock::finds_the_thumbnail_under_a_point()
{
    const SheetData data = SheetBlock::readBytes(sheet());

    QCOMPARE(data.frameAt(QPointF(11, 21)), 0);
    QCOMPARE(data.frameAt(QPointF(200, 60)), 1);
    QCOMPARE(data.frameAt(QPointF(90, 200)), 2);

    // the gaps between the thumbnails, and everything outside the sheet, belong to no thumbnail
    QCOMPARE(data.frameAt(QPointF(175, 60)), -1);
    QCOMPARE(data.frameAt(QPointF(0, 0)), -1);
    QCOMPARE(data.frameAt(QPointF(-5, -5)), -1);
    QCOMPARE(data.frameAt(QPointF(10000, 10000)), -1);
}

// A block of records written one inside the other. Read without a limit on that nesting it ran the stack
// out and took the whole viewer with it; the reader now refuses it (OR-4, rule 3).
const char *kRecordsInsideRecords = "/9j/2S1WVFhCR04t7q8AAB+LCAAAAAAAAgPtyLEJwDAQA0B/MLjIVpnBGLcuXCb7l+HLDJDuBEKHSpRvah5t9Hnt9aTjjjhyswAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAP/jfAG4mZyr7q8AAC1WVFhMRU4tMTYwLVZUWEVORC0=";
const char *kCodeInsideCode = "/9j/2S1WVFhCR04tyogAAB+LCAAAAAAAAgPtxbENADAIwDCYy5P8/wTqyAlIzhBHxq7+sgEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAwAHeAGntLeLKiAAALVZUWExFTi0xMDItVlRYRU5ELQ==";
void TestSheetBlock::records_inside_records_cannot_run_the_stack_out()
{
    QVERIFY(SheetBlock::readBytes(QByteArray::fromBase64(QByteArray(kRecordsInsideRecords))).isEmpty());
    QVERIFY(SheetBlock::readBytes(QByteArray::fromBase64(QByteArray(kCodeInsideCode))).isEmpty());
}

void TestSheetBlock::a_file_that_is_no_sheet_gives_nothing()
{
    // the reader is given whatever path it is given, and answers for all of them
    QVERIFY(SheetBlock::read(QString()).isEmpty());
    QVERIFY(SheetBlock::read(QStringLiteral("/this/file/is/not/there.jpg")).isEmpty());
    QVERIFY(SheetBlock::read(QDir::tempPath()).isEmpty()); // a folder, not a file

    QTemporaryFile tiny;
    QVERIFY(tiny.open());
    tiny.write("-VTXEND-", 8); // shorter than the smallest block, and nothing before it
    tiny.flush();
    QVERIFY(SheetBlock::read(tiny.fileName()).isEmpty());

    QTemporaryFile picture;
    QVERIFY(picture.open());
    picture.write(QByteArray(5000, 'x'));
    picture.flush();
    QVERIFY(SheetBlock::read(picture.fileName()).isEmpty());
}

void TestSheetBlock::reads_a_sheet_from_a_file()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    file.write(sheet());
    file.flush();

    const SheetData data = SheetBlock::read(file.fileName());
    QCOMPARE(data.frames.size(), 3);
    QCOMPARE(data.video, QStringLiteral("/films/birthday.mp4"));
    QCOMPARE(data.frames.at(1).seconds, 62.25);
}

// A sheet whose row of thumbnails is longer than the number of thumbnails it says it holds: the places behind
// them are empty, and what stands there is no thumbnail of ours.
const char *kPaddedRow = "/9j/2S1WVFhCR04tLgQAAB+LCAAAAAAAAv+NU1Fv0zAQdtYmjcsqgQRiwIQqnkCqsrbbxEuL2Ir2wiYNGlW8RW56baw4TmU728rvhmfwZW0nOla4yHaUu/vu7vsc4hBCflnDE213x27nIz6BPEyKbCwZF/qCpaBazREozXPZ73aDtn06reagEKZQ0JdQGMVEq3lZjAWPP8MizFOQfVkI4SL0m78hBqfApA5G4Td8qdqwV704FwJiY8t8SKPolMUpl7MzDmLyoqdAg7qCyaanMecxtqGH/DvoJ9qWOpE8Y4hyxgVUSIXsDxfaQBYM1vg6OFGKLc65NnSr10FKaIXcGcVeSRU/bc3EAC/i1q/dSNvm/OjqlkOXEN+ndifOaiEmJlDPbjvL9RhD0OPVUJyDKReZPrgJsvlRo1LDyDLZx6h3Wzi+vGUICRqFF+VAmEOp3Rrebt0eX5aTfFLs2jJ7J/dRqXb732qP24fT4+n7aaczOW6zQ+Ziif/vCid8ZkWOzabAz3sZU+l94fd7c2aSMC9LbDqrhmfw8KV5ufZ0N12V2OhqyWt1709Sgq+2OyZnApAx36M02DLeIMk1yNC2oaNhkisDcqWr+9P+cw+Co+DOjbNwr/nEJF4CfJYY1Nq3Vl9qjjCv7Xq7upS19f18+pFsWN2hy2vi/LCVsXp3O8befYxHvwGTBfBXLgQAAC1WVFhMRU4tNTE0LVZUWEVORC0=";
// A sheet whose rectangle holds the largest number that fits, which no picture can ever be.
const char *kHugeRectangle = "/9j/2S1WVFhCR04t4wMAAB+LCAAAAAAAAv+NU89v0zAUdsiPxsAkOCB+9VBxQ6qyttvEpUVsRbuwSYNGFbfITV4bK45T2c62cuG/5gp+LXQjsMKL7ET5nj+/9302cQgh323gG+PhPTudTXkGVZzX5UwyLvQ5K0B1O1NQmldyNBhEPfv0u51xLUytYCShNoqJbueingmefoBVXBUgR7IWwkfqV39jjE6ASR1N48/44dm0l8O0EgJSY7d5WyTJCUsLLhenHET2fKhAg7qErInsLXmKZegJ/wL6sbZbHUteMmQ55QJc4pL2ZKUNlNF4y6+jY6XY6oxrQ3eiDkpCXXITFGslHv7auRITgoRbXPuJtsWFyeVGQ5+QMKR2Js6vgZy4gAa3/j7CFESCFpqzP+ei1PvXUbk83HNbmLlN9V7v0PhioxAKNI3P1w2FSEjt9PFnC+8Vu7KS3vh8uLa592+bZ72D+dH8zbzfz4567ID5yP3/5WBrT6y7qWk6+3RYMlX86Xh7uGQmj6v1Fk3QM7yEu0/Liy0yaEJuarS3EfPZ76JEn2x1TC4EoGJhQGm0o71xXmmQsS1DJ5O8UgYkSo7D/2Yv253k6LRz7az8K56ZPMiBL3KDJoc26Oaqfr091qextT2Y7XekEfcf/ACoXzgg4wMAAC1WVFhMRU4tNDg3LVZUWEVORC0=";
void TestSheetBlock::reads_only_the_thumbnails_the_sheet_says_it_has()
{
    const SheetData data = SheetBlock::readBytes(QByteArray::fromBase64(QByteArray(kPaddedRow)));

    QCOMPARE(data.frames.size(), 2); // not the six empty places behind them
    QCOMPARE(data.frames.at(0).place, QRect(1, 2, 30, 40));
    QCOMPARE(data.frames.at(1).place, QRect(50, 2, 30, 40));
    QCOMPARE(data.frameAt(QPointF(60, 10)), 1);
}

void TestSheetBlock::a_rectangle_out_of_a_file_stays_within_what_a_picture_can_be()
{
    const SheetData data = SheetBlock::readBytes(QByteArray::fromBase64(QByteArray(kHugeRectangle)));

    QCOMPARE(data.frames.size(), 1);
    QCOMPARE(data.frames.at(0).place, QRect(1000000, 1000000, 1000000, 1000000));

    // the hit test may never count past what a number can hold
    QCOMPARE(data.frameAt(QPointF(1500000, 1500000)), 0);
    QCOMPARE(data.frameAt(QPointF(10, 10)), -1);
}

void TestSheetBlock::a_file_whose_figures_lie_gives_nothing()
{
    QTemporaryFile lying;
    QVERIFY(lying.open());
    lying.write(QByteArray(200, 'x'));
    lying.write("-VTXBGN-");
    lying.write(QByteArray(50, 'y'));
    lying.write("-VTXLEN-16000000-VTXEND-"); // it says sixteen million bytes stand before it
    lying.flush();

    QVERIFY(SheetBlock::read(lying.fileName()).isEmpty());
}

// --- Beyond the port --------------------------------------------------------
//
// The tests above came across with the reader and are its own (18.2.1). The
// two below are this project's, written while carrying it over.

void TestSheetBlock::a_sheet_behind_a_real_picture_is_read()
{
    // Every test above hands the reader a file that is almost all block. A
    // real sheet is a picture of some megabytes with the block behind its
    // end, so the reader seeks far into the file and reads only the end of
    // it (12.3.3, OR-5). That is the case a person actually has.
    QTemporaryFile file;
    QVERIFY(file.open());
    file.write(QByteArray(400000, 'x')); // the picture, as far as this test cares
    file.write(sheet());
    file.flush();

    const SheetData data = SheetBlock::read(file.fileName());

    QCOMPARE(data.frames.size(), 3);
    QCOMPARE(data.video, QStringLiteral("/films/birthday.mp4"));
    QCOMPARE(data.frames.at(1).seconds, 62.25);
}

void TestSheetBlock::no_damage_anywhere_in_a_sheet_breaks_the_reader()
{
    // **A picture is input from anywhere** (1.4.1, OR-4): a sheet may be
    // truncated at any point or have any byte of it changed, and the reader
    // must answer rather than fall over, hang or raise. The five damages
    // above are the ones that were once found by hand; this walks the whole
    // file.
    //
    // Whatever comes back, no rectangle may ever be larger than a picture
    // can be: that is the cap the reader puts on a number out of a file.
    const QByteArray whole = sheet();
    QVERIFY(whole.size() > 1000);
    constexpr int kFurthest = 1000000;

    const auto theAnswerIsSound = [kFurthest](const SheetData &data) {
        for (const SheetFrame &frame : data.frames) {
            if (qAbs(frame.place.x()) > kFurthest || qAbs(frame.place.y()) > kFurthest
                || qAbs(frame.place.width()) > kFurthest || qAbs(frame.place.height()) > kFurthest)
                return false;
        }
        return true;
    };

    // Cut short at every length. **A sheet that has lost even its last byte
    // has lost its end marker**, so every one of these is no sheet at all
    // and must come back empty — which is a real answer to check, where
    // "every rectangle is inside the cap" cannot fail, the reader holding
    // every rectangle to it anyway.
    for (int cut = 0; cut < whole.size(); ++cut) {
        const SheetData data = SheetBlock::readBytes(whole.left(cut));
        QVERIFY(data.isEmpty());
        QVERIFY(theAnswerIsSound(data));
    }

    // And the whole of it is still read.
    QCOMPARE(SheetBlock::readBytes(whole).frames.size(), 3);

    // and every single byte of it turned into another byte
    for (int at = 0; at < whole.size(); ++at) {
        QByteArray changed = whole;
        changed[at] = char(static_cast<unsigned char>(changed.at(at)) ^ 0xFF);
        QVERIFY(theAnswerIsSound(SheetBlock::readBytes(changed)));
    }
}

QTEST_APPLESS_MAIN(TestSheetBlock)

#include "test_sheet_block.moc"
