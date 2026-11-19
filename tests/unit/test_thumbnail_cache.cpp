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

#include "thumbnail_cache.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_thumbnail_cache.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

const QDateTime kChanged = QDateTime::fromString(QStringLiteral("2026-11-19T10:00:00Z"), Qt::ISODate);

QImage aThumbnail(int width, int height, QColor colour = Qt::darkCyan)
{
    QImage made(width, height, QImage::Format_RGB32);
    made.fill(colour);
    return made;
}

QStringList thumbnailsIn(const QString &folder)
{
    return QDir(folder).entryList({QStringLiteral("*.thumb")}, QDir::Files);
}

} // namespace

class TestThumbnailCache : public QObject
{
    Q_OBJECT

private slots:
    void what_is_written_is_read_back();
    void a_changed_file_or_another_size_is_another_entry();
    void a_damaged_entry_is_thrown_away();
    void the_size_in_real_pixels_is_rounded_up_to_a_multiple_of_32();
    void trimming_drops_the_least_recently_used_until_under_four_fifths();
    void emptying_deletes_only_our_own_files();
    void a_folder_that_is_not_ours_is_never_touched();
    void a_link_out_of_the_folder_is_never_followed();
    void an_empty_folder_without_the_mark_is_taken();
};

void TestThumbnailCache::what_is_written_is_read_back()
{
    QTemporaryDir home;
    ThumbnailCache cache(home.filePath(QStringLiteral("thumbnails")));
    const QString picture = QStringLiteral("/pictures/a.jpg");
    QVERIFY(cache.read(picture, 100, kChanged, 128).isNull());

    QVERIFY(cache.write(picture, 100, kChanged, 128, aThumbnail(128, 96)));
    const QImage back = cache.read(picture, 100, kChanged, 128);
    QCOMPARE(back.size(), QSize(128, 96));

    // **Made whole beside the entry, then put in place** (9.7.4): nothing
    // half-written is left standing.
    const QStringList left = QDir(cache.folder()).entryList(QDir::Files);
    for (const QString &name : left)
        QVERIFY2(!name.contains(QLatin1String(".part-")), qPrintable(name));
}

void TestThumbnailCache::a_changed_file_or_another_size_is_another_entry()
{
    // **A file that changed gets a new thumbnail, and one made small is
    // never shown large** (9.7.1).
    QTemporaryDir home;
    ThumbnailCache cache(home.filePath(QStringLiteral("thumbnails")));
    const QString picture = QStringLiteral("/pictures/a.jpg");
    QVERIFY(cache.write(picture, 100, kChanged, 64, aThumbnail(64, 64)));

    QVERIFY(cache.read(picture, 101, kChanged, 64).isNull());
    QVERIFY(cache.read(picture, 100, kChanged.addSecs(1), 64).isNull());
    QVERIFY(cache.read(picture, 100, kChanged, 128).isNull());
    QVERIFY(!cache.read(picture, 100, kChanged, 64).isNull());
}

void TestThumbnailCache::a_damaged_entry_is_thrown_away()
{
    // **A damaged or unreadable entry is thrown away and made again**
    // (9.7.3).
    QTemporaryDir home;
    ThumbnailCache cache(home.filePath(QStringLiteral("thumbnails")));
    const QString picture = QStringLiteral("/pictures/a.jpg");
    QVERIFY(cache.write(picture, 100, kChanged, 64, aThumbnail(64, 64)));

    const QString entry = cache.folder() + QLatin1Char('/') + ThumbnailCache::theNameFor(picture, 100, kChanged, 64);
    QFile damaged(entry);
    QVERIFY(damaged.open(QIODevice::WriteOnly | QIODevice::Truncate));
    damaged.write("this is no picture");
    damaged.close();

    QVERIFY(cache.read(picture, 100, kChanged, 64).isNull());
    QVERIFY(!QFileInfo::exists(entry));
}

void TestThumbnailCache::the_size_in_real_pixels_is_rounded_up_to_a_multiple_of_32()
{
    // The view's size, times the program's scale, times the machine's own,
    // rounded up to the next multiple of 32 (9.7.1).
    QCOMPARE(theRealEdgeFor(128, 100, 1.0), 128);
    QCOMPARE(theRealEdgeFor(64, 100, 1.0), 64);
    QCOMPARE(theRealEdgeFor(128, 125, 1.0), 160);
    QCOMPARE(theRealEdgeFor(128, 100, 1.5), 192);
    QCOMPARE(theRealEdgeFor(256, 110, 1.0), 288);
    QCOMPARE(theRealEdgeFor(64, 50, 1.0), 32);

    // **A slider dragged across its range leaves a handful of sizes and not
    // three hundred.**
    QSet<int> sizes;
    for (int percent = 50; percent <= 400; ++percent)
        sizes.insert(theRealEdgeFor(128, percent, 1.0));
    QVERIFY(sizes.size() <= 16);
}

void TestThumbnailCache::trimming_drops_the_least_recently_used_until_under_four_fifths()
{
    QTemporaryDir home;
    const QString folder = home.filePath(QStringLiteral("thumbnails"));
    qint64 oneEntry = 0;
    {
        ThumbnailCache cache(folder);
        for (int which = 0; which < 10; ++which) {
            QVERIFY(cache.write(QStringLiteral("/pictures/%1.png").arg(which), 100, kChanged, 64,
                                aThumbnail(64, 64, QColor(which * 20, 0, 0))));
        }
        cache.writeTheUses();
        oneEntry = cache.measure().bytes / 10;
        QVERIFY(oneEntry > 0);

        // The first one is used again, last of all, so it is the most
        // recently used and must survive (9.7.2.1).
        QTest::qWait(5);
        QVERIFY(!cache.read(QStringLiteral("/pictures/0.png"), 100, kChanged, 64).isNull());
    }

    ThumbnailCache cache(folder);
    const qint64 most = oneEntry * 5; // half of what it holds
    QCOMPARE(cache.trimTo(most), ThumbnailCache::Trimmed::Trimmed);
    const ThumbnailCache::Measured after = cache.measure();
    QVERIFY2(after.bytes < most / 5 * 4, qPrintable(QString::number(after.bytes)));
    QVERIFY(!cache.read(QStringLiteral("/pictures/0.png"), 100, kChanged, 64).isNull());
    QVERIFY(after.entries < 10);

    // Under the size, nothing goes.
    const int before = int(thumbnailsIn(folder).size());
    QCOMPARE(cache.trimTo(qint64(1) << 40), ThumbnailCache::Trimmed::NothingToDo);
    QCOMPARE(int(thumbnailsIn(folder).size()), before);
}

void TestThumbnailCache::emptying_deletes_only_our_own_files()
{
    // **Only this program's own thumbnail files, by their own shape of
    // name** (9.7.6).
    QTemporaryDir home;
    ThumbnailCache cache(home.filePath(QStringLiteral("thumbnails")));
    QVERIFY(cache.write(QStringLiteral("/pictures/a.jpg"), 1, kChanged, 64, aThumbnail(64, 64)));
    QVERIFY(cache.write(QStringLiteral("/pictures/b.jpg"), 1, kChanged, 64, aThumbnail(64, 64)));

    const QString somebodyElses = cache.folder() + QStringLiteral("/holiday.jpg");
    QFile other(somebodyElses);
    QVERIFY(other.open(QIODevice::WriteOnly));
    other.write("mine");
    other.close();
    QVERIFY(QDir(cache.folder()).mkdir(QStringLiteral("a-folder")));

    qint64 freed = 0;
    QCOMPARE(cache.empty(&freed), ThumbnailCache::Emptied::Emptied);
    QVERIFY(freed > 0);
    QVERIFY(thumbnailsIn(cache.folder()).isEmpty());
    QVERIFY(QFileInfo::exists(somebodyElses));
    QVERIFY(QFileInfo(cache.folder() + QStringLiteral("/a-folder")).isDir());
    QCOMPARE(cache.measure().entries, 0);

    // **Nothing there yet** is no fault.
    ThumbnailCache notYet(home.filePath(QStringLiteral("never-made")));
    QCOMPARE(notYet.empty(), ThumbnailCache::Emptied::NotThere);
    QCOMPARE(notYet.trimTo(1), ThumbnailCache::Trimmed::NothingToDo);
}

void TestThumbnailCache::a_folder_that_is_not_ours_is_never_touched()
{
    // **A folder that is there and is not ours**: nothing is written into
    // it and nothing deleted from it (9.7.6).
    QTemporaryDir home;
    const QString folder = home.filePath(QStringLiteral("thumbnails"));
    QVERIFY(QDir().mkpath(folder));
    const QString looksLikeOurs = folder + QLatin1Char('/')
                                  + ThumbnailCache::theNameFor(QStringLiteral("/p.jpg"), 1, kChanged, 64);
    QVERIFY(aThumbnail(64, 64).save(looksLikeOurs, "PNG"));

    ThumbnailCache cache(folder);
    QVERIFY(!cache.write(QStringLiteral("/q.jpg"), 1, kChanged, 64, aThumbnail(64, 64)));
    QCOMPARE(cache.empty(), ThumbnailCache::Emptied::NotOurs);
    QCOMPARE(cache.trimTo(1), ThumbnailCache::Trimmed::NotOurs);
    QVERIFY(QFileInfo::exists(looksLikeOurs));
    QVERIFY(!cache.measure().ours);
}

void TestThumbnailCache::a_link_out_of_the_folder_is_never_followed()
{
#ifdef Q_OS_WIN
    QSKIP("Making a link needs rights an ordinary account on Windows does not have.");
#else
    QTemporaryDir home;
    ThumbnailCache cache(home.filePath(QStringLiteral("thumbnails")));
    QVERIFY(cache.write(QStringLiteral("/pictures/a.jpg"), 1, kChanged, 64, aThumbnail(64, 64)));

    // A file elsewhere, shaped like one of ours, reached through a link that
    // stands in our folder under one of our names.
    const QString elsewhere = home.filePath(QStringLiteral("elsewhere.thumb"));
    QVERIFY(aThumbnail(64, 64).save(elsewhere, "PNG"));
    const QString link = cache.folder() + QLatin1Char('/')
                         + ThumbnailCache::theNameFor(QStringLiteral("/pictures/b.jpg"), 1, kChanged, 64);
    QVERIFY(QFile::link(elsewhere, link));

    QCOMPARE(cache.empty(), ThumbnailCache::Emptied::Emptied);
    QVERIFY(QFileInfo::exists(elsewhere));

    // **The cache folder itself, as a link, is not ours either.**
    const QString linkedFolder = home.filePath(QStringLiteral("linked"));
    QVERIFY(QFile::link(cache.folder(), linkedFolder));
    ThumbnailCache throughALink(linkedFolder);
    QCOMPARE(throughALink.empty(), ThumbnailCache::Emptied::NotOurs);
#endif
}

void TestThumbnailCache::an_empty_folder_without_the_mark_is_taken()
{
    // A program stopped between making the folder and marking it must not
    // leave the cache dead for good.
    QTemporaryDir home;
    const QString folder = home.filePath(QStringLiteral("thumbnails"));
    QVERIFY(QDir().mkpath(folder));
    ThumbnailCache cache(folder);
    QVERIFY(cache.write(QStringLiteral("/a.jpg"), 1, kChanged, 64, aThumbnail(64, 64)));
    QVERIFY(cache.measure().ours);
}

QTEST_GUILESS_MAIN(TestThumbnailCache)

#include "test_thumbnail_cache.moc"
