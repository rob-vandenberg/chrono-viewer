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

#include "display_text.h"
#include "message_line.h"

#include <QTest>
#include <QTimer>
#include <QWidget>

// --- Version ------------------------------------------------------------
// test_message_line.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// The line of text over the picture (10.3.1), which is where everything is
// said whenever the status bar is not on the screen.
class TestMessageLine : public QObject
{
    Q_OBJECT

private slots:
    void with_nothing_to_say_the_line_is_not_there_at_all();
    void what_is_said_is_shown_and_a_new_message_replaces_the_one_before();
    void words_from_outside_are_cut_and_the_text_is_plain();
    void it_keeps_itself_across_the_bottom_of_the_picture();
    void the_busy_mark_comes_and_goes_by_itself();
    void a_click_over_the_words_belongs_to_the_picture();
    void after_eight_seconds_it_fades_and_says_nothing();
};

void TestMessageLine::with_nothing_to_say_the_line_is_not_there_at_all()
{
    QWidget overThePicture;
    overThePicture.resize(600, 400);
    MessageLine line(&overThePicture);
    overThePicture.show();

    QVERIFY(line.wordsNow().isEmpty());
    QVERIFY(!line.isVisible());
    QVERIFY(!line.theBusyMarkIsShown());
}

void TestMessageLine::what_is_said_is_shown_and_a_new_message_replaces_the_one_before()
{
    QWidget overThePicture;
    overThePicture.resize(600, 400);
    MessageLine line(&overThePicture);
    overThePicture.show();

    line.say(QStringLiteral("Last picture of this folder"));
    QCOMPARE(line.wordsNow(), QStringLiteral("Last picture of this folder"));
    QVERIFY(line.isVisible());

    // A new message replaces the one before it; they never pile up
    // (14.1.3).
    line.say(QStringLiteral("That picture could not be read: broken.png"));
    QCOMPARE(line.wordsNow(), QStringLiteral("That picture could not be read: broken.png"));

    line.clearIt();
    QVERIFY(line.wordsNow().isEmpty());
    QVERIFY(!line.isVisible());
}

void TestMessageLine::words_from_outside_are_cut_and_the_text_is_plain()
{
    QWidget overThePicture;
    overThePicture.resize(600, 400);
    MessageLine line(&overThePicture);

    // A file's name is somebody else's writing: it is shown as words, never
    // as instructions, and anything longer than 300 characters is cut
    // (14.10).
    const QString tooLong = QString(5000, QLatin1Char('a'));
    line.say(tooLong);
    QCOMPARE(line.wordsNow().size(), kLongestShownText);
    QVERIFY(line.wordsNow().endsWith(QChar(0x2026)));

    // Characters that would move the text about are dropped.
    line.say(QStringLiteral("one\ntwo\tthree"));
    QCOMPARE(line.wordsNow(), QStringLiteral("onetwothree"));
}

void TestMessageLine::it_keeps_itself_across_the_bottom_of_the_picture()
{
    QWidget overThePicture;
    overThePicture.resize(600, 400);
    MessageLine line(&overThePicture);
    overThePicture.show();
    line.say(QStringLiteral("Reading holiday.jpg"));

    QCOMPARE(line.width(), 600);
    QCOMPARE(line.x(), 0);
    QCOMPARE(line.y() + line.height(), 400);

    // The room the picture has changes without the window changing size:
    // the menu bar and the status bar come and go (10.3). The line follows
    // the widget it stands over.
    overThePicture.resize(800, 300);
    QCOMPARE(line.width(), 800);
    QCOMPARE(line.y() + line.height(), 300);
}

void TestMessageLine::the_busy_mark_comes_and_goes_by_itself()
{
    QWidget overThePicture;
    overThePicture.resize(600, 400);
    MessageLine line(&overThePicture);
    overThePicture.show();

    // The busy mark of 7.7 stands here too, and with nothing said it is
    // reason enough for the line to be there.
    line.showTheBusyMark(true);
    QVERIFY(line.theBusyMarkIsShown());
    QVERIFY(line.isVisible());
    QVERIFY(line.wordsNow().isEmpty());

    line.showTheBusyMark(false);
    QVERIFY(!line.theBusyMarkIsShown());
    QVERIFY(!line.isVisible());
}

void TestMessageLine::a_click_over_the_words_belongs_to_the_picture()
{
    QWidget overThePicture;
    overThePicture.resize(600, 400);
    MessageLine line(&overThePicture);

    // A double-click near the bottom of a sheet must reach the picture, not
    // the words standing over it (7.11.3.2, 12.2).
    QVERIFY(line.testAttribute(Qt::WA_TransparentForMouseEvents));
}

void TestMessageLine::after_eight_seconds_it_fades_and_says_nothing()
{
    QWidget overThePicture;
    overThePicture.resize(600, 400);
    MessageLine line(&overThePicture);
    overThePicture.show();

    line.say(QStringLiteral("Last picture of this folder"));

    // **It stands for the eight seconds of 14.1.1 and then fades** (10.3.1).
    // The eight seconds are not waited out: a test whose result depends on
    // timing is a test that will fail one day for no reason (OR-11), so the
    // two timers are asked what they are and then made to fire.
    QTimer *stands = line.findChild<QTimer *>(QStringLiteral("it_stands"));
    QTimer *fades = line.findChild<QTimer *>(QStringLiteral("it_fades"));
    QVERIFY(stands);
    QVERIFY(fades);
    QVERIFY(stands->isSingleShot());
    QCOMPARE(stands->interval(), kHowLongAMessageStands);
    QCOMPARE(kHowLongAMessageStands, 8000);
    QVERIFY(stands->isActive());
    QVERIFY(!fades->isActive());
    QCOMPARE(line.howVisible(), 1.0);

    // The eight seconds are up: it begins to fade, and it is still being
    // said while it fades.
    QMetaObject::invokeMethod(stands, "timeout");
    stands->stop(); // firing it by hand leaves the real one armed
    QVERIFY(fades->isActive());
    QVERIFY(!line.wordsNow().isEmpty());

    // **It fades rather than going out at once**: the first step leaves it
    // part way, and it is still there.
    QMetaObject::invokeMethod(fades, "timeout");
    QVERIFY(line.howVisible() < 1.0);
    QVERIFY(line.howVisible() > 0.0);
    QVERIFY(line.isVisible());

    // And at the end of the fade it says nothing and is not there.
    for (int step = 0; step < 20 && !line.wordsNow().isEmpty(); ++step)
        QMetaObject::invokeMethod(fades, "timeout");
    QVERIFY(line.wordsNow().isEmpty());
    QVERIFY(!line.isVisible());
    QVERIFY(!fades->isActive());

    // **A new message starts the eight seconds again, from the top** —
    // which is only worth asking because the timer above was stopped.
    line.say(QStringLiteral("something else"));
    QVERIFY(stands->isActive());
    QVERIFY(!fades->isActive());
    QCOMPARE(line.howVisible(), 1.0);

    // **And a message that arrives in the middle of a fade is shown
    // whole**, not half faded and not cut short (14.1.3): the fade stops
    // and the eight seconds start again.
    QMetaObject::invokeMethod(stands, "timeout");
    stands->stop();
    QMetaObject::invokeMethod(fades, "timeout");
    QVERIFY(fades->isActive());
    QVERIFY(line.howVisible() < 1.0);

    line.say(QStringLiteral("and now this"));
    QCOMPARE(line.wordsNow(), QStringLiteral("and now this"));
    QCOMPARE(line.howVisible(), 1.0);
    QVERIFY(!fades->isActive());
    QVERIFY(stands->isActive());
    QVERIFY(line.isVisible());

    // And nothing is left running when there is nothing to say: a line
    // cleared stops both of its timers. The eight seconds are left running
    // here on purpose, so that "it is stopped" asks something.
    line.say(QStringLiteral("one more"));
    QVERIFY(stands->isActive());
    line.clearIt();
    QVERIFY(!stands->isActive());

    // And the same in the middle of a fade.
    line.say(QStringLiteral("and one more"));
    QMetaObject::invokeMethod(stands, "timeout");
    stands->stop();
    QMetaObject::invokeMethod(fades, "timeout");
    QVERIFY(fades->isActive());
    line.clearIt();
    QVERIFY(!fades->isActive());
    QVERIFY(line.wordsNow().isEmpty());
    QCOMPARE(line.howVisible(), 1.0);
}

QTEST_MAIN(TestMessageLine)
#include "test_message_line.moc"
