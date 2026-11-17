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

#include "sheet_lookup.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageIOHandler>
#include <QRect>
#include <QScopedPointer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <limits>

// --- Version ------------------------------------------------------------
// test_sheet_lookup.cpp 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: The video, not the film
// v1.0.2: A turned side reflects the middle of the pixel the click was in
// v1.0.1: A click with a fraction lands where the person aimed (12.5.3.4)
// v1.0.0: Initial release

// The reading of the block away from the window (12.3), the point put into the file's own grid (12.4.1),
// and which thumbnail a double-click landed on (12.4.2, 12.4.3).
//
// **No sheet is built here.** What a sheet holds is the carried-over reader's business and is tested in
// `tests/unit/test_sheet_block.cpp`, which is the one test file that may hold what a block holds (OR-7).
// What is tested here is everything around it: the thread, the keeping, and the arithmetic — and the hit
// test is given a `SheetData` filled in by hand, which needs no sheet at all.

namespace
{

// A sheet of two thumbnails as the reader would have answered, in the file's own grid.
SheetData aSheetOfTwo()
{
    SheetData sheet;
    sheet.video = QStringLiteral("/videos/holiday.mp4");

    SheetFrame first;
    first.place = QRect(10, 10, 100, 60);
    first.seconds = 1.5;
    sheet.frames.append(first);

    SheetFrame second;
    second.place = QRect(120, 10, 100, 60);
    second.seconds = 62.25;
    sheet.frames.append(second);

    return sheet;
}

} // namespace

class TestSheetLookup : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_folder.reset(new QTemporaryDir);
        QVERIFY(m_folder->isValid());
    }

    void cleanup() { m_folder.reset(); }

    // --- The point in the file's own grid (12.4.1) ----------------------

    void a_picture_the_right_way_up_leaves_the_point_where_it_is()
    {
        const QPointF same = theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                                            QSize(200, 100),
                                                            QImageIOHandler::TransformationNone);
        QCOMPARE(same, QPointF(30.0, 40.0));
    }

    // **A side that is turned round reflects the middle of the pixel the
    // click was in**, because a click is a place inside a pixel and that
    // pixel is turned round with the picture. So a click at 30 comes back
    // at 200 - 30.5, which is inside pixel 169 — the pixel that really is
    // the mirror of pixel 30.
    void a_picture_mirrored_has_its_point_mirrored_back()
    {
        const QPointF same = theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                                            QSize(200, 100),
                                                            QImageIOHandler::TransformationMirror);
        QCOMPARE(same, QPointF(169.5, 40.0));
    }

    void a_picture_flipped_has_its_point_flipped_back()
    {
        const QPointF same = theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                                            QSize(200, 100),
                                                            QImageIOHandler::TransformationFlip);
        QCOMPARE(same, QPointF(30.0, 59.5));
    }

    void a_picture_turned_half_way_has_its_point_turned_back()
    {
        const QPointF same = theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                                            QSize(200, 100),
                                                            QImageIOHandler::TransformationRotate180);
        QCOMPARE(same, QPointF(169.5, 59.5));
    }

    // A quarter turn swaps the two sides, so the shown picture is 100 across
    // and 200 down where the file is 200 across and 100 down.
    void a_picture_turned_a_quarter_has_its_point_turned_back()
    {
        const QPointF same = theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                                            QSize(200, 100),
                                                            QImageIOHandler::TransformationRotate90);
        QCOMPARE(same, QPointF(40.0, 69.5));
    }

    void a_picture_turned_three_quarters_has_its_point_turned_back()
    {
        const QPointF same = theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                                            QSize(200, 100),
                                                            QImageIOHandler::TransformationRotate270);
        QCOMPARE(same, QPointF(159.5, 30.0));
    }

    void a_picture_mirrored_and_turned_a_quarter_has_both_undone()
    {
        const QPointF same =
                theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                               QSize(200, 100),
                                               QImageIOHandler::TransformationMirrorAndRotate90);
        QCOMPARE(same, QPointF(159.5, 69.5));
    }

    // **The first row and column of a turned picture stay inside it.**
    // Reflecting the click as it came would put a click on the picture's
    // own first pixel at exactly the far edge, which is one pixel outside
    // the picture, and the double-click would fall through to full screen
    // on a strip a person can easily hit.
    void the_first_pixel_of_a_turned_picture_is_still_inside_it()
    {
        const QSize stored(200, 100);

        const QPointF mirrored = theSamePointInTheStoredPicture(
                QPointF(0.0, 0.0), stored, QImageIOHandler::TransformationMirror);
        QCOMPARE(mirrored, QPointF(199.5, 0.0));
        QVERIFY(mirrored.x() < stored.width());

        const QPointF flipped = theSamePointInTheStoredPicture(
                QPointF(0.0, 0.0), stored, QImageIOHandler::TransformationFlip);
        QCOMPARE(flipped, QPointF(0.0, 99.5));
        QVERIFY(flipped.y() < stored.height());

        const QPointF turned = theSamePointInTheStoredPicture(
                QPointF(0.0, 0.0), stored, QImageIOHandler::TransformationRotate180);
        QCOMPARE(turned, QPointF(199.5, 99.5));
    }

    void a_picture_flipped_and_turned_a_quarter_has_both_undone()
    {
        const QPointF same =
                theSamePointInTheStoredPicture(QPointF(30.0, 40.0),
                                               QSize(200, 100),
                                               QImageIOHandler::TransformationFlipAndRotate90);
        QCOMPARE(same, QPointF(40.0, 30.0));
    }

    // A value this version of Qt knows and we do not must not throw the
    // point away: the picture was shown as it was, so the point stands
    // (OR-4).
    void a_turning_we_do_not_know_leaves_the_point_alone()
    {
        const QPointF same = theSamePointInTheStoredPicture(QPointF(30.0, 40.0), QSize(200, 100), 99);
        QCOMPARE(same, QPointF(30.0, 40.0));
    }

    // --- Which thumbnail was clicked (12.4.2, 12.4.3) -------------------

    void a_point_on_a_thumbnail_is_that_thumbnail()
    {
        QCOMPARE(whichFrameWasClicked(aSheetOfTwo(),
                                      QPointF(50.0, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 0);
        QCOMPARE(whichFrameWasClicked(aSheetOfTwo(),
                                      QPointF(150.0, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 1);
    }

    // **A thumbnail's edge is where it looks.** A click arrives with a
    // fraction whenever the picture is zoomed, and the reader used to round
    // it to a whole pixel first, which moved every edge by half a pixel:
    // 109.6 on a thumbnail covering 10 to 109 rounded to 110 and missed it,
    // and 9.6 rounded to 10 and hit a thumbnail it was outside of
    // (12.5.3.4).
    void a_click_with_a_fraction_lands_where_the_person_aimed()
    {
        const SheetData sheet = aSheetOfTwo(); // the first covers 10 to 109 across, 10 to 69 down

        // Just inside the far edge: a hit, and it used to be a miss.
        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(109.6, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 0);

        // Just outside the near edge: no hit, and it used to be one.
        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(9.6, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);

        // And the same at the top and the bottom edge.
        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(50.0, 69.6),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 0);
        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(50.0, 9.6),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
    }

    // The very corner of a thumbnail belongs to it, and the pixel after its
    // far edge does not.
    void a_thumbnail_holds_its_own_corner_and_stops_at_its_far_edge()
    {
        const SheetData sheet = aSheetOfTwo();

        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(10.0, 10.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 0);
        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(110.0, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
    }

    // A point that is no number is on no thumbnail, and nothing falls over
    // (OR-4).
    void a_point_that_is_no_number_is_on_no_thumbnail()
    {
        const SheetData sheet = aSheetOfTwo();
        const double notANumber = std::numeric_limits<double>::quiet_NaN();
        const double endless = std::numeric_limits<double>::infinity();

        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(notANumber, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(50.0, notANumber),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
        QCOMPARE(whichFrameWasClicked(sheet,
                                      QPointF(endless, endless),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
    }

    void a_point_in_the_gap_between_two_thumbnails_is_no_thumbnail()
    {
        QCOMPARE(whichFrameWasClicked(aSheetOfTwo(),
                                      QPointF(115.0, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
    }

    void a_point_in_the_margin_of_the_sheet_is_no_thumbnail()
    {
        QCOMPARE(whichFrameWasClicked(aSheetOfTwo(),
                                      QPointF(5.0, 5.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
    }

    void a_point_outside_the_picture_is_no_thumbnail()
    {
        QCOMPARE(whichFrameWasClicked(aSheetOfTwo(),
                                      QPointF(-5.0, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
        QCOMPARE(whichFrameWasClicked(aSheetOfTwo(),
                                      QPointF(50.0, 400.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
    }

    void a_picture_that_carries_nothing_has_no_thumbnail_anywhere()
    {
        const SheetData nothing;
        QVERIFY(nothing.isEmpty());
        QCOMPARE(whichFrameWasClicked(nothing,
                                      QPointF(50.0, 30.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationNone),
                 -1);
    }

    // The turning is undone before the rectangles are looked at, so the same
    // click on the same thumbnail is that thumbnail whichever way the file
    // says the picture stands.
    void a_turned_sheet_still_hits_the_thumbnail_the_person_clicked()
    {
        // The file is 300 across and 100 down; turned a quarter it is shown
        // 100 across and 300 down. The point 60, 40 of the shown picture is
        // the point 50, 40 of the file, which is inside the first
        // thumbnail's 10, 10 to 110, 70.
        QCOMPARE(whichFrameWasClicked(aSheetOfTwo(),
                                      QPointF(60.0, 50.0),
                                      QSize(300, 100),
                                      QImageIOHandler::TransformationRotate90),
                 0);
    }

    // --- The reading itself (12.3, 12.6.3) ------------------------------

    void an_ordinary_picture_answers_that_it_carries_nothing()
    {
        const QString picture = aPlainPicture(QStringLiteral("ordinary.png"));

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(picture, QFileInfo(picture).size(), QDateTime::currentDateTime(), 1);
        QVERIFY(answered.wait(5000));

        QCOMPARE(answered.count(), 1);
        QCOMPARE(answered.at(0).at(0).toULongLong(), 1ull);
        QVERIFY(answered.at(0).at(2).value<SheetData>().isEmpty());
    }

    // Any failure of any kind means "no block", and nothing is said (12.6.3).
    void a_file_that_is_not_a_picture_at_all_answers_that_it_carries_nothing()
    {
        const QString notAPicture = m_folder->filePath(QStringLiteral("notes.txt"));
        QFile file(notAPicture);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("this is not a picture and it carries no block at all");
        file.close();

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(notAPicture, QFileInfo(notAPicture).size(), QDateTime::currentDateTime(), 1);
        QVERIFY(answered.wait(5000));
        QVERIFY(answered.at(0).at(2).value<SheetData>().isEmpty());
    }

    void a_picture_that_is_not_there_answers_that_it_carries_nothing()
    {
        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(m_folder->filePath(QStringLiteral("gone.png")), 0, QDateTime(), 1);
        QVERIFY(answered.wait(5000));
        QVERIFY(answered.at(0).at(2).value<SheetData>().isEmpty());
    }

    // The answer is kept for that one picture, so a second double-click does
    // not read the file again (12.3.2).
    void the_same_picture_is_not_read_a_second_time()
    {
        const QString picture = aPlainPicture(QStringLiteral("kept.png"));
        const qint64 size = QFileInfo(picture).size();
        const QDateTime changed = QFileInfo(picture).lastModified();

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(picture, size, changed, 1);
        QVERIFY(answered.wait(5000));
        QCOMPARE(lookup.howManyTimesAFileWasRead(), 1);

        lookup.ask(picture, size, changed, 2);
        QCOMPARE(answered.count(), 2);
        QCOMPARE(answered.at(1).at(0).toULongLong(), 2ull);
        QCOMPARE(lookup.howManyTimesAFileWasRead(), 1);
    }

    // The kept answer belongs to the path together with the file's size and
    // its moment of last change, so a file that changed is read again
    // (12.3.2).
    void a_file_that_changed_is_read_again()
    {
        const QString picture = aPlainPicture(QStringLiteral("changing.png"));
        const QDateTime changed = QFileInfo(picture).lastModified();

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(picture, QFileInfo(picture).size(), changed, 1);
        QVERIFY(answered.wait(5000));
        QCOMPARE(lookup.howManyTimesAFileWasRead(), 1);

        lookup.ask(picture, QFileInfo(picture).size() + 1, changed, 2);
        QVERIFY(answered.wait(5000));
        QCOMPARE(lookup.howManyTimesAFileWasRead(), 2);
    }

    void another_picture_is_read_rather_than_the_kept_answer_given()
    {
        const QString one = aPlainPicture(QStringLiteral("one.png"));
        const QString two = aPlainPicture(QStringLiteral("two.png"));

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(one, QFileInfo(one).size(), QFileInfo(one).lastModified(), 1);
        QVERIFY(answered.wait(5000));
        lookup.ask(two, QFileInfo(two).size(), QFileInfo(two).lastModified(), 2);
        QVERIFY(answered.wait(5000));

        QCOMPARE(lookup.howManyTimesAFileWasRead(), 2);
        QCOMPARE(answered.at(1).at(1).toString(), two);
    }

    // A second ask while the first is still being answered is ignored
    // (12.3.1.1), so it is never answered and nothing happens for it.
    void a_second_ask_while_one_is_still_being_answered_is_ignored()
    {
        const QString picture = aPlainPicture(QStringLiteral("busy.png"));
        const qint64 size = QFileInfo(picture).size();
        const QDateTime changed = QFileInfo(picture).lastModified();

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(picture, size, changed, 1);
        QVERIFY(lookup.oneIsStillBeingAnswered());
        lookup.ask(picture, size, changed, 2);

        QVERIFY(answered.wait(5000));
        QCOMPARE(answered.count(), 1);
        QCOMPARE(answered.at(0).at(0).toULongLong(), 1ull);
    }

    void forgetting_what_is_kept_makes_the_file_be_read_again()
    {
        const QString picture = aPlainPicture(QStringLiteral("forgotten.png"));
        const qint64 size = QFileInfo(picture).size();
        const QDateTime changed = QFileInfo(picture).lastModified();

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(picture, size, changed, 1);
        QVERIFY(answered.wait(5000));

        lookup.forgetWhatIsKept();
        lookup.ask(picture, size, changed, 2);
        QVERIFY(answered.wait(5000));
        QCOMPARE(lookup.howManyTimesAFileWasRead(), 2);
    }

    void the_size_of_the_picture_as_the_file_holds_it_comes_back_with_the_answer()
    {
        const QString picture = aPlainPicture(QStringLiteral("sized.png"));

        SheetLookup lookup;
        QSignalSpy answered(&lookup, &SheetLookup::answered);
        lookup.ask(picture, QFileInfo(picture).size(), QDateTime::currentDateTime(), 1);
        QVERIFY(answered.wait(5000));

        QCOMPARE(answered.at(0).at(4).toSize(), QSize(40, 20));
        QCOMPARE(answered.at(0).at(3).toInt(), int(QImageIOHandler::TransformationNone));
    }

private:
    // A picture carrying nothing behind it, which is what nearly every
    // picture is.
    QString aPlainPicture(const QString &name)
    {
        const QString path = m_folder->filePath(name);
        QImage picture(40, 20, QImage::Format_RGB32);
        picture.fill(Qt::darkCyan);
        if (!picture.save(path))
            return QString();
        return path;
    }

    QScopedPointer<QTemporaryDir> m_folder;
};

QTEST_MAIN(TestSheetLookup)
#include "test_sheet_lookup.moc"
