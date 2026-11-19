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

#include "thumbnail_maker.h"

#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

// --- Version ------------------------------------------------------------
// test_thumbnail_maker.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

QString aPicture(const QTemporaryDir &folder, const QString &name, const QSize &size, const char *format)
{
    QImage made(size, QImage::Format_RGB32);
    made.fill(Qt::darkGreen);
    const QString path = folder.filePath(name);
    if (!made.save(path, format))
        return {};
    return path;
}

ThumbnailWanted wantedFor(const QString &path, int realEdge)
{
    const QFileInfo info(path);
    return {path, info.size(), info.lastModified(), realEdge};
}

} // namespace

class TestThumbnailMaker : public QObject
{
    Q_OBJECT

private slots:
    void as_many_threads_as_cores_less_one_and_never_fewer_than_one();
    void a_jpeg_and_a_png_are_made_to_fit_the_square();
    void what_was_made_is_kept_and_read_back_from_the_cache();
    void a_file_that_is_no_picture_cannot_be_made();
    void the_answers_come_back_and_nothing_is_left_waiting();
    void asking_again_replaces_what_was_asked_before();
};

void TestThumbnailMaker::as_many_threads_as_cores_less_one_and_never_fewer_than_one()
{
    // 9.5.
    QCOMPARE(ThumbnailMaker::howManyThreads(), qMax(1, QThread::idealThreadCount() - 1));
    QVERIFY(ThumbnailMaker::howManyThreads() >= 1);
}

void TestThumbnailMaker::a_jpeg_and_a_png_are_made_to_fit_the_square()
{
    QTemporaryDir folder;
    const QString jpeg = aPicture(folder, QStringLiteral("wide.jpg"), QSize(1600, 800), "JPEG");
    const QString png = aPicture(folder, QStringLiteral("tall.png"), QSize(300, 900), "PNG");
    const QString small = aPicture(folder, QStringLiteral("small.png"), QSize(20, 10), "PNG");
    QVERIFY(!jpeg.isEmpty() && !png.isEmpty() && !small.isEmpty());

    DecodeBudget budget;
    QCOMPARE(ThumbnailMaker::make(nullptr, wantedFor(jpeg, 128), &budget).size(), QSize(128, 64));
    QCOMPARE(ThumbnailMaker::make(nullptr, wantedFor(png, 96), &budget).size(), QSize(32, 96));

    // A picture smaller than its square is never blown up.
    QCOMPARE(ThumbnailMaker::make(nullptr, wantedFor(small, 64), &budget).size(), QSize(20, 10));
    QCOMPARE(budget.inUse(), quint64(0));
}

void TestThumbnailMaker::what_was_made_is_kept_and_read_back_from_the_cache()
{
    QTemporaryDir folder;
    const QString png = aPicture(folder, QStringLiteral("a.png"), QSize(400, 400), "PNG");
    ThumbnailCache cache(folder.filePath(QStringLiteral("thumbnails")));
    DecodeBudget budget;

    const ThumbnailWanted wanted = wantedFor(png, 64);
    QVERIFY(!ThumbnailMaker::make(&cache, wanted, &budget).isNull());

    // **The second visit is immediate** (9.7): the picture itself is gone
    // and the thumbnail still comes, from the cache.
    QVERIFY(QFile::remove(png));
    QCOMPARE(ThumbnailMaker::make(&cache, wanted, &budget).size(), QSize(64, 64));
}

void TestThumbnailMaker::a_file_that_is_no_picture_cannot_be_made()
{
    QTemporaryDir folder;
    const QString broken = folder.filePath(QStringLiteral("broken.jpg"));
    QFile file(broken);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("not a picture at all");
    file.close();

    DecodeBudget budget;
    bool noRoomYet = true;
    QVERIFY(ThumbnailMaker::make(nullptr, wantedFor(broken, 64), &budget, &noRoomYet).isNull());
    QVERIFY(!noRoomYet);

    // **Only plain files are read** (14.9): a folder is not.
    QVERIFY(ThumbnailMaker::make(nullptr, wantedFor(folder.path(), 64), &budget).isNull());
}

void TestThumbnailMaker::the_answers_come_back_and_nothing_is_left_waiting()
{
    QTemporaryDir folder;
    ThumbnailCache cache(folder.filePath(QStringLiteral("thumbnails")));
    ThumbnailMaker maker(&cache);
    QSignalSpy made(&maker, &ThumbnailMaker::made);
    QSignalSpy notMade(&maker, &ThumbnailMaker::couldNotBeMade);

    QList<ThumbnailWanted> wanted;
    for (int which = 0; which < 6; ++which) {
        const QString path = aPicture(folder, QStringLiteral("%1.png").arg(which), QSize(200, 100), "PNG");
        wanted.append(wantedFor(path, 64));
    }
    wanted.append({folder.filePath(QStringLiteral("missing.png")), 1, QDateTime(), 64});

    maker.want(wanted);
    QTRY_COMPARE_WITH_TIMEOUT(made.count() + notMade.count(), 7, 10000);
    QCOMPARE(made.count(), 6);
    QCOMPARE(notMade.count(), 1);
    QCOMPARE(maker.howManyAreWaiting(), 0);

    // Each answer says which picture and which size it is for.
    const QList<QVariant> first = made.first();
    QCOMPARE(first.at(1).toInt(), 64);
    QCOMPARE(first.at(2).value<QImage>().size(), QSize(64, 32));
}

void TestThumbnailMaker::asking_again_replaces_what_was_asked_before()
{
    // **What is asked for last replaces what was asked before** (9.5).
    QTemporaryDir folder;
    ThumbnailMaker maker(nullptr);
    QList<ThumbnailWanted> many;
    for (int which = 0; which < 50; ++which)
        many.append({folder.filePath(QStringLiteral("none-%1.png").arg(which)), 1, QDateTime(), 64});
    maker.want(many);
    maker.wantNothing();
    QCOMPARE(maker.howManyAreWaiting(), 0);
}

QTEST_GUILESS_MAIN(TestThumbnailMaker)

#include "test_thumbnail_maker.moc"
