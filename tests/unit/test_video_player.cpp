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


#include "video_player.h"

#include <QFile>
#include <QStringList>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>
#include <QVector>

#include <cmath>
#include <limits>

// --- Version ------------------------------------------------------------
// test_video_player.cpp 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: Renamed from the film player test
// v1.0.2: This project's own: the gate between a sheet and a player, and every switch
// v1.0.1: The paragraphs of this project's brief, where the old comments named another document
// v1.0.0: Carried over with the player and ported to Qt Test (18.2.1)

// The tests of the carried-over player (12.5.2), ported from the framework they were written for to Qt's
// own, which this project uses (18.2.1): each test is a slot and each comparison is Qt's, and **what they
// feed in and what they expect is unchanged** — every command they read, every player they make, and every
// moment they expect written down.
//
// No test here ever starts a real player (18.7): the class is asked only what it knows.

namespace
{
/** A file standing in for a program, so these tests do not depend on what a machine happens to hold. */
QString aProgram(QTemporaryDir &folder, const QString &name)
{
    const QString whole = folder.filePath(name);
    QFile file(whole);
    if (!file.open(QIODevice::WriteOnly))
        return QString();
    file.write("not really a program");
    file.close();
    return whole;
}

// The words a failure says, kept as the tests wrote them: Qt takes them as one piece of text.
const char *aboutIt(const char *program, const char *what)
{
    static QByteArray said;
    said = QByteArray(program) + ' ' + what;
    return said.constData();
}

} // namespace

class TestVideoPlayer : public QObject
{
    Q_OBJECT

private slots:
    void reads_what_the_machine_really_runs();
    void a_player_we_do_not_know_is_still_a_player();
    void gives_the_player_the_moment_where_it_can_read_it();
    void closes_only_what_is_a_video_player();
    void leaves_to_the_system_what_is_not_ours_to_run();
    void takes_the_player_out_of_the_machines_own_command();
    void runs_a_program_it_does_not_know();
    void writes_the_moment_the_way_each_player_wants_it();
    void every_player_we_know_has_the_shape_it_wants();
    void the_table_gives_each_player_its_own_shape();
    void a_player_picked_from_the_disk_is_driven_by_its_name();

    // Beyond the port: this project's own tests of the carried player.
    void whether_a_path_names_a_video();
    void every_player_we_know_is_given_the_switch_the_brief_names();
};

void TestVideoPlayer::reads_what_the_machine_really_runs()
{
    // a desktop entry names the program and what the desktop standard wants beside it
    QCOMPARE(VideoPlayers::wordsOfCommand(QStringLiteral("haruna %u")), QStringList{QStringLiteral("haruna")});
    QCOMPARE(VideoPlayers::wordsOfCommand(QStringLiteral("/usr/bin/vlc --started-from-file %U")),
              (QStringList{QStringLiteral("/usr/bin/vlc"), QStringLiteral("--started-from-file")}));

    // what the machine puts in front of the program is not the program
    QCOMPARE(VideoPlayers::wordsOfCommand(QStringLiteral("env LANG=C /usr/bin/mpv -- %f")),
              (QStringList{QStringLiteral("/usr/bin/mpv"), QStringLiteral("--")}));
    QCOMPARE(VideoPlayers::wordsOfCommand(QStringLiteral("LD_LIBRARY_PATH=/opt/x/lib /opt/x/bin/player %U")),
              QStringList{QStringLiteral("/opt/x/bin/player")});

    // a wrapper keeps every word it needs, or it starts nothing
    QCOMPARE(VideoPlayers::wordsOfCommand(
                  QStringLiteral("/usr/bin/flatpak run --command=vlc org.videolan.VLC @@u %U @@")),
              (QStringList{QStringLiteral("/usr/bin/flatpak"), QStringLiteral("run"),
                           QStringLiteral("--command=vlc"), QStringLiteral("org.videolan.VLC")}));

    // a path with a space in it stands in quotes, the way a registry writes it, and may hold a % itself
    QCOMPARE(VideoPlayers::wordsOfCommand(QStringLiteral("\"C:\\Program Files\\VideoLAN\\vlc.exe\" \"%1\"")),
              QStringList{QStringLiteral("C:\\Program Files\\VideoLAN\\vlc.exe")});
    QCOMPARE(VideoPlayers::wordsOfCommand(
                  QStringLiteral("\"%ProgramFiles%\\Windows Media Player\\wmplayer.exe\" /prefetch:6 /Open \"%L\"")),
              (QStringList{QStringLiteral("%ProgramFiles%\\Windows Media Player\\wmplayer.exe"),
                           QStringLiteral("/prefetch:6"), QStringLiteral("/Open")}));

    // nothing to read
    QVERIFY(VideoPlayers::wordsOfCommand(QString()).isEmpty());
    QVERIFY(VideoPlayers::wordsOfCommand(QStringLiteral("   ")).isEmpty());
    QVERIFY(VideoPlayers::wordsOfCommand(QStringLiteral("%U")).isEmpty());
}

void TestVideoPlayer::a_player_we_do_not_know_is_still_a_player()
{
    // a machine may open videos with something we have never heard of; it is started with the video alone,
    // and never swapped for another player (12.7.5)
    QTemporaryFile strange;
    QVERIFY(strange.open());

    const VideoPlayer player = VideoPlayers::byProgram(strange.fileName());
    QVERIFY(!(player.isEmpty()));
    QVERIFY(player.moment.isEmpty()); // no way of telling it a moment
    QCOMPARE(player.program, strange.fileName());

    // one that is not there at all is no player
    QVERIFY(VideoPlayers::byProgram(QStringLiteral("/no/such/player")).isEmpty());
    QVERIFY(VideoPlayers::byProgram(QString()).isEmpty());
}

void TestVideoPlayer::gives_the_player_the_moment_where_it_can_read_it()
{
    const QString video = QStringLiteral("/videos/a video.mp4");

    // the plain case: the moment, then the video
    VideoPlayer vlc;
    vlc.program = QStringLiteral("/usr/bin/vlc");
    vlc.moment = QStringLiteral("--start-time=%1");
    QCOMPARE(VideoPlayers::wordsForVideo(vlc, video, 62.25),
              (QStringList{QStringLiteral("--start-time=62.250"), video}));

    // the machine's own options are kept, and a -- means every word after it is a file name
    VideoPlayer mpv;
    mpv.program = QStringLiteral("/usr/bin/mpv");
    mpv.moment = QStringLiteral("--start=%1");
    mpv.before = QStringList{QStringLiteral("--player-operation-mode=pseudo-gui"), QStringLiteral("--")};
    QCOMPARE(VideoPlayers::wordsForVideo(mpv, video, 5.0),
              (QStringList{QStringLiteral("--player-operation-mode=pseudo-gui"), QStringLiteral("--start=5.000"),
                           QStringLiteral("--"), video}));

    // a player that understands no moment is given the video alone
    VideoPlayer haruna;
    haruna.program = QStringLiteral("/usr/bin/haruna");
    QCOMPARE(VideoPlayers::wordsForVideo(haruna, video, 5.0), QStringList{video});

    // the video is a word of its own, never written into another word: a path out of a sheet is untrusted
    VideoPlayer odd;
    odd.program = QStringLiteral("/usr/bin/player");
    odd.before = QStringList{QStringLiteral("/config"), QStringLiteral("%USERPROFILE%\\x.ini")};
    QCOMPARE(VideoPlayers::wordsForVideo(odd, QStringLiteral("/videos/$(rm -rf ~);x.mp4"), 5.0),
              (QStringList{QStringLiteral("/config"), QStringLiteral("%USERPROFILE%\\x.ini"),
                           QStringLiteral("/videos/$(rm -rf ~);x.mp4")}));

    // a moment that is no number, or before the start, is the start
    QCOMPARE(VideoPlayers::wordsForVideo(vlc, video, -10.0),
              (QStringList{QStringLiteral("--start-time=0.000"), video}));
    QCOMPARE(VideoPlayers::wordsForVideo(vlc, video, std::nan("")),
              (QStringList{QStringLiteral("--start-time=0.000"), video}));
}

void TestVideoPlayer::closes_only_what_is_a_video_player()
{
    VideoPlayer known;
    known.program = QStringLiteral("/usr/bin/vlc");
    known.moment = QStringLiteral("--start-time=%1");
    QVERIFY(VideoPlayers::isThePlayerItself(known));

    // whatever else a machine opens videos with: a browser, an editor, a wrapper. None of those is closed.
    VideoPlayer browser;
    browser.program = QStringLiteral("/usr/bin/firefox");
    QVERIFY(!(VideoPlayers::isThePlayerItself(browser)));

    VideoPlayer wrapper;
    wrapper.program = QStringLiteral("/usr/bin/flatpak");
    wrapper.before = QStringList{QStringLiteral("run"), QStringLiteral("org.videolan.VLC")};
    QVERIFY(!(VideoPlayers::isThePlayerItself(wrapper)));
}

void TestVideoPlayer::leaves_to_the_system_what_is_not_ours_to_run()
{
    // a command that runs a shell would have us write the video's path into a line of shell, and a sheet is
    // untrusted, so we do not run it ourselves at all
    QVERIFY(VideoPlayers::playerOfCommand(QStringLiteral("sh -c \"vlc %U\"")).isEmpty());
    QVERIFY(VideoPlayers::playerOfCommand(QStringLiteral("/bin/bash -c 'mpv %f'")).isEmpty());
    QVERIFY(VideoPlayers::playerOfCommand(QStringLiteral("/bin/sh -c \"/usr/bin/true %U\"")).isEmpty());

    // A command that puts settings around its program needs them to work, and we cannot carry them over.
    // The program here is made by the test, so this proves the setting is what makes it refuse, on any machine.
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString program = aProgram(folder, QStringLiteral("player"));
    QVERIFY(!(program.isEmpty()));
    const QString quoted = QLatin1Char('"') + program + QLatin1Char('"');

    QVERIFY(VideoPlayers::playerOfCommand(QStringLiteral("LD_LIBRARY_PATH=/opt/x/lib ") + quoted).isEmpty());
    QVERIFY(VideoPlayers::playerOfCommand(QStringLiteral("env FOO=1 ") + quoted).isEmpty());
    QVERIFY(!(VideoPlayers::playerOfCommand(quoted).isEmpty())); // the same program on its own is taken

    // a name that is on no PATH
    QVERIFY(VideoPlayers::playerOfCommand(QStringLiteral("nosuchplayer %U")).isEmpty());

    // nothing at all
    QVERIFY(VideoPlayers::playerOfCommand(QString()).isEmpty());
    QVERIFY(VideoPlayers::playerOfCommand(QStringLiteral("/no/such/player %U")).isEmpty());
}

void TestVideoPlayer::takes_the_player_out_of_the_machines_own_command()
{
    // a player this machine really has, read out of a command of the shape a desktop entry holds
    const QVector<VideoPlayer> here = VideoPlayers::onThisMachine();
    if (here.isEmpty())
        QSKIP("this machine has no player we know");

    const VideoPlayer known = here.first();
    // in quotes, the way a machine writes a path that may hold a space
    const VideoPlayer read = VideoPlayers::playerOfCommand(QLatin1Char('"') + known.program
                                                                 + QStringLiteral("\" --its-own-option %U"));

    QVERIFY(!(read.isEmpty()));
    QCOMPARE(read.program, known.program);
    QCOMPARE(read.moment, known.moment); // it keeps the way to tell it a moment
    QCOMPARE(read.before, QStringList{QStringLiteral("--its-own-option")});
}

void TestVideoPlayer::runs_a_program_it_does_not_know()
{
    // a machine may open videos with something we have never heard of; it is started as the machine starts
    // it, with its own options, and told no moment. It is never swapped for a player we do know (12.7.5).
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString program = aProgram(folder, QStringLiteral("strangeplayer"));
    QVERIFY(!(program.isEmpty()));

    const VideoPlayer player = VideoPlayers::playerOfCommand(
        QLatin1Char('"') + program + QStringLiteral("\" --quiet --option=value %U"));

    QVERIFY(!(player.isEmpty()));
    QCOMPARE(player.program, program);
    QCOMPARE(player.name, QStringLiteral("strangeplayer"));
    QVERIFY(player.moment.isEmpty());
    QCOMPARE(player.before, (QStringList{QStringLiteral("--quiet"), QStringLiteral("--option=value")}));
    QVERIFY(!(VideoPlayers::isThePlayerItself(player))); // so nothing of the person's is closed for it
}

void TestVideoPlayer::writes_the_moment_the_way_each_player_wants_it()
{
    // seconds, as VLC and mpv want it
    QCOMPARE(VideoPlayers::momentInShape(62.25, VideoPlayer::Seconds), QStringLiteral("62.250"));

    // whole milliseconds, as Media Player Classic's /start wants it
    QCOMPARE(VideoPlayers::momentInShape(62.25, VideoPlayer::Milliseconds), QStringLiteral("62250"));
    QCOMPARE(VideoPlayers::momentInShape(0.0, VideoPlayer::Milliseconds), QStringLiteral("0"));

    // a clock, as PotPlayer's /seek wants it, which must still be right past an hour
    QCOMPARE(VideoPlayers::momentInShape(62.25, VideoPlayer::Clock), QStringLiteral("00:01:02"));
    QCOMPARE(VideoPlayers::momentInShape(3661.0, VideoPlayer::Clock), QStringLiteral("01:01:01"));
    QCOMPARE(VideoPlayers::momentInShape(36000.0, VideoPlayer::Clock), QStringLiteral("10:00:00"));

    // a moment that is no number, or before the start of the video, is the start, in every shape
    for (const VideoPlayer::Shape shape : {VideoPlayer::Seconds, VideoPlayer::Milliseconds, VideoPlayer::Clock}) {
        const QString start = VideoPlayers::momentInShape(0.0, shape);
        QCOMPARE(VideoPlayers::momentInShape(-5.0, shape), start);
        QCOMPARE(VideoPlayers::momentInShape(std::nan(""), shape), start);
        QCOMPARE(VideoPlayers::momentInShape(std::numeric_limits<double>::infinity(), shape), start);
    }

    // a moment no video ever reaches is brought back to one that can be written down
    QCOMPARE(VideoPlayers::momentInShape(1e300, VideoPlayer::Milliseconds), QStringLiteral("360000000"));
    QCOMPARE(VideoPlayers::momentInShape(1e300, VideoPlayer::Clock), QStringLiteral("100:00:00"));
    QCOMPARE(VideoPlayers::momentInShape(1e300, VideoPlayer::Seconds), QStringLiteral("360000.000"));

    // a moment of minus nothing is the start, without a minus in front of it
    QCOMPARE(VideoPlayers::momentInShape(-0.0, VideoPlayer::Seconds), QStringLiteral("0.000"));

    // a player that reads the video before its own words gets it in that order
    VideoPlayer pot;
    pot.program = QStringLiteral("C:\\Program Files\\PotPlayer\\PotPlayerMini64.exe");
    pot.moment = QStringLiteral("/seek=%1");
    pot.shape = VideoPlayer::Clock;
    pot.momentAfterVideo = true;
    QCOMPARE(VideoPlayers::wordsForVideo(pot, QStringLiteral("X:\\a video.mp4"), 62.25),
              (QStringList{QStringLiteral("X:\\a video.mp4"), QStringLiteral("/seek=00:01:02")}));

    // whatever the machine puts in front of the program still comes first, before the video
    pot.before = QStringList{QStringLiteral("/current")};
    QCOMPARE(VideoPlayers::wordsForVideo(pot, QStringLiteral("X:\\a video.mp4"), 62.25),
              (QStringList{QStringLiteral("/current"), QStringLiteral("X:\\a video.mp4"),
                           QStringLiteral("/seek=00:01:02")}));

    // and one that reads the video first but understands no moment is given the video alone
    pot.before.clear();
    pot.moment.clear();
    QCOMPARE(VideoPlayers::wordsForVideo(pot, QStringLiteral("X:\\a video.mp4"), 62.25),
              QStringList{QStringLiteral("X:\\a video.mp4")});

    // and the whole command, the way a player really gets it
    VideoPlayer classic;
    classic.program = QStringLiteral("C:\\MPC-HC\\mpc-hc64.exe");
    classic.moment = QStringLiteral("/start %1");
    classic.shape = VideoPlayer::Milliseconds;
    QCOMPARE(VideoPlayers::wordsForVideo(classic, QStringLiteral("f.mp4"), 62.25),
              (QStringList{QStringLiteral("/start"), QStringLiteral("62250"), QStringLiteral("f.mp4")}));
}

void TestVideoPlayer::every_player_we_know_has_the_shape_it_wants()
{
    const QVector<VideoPlayer> here = VideoPlayers::onThisMachine();
    if (here.isEmpty())
        QSKIP("this machine has no player we know");

    // the shape belongs to the player, so it must come back with the player wherever one is made
    for (const VideoPlayer &player : here) {
        const VideoPlayer again = VideoPlayers::byProgram(player.program);
        QCOMPARE(again.moment, player.moment);
        QCOMPARE(static_cast<int>(again.shape), static_cast<int>(player.shape));

        // what the player is told must hold the moment, written the way that player wants it
        const QStringList words = VideoPlayers::wordsForVideo(player, QStringLiteral("f.mp4"), 62.25);
        QVERIFY(!(words.isEmpty()));
        QVERIFY(words.join(QLatin1Char(' ')).contains(VideoPlayers::momentInShape(62.25, player.shape)));
    }
}

void TestVideoPlayer::the_table_gives_each_player_its_own_shape()
{
    // The shape is a fact about the player, not about this machine, so it is checked with files named after
    // the players themselves. A player not of this machine's kind is simply not in the table here.
    QTemporaryDir folder;
    QVERIFY(folder.isValid());

    struct Wanted {
        const char *program;
        VideoPlayer::Shape shape;
        bool momentAfterVideo;
    };
    const QVector<Wanted> wanted = {
#ifdef Q_OS_WIN
        {"vlc.exe", VideoPlayer::Seconds, false},
        {"mpv.exe", VideoPlayer::Seconds, false},
        {"mpc-hc64.exe", VideoPlayer::Milliseconds, false},
        {"mpc-be64.exe", VideoPlayer::Milliseconds, false},
        {"PotPlayerMini64.exe", VideoPlayer::Clock, true},
        {"PotPlayerMini.exe", VideoPlayer::Clock, true},
#else
        {"vlc", VideoPlayer::Seconds, false},
        {"mpv", VideoPlayer::Seconds, false},
        {"celluloid", VideoPlayer::Seconds, false},
        {"smplayer", VideoPlayer::Seconds, false},
        {"mplayer", VideoPlayer::Seconds, false},
        {"totem", VideoPlayer::Seconds, false},
#endif
    };

    for (const Wanted &one : wanted) {
        const QString program = aProgram(folder, QString::fromLatin1(one.program));
        QVERIFY(!(program.isEmpty()));

        const VideoPlayer player = VideoPlayers::byProgram(program);
        QVERIFY2(!player.moment.isEmpty(), aboutIt(one.program, "is no longer a player we know"));
        QVERIFY2(static_cast<int>(player.shape) == static_cast<int>(one.shape),
                 aboutIt(one.program, "is told its moment in the wrong shape"));
        QVERIFY2(player.momentAfterVideo == one.momentAfterVideo,
                 aboutIt(one.program, "is given the video in the wrong place"));
    }
}

void TestVideoPlayer::a_player_picked_from_the_disk_is_driven_by_its_name()
{
    // a player this program never found, pointed at by the person themselves, is still driven as the player
    // it is: its name is what says how it wants its moment (12.7.3.7)
    QTemporaryDir elsewhere;
    QVERIFY(elsewhere.isValid());

#ifdef Q_OS_WIN
    const QString name = QStringLiteral("PotPlayerMini64.exe");
#else
    const QString name = QStringLiteral("vlc");
#endif

    const QString picked = aProgram(elsewhere, name);
    QVERIFY(!(picked.isEmpty()));

    const VideoPlayer player = VideoPlayers::byProgram(picked);
    QVERIFY(!(player.isEmpty()));
    QCOMPARE(player.program, picked); // where the person said, not where we look
    QVERIFY(!(player.moment.isEmpty())); // and it is told its moment
}

// --- Beyond the port --------------------------------------------------------
//
// The tests above came across with the player and are its own (18.2.1). The
// two below are this project's, written while carrying it over.

void TestVideoPlayer::whether_a_path_names_a_video()
{
    // **This is the gate between a sheet and a player** (12.10.1): the path
    // in a sheet is whatever its maker wrote, and a sheet may never make
    // this program open a document, a script or a program. The helper was
    // opened up for that (12.5.3.5) and nothing in the carried tests asked
    // it anything.
    QVERIFY(isVideo(QStringLiteral("/videos/birthday.mp4")));
    QVERIFY(isVideo(QStringLiteral("/videos/a video with spaces.mkv")));
    QVERIFY(isVideo(QStringLiteral("C:\\videos\\holiday.avi")));

    // Capitals in an ending never matter, here as everywhere (4.1.1).
    QVERIFY(isVideo(QStringLiteral("/videos/BIRTHDAY.MP4")));
    QVERIFY(isVideo(QStringLiteral("/videos/birthday.MkV")));

    // Everything else is refused, and these are the ones that would hurt.
    QVERIFY(!isVideo(QStringLiteral("/tmp/harm.exe")));
    QVERIFY(!isVideo(QStringLiteral("/tmp/harm.sh")));
    QVERIFY(!isVideo(QStringLiteral("/tmp/harm.desktop")));
    QVERIFY(!isVideo(QStringLiteral("/tmp/harm.lnk")));
    QVERIFY(!isVideo(QStringLiteral("/tmp/harm.bat")));
    QVERIFY(!isVideo(QStringLiteral("/tmp/harm.cmd")));
    QVERIFY(!isVideo(QStringLiteral("/tmp/document.pdf")));
    QVERIFY(!isVideo(QStringLiteral("/pictures/holiday.jpg")));

    // A video's ending is the last one, so a name that only begins like a
    // video is no video.
    QVERIFY(!isVideo(QStringLiteral("/tmp/birthday.mp4.exe")));

    // Nothing to judge is no video.
    QVERIFY(!isVideo(QString()));
    QVERIFY(!isVideo(QStringLiteral("/videos/birthday")));
    QVERIFY(!isVideo(QStringLiteral("/videos/")));
}

void TestVideoPlayer::every_player_we_know_is_given_the_switch_the_brief_names()
{
    // The table the player carries is where the field of Settings > Videos is
    // filled from (12.7.3.5), so **a typo in one of these switches would
    // start every video of that player at its beginning** and say nothing at
    // all. The table test above holds the shape and the order; this holds
    // the switch itself, word for word, against the table of 12.7.3.
    QTemporaryDir folder;
    QVERIFY(folder.isValid());

    struct Named {
        const char *program;
        const char *switchItWants;
    };
    const QVector<Named> named = {
#ifdef Q_OS_WIN
        {"vlc.exe", "--start-time=%1"},
        {"mpv.exe", "--start=%1"},
        {"mpc-hc64.exe", "/start %1"},
        {"mpc-be64.exe", "/start %1"},
        {"PotPlayerMini64.exe", "/seek=%1"},
        {"PotPlayerMini.exe", "/seek=%1"},
#else
        {"vlc", "--start-time=%1"},
        {"mpv", "--start=%1"},
        {"celluloid", "--mpv-start=%1"},
        {"smplayer", "-start %1"},
        {"mplayer", "-ss %1"},
        {"totem", "--seek %1"},
#endif
    };

    for (const Named &one : named) {
        const QString program = aProgram(folder, QString::fromLatin1(one.program));
        QVERIFY(!program.isEmpty());

        const VideoPlayer player = VideoPlayers::byProgram(program);
        QCOMPARE(player.moment, QString::fromLatin1(one.switchItWants));
    }
}

QTEST_APPLESS_MAIN(TestVideoPlayer)

#include "test_video_player.moc"
