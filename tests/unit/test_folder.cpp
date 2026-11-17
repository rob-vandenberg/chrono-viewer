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

#include "folder.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_folder.cpp 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: Where a step starts from, and a folder emptied under the person
// v1.0.3: Ten on and ten back at the ends of a shrunken list
// v1.0.2: The ends of a shrunken list, every mover from an unlisted picture, two passes
// v1.0.1: A position, one step, and a picture the folder does not list
// v1.0.0: Initial release

namespace {

const QString kFolder = QStringLiteral("/pictures");

QString pathOf(const QString &name)
{
    return kFolder + QLatin1Char('/') + name;
}

FolderEntry entry(const QString &name, qint64 size = 100)
{
    FolderEntry made;
    made.name = name;
    made.path = pathOf(name);
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    made.ending = dot > 0 ? name.mid(dot + 1).toLower() : QString();
    made.changed = QDateTime::fromString(QStringLiteral("2026-01-01T12:00:00"), Qt::ISODate);
    made.size = size;
    return made;
}

QList<FolderEntry> threePictures()
{
    return {entry(QStringLiteral("a.jpg")),
            entry(QStringLiteral("b.jpg")),
            entry(QStringLiteral("c.jpg"))};
}

// A folder large enough for ten-at-a-time to mean something: p01 to p20,
// named so that the order by name is the order they are made in.
QList<FolderEntry> twentyPictures()
{
    QList<FolderEntry> made;
    for (int number = 1; number <= 20; ++number)
        made.append(entry(QStringLiteral("p%1.jpg").arg(number, 2, 10, QLatin1Char('0'))));
    return made;
}

// The three pictures without the middle one: the listing that arrives after
// somebody has deleted the picture being shown.
QList<FolderEntry> threePicturesWithoutTheMiddle()
{
    return {entry(QStringLiteral("a.jpg")), entry(QStringLiteral("c.jpg"))};
}

} // namespace

class TestFolder : public QObject
{
    Q_OBJECT

private slots:
    void nothing_moves_through_a_folder_that_has_not_been_listed();
    void next_and_previous_walk_the_folder();
    void the_folder_does_not_wrap_round();
    void first_and_last_jump_to_the_ends();
    void a_number_goes_to_that_picture();
    void the_number_and_the_count_are_what_the_title_bar_needs();
    void changing_the_order_changes_nothing_but_the_order();
    void an_order_asked_for_too_early_is_used_when_the_listing_comes();
    void a_picture_added_to_the_folder_moves_the_number_up();

    // The place in the folder is a position, and one step is one step
    // (D-009, 8.5.3, 8.7, 8.7.0, 8.7.1).
    void nothing_changes_because_a_listing_arrived_without_the_picture();
    void a_picture_the_folder_does_not_list_is_no_member_of_it();
    void a_step_from_such_a_picture_lands_on_what_took_its_place();
    void going_forward_and_then_back_lands_on_the_picture_before();
    void a_change_of_order_after_a_deletion_simply_reorders_what_is_left();
    void a_picture_the_folder_never_listed_is_treated_the_same_way();
    void ten_on_is_one_step_taken_ten_times();
    void ten_back_from_there_does_not_land_where_it_started();
    void every_mover_is_built_from_the_one_step();
    void a_position_beyond_a_shrunken_list_still_steps_to_a_picture_that_is_there();
    void the_last_picture_deleted_leaves_the_end_of_the_folder_at_the_end();
    void the_first_picture_deleted_leaves_the_start_at_the_start();
    void every_mover_starts_from_the_gap_an_unlisted_picture_left();
    void the_second_pass_of_a_listing_puts_the_numbers_right();
    void ten_on_and_ten_back_do_nothing_at_the_ends_of_a_shrunken_list();
    void a_folder_emptied_under_the_person_leads_nowhere_and_comes_back();
};

void TestFolder::nothing_moves_through_a_folder_that_has_not_been_listed()
{
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));

    QVERIFY(!folder.hasBeenListed());
    QCOMPARE(folder.count(), 0);
    QVERIFY(folder.next().isEmpty());
    QVERIFY(folder.previous().isEmpty());
    QVERIFY(folder.first().isEmpty());
    QVERIFY(folder.last().isEmpty());
    QVERIFY(folder.numbered(1).isEmpty());
}

void TestFolder::next_and_previous_walk_the_folder()
{
    Folder folder;
    folder.showing(pathOf(QStringLiteral("a.jpg")));
    folder.take(kFolder, threePictures());

    QCOMPARE(folder.next(), pathOf(QStringLiteral("b.jpg")));

    folder.showing(pathOf(QStringLiteral("b.jpg")));
    QCOMPARE(folder.next(), pathOf(QStringLiteral("c.jpg")));
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("a.jpg")));
}

void TestFolder::the_folder_does_not_wrap_round()
{
    // At the last picture, next does nothing; the same at the first (8.5.4).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("c.jpg")));
    folder.take(kFolder, threePictures());

    QVERIFY(folder.next().isEmpty());
    QVERIFY(folder.isAtLast());
    QVERIFY(!folder.isAtFirst());

    folder.showing(pathOf(QStringLiteral("a.jpg")));
    QVERIFY(folder.previous().isEmpty());
    QVERIFY(folder.isAtFirst());
    QVERIFY(!folder.isAtLast());
}

void TestFolder::first_and_last_jump_to_the_ends()
{
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());

    QCOMPARE(folder.first(), pathOf(QStringLiteral("a.jpg")));
    QCOMPARE(folder.last(), pathOf(QStringLiteral("c.jpg")));

    // Standing on the first, there is nowhere for First to go.
    folder.showing(pathOf(QStringLiteral("a.jpg")));
    QVERIFY(folder.first().isEmpty());
}

void TestFolder::a_number_goes_to_that_picture()
{
    Folder folder;
    folder.showing(pathOf(QStringLiteral("a.jpg")));
    folder.take(kFolder, threePictures());

    QCOMPARE(folder.numbered(3), pathOf(QStringLiteral("c.jpg")));
    QVERIFY(folder.numbered(0).isEmpty());
    QVERIFY(folder.numbered(4).isEmpty());
    QVERIFY(folder.numbered(1).isEmpty()); // it is already showing the first
}

void TestFolder::the_number_and_the_count_are_what_the_title_bar_needs()
{
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());

    QCOMPARE(folder.count(), 3);
    QCOMPARE(folder.currentNumber(), 2);
}

void TestFolder::changing_the_order_changes_nothing_but_the_order()
{
    // The picture being shown stays; only its number and what comes next
    // and before are worked out again (8.2.0.1).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("a.jpg")));
    folder.take(kFolder, threePictures());
    QCOMPARE(folder.currentNumber(), 1);

    folder.setOrder(FolderSort::Name, SortDirection::Descending);

    QCOMPARE(folder.current(), pathOf(QStringLiteral("a.jpg")));
    QCOMPARE(folder.currentNumber(), 3);
    QVERIFY(folder.next().isEmpty());
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("b.jpg")));
}

void TestFolder::an_order_asked_for_too_early_is_used_when_the_listing_comes()
{
    // Changing it while the folder is still being read is remembered and
    // used the moment the folder is there (8.2.0.1).
    Folder folder;
    folder.setOrder(FolderSort::Name, SortDirection::Descending);
    folder.showing(pathOf(QStringLiteral("c.jpg")));
    folder.take(kFolder, threePictures());

    QCOMPARE(folder.currentNumber(), 1);
    QCOMPARE(folder.next(), pathOf(QStringLiteral("b.jpg")));
}

void TestFolder::a_picture_added_to_the_folder_moves_the_number_up()
{
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());
    QCOMPARE(folder.currentNumber(), 2);

    QList<FolderEntry> andMore = threePictures();
    andMore.append(entry(QStringLiteral("aa.jpg")));
    folder.take(kFolder, andMore);

    // The picture being shown keeps being shown, and a picture inserted
    // before it moves its number up (8.7).
    QCOMPARE(folder.current(), pathOf(QStringLiteral("b.jpg")));
    QCOMPARE(folder.count(), 4);
    QCOMPARE(folder.currentNumber(), 3);
}

void TestFolder::nothing_changes_because_a_listing_arrived_without_the_picture()
{
    // **Nothing on the screen changes because of a listing that no longer
    // holds the picture being shown** (8.7.0). The folder keeps its own
    // count of what it really holds; what the window shows it keeps showing,
    // and nothing here says a word about what became of anything.
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());
    QCOMPARE(folder.currentNumber(), 2);

    folder.take(kFolder, threePicturesWithoutTheMiddle());

    QCOMPARE(folder.current(), pathOf(QStringLiteral("b.jpg")));
    QCOMPARE(folder.count(), 2);
}

void TestFolder::a_picture_the_folder_does_not_list_is_no_member_of_it()
{
    // It is on the screen because it could be opened, and the folder knows
    // nothing about it: no number of its own, and no place kept for it
    // (8.7.1). That is what leaves the title the name alone (6.2).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePicturesWithoutTheMiddle());

    QCOMPARE(folder.currentNumber(), 0);
    QCOMPARE(folder.numberOf(pathOf(QStringLiteral("b.jpg"))), 0);
    QCOMPARE(folder.numberOf(pathOf(QStringLiteral("c.jpg"))), 2);
}

void TestFolder::a_step_from_such_a_picture_lands_on_what_took_its_place()
{
    // The position stands in the gap where the picture used to be, so a step
    // forward lands on whatever took that slot and a step back on the one
    // before it (D-009, 8.7.1.1).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());
    folder.take(kFolder, threePicturesWithoutTheMiddle());

    QCOMPARE(folder.next(), pathOf(QStringLiteral("c.jpg")));
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("a.jpg")));
}

void TestFolder::going_forward_and_then_back_lands_on_the_picture_before()
{
    // Forward and then back does **not** return to the picture that was on
    // the screen: it returns to the one before it, because for this program
    // that picture is not in the folder at all (8.7.1.1).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());
    folder.take(kFolder, threePicturesWithoutTheMiddle());

    const QString forward = folder.next();
    QCOMPARE(forward, pathOf(QStringLiteral("c.jpg")));

    folder.showing(forward);
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("a.jpg")));
}

void TestFolder::a_change_of_order_after_a_deletion_simply_reorders_what_is_left()
{
    // Nothing is remembered about the picture that went — not its date, not
    // its size, not where it stood (8.7.1.2) — so a change of order has
    // nothing to put back anywhere: it reorders what the folder holds.
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());
    folder.take(kFolder, threePicturesWithoutTheMiddle());

    folder.setOrder(FolderSort::Name, SortDirection::Descending);

    QCOMPARE(folder.current(), pathOf(QStringLiteral("b.jpg")));
    QCOMPARE(folder.count(), 2);
    QCOMPARE(folder.numberOf(pathOf(QStringLiteral("c.jpg"))), 1);
    QCOMPARE(folder.numberOf(pathOf(QStringLiteral("a.jpg"))), 2);
    QCOMPARE(folder.currentNumber(), 0);

    // And the position still works: the list is now c, a with the gap where
    // it stood, so forward lands on what holds that slot and back on the
    // one before it.
    QCOMPARE(folder.next(), pathOf(QStringLiteral("a.jpg")));
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("c.jpg")));
}

void TestFolder::a_picture_the_folder_never_listed_is_treated_the_same_way()
{
    // A hidden file, or one the folder leaves out, is handled exactly as one
    // that has just been deleted: no number of its own, no place kept for
    // it, nothing said about it, and the ordinary step from the position
    // (8.7.1). **There is no second path through the code for it**, which is
    // what this shows.
    //
    // Their positions are not the same, and that is right rather than a
    // fault: a picture that was in the folder leaves a gap at its own place,
    // while one that was never there has no gap, so the position is wherever
    // it already stood. For a hidden picture opened on its own that is
    // before the first picture, and forward gives the first picture of the
    // folder — which is what a person pressing Right would expect.
    Folder deleted;
    deleted.showing(pathOf(QStringLiteral("b.jpg")));
    deleted.take(kFolder, threePictures());
    deleted.take(kFolder, threePicturesWithoutTheMiddle());

    Folder neverListed;
    neverListed.showing(pathOf(QStringLiteral("b.jpg")));
    neverListed.take(kFolder, threePicturesWithoutTheMiddle());

    // Neither is a member of the folder, and neither changes its count.
    QCOMPARE(deleted.currentNumber(), 0);
    QCOMPARE(neverListed.currentNumber(), 0);
    QCOMPARE(deleted.count(), 2);
    QCOMPARE(neverListed.count(), 2);

    // Both are still shown, and both step by the one step from where their
    // position stands.
    QCOMPARE(deleted.current(), pathOf(QStringLiteral("b.jpg")));
    QCOMPARE(neverListed.current(), pathOf(QStringLiteral("b.jpg")));
    QCOMPARE(deleted.next(), pathOf(QStringLiteral("c.jpg")));
    QCOMPARE(neverListed.next(), pathOf(QStringLiteral("a.jpg")));
    QVERIFY(neverListed.previous().isEmpty());
}

void TestFolder::ten_on_is_one_step_taken_ten_times()
{
    // Exactly as pressing the key ten times would be: four before the end,
    // four of those steps move and the other six do nothing (8.5.3).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("p16.jpg")));
    folder.take(kFolder, twentyPictures());
    QCOMPARE(folder.currentNumber(), 16);

    QCOMPARE(folder.onFrom(10), pathOf(QStringLiteral("p20.jpg")));

    // And from the last picture, every one of the ten does nothing.
    folder.showing(pathOf(QStringLiteral("p20.jpg")));
    QVERIFY(folder.onFrom(10).isEmpty());
}

void TestFolder::ten_back_from_there_does_not_land_where_it_started()
{
    // Ten on from p16 lands on p20 and ten back from p20 lands on p10:
    // nothing is done to make the two cancel out, because that is simply
    // where ten forward and ten back puts a person (8.5.3).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("p16.jpg")));
    folder.take(kFolder, twentyPictures());

    const QString tenOn = folder.onFrom(10);
    QCOMPARE(tenOn, pathOf(QStringLiteral("p20.jpg")));

    folder.showing(tenOn);
    QCOMPARE(folder.onFrom(-10), pathOf(QStringLiteral("p10.jpg")));
}

void TestFolder::every_mover_is_built_from_the_one_step()
{
    // There is one step, and every mover goes through it, so the ends of the
    // folder are answered in one place: nothing beyond them, and no wrapping
    // round (8.5.4, D-009).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("p01.jpg")));
    folder.take(kFolder, twentyPictures());

    QVERIFY(folder.previous().isEmpty());
    QVERIFY(folder.onFrom(-10).isEmpty());
    QVERIFY(folder.first().isEmpty()); // it is already showing the first
    QCOMPARE(folder.last(), pathOf(QStringLiteral("p20.jpg")));
    QCOMPARE(folder.numbered(2), pathOf(QStringLiteral("p02.jpg")));
    QVERIFY(folder.numbered(21).isEmpty());
    QVERIFY(folder.isAtFirst());
    QVERIFY(!folder.isAtLast());

    folder.showing(pathOf(QStringLiteral("p20.jpg")));
    QVERIFY(folder.next().isEmpty());
    QVERIFY(folder.isAtLast());
    QVERIFY(!folder.isAtFirst());
}

void TestFolder::a_position_beyond_a_shrunken_list_still_steps_to_a_picture_that_is_there()
{
    // The folder was read again and holds far less than it did, so the gap
    // this picture left is past the end of the list altogether. A position
    // runs from nothing to one past the last entry, and that is where it is
    // held: forward is the end of the folder, and back is the last picture
    // there now — so the person can always reach what is left.
    Folder folder;
    folder.showing(pathOf(QStringLiteral("c.jpg")));
    folder.take(kFolder, threePictures());
    QCOMPARE(folder.currentNumber(), 3);

    folder.take(kFolder, {entry(QStringLiteral("a.jpg"))});

    QCOMPARE(folder.count(), 1);
    QCOMPARE(folder.currentNumber(), 0);
    QVERIFY(folder.next().isEmpty());
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("a.jpg")));
}

void TestFolder::the_last_picture_deleted_leaves_the_end_of_the_folder_at_the_end()
{
    // **This is what went wrong before.** Standing on the last picture of
    // three and having it deleted, a step forward used to land on the
    // picture *before* it and a step back used to skip one, because the
    // position was held to the last entry instead of to the end. The gap
    // belongs past the end: forward is nowhere, back is the one before the
    // gap (8.7.1.1).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("c.jpg")));
    folder.take(kFolder, threePictures());

    folder.take(kFolder, {entry(QStringLiteral("a.jpg")), entry(QStringLiteral("b.jpg"))});

    QCOMPARE(folder.count(), 2);
    QVERIFY(folder.next().isEmpty());
    QVERIFY(folder.isAtLast());
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("b.jpg")));
}

void TestFolder::the_first_picture_deleted_leaves_the_start_at_the_start()
{
    // The other end of the same thing: the gap is the first slot, so
    // forward lands on whatever took it and there is nothing behind it.
    Folder folder;
    folder.showing(pathOf(QStringLiteral("a.jpg")));
    folder.take(kFolder, threePictures());

    folder.take(kFolder, {entry(QStringLiteral("b.jpg")), entry(QStringLiteral("c.jpg"))});

    QCOMPARE(folder.count(), 2);
    QCOMPARE(folder.next(), pathOf(QStringLiteral("b.jpg")));
    QVERIFY(folder.previous().isEmpty());
    QVERIFY(folder.isAtFirst());
}

void TestFolder::every_mover_starts_from_the_gap_an_unlisted_picture_left()
{
    // Every mover is built from the one step, so every one of them starts
    // from the gap as well — not only next and previous (D-009).
    Folder folder;
    folder.showing(pathOf(QStringLiteral("p10.jpg")));
    folder.take(kFolder, twentyPictures());
    QCOMPARE(folder.currentNumber(), 10);

    QList<FolderEntry> without = twentyPictures();
    without.removeAt(9); // p10, deleted under the person
    folder.take(kFolder, without);
    QCOMPARE(folder.count(), 19);
    QCOMPARE(folder.currentNumber(), 0);

    // Ten in either direction runs into an end, where a step too many is
    // simply dropped — so these two alone would not show where a step
    // **starts** from. Five does: forward starts at the entry before the
    // gap and back starts at the gap itself.
    QCOMPARE(folder.onFrom(10), pathOf(QStringLiteral("p20.jpg")));
    QCOMPARE(folder.onFrom(-10), pathOf(QStringLiteral("p01.jpg")));
    QCOMPARE(folder.onFrom(5), pathOf(QStringLiteral("p15.jpg")));
    QCOMPARE(folder.onFrom(-5), pathOf(QStringLiteral("p05.jpg")));
    QCOMPARE(folder.neighbour(3), pathOf(QStringLiteral("p13.jpg")));
    QCOMPARE(folder.neighbour(-3), pathOf(QStringLiteral("p07.jpg")));

    // The two ends and a number are places in the folder's own list, so they
    // do not depend on the gap at all.
    QCOMPARE(folder.first(), pathOf(QStringLiteral("p01.jpg")));
    QCOMPARE(folder.last(), pathOf(QStringLiteral("p20.jpg")));
    QCOMPARE(folder.numbered(9), pathOf(QStringLiteral("p09.jpg")));
    QCOMPARE(folder.numbered(10), pathOf(QStringLiteral("p11.jpg")));
}

void TestFolder::the_second_pass_of_a_listing_puts_the_numbers_right()
{
    // A folder is listed twice where the dates and sizes do not come free
    // with the names (8.2.0.2): the names first, with no size and no date,
    // and the rest after. Under an order that rests on those, the second
    // listing is what puts the pictures in their real places — and the
    // picture being shown keeps its own number through it (8.2.0.1).
    Folder folder;
    folder.setOrder(FolderSort::Size, SortDirection::Ascending);
    folder.showing(pathOf(QStringLiteral("a.jpg")));

    QList<FolderEntry> names = threePictures();
    for (FolderEntry &one : names) {
        one.size = 0;
        one.changed = QDateTime();
    }
    folder.take(kFolder, names);

    // Every size is the same, so the names decide and a.jpg is the first
    // (8.2.0.3).
    QCOMPARE(folder.currentNumber(), 1);

    QList<FolderEntry> andTheRest = {entry(QStringLiteral("a.jpg"), 900),
                                     entry(QStringLiteral("b.jpg"), 100),
                                     entry(QStringLiteral("c.jpg"), 500)};
    folder.take(kFolder, andTheRest);

    QCOMPARE(folder.current(), pathOf(QStringLiteral("a.jpg")));
    QCOMPARE(folder.currentNumber(), 3);
    QCOMPARE(folder.numberOf(pathOf(QStringLiteral("b.jpg"))), 1);
    QVERIFY(folder.next().isEmpty());
    QCOMPARE(folder.previous(), pathOf(QStringLiteral("c.jpg")));
}

void TestFolder::ten_on_and_ten_back_do_nothing_at_the_ends_of_a_shrunken_list()
{
    // **Ten on is the one step taken ten times** (8.5.3), so where one step
    // does nothing, ten do nothing either. At the gap the deleted last
    // picture left, ten on used to answer with the picture *before* the gap:
    // the person pressed Page down at the end of the folder and went
    // backwards.
    Folder atTheEnd;
    atTheEnd.showing(pathOf(QStringLiteral("c.jpg")));
    atTheEnd.take(kFolder, threePictures());
    atTheEnd.take(kFolder, {entry(QStringLiteral("a.jpg")), entry(QStringLiteral("b.jpg"))});

    QVERIFY(atTheEnd.next().isEmpty());
    QVERIFY(atTheEnd.onFrom(1).isEmpty());
    QVERIFY(atTheEnd.onFrom(10).isEmpty());

    // Backwards from there, the steps do move: ten back from the gap stops
    // at the first picture there is.
    QCOMPARE(atTheEnd.onFrom(-10), pathOf(QStringLiteral("a.jpg")));
    QCOMPARE(atTheEnd.onFrom(-1), pathOf(QStringLiteral("b.jpg")));

    // And the same at the other end, where the first picture was deleted.
    Folder atTheStart;
    atTheStart.showing(pathOf(QStringLiteral("a.jpg")));
    atTheStart.take(kFolder, threePictures());
    atTheStart.take(kFolder, {entry(QStringLiteral("b.jpg")), entry(QStringLiteral("c.jpg"))});

    QVERIFY(atTheStart.previous().isEmpty());
    QVERIFY(atTheStart.onFrom(-1).isEmpty());
    QVERIFY(atTheStart.onFrom(-10).isEmpty());
    QCOMPARE(atTheStart.onFrom(10), pathOf(QStringLiteral("c.jpg")));
}

void TestFolder::a_folder_emptied_under_the_person_leads_nowhere_and_comes_back()
{
    // Somebody empties the folder while a picture of it is on the screen.
    // The picture stays, because it is on the screen (8.7.0), and there is
    // nowhere to move to — every mover says so, and nothing pretends
    // otherwise. When the pictures come back, the place is found again.
    Folder folder;
    folder.showing(pathOf(QStringLiteral("b.jpg")));
    folder.take(kFolder, threePictures());
    QCOMPARE(folder.currentNumber(), 2);

    folder.take(kFolder, QList<FolderEntry>());

    QCOMPARE(folder.count(), 0);
    QCOMPARE(folder.current(), pathOf(QStringLiteral("b.jpg")));
    QCOMPARE(folder.currentNumber(), 0);
    QVERIFY(folder.next().isEmpty());
    QVERIFY(folder.previous().isEmpty());
    QVERIFY(folder.first().isEmpty());
    QVERIFY(folder.last().isEmpty());
    QVERIFY(folder.onFrom(10).isEmpty());
    QVERIFY(folder.onFrom(-10).isEmpty());
    QVERIFY(folder.numbered(1).isEmpty());
    QVERIFY(folder.isAtFirst());
    QVERIFY(folder.isAtLast());

    folder.take(kFolder, threePictures());

    QCOMPARE(folder.count(), 3);
    QCOMPARE(folder.currentNumber(), 2);
    QCOMPARE(folder.next(), pathOf(QStringLiteral("c.jpg")));
}

QTEST_APPLESS_MAIN(TestFolder)

#include "test_folder.moc"
