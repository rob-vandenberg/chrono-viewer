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

#include "start_request.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_start_request.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The dots tried on either system, and a link left as a link
// v1.0.1: Every path is made whole and absolute at the door
// v1.0.0: Initial release

class TestStartRequest : public QObject
{
    Q_OBJECT

private slots:
    void nothing_given_asks_for_no_picture();
    void one_path_is_the_picture_and_nothing_is_left();
    void several_paths_take_the_first_and_count_the_rest();
    void paths_that_do_not_exist_are_passed_through_unchanged();

    // Every path is made whole and absolute at the door, and the program
    // never holds a relative one (D-009, `theWholePath`).
    void a_relative_path_is_made_whole_at_the_door();
    void a_path_holding_a_single_dot_comes_out_without_it();
    void a_path_holding_two_dots_comes_out_without_them();
    void a_path_that_is_already_whole_is_left_as_it_is();
    void an_empty_path_stays_empty();
    void the_first_of_several_is_made_whole_too();
    void a_link_is_left_as_the_person_wrote_it();
};

void TestStartRequest::nothing_given_asks_for_no_picture()
{
    const StartRequest request = requestFromPaths({});

    QVERIFY(request.path.isEmpty());
    QCOMPARE(request.othersLeft, 0);
}

void TestStartRequest::one_path_is_the_picture_and_nothing_is_left()
{
    const StartRequest request = requestFromPaths({QStringLiteral("/pictures/one.png")});

    QCOMPARE(request.path, QStringLiteral("/pictures/one.png"));
    QCOMPARE(request.othersLeft, 0);
}

void TestStartRequest::several_paths_take_the_first_and_count_the_rest()
{
    const StartRequest request = requestFromPaths({QStringLiteral("/pictures/one.png"),
                                                   QStringLiteral("/pictures/two.png"),
                                                   QStringLiteral("/pictures/three.png")});

    QCOMPARE(request.path, QStringLiteral("/pictures/one.png"));
    QCOMPARE(request.othersLeft, 2);
}

void TestStartRequest::paths_that_do_not_exist_are_passed_through_unchanged()
{
    // Whether a path is there is not this one's business: the disk is the
    // reader's business, away from the window (1.4.2, 15.6).
    const StartRequest request = requestFromPaths(
        {QStringLiteral("/no/such/folder/at/all/holiday.jpg"), QStringLiteral("/nor/this.png")});

    QCOMPARE(request.path, QStringLiteral("/no/such/folder/at/all/holiday.jpg"));
    QCOMPARE(request.othersLeft, 1);
}

void TestStartRequest::a_relative_path_is_made_whole_at_the_door()
{
    // A path from the command line, from a drop or from a hand-over may be
    // relative to wherever the program was started. It is made whole here,
    // once, so that nothing further in the program ever holds a relative
    // one — and so that the picture is the same string the folder listing
    // holds, which is what makes it a member of its folder (8.7.1).
    //
    // The working directory is read rather than set: setting it would reach
    // every other test in this program, and a test never depends on what ran
    // before it (OR-11).
    const QString whole = theWholePath(QStringLiteral("holiday.jpg"));

    QCOMPARE(whole, QDir::current().absoluteFilePath(QStringLiteral("holiday.jpg")));
    QVERIFY(QDir::isAbsolutePath(whole));
}

void TestStartRequest::a_path_holding_a_single_dot_comes_out_without_it()
{
    // Written from the root this machine really has, so that it holds on
    // the Linux machine and on the Windows one, where a whole path begins
    // with a drive letter.
    const QString root = QDir::rootPath();
    QCOMPARE(theWholePath(root + QStringLiteral("pictures/./holiday.jpg")),
             root + QStringLiteral("pictures/holiday.jpg"));
}

void TestStartRequest::a_path_holding_two_dots_comes_out_without_them()
{
    const QString root = QDir::rootPath();
    QCOMPARE(theWholePath(root + QStringLiteral("pictures/album/../holiday.jpg")),
             root + QStringLiteral("pictures/holiday.jpg"));
}

void TestStartRequest::a_path_that_is_already_whole_is_left_as_it_is()
{
    const QString root = QDir::rootPath();
    QCOMPARE(theWholePath(root + QStringLiteral("pictures/holiday.jpg")),
             root + QStringLiteral("pictures/holiday.jpg"));
}

void TestStartRequest::an_empty_path_stays_empty()
{
    // Nothing was given, so there is nothing to make whole: the working
    // directory is not an answer to "which picture".
    QVERIFY(theWholePath(QString()).isEmpty());
}

void TestStartRequest::the_first_of_several_is_made_whole_too()
{
    const QString root = QDir::rootPath();
    const StartRequest request = requestFromPaths({root + QStringLiteral("pictures/./one.png"),
                                                   QStringLiteral("two.png")});

    QCOMPARE(request.path, root + QStringLiteral("pictures/one.png"));
    QCOMPARE(request.othersLeft, 1);
}

void TestStartRequest::a_link_is_left_as_the_person_wrote_it()
{
#ifdef Q_OS_WIN
    QSKIP("Links are another matter on this system");
#else
    // **A link is not followed** (D-009): the path is made whole, which the
    // operating system answers from memory, and not resolved to what it
    // really points at — which would ask the file system about every part of
    // it, can hold on a dead mount, and answers nothing at all for a file
    // that is not there. It also has to stay the same string the folder
    // listing holds, or the picture would be no member of its own folder.
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString real = folder.filePath(QStringLiteral("real"));
    const QString link = folder.filePath(QStringLiteral("linked"));
    QVERIFY(QDir().mkpath(real));
    QVERIFY(QFile::link(real, link));

    const QString whole = theWholePath(link + QStringLiteral("/./holiday.jpg"));

    QCOMPARE(whole, link + QStringLiteral("/holiday.jpg"));
    QVERIFY(!whole.contains(QStringLiteral("/real/")));
#endif
}

QTEST_APPLESS_MAIN(TestStartRequest)

#include "test_start_request.moc"
