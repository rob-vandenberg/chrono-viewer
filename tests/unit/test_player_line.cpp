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


#include "player_line.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_player_line.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The video, not the film
// v1.0.0: Initial release

namespace {

// A player of our own making, so that these tests never depend on what is
// installed on the machine they run on (OR-11).
VideoPlayer aPlayer(const char *moment, VideoPlayer::Shape shape, bool momentAfterVideo = false)
{
    VideoPlayer player;
    player.name = QStringLiteral("A player");
    player.program = QStringLiteral("/usr/bin/a-player");
    player.moment = QString::fromLatin1(moment);
    player.shape = shape;
    player.momentAfterVideo = momentAfterVideo;
    return player;
}

} // namespace

class TestPlayerLine : public QObject
{
    Q_OBJECT

private slots:
    void the_line_we_know_is_the_table_of_the_brief();
    void a_player_we_never_heard_of_has_no_line();
    void the_variables_are_put_in();
    void the_video_is_one_word_whatever_its_path_holds();
    void a_line_with_no_video_in_it_still_gets_the_video();
    void double_quotes_hold_a_word_together();
    void two_percent_signs_are_one_and_are_not_a_variable();
    void a_variable_we_do_not_know_is_left_as_it_stands();
    void what_is_put_in_is_never_looked_at_again();
    void a_quote_that_is_not_closed_cannot_be_used();
    void a_line_longer_than_anybody_writes_cannot_be_used();
    void an_empty_line_starts_the_player_with_the_video_alone();
    void whether_a_line_names_the_video();
};

void TestPlayerLine::the_line_we_know_is_the_table_of_the_brief()
{
    // The table of 12.7.3, built from what the carried-over player knows,
    // so that the table lives in one place.
    QCOMPARE(theLineWeKnowFor(aPlayer("--start-time=%1", VideoPlayer::Seconds)),
             QStringLiteral("--start-time=%seconds% %video%"));
    QCOMPARE(theLineWeKnowFor(aPlayer("-ss %1", VideoPlayer::Seconds)),
             QStringLiteral("-ss %seconds% %video%"));
    QCOMPARE(theLineWeKnowFor(aPlayer("/start %1", VideoPlayer::Milliseconds)),
             QStringLiteral("/start %milliseconds% %video%"));

    // **Where %video% stands is where the video goes**, which is why
    // PotPlayer's line has it first (12.7.3.2).
    QCOMPARE(theLineWeKnowFor(aPlayer("/seek=%1", VideoPlayer::Clock, true)),
             QStringLiteral("%video% /seek=%clock%"));
}

void TestPlayerLine::a_player_we_never_heard_of_has_no_line()
{
    // The field is empty and whatever the person writes is what it gets
    // (12.7.3.7).
    VideoPlayer unknown;
    unknown.name = QStringLiteral("Something");
    unknown.program = QStringLiteral("/usr/bin/something");
    QVERIFY(theLineWeKnowFor(unknown).isEmpty());
}

void TestPlayerLine::the_variables_are_put_in()
{
    const TheWordsOfTheLine made = theWordsOfTheLine(
        QStringLiteral("--at=%seconds% --ms=%milliseconds% --clock=%clock% %video%"),
        QStringLiteral("/videos/holiday.mp4"),
        62.25);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words,
             QStringList({QStringLiteral("--at=62.250"),
                          QStringLiteral("--ms=62250"),
                          QStringLiteral("--clock=00:01:02"),
                          QStringLiteral("/videos/holiday.mp4")}));
}

void TestPlayerLine::the_video_is_one_word_whatever_its_path_holds()
{
    // A path with spaces in it is still one word, even where the variable
    // stands inside a longer one (12.7.3.4.3).
    const TheWordsOfTheLine made = theWordsOfTheLine(QStringLiteral("--file=%video% --then"),
                                                     QStringLiteral("/videos/my holiday video.mp4"),
                                                     1.0);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words,
             QStringList({QStringLiteral("--file=/videos/my holiday video.mp4"),
                          QStringLiteral("--then")}));
}

void TestPlayerLine::a_line_with_no_video_in_it_still_gets_the_video()
{
    // An empty field or a half-written one never starts a player with
    // nothing to play (12.7.3.3).
    const TheWordsOfTheLine made = theWordsOfTheLine(QStringLiteral("--start=%seconds%"),
                                                     QStringLiteral("/videos/holiday.mp4"),
                                                     3.0);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words, QStringList({QStringLiteral("--start=3.000"), QStringLiteral("/videos/holiday.mp4")}));
}

void TestPlayerLine::double_quotes_hold_a_word_together()
{
    // `"C:\Program Files\x.exe"` is one word (12.7.3.4.1).
    const TheWordsOfTheLine made = theWordsOfTheLine(QStringLiteral("\"two words\" alone %video%"),
                                                     QStringLiteral("/videos/a.mp4"),
                                                     0.0);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words,
             QStringList({QStringLiteral("two words"),
                          QStringLiteral("alone"),
                          QStringLiteral("/videos/a.mp4")}));
}

void TestPlayerLine::two_percent_signs_are_one_and_are_not_a_variable()
{
    // `%%` is a single `%` (12.7.3.4.1), and a `%%seconds%%` a person wrote
    // stays the words they wrote.
    const TheWordsOfTheLine made = theWordsOfTheLine(QStringLiteral("--a=100%% --b=%%seconds%% %video%"),
                                                     QStringLiteral("/videos/a.mp4"),
                                                     5.0);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words,
             QStringList({QStringLiteral("--a=100%"),
                          QStringLiteral("--b=%seconds%"),
                          QStringLiteral("/videos/a.mp4")}));
}

void TestPlayerLine::a_variable_we_do_not_know_is_left_as_it_stands()
{
    // It may be something the player wants (12.7.3.4.4).
    const TheWordsOfTheLine made = theWordsOfTheLine(QStringLiteral("--who=%user% %video%"),
                                                     QStringLiteral("/videos/a.mp4"),
                                                     0.0);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words, QStringList({QStringLiteral("--who=%user%"), QStringLiteral("/videos/a.mp4")}));
}

void TestPlayerLine::what_is_put_in_is_never_looked_at_again()
{
    // A video whose own name holds `%seconds%` is just a name (12.7.3.4.2),
    // and a path with a space in it is not split by what we put in.
    const TheWordsOfTheLine made = theWordsOfTheLine(QStringLiteral("%video%"),
                                                     QStringLiteral("/videos/%seconds% and %video%.mp4"),
                                                     7.0);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words, QStringList({QStringLiteral("/videos/%seconds% and %video%.mp4")}));
}

void TestPlayerLine::a_quote_that_is_not_closed_cannot_be_used()
{
    // Nothing is started, and 12.8.6 says so to the person (12.7.3.4.6).
    const TheWordsOfTheLine made = theWordsOfTheLine(QStringLiteral("--name=\"not closed %video%"),
                                                     QStringLiteral("/videos/a.mp4"),
                                                     0.0);
    QVERIFY(!made.canBeUsed());
    QCOMPARE(made.why, WhyTheLineCannotBeUsed::AQuoteIsNotClosed);
    QVERIFY(made.words.isEmpty());
}

void TestPlayerLine::a_line_longer_than_anybody_writes_cannot_be_used()
{
    const QString tooLong = QString(kLongestLine + 1, QLatin1Char('a'));
    const TheWordsOfTheLine made = theWordsOfTheLine(tooLong, QStringLiteral("/videos/a.mp4"), 0.0);
    QVERIFY(!made.canBeUsed());
    QCOMPARE(made.why, WhyTheLineCannotBeUsed::ItIsTooLong);
    QVERIFY(made.words.isEmpty());

    // Exactly as long as a person may write still works.
    const TheWordsOfTheLine just = theWordsOfTheLine(QString(kLongestLine, QLatin1Char('a')),
                                                     QStringLiteral("/videos/a.mp4"),
                                                     0.0);
    QVERIFY(just.canBeUsed());
}

void TestPlayerLine::an_empty_line_starts_the_player_with_the_video_alone()
{
    // The field may be left empty (13.5.3.4, 12.7.3.3).
    const TheWordsOfTheLine made = theWordsOfTheLine(QString(), QStringLiteral("/videos/a.mp4"), 4.0);
    QVERIFY(made.canBeUsed());
    QCOMPARE(made.words, QStringList({QStringLiteral("/videos/a.mp4")}));
}

void TestPlayerLine::whether_a_line_names_the_video()
{
    QVERIFY(theLineNamesTheVideo(QStringLiteral("--start=%seconds% %video%")));
    QVERIFY(theLineNamesTheVideo(QStringLiteral("--file=%video%")));
    QVERIFY(!theLineNamesTheVideo(QStringLiteral("--start=%seconds%")));

    // An escaped one is not the variable (12.7.3.4.1).
    QVERIFY(!theLineNamesTheVideo(QStringLiteral("--name=%%video%%")));
}

QTEST_APPLESS_MAIN(TestPlayerLine)

#include "test_player_line.moc"
