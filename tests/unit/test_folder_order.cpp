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

#include "folder_order.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_folder_order.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The fifth order, by the size in pixels
// v1.0.0: Initial release

namespace {

FolderEntry entry(const QString &name,
                  const QString &changed = QStringLiteral("2026-01-01T12:00:00"),
                  qint64 size = 100)
{
    FolderEntry made;
    made.name = name;
    made.path = QStringLiteral("/pictures/") + name;
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    made.ending = dot > 0 ? name.mid(dot + 1).toLower() : QString();
    made.changed = QDateTime::fromString(changed, Qt::ISODate);
    made.size = size;
    return made;
}

QStringList namesOf(const QList<FolderEntry> &entries)
{
    QStringList names;
    for (const FolderEntry &one : entries)
        names.append(one.name);
    return names;
}

} // namespace

class TestFolderOrder : public QObject
{
    Q_OBJECT

private slots:
    void numbers_in_a_name_count_as_numbers();
    void capitals_do_not_matter();
    void a_letter_with_an_accent_sorts_beside_the_plain_letter();
    void two_names_that_compare_equal_are_still_put_in_a_fixed_order();
    void by_name_upwards_and_downwards();
    void by_date_with_the_names_deciding_ties();
    void by_type_and_by_size();
    void the_same_list_always_comes_out_the_same_way();
    void the_words_the_settings_keep_these_under();
    void by_dimensions_on_the_number_of_pixels_with_an_unreadable_one_last();
};

void TestFolderOrder::numbers_in_a_name_count_as_numbers()
{
    // picture2.jpg comes before picture10.jpg (8.2.1).
    QVERIFY(compareNames(QStringLiteral("picture2.jpg"), QStringLiteral("picture10.jpg")) < 0);
    QVERIFY(compareNames(QStringLiteral("picture10.jpg"), QStringLiteral("picture2.jpg")) > 0);

    QList<FolderEntry> entries{entry(QStringLiteral("picture10.jpg")),
                               entry(QStringLiteral("picture2.jpg")),
                               entry(QStringLiteral("picture1.jpg"))};
    sortEntries(entries, FolderSort::Name, SortDirection::Ascending);

    QCOMPARE(namesOf(entries),
             QStringList({QStringLiteral("picture1.jpg"),
                          QStringLiteral("picture2.jpg"),
                          QStringLiteral("picture10.jpg")}));
}

void TestFolderOrder::capitals_do_not_matter()
{
    // Album.jpg next to album.jpg (8.2.1).
    QList<FolderEntry> entries{entry(QStringLiteral("beach.jpg")),
                               entry(QStringLiteral("Album.jpg")),
                               entry(QStringLiteral("cat.jpg"))};
    sortEntries(entries, FolderSort::Name, SortDirection::Ascending);

    QCOMPARE(namesOf(entries).first(), QStringLiteral("Album.jpg"));
    QCOMPARE(namesOf(entries).last(), QStringLiteral("cat.jpg"));
}

void TestFolderOrder::a_letter_with_an_accent_sorts_beside_the_plain_letter()
{
    QList<FolderEntry> entries{entry(QStringLiteral("zebra.jpg")),
                               entry(QString::fromUtf8("éclair.jpg")),
                               entry(QStringLiteral("eagle.jpg")),
                               entry(QStringLiteral("fox.jpg"))};
    sortEntries(entries, FolderSort::Name, SortDirection::Ascending);

    const QStringList names = namesOf(entries);
    // The accented e stands with the plain e, before f, and nowhere near z.
    QVERIFY(names.indexOf(QString::fromUtf8("éclair.jpg")) < names.indexOf(QStringLiteral("fox.jpg")));
    QVERIFY(names.indexOf(QStringLiteral("eagle.jpg")) < names.indexOf(QStringLiteral("fox.jpg")));
    QCOMPARE(names.last(), QStringLiteral("zebra.jpg"));
}

void TestFolderOrder::two_names_that_compare_equal_are_still_put_in_a_fixed_order()
{
    // On Linux both of these can stand in one folder, and the order may
    // never depend on which was found first (8.2.1.2).
    QVERIFY(compareNames(QStringLiteral("Album.jpg"), QStringLiteral("album.jpg")) != 0);

    QList<FolderEntry> oneWay{entry(QStringLiteral("album.jpg")), entry(QStringLiteral("Album.jpg"))};
    QList<FolderEntry> theOther{entry(QStringLiteral("Album.jpg")), entry(QStringLiteral("album.jpg"))};
    sortEntries(oneWay, FolderSort::Name, SortDirection::Ascending);
    sortEntries(theOther, FolderSort::Name, SortDirection::Ascending);

    QCOMPARE(namesOf(oneWay), namesOf(theOther));
}

void TestFolderOrder::by_name_upwards_and_downwards()
{
    QList<FolderEntry> entries{entry(QStringLiteral("b.jpg")),
                               entry(QStringLiteral("a.jpg")),
                               entry(QStringLiteral("c.jpg"))};

    sortEntries(entries, FolderSort::Name, SortDirection::Ascending);
    QCOMPARE(namesOf(entries),
             QStringList({QStringLiteral("a.jpg"), QStringLiteral("b.jpg"), QStringLiteral("c.jpg")}));

    sortEntries(entries, FolderSort::Name, SortDirection::Descending);
    QCOMPARE(namesOf(entries),
             QStringList({QStringLiteral("c.jpg"), QStringLiteral("b.jpg"), QStringLiteral("a.jpg")}));
}

void TestFolderOrder::by_date_with_the_names_deciding_ties()
{
    const QString older = QStringLiteral("2026-01-01T09:00:00");
    const QString newer = QStringLiteral("2026-06-01T09:00:00");

    QList<FolderEntry> entries{entry(QStringLiteral("z-older.jpg"), older),
                               entry(QStringLiteral("b-newer.jpg"), newer),
                               entry(QStringLiteral("a-newer.jpg"), newer)};

    sortEntries(entries, FolderSort::DateModified, SortDirection::Ascending);
    QCOMPARE(namesOf(entries),
             QStringList({QStringLiteral("z-older.jpg"),
                          QStringLiteral("a-newer.jpg"),
                          QStringLiteral("b-newer.jpg")}));

    // Newest first turns the dates round, and the two of one date are still
    // in the order a person reads names in (8.2.0.3).
    sortEntries(entries, FolderSort::DateModified, SortDirection::Descending);
    QCOMPARE(namesOf(entries),
             QStringList({QStringLiteral("a-newer.jpg"),
                          QStringLiteral("b-newer.jpg"),
                          QStringLiteral("z-older.jpg")}));
}

void TestFolderOrder::by_type_and_by_size()
{
    QList<FolderEntry> entries{
        entry(QStringLiteral("one.png"), QStringLiteral("2026-01-01T09:00:00"), 300),
        entry(QStringLiteral("two.jpg"), QStringLiteral("2026-01-01T09:00:00"), 100),
        entry(QStringLiteral("three.jpg"), QStringLiteral("2026-01-01T09:00:00"), 200)};

    sortEntries(entries, FolderSort::Type, SortDirection::Ascending);
    // The two jpg files come before the png, and within one type the names
    // decide.
    QCOMPARE(namesOf(entries),
             QStringList({QStringLiteral("three.jpg"),
                          QStringLiteral("two.jpg"),
                          QStringLiteral("one.png")}));

    sortEntries(entries, FolderSort::Size, SortDirection::Ascending);
    QCOMPARE(namesOf(entries),
             QStringList({QStringLiteral("two.jpg"),
                          QStringLiteral("three.jpg"),
                          QStringLiteral("one.png")}));

    sortEntries(entries, FolderSort::Size, SortDirection::Descending);
    QCOMPARE(namesOf(entries).first(), QStringLiteral("one.png"));
}

void TestFolderOrder::the_same_list_always_comes_out_the_same_way()
{
    const QString when = QStringLiteral("2026-01-01T09:00:00");
    QList<FolderEntry> first{entry(QStringLiteral("a.jpg"), when, 10),
                             entry(QStringLiteral("b.jpg"), when, 10),
                             entry(QStringLiteral("c.jpg"), when, 10)};
    QList<FolderEntry> second{entry(QStringLiteral("c.jpg"), when, 10),
                              entry(QStringLiteral("b.jpg"), when, 10),
                              entry(QStringLiteral("a.jpg"), when, 10)};

    // Everything is equal but the names, on every one of the four orders.
    for (const FolderSort sort : {FolderSort::Name,
                                  FolderSort::DateModified,
                                  FolderSort::Type,
                                  FolderSort::Size}) {
        sortEntries(first, sort, SortDirection::Ascending);
        sortEntries(second, sort, SortDirection::Ascending);
        QCOMPARE(namesOf(first), namesOf(second));
    }
}

void TestFolderOrder::the_words_the_settings_keep_these_under()
{
    for (const FolderSort sort : {FolderSort::Name,
                                  FolderSort::DateModified,
                                  FolderSort::Type,
                                  FolderSort::Size,
                                  FolderSort::Dimensions}) {
        QCOMPARE(sortFromName(nameOfSort(sort)), sort);
    }
    for (const SortDirection way : {SortDirection::Ascending, SortDirection::Descending})
        QCOMPARE(directionFromName(nameOfDirection(way)), way);

    // Anything else falls back, so a damaged or newer settings file never
    // leaves the folder in no order at all (13.8).
    QCOMPARE(sortFromName(QStringLiteral("by moonlight")), FolderSort::Name);
    QCOMPARE(directionFromName(QString()), SortDirection::Ascending);
}

void TestFolderOrder::by_dimensions_on_the_number_of_pixels_with_an_unreadable_one_last()
{
    // **It sorts on the number of pixels**: a wide picture and a tall one of
    // the same size stand together, their names deciding between them, and
    // a picture whose size could not be read sorts last either way round
    // (9.0.4.2).
    FolderEntry wide = entry(QStringLiteral("wide.jpg"));
    wide.pixels = 200 * 100;
    FolderEntry tall = entry(QStringLiteral("tall.jpg"));
    tall.pixels = 100 * 200;
    FolderEntry small = entry(QStringLiteral("small.jpg"));
    small.pixels = 10 * 10;
    FolderEntry large = entry(QStringLiteral("large.jpg"));
    large.pixels = 1000 * 1000;
    FolderEntry broken = entry(QStringLiteral("broken.jpg"));
    broken.pixels = 0;

    QList<FolderEntry> entries{broken, wide, large, small, tall};
    sortEntries(entries, FolderSort::Dimensions, SortDirection::Ascending);
    QCOMPARE(namesOf(entries),
             (QStringList{QStringLiteral("small.jpg"), QStringLiteral("tall.jpg"), QStringLiteral("wide.jpg"),
                          QStringLiteral("large.jpg"), QStringLiteral("broken.jpg")}));

    sortEntries(entries, FolderSort::Dimensions, SortDirection::Descending);
    QCOMPARE(namesOf(entries),
             (QStringList{QStringLiteral("large.jpg"), QStringLiteral("tall.jpg"), QStringLiteral("wide.jpg"),
                          QStringLiteral("small.jpg"), QStringLiteral("broken.jpg")}));
}

QTEST_APPLESS_MAIN(TestFolderOrder)

#include "test_folder_order.moc"
