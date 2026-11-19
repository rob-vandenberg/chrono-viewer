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


#include "shortcuts.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_shortcuts.cpp 1.0.7

// --- Version history ----------------------------------------------------
// v1.0.7: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.6: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.5: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.4: Play video answers to both Enter keys
// v1.0.3: F1 opens About, and Keyboard shortcuts answers to no key
// v1.0.2: A key pressed on a real keyboard is the key chapter 11 names
// v1.0.1: One key never answers two actions, whatever a settings file says
// v1.0.0: Initial release

class TestShortcuts : public QObject
{
    Q_OBJECT

private slots:
    void the_table_of_chapter_eleven_is_what_the_program_starts_with();
    void one_action_may_answer_to_several_keys();
    void every_action_stands_in_the_table_once_and_once_only();
    void the_keys_the_window_answers_itself_are_in_it_too();
    void keys_are_written_and_read_back_the_same();
    void a_written_key_that_is_no_key_is_left_out();
    void what_the_person_set_is_laid_over_the_defaults();
    void an_action_left_with_no_keys_answers_to_nothing();
    void a_key_that_is_already_taken_is_found();
    void a_name_that_is_not_ours_has_no_keys_and_no_row();
    void a_key_the_person_gave_away_is_taken_from_the_action_that_had_it();
    void two_actions_set_to_one_key_leave_it_with_the_first_of_them();
    void a_key_pressed_on_a_real_keyboard_is_the_key_chapter_eleven_names();
};

void TestShortcuts::the_table_of_chapter_eleven_is_what_the_program_starts_with()
{
    // A handful of the rows of chapter 11, by the keys the chapter lists.
    QCOMPARE(theDefaultKeysFor(kActionNextPicture), QList<QKeySequence>({QKeySequence(Qt::Key_Right)}));

    // **Space is the slideshow's** (10.7.1), by the owner's word of 19
    // November 2026.
    QCOMPARE(theDefaultKeysFor(kActionSlideshow), QList<QKeySequence>({QKeySequence(Qt::Key_Space)}));
    QCOMPARE(theDefaultKeysFor(kActionFullScreen), QList<QKeySequence>({QKeySequence(Qt::Key_F11)}));
    QCOMPARE(theDefaultKeysFor(kActionSettings),
             QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P)}));
    QCOMPARE(theDefaultKeysFor(kActionQuit), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_Q)}));
    // **F1 opens About**, and Keyboard shortcuts answers to nothing at
    // all, by the owner's word of 17 November 2026. Its entry is still in
    // the Help menu, and a person who wants a key gives it one.
    QCOMPARE(theDefaultKeysFor(kActionAbout), QList<QKeySequence>({QKeySequence(Qt::Key_F1)}));

    // **Play video answers to Ctrl+Enter, with both Enter keys** (12.11),
    // by the owner's word of 19 November 2026: a keyboard has two of them
    // and a program has to answer them apart.
    QCOMPARE(theDefaultKeysFor(kActionPlayVideo),
             QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_Return), QKeySequence(Qt::CTRL | Qt::Key_Enter)}));
    QCOMPARE(theDefaultKeysFor(kActionKeyboardShortcuts), QList<QKeySequence>());
}

void TestShortcuts::one_action_may_answer_to_several_keys()
{
    // Previous picture answering to both Left and Backspace is the ordinary
    // case (11.1.1).
    QCOMPARE(theDefaultKeysFor(kActionPreviousPicture).size(), 2);
    QCOMPARE(theDefaultKeysFor(kActionZoomIn).size(), 2);
    QCOMPARE(theDefaultKeysFor(kActionZoomOut).size(), 2);
}

void TestShortcuts::every_action_stands_in_the_table_once_and_once_only()
{
    QStringList names;
    const TheKeysNow table = theDefaultsOfChapterEleven();
    for (const KeysOfAnAction &one : table) {
        QVERIFY2(!names.contains(one.action), qPrintable(one.action + QLatin1String(" stands twice")));
        names << one.action;
    }
    QVERIFY(names.size() > 25);

    // **No key is on two actions**, because then neither would work and
    // nothing on the screen would say why (11.1.2).
    QList<QKeySequence> every;
    for (const KeysOfAnAction &one : table) {
        for (const QKeySequence &key : one.keys) {
            QVERIFY2(!every.contains(key),
                     qPrintable(key.toString() + QLatin1String(" answers two actions")));
            every.append(key);
        }
    }
}

void TestShortcuts::the_keys_the_window_answers_itself_are_in_it_too()
{
    // Zooming in and out are changed like any others (11.1.4). **Escape is
    // nobody's** (10.1.1): no action answers to it to begin with, and the
    // slideshow stops on S.
    QVERIFY(thereIsSuchAnAction(kActionZoomIn));
    QVERIFY(thereIsSuchAnAction(kActionZoomOut));
    QVERIFY(!thereIsSuchAnAction(QStringLiteral("leave_full_screen_or_quit")));
    QCOMPARE(theDefaultKeysFor(kActionSlideshowStop), QList<QKeySequence>({QKeySequence(Qt::Key_S)}));
    for (const KeysOfAnAction &one : theDefaultsOfChapterEleven())
        QVERIFY(!one.keys.contains(QKeySequence(Qt::Key_Escape)));
}

void TestShortcuts::keys_are_written_and_read_back_the_same()
{
    const QList<QKeySequence> keys{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P), QKeySequence(Qt::Key_F7)};
    const QString written = keysWritten(keys);
    QVERIFY(!written.isEmpty());
    QCOMPARE(keysFromWritten(written), keys);

    // Nothing at all is no keys, which is an action that answers to nothing
    // (11.1.3).
    QVERIFY(keysWritten({}).isEmpty());
    QVERIFY(keysFromWritten(QString()).isEmpty());
    QVERIFY(keysFromWritten(QStringLiteral("   ")).isEmpty());
}

void TestShortcuts::a_written_key_that_is_no_key_is_left_out()
{
    // A settings file may have been written by hand, and it never stops the
    // program (13.8).
    const QList<QKeySequence> read = keysFromWritten(QStringLiteral("Ctrl+P; ; nonsense+nonsense; F7"));
    QVERIFY(read.contains(QKeySequence(Qt::CTRL | Qt::Key_P)));
    QVERIFY(read.contains(QKeySequence(Qt::Key_F7)));
}

void TestShortcuts::what_the_person_set_is_laid_over_the_defaults()
{
    TheKeysNow set;
    set.append({kActionFullScreen, {QKeySequence(Qt::Key_F5)}});

    const TheKeysNow all = theDefaultsWith(set);

    // The one they changed is theirs, and every other is the chapter's.
    QCOMPARE(theKeysFor(all, kActionFullScreen), QList<QKeySequence>({QKeySequence(Qt::Key_F5)}));
    QCOMPARE(theKeysFor(all, kActionQuit), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_Q)}));

    // And every action of the chapter still stands in it.
    QCOMPARE(all.size(), theDefaultsOfChapterEleven().size());
}

void TestShortcuts::an_action_left_with_no_keys_answers_to_nothing()
{
    TheKeysNow set;
    set.append({kActionQuit, {}});

    const TheKeysNow all = theDefaultsWith(set);
    QVERIFY2(theKeysFor(all, kActionQuit).isEmpty(),
             "an action the person emptied fell back to the key of chapter 11");
}

void TestShortcuts::a_key_that_is_already_taken_is_found()
{
    const TheKeysNow all = theDefaultsOfChapterEleven();

    // F11 is full screen's (11.1.2).
    QCOMPARE(theActionThatAnswers(all, QKeySequence(Qt::Key_F11)), QString(kActionFullScreen));

    // An action cannot clash with itself.
    QVERIFY(theActionThatAnswers(all, QKeySequence(Qt::Key_F11), kActionFullScreen).isEmpty());

    // A key nobody answers to is free.
    QVERIFY(theActionThatAnswers(all, QKeySequence(Qt::Key_F9)).isEmpty());

    // Nothing is not a key, and never clashes.
    QVERIFY(theActionThatAnswers(all, QKeySequence()).isEmpty());
}

void TestShortcuts::a_name_that_is_not_ours_has_no_keys_and_no_row()
{
    QVERIFY(!thereIsSuchAnAction(QStringLiteral("make_the_tea")));
    QVERIFY(theDefaultKeysFor(QStringLiteral("make_the_tea")).isEmpty());
}

void TestShortcuts::a_key_the_person_gave_away_is_taken_from_the_action_that_had_it()
{
    // **The program never ends up with one key on two actions, because then
    // neither would work and nothing on the screen would say why** (11.1.2).
    // A settings file can be written by hand, or come from a newer version
    // (13.8), and this is where that is caught.
    TheKeysNow set;
    set.append({kActionNextPicture, {QKeySequence(Qt::CTRL | Qt::Key_G), QKeySequence(Qt::Key_Right)}});

    const TheKeysNow all = theDefaultsWith(set);

    // What the person set wins, and Go to — which had Ctrl+G only by
    // default — loses that one key.
    QVERIFY(theKeysFor(all, kActionNextPicture).contains(QKeySequence(Qt::CTRL | Qt::Key_G)));
    QVERIFY2(!theKeysFor(all, kActionGoTo).contains(QKeySequence(Qt::CTRL | Qt::Key_G)),
             "one key answered two actions, so neither of them would work");

    // Nothing else of the action that lost it is touched.
    QCOMPARE(theKeysFor(all, kActionNextPicture).size(), 2);

    // And no key answers twice anywhere in the table.
    QList<QKeySequence> every;
    for (const KeysOfAnAction &one : all) {
        for (const QKeySequence &key : one.keys) {
            QVERIFY2(!every.contains(key), qPrintable(key.toString() + QLatin1String(" answers twice")));
            every.append(key);
        }
    }
}

void TestShortcuts::two_actions_set_to_one_key_leave_it_with_the_first_of_them()
{
    // Both were written by hand to the same key. The first in the chapter's
    // own order keeps it, so the answer never depends on the order a file
    // happened to be written in (13.8).
    TheKeysNow set;
    set.append({kActionQuit, {QKeySequence(Qt::Key_F8)}});
    set.append({kActionNextPicture, {QKeySequence(Qt::Key_F8)}});

    const TheKeysNow all = theDefaultsWith(set);
    QCOMPARE(theKeysFor(all, kActionNextPicture), QList<QKeySequence>({QKeySequence(Qt::Key_F8)}));
    QVERIFY(theKeysFor(all, kActionQuit).isEmpty());

    // The other way round in the file, and the answer is the same.
    TheKeysNow turnedRound;
    turnedRound.append({kActionNextPicture, {QKeySequence(Qt::Key_F8)}});
    turnedRound.append({kActionQuit, {QKeySequence(Qt::Key_F8)}});
    const TheKeysNow again = theDefaultsWith(turnedRound);
    QCOMPARE(theKeysFor(again, kActionNextPicture), QList<QKeySequence>({QKeySequence(Qt::Key_F8)}));
    QVERIFY(theKeysFor(again, kActionQuit).isEmpty());
}

void TestShortcuts::a_key_pressed_on_a_real_keyboard_is_the_key_chapter_eleven_names()
{
    // **The same physical key** (7.3.1). On most keyboards a plus is Shift
    // and the equals key, and the machine reports a plus with Shift held,
    // or the equals key itself; a minus the same way with the underscore.
    // Stored as it arrived, the key a person pressed would be a different
    // key from the one chapter 11 names, and a clash with it would go
    // unseen (11.1.2).
    const QKeySequence plus(Qt::Key_Plus);
    const QKeySequence minus(Qt::Key_Minus);

    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::ShiftModifier, Qt::Key_Plus), plus);
    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::NoModifier, Qt::Key_Equal), plus);
    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::ShiftModifier, Qt::Key_Equal), plus);
    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::ShiftModifier, Qt::Key_Underscore), minus);
    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::NoModifier, Qt::Key_Minus), minus);

    // So the clash with the zoom keys of chapter 11 is seen, whichever
    // keyboard typed it.
    const TheKeysNow all = theDefaultsOfChapterEleven();
    QCOMPARE(theActionThatAnswers(all, theKeyAsTheTableHoldsIt(Qt::ShiftModifier, Qt::Key_Equal)),
             QString(kActionZoomIn));
    QCOMPARE(theActionThatAnswers(all, theKeyAsTheTableHoldsIt(Qt::ShiftModifier, Qt::Key_Underscore)),
             QString(kActionZoomOut));

    // The number pad's own modifier never makes a key another key.
    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::KeypadModifier, Qt::Key_Plus), plus);

    // And nothing else is touched: Ctrl and Shift still say which key it is.
    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::ShiftModifier, Qt::Key_R),
             QKeySequence(Qt::SHIFT | Qt::Key_R));
    QCOMPARE(theKeyAsTheTableHoldsIt(Qt::ControlModifier | Qt::ShiftModifier, Qt::Key_P),
             QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P));
}

QTEST_APPLESS_MAIN(TestShortcuts)

#include "test_shortcuts.moc"
