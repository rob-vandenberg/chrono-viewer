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

#include "pixel_sizes.h"

#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_pixel_sizes.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

FolderEntry anEntry(const QString &path)
{
    const QFileInfo info(path);
    FolderEntry entry;
    entry.path = path;
    entry.name = info.fileName();
    entry.ending = info.suffix().toLower();
    entry.changed = info.lastModified();
    entry.size = info.size();
    return entry;
}

FolderEntry aPicture(const QTemporaryDir &folder, const QString &name, const QSize &size)
{
    QImage made(size, QImage::Format_RGB32);
    made.fill(Qt::gray);
    const QString path = folder.filePath(name);
    made.save(path, "PNG");
    return anEntry(path);
}

} // namespace

class TestPixelSizes : public QObject
{
    Q_OBJECT

private slots:
    void the_sizes_are_read_in_the_background_and_kept();
    void a_file_whose_size_cannot_be_read_is_known_as_empty();
    void nothing_is_read_until_it_is_asked();
    void a_changed_file_is_read_again();
};

void TestPixelSizes::the_sizes_are_read_in_the_background_and_kept()
{
    QTemporaryDir folder;
    const QList<FolderEntry> entries{aPicture(folder, QStringLiteral("a.png"), QSize(30, 20)),
                                     aPicture(folder, QStringLiteral("b.png"), QSize(5, 7))};
    PixelSizes sizes;
    QSignalSpy all(&sizes, &PixelSizes::allFound);
    QVERIFY(!sizes.allAreKnown(entries));

    sizes.want(entries);
    QTRY_COMPARE_WITH_TIMEOUT(all.count(), 1, 10000);
    QVERIFY(sizes.allAreKnown(entries));
    QCOMPARE(sizes.sizeOf(entries.at(0)), QSize(30, 20));
    QCOMPARE(sizes.sizeOf(entries.at(1)), QSize(5, 7));

    // **A folder read before is known at once** (9.0.4.1): nothing is read
    // again, and nothing is signalled from inside the asking.
    const int read = sizes.howManyWereRead();
    sizes.want(entries);
    QCOMPARE(all.count(), 1);
    QCOMPARE(sizes.howManyWereRead(), read);
}

void TestPixelSizes::a_file_whose_size_cannot_be_read_is_known_as_empty()
{
    QTemporaryDir folder;
    const QString broken = folder.filePath(QStringLiteral("broken.png"));
    QFile file(broken);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("nothing like a picture");
    file.close();
    const FolderEntry entry = anEntry(broken);

    PixelSizes sizes;
    QSignalSpy all(&sizes, &PixelSizes::allFound);
    sizes.want({entry});
    QTRY_COMPARE_WITH_TIMEOUT(all.count(), 1, 10000);
    QVERIFY(sizes.isKnown(entry));
    QVERIFY(sizes.sizeOf(entry).isEmpty());
}

void TestPixelSizes::nothing_is_read_until_it_is_asked()
{
    // **Turned off, not a single file is opened for it** (9.0.4).
    QTemporaryDir folder;
    const FolderEntry entry = aPicture(folder, QStringLiteral("a.png"), QSize(3, 3));
    PixelSizes sizes;
    QVERIFY(!sizes.isKnown(entry));
    QCOMPARE(sizes.howManyWereRead(), 0);
}

void TestPixelSizes::a_changed_file_is_read_again()
{
    QTemporaryDir folder;
    FolderEntry entry = aPicture(folder, QStringLiteral("a.png"), QSize(10, 10));
    PixelSizes sizes;
    QSignalSpy all(&sizes, &PixelSizes::allFound);
    sizes.want({entry});
    QTRY_COMPARE_WITH_TIMEOUT(all.count(), 1, 10000);

    // The same path, another size on disk: another picture as far as the
    // sizes are concerned.
    entry = aPicture(folder, QStringLiteral("a.png"), QSize(40, 10));
    entry.size += 1; // even where the bytes happen to come out equal
    QVERIFY(!sizes.isKnown(entry));
    sizes.want({entry});
    QTRY_COMPARE_WITH_TIMEOUT(all.count(), 2, 10000);
    QCOMPARE(sizes.sizeOf(entry), QSize(40, 10));
}

QTEST_GUILESS_MAIN(TestPixelSizes)

#include "test_pixel_sizes.moc"
