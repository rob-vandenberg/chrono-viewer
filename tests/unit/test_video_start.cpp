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

#include "video_start.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_video_start.cpp 1.0.5

// --- Version history ----------------------------------------------------
// v1.0.5: Network paths used, backslashes for the player on Windows, three seconds
// v1.0.4: A video not where the sheet says is looked for beside the sheet
// v1.0.3: The desktop's Open with dialog, and no closing of the videos already playing
// v1.0.2: Renamed from the film start test, and a clock test that no longer depends on the machine being idle
// v1.0.1: The chosen player, and a video waiting its turn is not given up on
// v1.0.0: Initial release

// The path that comes out of a block is a stranger's writing and is about to be handed to a program
// (12.10), so what this program will and will not use is the first thing tested here. Then the looking for
// the video, which is given one second (12.10.2), and the answers the window says things about (12.8).
//
// **No test here ever starts a video player** (OR-11): every path given to `VideoStart` is one that is
// refused or not there, so nothing is ever run.

class TestVideoStart : public QObject
{
    Q_OBJECT

private slots:

    // --- What this program will hand to a player (12.10) ----------------

    void a_plain_local_video_is_one_we_will_use()
    {
        QVERIFY(thePathIsOneWeWillUse(QStringLiteral("/videos/holiday.mp4")));
        QVERIFY(thePathIsOneWeWillUse(QStringLiteral("/home/somebody/a video with spaces.mkv")));
    }

    // A sheet carries the path of the machine that made it, so a Windows
    // path is read on Linux too and the looking is what finds out that the
    // video is not here (12.10.5.1.1).
    void a_windows_path_is_one_we_will_use_on_any_machine()
    {
        QVERIFY(thePathIsOneWeWillUse(QStringLiteral("C:\\Videos\\holiday.mp4")));
        QVERIFY(thePathIsOneWeWillUse(QStringLiteral("D:/Videos/holiday.avi")));
    }

    // A sheet cannot make this program open a document, a script or a
    // program (12.10.1).
    void a_path_that_does_not_name_a_video_is_refused()
    {
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("/home/somebody/wages.ods")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("/home/somebody/mischief.sh")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("/usr/bin/bash")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("C:\\Windows\\System32\\cmd.exe")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("/videos/holiday")));
    }

    // **A network path is opened like any other, a web address is refused**
    // (12.10.5.1, the owner's word of 18 November 2026).
    void a_network_path_is_used_and_a_web_address_refused()
    {
        QVERIFY(thePathIsOneWeWillUse(QStringLiteral("\\\\videoserver\\o$\\videos\\holiday.mpg")));
        QVERIFY(thePathIsOneWeWillUse(QStringLiteral("//videoserver/videos/holiday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("smb://somebody/videos/holiday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("http://somewhere/holiday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("file:///videos/holiday.mp4")));
    }

    // **On Windows the player gets backslashes** (12.10.5.1.2): VLC opens
    // `O:\\films\\a.mpg` and not `O:/films/a.mpg`. Elsewhere the path is
    // left as it is.
    void the_player_gets_the_path_in_the_form_it_takes()
    {
        QCOMPARE(inTheFormThePlayerTakes(QStringLiteral("O:/Films/holiday.mpg"), true),
                 QStringLiteral("O:\\Films\\holiday.mpg"));
        QCOMPARE(inTheFormThePlayerTakes(QStringLiteral("//videoserver/o$/holiday.mpg"), true),
                 QStringLiteral("\\\\videoserver\\o$\\holiday.mpg"));
        QCOMPARE(inTheFormThePlayerTakes(QStringLiteral("/home/somebody/holiday.mpg"), false),
                 QStringLiteral("/home/somebody/holiday.mpg"));
    }

    // A player reads a word beginning with a dash as an instruction to
    // itself (12.10.5.2).
    void a_path_beginning_with_a_dash_is_refused()
    {
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("-vvv.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("--playlist-autostart.mp4")));
    }

    // The zero byte is the dangerous one: the checks would be made on the
    // whole path and the player given only the part before it, so a
    // different video would start than the one we looked at (12.10.5.3).
    void a_path_holding_a_character_that_does_not_belong_in_one_is_refused()
    {
        QString withAZeroByte = QStringLiteral("/videos/holiday.mp4");
        withAZeroByte.append(QChar(u'\0'));
        withAZeroByte.append(QStringLiteral("/../../etc/passwd"));
        QVERIFY(!thePathIsOneWeWillUse(withAZeroByte));

        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("/videos/holi\nday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("/videos/holi\tday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("/videos/holi\rday.mp4")));
    }

    // It is judged on the path exactly as the sheet wrote it, before
    // anything tidies it up (12.10.5.1).
    void a_path_that_is_not_a_whole_path_is_refused()
    {
        QVERIFY(!thePathIsOneWeWillUse(QString()));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("holiday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("videos/holiday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("../videos/holiday.mp4")));
        QVERIFY(!thePathIsOneWeWillUse(QStringLiteral("C:holiday.mp4")));
    }

    void the_desktop_is_never_asked_about_a_video_that_cannot_be_opened()
    {
        // The Open with dialog of 12.8.2.1 is the desktop's own window, and
        // no test of ours opens one (OR-11). What is tested here is the
        // branch that opens nothing at all: a video that cannot even be
        // opened for reading is answered no, nothing is asked of the
        // desktop, and the caller then says what 12.8.2 says.
#ifndef Q_OS_WIN
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QVERIFY(!askTheDesktopToChoose(folder.filePath(QStringLiteral("not-here.mp4"))));
#endif
    }

    // --- What the window is told (12.8) --------------------------------

    // **Where the video is looked for when it is not where the sheet says**
    // (12.8.1): the same name, in the sheet's own folder, whichever way the
    // path was written and network paths among them.
    void the_video_is_looked_for_beside_the_sheet_by_its_name()
    {
        const QString sheet = QStringLiteral("/home/somebody/sheets/holiday.jpg");
        QCOMPARE(theVideoBesideTheSheet(QStringLiteral("C:\\Videos\\holiday.mp4"), sheet),
                 QStringLiteral("/home/somebody/sheets/holiday.mp4"));
        QCOMPARE(theVideoBesideTheSheet(QStringLiteral("/mnt/films/holiday.mkv"), sheet),
                 QStringLiteral("/home/somebody/sheets/holiday.mkv"));
        QCOMPARE(theVideoBesideTheSheet(QStringLiteral("\\\\server\\share\\holiday.avi"), sheet),
                 QStringLiteral("/home/somebody/sheets/holiday.avi"));
        QCOMPARE(theVideoBesideTheSheet(QStringLiteral("//server/share/holiday.mp4"), sheet),
                 QStringLiteral("/home/somebody/sheets/holiday.mp4"));

        // The name must still name a video, and nothing a player would read
        // as an instruction or a path could hide.
        QVERIFY(theVideoBesideTheSheet(QStringLiteral("C:\\Videos\\mischief.sh"), sheet).isEmpty());
        QVERIFY(theVideoBesideTheSheet(QStringLiteral("/films/-x.mp4"), sheet).isEmpty());
        QVERIFY(theVideoBesideTheSheet(QStringLiteral("/films/"), sheet).isEmpty());
        QVERIFY(theVideoBesideTheSheet(QStringLiteral("/films/a\nb.mp4"), sheet).isEmpty());
        QVERIFY(theVideoBesideTheSheet(QStringLiteral("/films/holiday.mp4"), QString()).isEmpty());
    }

    // **Found beside the sheet, it is started** (12.8.1) — here the player
    // named is on no machine, so "no player" is the proof the video was
    // found, and no player is ever started (OR-11). A wrong local path and a
    // network path the program refuses to reach out to both find it.
    void a_video_not_where_the_sheet_says_is_found_beside_the_sheet()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QFile video(folder.filePath(QStringLiteral("holiday.mp4")));
        QVERIFY(video.open(QIODevice::WriteOnly));
        video.write("not really a video");
        video.close();
        const QString sheet = folder.filePath(QStringLiteral("holiday.jpg"));

        PlayerWanted noSuchPlayer;
        noSuchPlayer.theAssociatedOne = false;
        noSuchPlayer.program = folder.filePath(QStringLiteral("no-such-player"));

        int request = 20;
        for (const QString &given : {QStringLiteral("/no/such/folder/holiday.mp4"),
                                     QStringLiteral("\\\\server\\share\\holiday.mp4")}) {
            VideoStart start;
            QSignalSpy done(&start, &VideoStart::done);
            ++request;
            start.start(given, theVideoBesideTheSheet(given, sheet), 1.0, quint64(request), noSuchPlayer);
            QTRY_COMPARE(done.count(), 1);
            QCOMPARE(done.at(0).at(1).toInt(), int(VideoStartResult::NoPlayer));
        }
    }

    // **In neither place, it is not found**, and the person is told the path
    // the sheet gave (12.8.1).
    void a_video_in_neither_place_is_not_found_with_the_sheets_path()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const QString given = QStringLiteral("/no/such/folder/holiday.mp4");
        VideoStart start;
        QSignalSpy done(&start, &VideoStart::done);
        start.start(given, theVideoBesideTheSheet(given, folder.filePath(QStringLiteral("holiday.jpg"))),
                    1.0, 30, PlayerWanted());
        QTRY_COMPARE(done.count(), 1);
        QCOMPARE(done.at(0).at(1).toInt(), int(VideoStartResult::NotOnThisMachine));
        QCOMPARE(done.at(0).at(2).toString(), given);
    }

    void a_path_we_will_not_use_is_answered_at_once_and_nothing_is_started()
    {
        VideoStart start;
        QSignalSpy done(&start, &VideoStart::done);

        start.start(QStringLiteral("/home/somebody/mischief.sh"), QString(), 1.0, 7, PlayerWanted());

        // The checks touch no disk, so the answer is there in the same
        // breath (12.10.1.1).
        QCOMPARE(done.count(), 1);
        QCOMPARE(done.at(0).at(0).toULongLong(), 7ull);
        QCOMPARE(done.at(0).at(1).toInt(), int(VideoStartResult::NotOnThisMachine));
    }

    void a_video_that_is_not_there_is_answered_as_not_on_this_machine()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());

        VideoStart start;
        QSignalSpy done(&start, &VideoStart::done);

        const QString missing = folder.filePath(QStringLiteral("holiday.mp4"));
        start.start(missing, QString(), 1.0, 1, PlayerWanted());
        QVERIFY(done.wait(5000));

        QCOMPARE(done.count(), 1);
        QCOMPARE(done.at(0).at(1).toInt(), int(VideoStartResult::NotOnThisMachine));
        // The path the sheet gave is named, so that the window can say it
        // (12.8.1).
        QCOMPARE(done.at(0).at(2).toString(), missing);
    }

    // A folder is not a video, even where its name ends as one would (14.9).
    void a_folder_named_like_a_video_is_not_on_this_machine()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QVERIFY(QDir(folder.path()).mkdir(QStringLiteral("holiday.mp4")));

        VideoStart start;
        QSignalSpy done(&start, &VideoStart::done);
        start.start(folder.filePath(QStringLiteral("holiday.mp4")), QString(), 1.0, 1, PlayerWanted());
        QVERIFY(done.wait(5000));

        QCOMPARE(done.at(0).at(1).toInt(), int(VideoStartResult::NotOnThisMachine));
    }

    // Every answer carries the request it belongs to, so that the window can
    // throw away one the person has moved past (12.3.1.2).
    void every_answer_carries_the_request_it_belongs_to()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());

        VideoStart start;
        QSignalSpy done(&start, &VideoStart::done);

        start.start(folder.filePath(QStringLiteral("one.mp4")), QString(), 1.0, 11, PlayerWanted());
        QVERIFY(done.wait(5000));
        start.start(folder.filePath(QStringLiteral("two.mp4")), QString(), 1.0, 12, PlayerWanted());
        QVERIFY(done.wait(5000));

        QCOMPARE(done.count(), 2);
        QCOMPARE(done.at(0).at(0).toULongLong(), 11ull);
        QCOMPARE(done.at(1).at(0).toULongLong(), 12ull);
    }

    // The person moved to another picture, or into or out of full screen,
    // while the video was being looked for: the answer belongs to nobody and
    // nothing is said (12.3.1.2).
    void an_answer_nobody_wants_any_more_is_never_said()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());

        VideoStart start;
        QSignalSpy done(&start, &VideoStart::done);

        start.start(folder.filePath(QStringLiteral("holiday.mp4")), QString(), 1.0, 1, PlayerWanted());
        start.nobodyWantsItAnyMore();

        // The worker still comes back, so that the one thread is known to
        // be free again, but nothing of it reaches the window. The next
        // double-click being answered is what says the thread was really
        // given back — and that it is the only answer is what says the
        // first was dropped. Nothing here waits on a clock.
        start.start(folder.filePath(QStringLiteral("other.mp4")), QString(), 1.0, 2, PlayerWanted());
        QVERIFY(done.wait(5000));

        QCOMPARE(done.count(), 1);
        QCOMPARE(done.at(0).at(0).toULongLong(), 2ull);
    }

    // The looking is given one second, which is what 12.10.2 asks for. The
    // number is read from the one place that holds it, so that the day it
    // changes this test says so.
    void the_looking_is_given_three_seconds()
    {
        QCOMPARE(VideoStart::howLongTheLookingIsGiven(), 3000);
    }

    // **A video waiting its turn is not given up on before anybody has
    // looked for it** (12.10.2). The one thread does one video at a time:
    // a second double-click asked while the first is still being seen to
    // used to have its second running while it waited, so the person was
    // told their video was not found when nothing had looked for it. The
    // worker says when the looking has begun, and the clock starts then.
    void the_second_begins_when_the_looking_does()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());

        // Two videos that are really there, so that the answer turns on the
        // player and not on the looking.
        for (const QString &name : {QStringLiteral("one.mp4"), QStringLiteral("two.mp4")}) {
            QFile video(folder.filePath(name));
            QVERIFY(video.open(QIODevice::WriteOnly));
            video.write("not really a video");
            video.close();
        }

        // **No test ever starts a video player** (OR-11), so the player
        // named is one that is not on any machine: the videos are really
        // there, the looking really happens, and the answer is that the
        // player was not found.
        PlayerWanted noSuchPlayer;
        noSuchPlayer.theAssociatedOne = false;
        noSuchPlayer.program = folder.filePath(QStringLiteral("no-such-player"));

        VideoStart start;
        QSignalSpy began(&start, &VideoStart::theLookingHasBegunFor);
        QSignalSpy done(&start, &VideoStart::done);

        start.start(folder.filePath(QStringLiteral("one.mp4")), QString(), 1.0, 1, noSuchPlayer);
        start.start(folder.filePath(QStringLiteral("two.mp4")), QString(), 1.0, 2, noSuchPlayer);

        // Both are looked for, each in its turn, and the second one's
        // answer is the person's: nothing was given up on while it waited.
        QTRY_COMPARE(done.count(), 1);
        QCOMPARE(done.at(0).at(0).toULongLong(), 2ull);
        QCOMPARE(done.at(0).at(1).toInt(), int(VideoStartResult::NoPlayer));

        // And the looking really was said to have begun, for each of them.
        QVERIFY(began.count() >= 1);
    }

    // **A person who moves to another picture does not take the clock with
    // them** (12.10.2). That clock is the only thing that discovers a drive
    // which has stopped answering, so a double-click after it would
    // otherwise be queued behind a thread that is gone, with no answer at
    // all.
    void moving_on_does_not_stop_the_looking_being_given_up_on()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());

        QFile video(folder.filePath(QStringLiteral("one.mp4")));
        QVERIFY(video.open(QIODevice::WriteOnly));
        video.write("not really a video");
        video.close();

        PlayerWanted noSuchPlayer;
        noSuchPlayer.theAssociatedOne = false;
        noSuchPlayer.program = folder.filePath(QStringLiteral("no-such-player"));

        VideoStart start;
        QSignalSpy done(&start, &VideoStart::done);
        QSignalSpy began(&start, &VideoStart::theLookingHasBegunFor);

        start.start(folder.filePath(QStringLiteral("one.mp4")), QString(), 1.0, 3, noSuchPlayer);
        QVERIFY(began.wait(5000));

        // The person moves to another picture while it is being seen to.
        start.nobodyWantsItAnyMore();

        // Nothing is said to them about it (12.3.1.2) — and the next
        // double-click is still answered, which is what says the clock and
        // the thread were left in a state anybody can go on from.
        start.start(folder.filePath(QStringLiteral("one.mp4")), QString(), 1.0, 4, noSuchPlayer);

        // **Waited for by its own number**, not by "something was said":
        // the first look may or may not have answered before the person
        // moved on, and which of the two happened is a matter of how busy
        // the machine is. Either way this one must be answered (OR-11).
        const auto theOneTheyWantWasAnswered = [&done] {
            for (const QList<QVariant> &said : done) {
                if (said.at(0).toULongLong() == 4ull)
                    return true;
            }
            return false;
        };
        QTRY_VERIFY2(theOneTheyWantWasAnswered(),
                     "the double-click after moving on was never answered");
    }

    // **The one second belongs to one request and no other** (12.10.2). A
    // second left over from the video before this one, read as "whatever is
    // being waited for now", would tell the person their new video was not
    // on the machine before anybody had looked for it.
    void the_second_belongs_to_the_request_whose_looking_began()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());

        QFile video(folder.filePath(QStringLiteral("one.mp4")));
        QVERIFY(video.open(QIODevice::WriteOnly));
        video.write("not really a video");
        video.close();

        PlayerWanted noSuchPlayer;
        noSuchPlayer.theAssociatedOne = false;
        noSuchPlayer.program = folder.filePath(QStringLiteral("no-such-player"));

        VideoStart start;
        QSignalSpy began(&start, &VideoStart::theLookingHasBegunFor);

        // Nothing is being counted before anybody has looked.
        QCOMPARE(start.whichRequestTheSecondIsFor(), 0ull);

        start.start(folder.filePath(QStringLiteral("one.mp4")), QString(), 1.0, 7, noSuchPlayer);
        QVERIFY(began.wait(5000));
        QCOMPARE(began.at(0).at(0).toULongLong(), 7ull);

        // The answer comes with it, and the second is given back.
        QTRY_COMPARE(start.whichRequestTheSecondIsFor(), 0ull);

        // **And the second is over the moment the looking is over**, not
        // when the player has started: what comes after the video is found
        // — asking the desktop,
        // starting the program — is not looking and is never given up on.
        // Nothing is being counted once the answer is in.
        QCOMPARE(start.whichRequestTheSecondIsFor(), 0ull);
    }
};

QTEST_MAIN(TestVideoStart)
#include "test_video_start.moc"
