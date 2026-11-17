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


#include "players_here.h"
#include "video_player.h"

#include <QFileInfo>
#include <QSet>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_players_here.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The players are found through avi, mp4, mpg and mkv, never ts
// v1.0.0: Initial release

// **Every program on this machine that opens a video** (13.5.1.2). These
// cannot say which players a machine has — that is the machine's business
// and differs from one to the next — so they say what must hold on every
// machine, including one with no player at all.
class TestPlayersHere : public QObject
{
    Q_OBJECT

private slots:
    void the_endings_we_look_for_are_plain_and_lower_case()
    {
        const QStringList endings = theVideoEndingsWeLookFor();
        QVERIFY(!endings.isEmpty());
        for (const QString &one : endings) {
            QVERIFY2(!one.startsWith(QLatin1Char('.')), "an ending was written with its dot");
            QCOMPARE(one, one.toLower());
        }
        QVERIFY(endings.contains(QStringLiteral("mp4")));
    }

    void the_players_are_found_through_avi_mp4_mpg_and_mkv_and_never_ts()
    {
        // 12.7.6, the owner's words of 18 November 2026: the most common kinds
        // of video, and never .ts, which is also TypeScript and brought
        // editors in as players.
        QCOMPARE(theVideoEndingsWeLookFor(),
                 QStringList({QStringLiteral("avi"), QStringLiteral("mp4"), QStringLiteral("mpg"),
                              QStringLiteral("mkv")}));
    }

    void every_player_it_finds_is_really_there_and_can_be_run()
    {
        const QVector<APlayerHere> players = everyPlayerOnThisMachine();
        for (const APlayerHere &one : players) {
            const QFileInfo about(one.program);
            QVERIFY2(about.exists(), qPrintable(QStringLiteral("not there: %1").arg(one.program)));
            QVERIFY2(about.isFile(), qPrintable(QStringLiteral("not a file: %1").arg(one.program)));
            QVERIFY2(about.isExecutable(), qPrintable(QStringLiteral("cannot be run: %1").arg(one.program)));
            QVERIFY2(!one.name.isEmpty(), "a player with no name was offered");
        }
    }

    void a_shell_is_never_offered_as_a_player()
    {
        // A shell would take the line of words apart a second time, which
        // 12.7.3.4 exists to prevent (13.5.1.3.1).
        const QVector<APlayerHere> players = everyPlayerOnThisMachine();
        for (const APlayerHere &one : players)
            QVERIFY2(!VideoPlayers::itIsAShell(one.program),
                     qPrintable(QStringLiteral("a shell was offered: %1").arg(one.program)));
    }

    void no_program_is_offered_twice()
    {
        const QVector<APlayerHere> players = everyPlayerOnThisMachine();
        QSet<QString> seen;
        for (const APlayerHere &one : players) {
            QVERIFY2(!seen.contains(one.program),
                     qPrintable(QStringLiteral("offered twice: %1").arg(one.program)));
            seen.insert(one.program);
        }
    }

    void the_ones_we_can_tell_a_moment_to_come_first()
    {
        const QVector<APlayerHere> players = everyPlayerOnThisMachine();
        bool pastThem = false;
        for (const APlayerHere &one : players) {
            if (!one.weCanTellItAMoment)
                pastThem = true;
            else
                QVERIFY2(!pastThem, "a player we can drive stood after one we cannot");
        }
    }

    void what_we_say_we_can_drive_is_what_the_table_knows()
    {
        // The mark on the page is drawn from this one answer, so it must
        // agree with the table of 12.7.3 and nothing else.
        const QVector<APlayerHere> players = everyPlayerOnThisMachine();
        for (const APlayerHere &one : players) {
            // **The table answers with a player for anything that is
            // there**, so existing is not knowing: what says we can drive
            // it is the switch for the moment (12.7.3).
            const VideoPlayer asTheTableHasIt = VideoPlayers::byProgram(one.program);
            QCOMPARE(one.weCanTellItAMoment, !asTheTableHasIt.moment.isEmpty());
            QCOMPARE(one.asWeDriveIt.moment, asTheTableHasIt.moment);
        }
    }

    void a_wrapper_is_never_offered_as_a_player()
    {
        // `env FOO=1 vlc`, `flatpak run org.x.Player`, `snap run x`: the
        // first word of such a command is the wrapper, not the player. One
        // of those offered under a player's name would start nothing at
        // all, and every snap or flatpak player would look like the same
        // program.
        const QVector<APlayerHere> players = everyPlayerOnThisMachine();
        static const QStringList wrappers{QStringLiteral("env"),
                                          QStringLiteral("flatpak"),
                                          QStringLiteral("snap"),
                                          QStringLiteral("xdg-open")};
        for (const APlayerHere &one : players) {
            const QString name = QFileInfo(one.program).fileName();
            QVERIFY2(!wrappers.contains(name),
                     qPrintable(QStringLiteral("a wrapper was offered: %1").arg(one.program)));
        }
    }

    void asking_twice_gives_the_same_answer()
    {
        // Nothing about it depends on what ran before it (OR-11).
        const QVector<APlayerHere> once = everyPlayerOnThisMachine();
        const QVector<APlayerHere> again = everyPlayerOnThisMachine();
        QCOMPARE(once.size(), again.size());
        for (int i = 0; i < once.size(); ++i) {
            QCOMPARE(once.at(i).program, again.at(i).program);
            QCOMPARE(once.at(i).name, again.at(i).name);
            QCOMPARE(once.at(i).weCanTellItAMoment, again.at(i).weCanTellItAMoment);
        }
    }
};

QTEST_MAIN(TestPlayersHere)
#include "test_players_here.moc"
