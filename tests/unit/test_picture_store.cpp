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

#include "decode_budget.h"
#include "picture_store.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_picture_store.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

const QDateTime kWhen = QDateTime::fromString(QStringLiteral("2026-01-01T12:00:00"), Qt::ISODate);

QImage pictureOf(int across)
{
    QImage made(across, across, QImage::Format_ARGB32);
    made.fill(Qt::blue);
    return made;
}

} // namespace

class TestPictureStore : public QObject
{
    Q_OBJECT

private slots:
    void a_kept_picture_comes_back();
    void a_file_that_changed_is_not_what_is_kept();
    void a_picture_more_than_two_away_is_dropped();
    void one_the_person_has_left_altogether_is_dropped();
    void above_the_size_it_may_hold_the_furthest_goes_first();
    void one_larger_than_the_whole_store_is_not_kept();

    void one_too_large_to_ever_keep_is_remembered_as_such();
    void the_budget_lets_one_decode_through();
    void the_budget_refuses_what_does_not_fit();
    void one_too_large_for_the_budget_runs_alone();
    void the_budget_never_refuses_the_picture_being_shown();
};

void TestPictureStore::a_kept_picture_comes_back()
{
    PictureStore store;
    store.keep(QStringLiteral("/pictures/a.jpg"), 100, kWhen, pictureOf(10), 1);

    QVERIFY(store.holds(QStringLiteral("/pictures/a.jpg"), 100, kWhen));
    QCOMPARE(store.take(QStringLiteral("/pictures/a.jpg"), 100, kWhen).size(), QSize(10, 10));
    QCOMPARE(store.countHeld(), 1);
    QVERIFY(store.bytesHeld() > 0);
}

void TestPictureStore::a_file_that_changed_is_not_what_is_kept()
{
    PictureStore store;
    store.keep(QStringLiteral("/pictures/a.jpg"), 100, kWhen, pictureOf(10), 1);

    // A kept picture belongs to a path together with the file's size and its
    // moment of last change, so a file that changed is read again (8.6).
    QVERIFY(!store.holds(QStringLiteral("/pictures/a.jpg"), 101, kWhen));
    QVERIFY(!store.holds(QStringLiteral("/pictures/a.jpg"), 100, kWhen.addSecs(1)));
    QVERIFY(store.take(QStringLiteral("/pictures/a.jpg"), 100, kWhen.addSecs(1)).isNull());
}

void TestPictureStore::a_picture_more_than_two_away_is_dropped()
{
    PictureStore store;
    store.keep(QStringLiteral("/pictures/a.jpg"), 100, kWhen, pictureOf(10), 1);
    store.keep(QStringLiteral("/pictures/b.jpg"), 100, kWhen, pictureOf(10), 2);

    // One three away is not kept at all.
    store.keep(QStringLiteral("/pictures/c.jpg"), 100, kWhen, pictureOf(10), 3);
    QCOMPARE(store.countHeld(), 2);

    // And the person moving on drops what is now too far (8.6).
    QHash<QString, int> distances;
    distances.insert(QStringLiteral("/pictures/a.jpg"), 2);
    distances.insert(QStringLiteral("/pictures/b.jpg"), 3);
    store.setDistances(distances);

    QVERIFY(store.holds(QStringLiteral("/pictures/a.jpg"), 100, kWhen));
    QVERIFY(!store.holds(QStringLiteral("/pictures/b.jpg"), 100, kWhen));
}

void TestPictureStore::one_the_person_has_left_altogether_is_dropped()
{
    PictureStore store;
    store.keep(QStringLiteral("/pictures/a.jpg"), 100, kWhen, pictureOf(10), 1);

    // A picture no longer named among the ones around the person is as far
    // away as it gets.
    store.setDistances(QHash<QString, int>());

    QCOMPARE(store.countHeld(), 0);
    QCOMPARE(store.bytesHeld(), quint64(0));
}

void TestPictureStore::above_the_size_it_may_hold_the_furthest_goes_first()
{
    PictureStore store;

    // Four bytes a pixel: 6000 x 6000 is about 137 MB, so four of them pass
    // the 512 MB the store may hold.
    const int across = 6000;
    store.keep(QStringLiteral("/pictures/near.jpg"), 1, kWhen, pictureOf(across), 1);
    store.keep(QStringLiteral("/pictures/alsonear.jpg"), 1, kWhen, pictureOf(across), -1);
    store.keep(QStringLiteral("/pictures/far.jpg"), 1, kWhen, pictureOf(across), 2);
    store.keep(QStringLiteral("/pictures/alsofar.jpg"), 1, kWhen, pictureOf(across), -2);

    QVERIFY(store.bytesHeld() <= PictureStore::kMostItMayHold);
    // What is nearest the person is what is still there.
    QVERIFY(store.holds(QStringLiteral("/pictures/near.jpg"), 1, kWhen));
    QVERIFY(store.holds(QStringLiteral("/pictures/alsonear.jpg"), 1, kWhen));
    QVERIFY(store.countHeld() < 4);
}

void TestPictureStore::one_larger_than_the_whole_store_is_not_kept()
{
    PictureStore store;
    // 12000 x 12000 at four bytes a pixel is about 549 MB, more than the
    // store may hold at all.
    store.keep(QStringLiteral("/pictures/enormous.jpg"), 1, kWhen, pictureOf(12000), 1);

    QCOMPARE(store.countHeld(), 0);
    QCOMPARE(store.bytesHeld(), quint64(0));
}

void TestPictureStore::one_too_large_to_ever_keep_is_remembered_as_such()
{
    PictureStore store;
    QVERIFY(!store.tooLargeToEverKeep(QStringLiteral("/pictures/enormous.jpg")));

    store.keep(QStringLiteral("/pictures/enormous.jpg"), 1, kWhen, pictureOf(12000), 1);

    // It could never be held, so nothing reads it ahead a second time (8.6).
    QVERIFY(store.tooLargeToEverKeep(QStringLiteral("/pictures/enormous.jpg")));
    QCOMPARE(store.countHeld(), 0);

    store.forgetEverything();
    QVERIFY(!store.tooLargeToEverKeep(QStringLiteral("/pictures/enormous.jpg")));
}

void TestPictureStore::the_budget_lets_one_decode_through()
{
    DecodeBudget budget;
    QVERIFY(budget.takeIfItFits(100));
    QCOMPARE(budget.inUse(), quint64(100));
    budget.giveBack(100);
    QCOMPARE(budget.inUse(), quint64(0));
}

void TestPictureStore::the_budget_refuses_what_does_not_fit()
{
    DecodeBudget budget;
    const quint64 nearlyAll = DecodeBudget::kAllTheDecodesTogether - 50;
    QVERIFY(budget.takeIfItFits(nearlyAll));

    // Together they would pass the 1 GB of 14.3.3, so the second is dropped
    // rather than made to wait.
    QVERIFY(!budget.takeIfItFits(100));
    budget.giveBack(nearlyAll);
    QVERIFY(budget.takeIfItFits(100));
}

void TestPictureStore::one_too_large_for_the_budget_runs_alone()
{
    DecodeBudget budget;
    const quint64 largerThanTheLot = DecodeBudget::kAllTheDecodesTogether + 1;

    QVERIFY(budget.takeIfItFits(largerThanTheLot));
    budget.giveBack(largerThanTheLot);

    // But not while anything else is being decoded.
    QVERIFY(budget.takeIfItFits(10));
    QVERIFY(!budget.takeIfItFits(largerThanTheLot));
}

void TestPictureStore::the_budget_never_refuses_the_picture_being_shown()
{
    // Whatever room it needs, it gets before anything read ahead
    // (14.3.2.3). This is the budget's own promise; that the reader asks it
    // the right way round is `test_image_loader`'s business.
    DecodeBudget budget;
    budget.takeWhateverIsNeeded(DecodeBudget::kAllTheDecodesTogether * 3);
    QVERIFY(budget.inUse() > DecodeBudget::kAllTheDecodesTogether);

    // And nothing read ahead gets in beside it.
    QVERIFY(!budget.takeIfItFits(10));
}

QTEST_APPLESS_MAIN(TestPictureStore)

#include "test_picture_store.moc"
