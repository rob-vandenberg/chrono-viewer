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

#include "image_loader.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QImageReader>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#ifndef Q_OS_WIN
#include <sys/stat.h>
#endif

// --- Version ------------------------------------------------------------
// test_image_loader.cpp 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: A failed read carries the system's own reason (14.4)
// v1.0.2: The reader shows one picture and reads the ones around it
// v1.0.1: A folder and a pipe are told apart
// v1.0.0: Initial release

namespace {

quint32 crc32Of(const QByteArray &data)
{
    quint32 crc = 0xFFFFFFFFu;
    for (const char c : data) {
        crc ^= static_cast<quint8>(c);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
    }
    return crc ^ 0xFFFFFFFFu;
}

QByteArray fourBytes(quint32 value)
{
    QByteArray bytes(4, '\0');
    bytes[0] = char((value >> 24) & 0xFF);
    bytes[1] = char((value >> 16) & 0xFF);
    bytes[2] = char((value >> 8) & 0xFF);
    bytes[3] = char(value & 0xFF);
    return bytes;
}

QByteArray chunk(const char *type, const QByteArray &data)
{
    const QByteArray body = QByteArray(type, 4) + data;
    return fourBytes(quint32(data.size())) + body + fourBytes(crc32Of(body));
}

// A picture that says it is this large and is nothing of the sort: what it
// declares is all that the gate of 14.3.1 ever looks at.
QByteArray pngHeaderOf(quint32 across, quint32 down)
{
    QByteArray header = fourBytes(across) + fourBytes(down);
    header += char(8); // eight bits a colour
    header += char(2); // truecolour
    header += char(0); // the usual compression, filtering and interlacing
    header += char(0);
    header += char(0);

    return QByteArray("\x89PNG\r\n\x1a\n", 8) + chunk("IHDR", header)
           + chunk("IDAT", QByteArray(8, '\0')) + chunk("IEND", QByteArray());
}

// At four bytes a pixel, 50000 x 50000 is 10 GB, so it is refused outright.
QByteArray hugePngHeader()
{
    return pngHeaderOf(50000, 50000);
}

} // namespace

namespace {

// What the window hands the reader for a picture it knows nothing else
// about: the tests of this file are about the reading, not the folder.
PictureWanted justThePath(const QString &path)
{
    PictureWanted wanted;
    wanted.path = path;
    return wanted;
}

} // namespace

class TestImageLoader : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void a_picture_is_read_and_comes_back_whole();
    void a_file_that_is_not_a_picture_fails_by_itself();
    void a_file_of_no_bytes_at_all_fails_by_itself();
    void a_picture_that_is_not_there_says_so();
    void a_folder_named_like_a_picture_is_never_opened();
    void a_pipe_named_like_a_picture_is_never_opened();
    void a_picture_too_large_for_this_machine_is_refused_before_it_is_decoded();
    void a_picture_whose_name_says_nothing_is_still_read();
    void the_last_thing_asked_for_wins();
    void the_pictures_around_the_one_shown_are_read_and_held();
    void a_picture_that_is_held_is_shown_at_once();
    void the_picture_just_left_is_held_without_being_read_again();
    void the_one_on_the_screen_is_not_counted_against_what_is_held();
    void a_picture_too_large_to_ever_hold_is_not_read_ahead_at_all();
    void a_picture_passed_over_is_never_decoded_at_all();

    // A failed read carries the system's own words for why, as a string of
    // its own beside the program's sentence (14.4).
    void a_file_that_cannot_be_opened_carries_the_systems_own_reason();
    void a_damaged_picture_carries_the_readers_own_words();
    void a_picture_that_was_read_carries_no_reason_at_all();

private:
    QString writePicture(const QString &name, int width, int height) const;
    QString write(const QString &name, const QByteArray &contents) const;

    QTemporaryDir m_folder;
};

QString TestImageLoader::writePicture(const QString &name, int width, int height) const
{
    const QString path = m_folder.filePath(name);
    QImage picture(width, height, QImage::Format_RGB32);
    picture.fill(Qt::red);
    return picture.save(path, "PNG") ? path : QString();
}

QString TestImageLoader::write(const QString &name, const QByteArray &contents) const
{
    const QString path = m_folder.filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return QString();
    file.write(contents);
    file.close();
    return path;
}

void TestImageLoader::initTestCase()
{
    QVERIFY(m_folder.isValid());
}

void TestImageLoader::a_picture_is_read_and_comes_back_whole()
{
    const QString path = writePicture(QStringLiteral("red.png"), 40, 24);
    QVERIFY(!path.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(path));

    QTRY_COMPARE(loaded.count(), 1);
    QCOMPARE(failed.count(), 0);
    QCOMPARE(loaded.at(0).at(0).toString(), path);
    QCOMPARE(loaded.at(0).at(1).value<QImage>().size(), QSize(40, 24));
}

void TestImageLoader::a_file_that_is_not_a_picture_fails_by_itself()
{
    const QString path = write(QStringLiteral("words.png"), "nothing of a picture here\n");
    QVERIFY(!path.isEmpty());

    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(path));

    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1).value<LoadFailure>(), LoadFailure::CouldNotBeRead);
}

void TestImageLoader::a_file_of_no_bytes_at_all_fails_by_itself()
{
    const QString path = write(QStringLiteral("empty.png"), QByteArray());
    QVERIFY(!path.isEmpty());

    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(path));

    QTRY_COMPARE(failed.count(), 1);
}

void TestImageLoader::a_picture_that_is_not_there_says_so()
{
    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(m_folder.filePath(QStringLiteral("nowhere.png"))));

    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1).value<LoadFailure>(), LoadFailure::NotThere);
}

void TestImageLoader::a_folder_named_like_a_picture_is_never_opened()
{
    const QString folder = m_folder.filePath(QStringLiteral("folder.png"));
    QVERIFY(QDir().mkpath(folder));

    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(folder));

    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1).value<LoadFailure>(), LoadFailure::IsAFolder);
}

void TestImageLoader::a_pipe_named_like_a_picture_is_never_opened()
{
#ifdef Q_OS_WIN
    QSKIP("A pipe is not a file on this system");
#else
    // Reading one of these can hold a thread until the machine is
    // restarted, so it is never opened (4.1.2, 14.9). Asking what it is
    // does not read it.
    const QString pipe = m_folder.filePath(QStringLiteral("pipe.png"));
    QVERIFY(mkfifo(pipe.toLocal8Bit().constData(), 0600) == 0);

    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(pipe));

    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1).value<LoadFailure>(), LoadFailure::NotAPlainFile);
#endif
}

void TestImageLoader::a_picture_too_large_for_this_machine_is_refused_before_it_is_decoded()
{
    // A PNG that says it is 50000 x 50000 and holds nothing else: that is
    // 10 GB, so it is refused on what it declares, before anything at all
    // is made for it (14.3.1).
    const QString path = write(QStringLiteral("enormous.png"), hugePngHeader());
    QVERIFY(!path.isEmpty());

    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(path));

    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1).value<LoadFailure>(), LoadFailure::TooLargeForThisMachine);
    QCOMPARE(loader.decodesStarted(), 0);
}

void TestImageLoader::a_picture_whose_name_says_nothing_is_still_read()
{
    // A picture called holiday.dat is read by what it holds (4.5).
    const QString path = writePicture(QStringLiteral("holiday.dat"), 12, 9);
    QVERIFY(!path.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);

    loader.show(justThePath(path));

    QTRY_COMPARE(loaded.count(), 1);
    QCOMPARE(loaded.at(0).at(1).value<QImage>().size(), QSize(12, 9));
}

void TestImageLoader::the_last_thing_asked_for_wins()
{
    const QString first = writePicture(QStringLiteral("first.png"), 30, 30);
    const QString second = writePicture(QStringLiteral("second.png"), 50, 50);
    QVERIFY(!first.isEmpty());
    QVERIFY(!second.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);

    loader.show(justThePath(first));
    loader.show(justThePath(second));

    // The answer to the first is given to nobody (7.7.2), so exactly one
    // answer can ever arrive.
    QTRY_COMPARE(loaded.count(), 1);
    QCOMPARE(loaded.at(0).at(0).toString(), second);
}

void TestImageLoader::a_picture_passed_over_is_never_decoded_at_all()
{
    // The reader is asked here directly, with the request number that is
    // wanted set by hand, so that this says exactly what it means and never
    // depends on which thread was quicker (OR-11).
    const QString path = writePicture(QStringLiteral("passed-over.png"), 40, 40);
    QVERIFY(!path.isEmpty());

    std::atomic<quint64> wanted = 2;
    std::atomic<int> decodes = 0;
    DecodeBudget budget;
    ImageWorker worker(&wanted, &decodes, &budget, false);
    QSignalSpy done(&worker, &ImageWorker::done);

    // Number 1 has been passed over: nothing is read for it and nobody is
    // answered (7.7.2).
    worker.load(path, 1);
    QCOMPARE(decodes.load(), 0);
    QCOMPARE(done.count(), 0);

    // Number 2 is the one being waited for.
    worker.load(path, 2);
    QCOMPARE(decodes.load(), 1);
    QCOMPARE(done.count(), 1);
}

void TestImageLoader::the_pictures_around_the_one_shown_are_read_and_held()
{
    const QString here = writePicture(QStringLiteral("here.png"), 20, 20);
    const QString after = writePicture(QStringLiteral("after.png"), 20, 20);
    QVERIFY(!here.isEmpty());
    QVERIFY(!after.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);
    loader.show(justThePath(here));
    QTRY_COMPARE(loaded.count(), 1);

    PictureWanted next = justThePath(after);
    next.distance = 1;
    loader.readAhead({next});

    // The next two and the previous two are decoded in the background and
    // kept, so that going through a folder is instant (8.6).
    QTRY_VERIFY(loader.held().holds(after, 0, QDateTime()));
}

void TestImageLoader::a_picture_that_is_held_is_shown_at_once()
{
    const QString here = writePicture(QStringLiteral("here.png"), 20, 20);
    const QString after = writePicture(QStringLiteral("after.png"), 24, 24);
    QVERIFY(!here.isEmpty());
    QVERIFY(!after.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);
    loader.show(justThePath(here));
    QTRY_COMPARE(loaded.count(), 1);

    PictureWanted next = justThePath(after);
    next.distance = 1;
    loader.readAhead({next});
    QTRY_VERIFY(loader.held().holds(after, 0, QDateTime()));

    const int decodesBefore = loader.decodesStarted();
    loader.show(justThePath(after));

    // Moving to a picture that was read ahead shows it at once (15.3): the
    // answer is there before this line, with no waiting and no second
    // reading of the file.
    QCOMPARE(loaded.count(), 2);
    QCOMPARE(loaded.at(1).at(0).toString(), after);
    QCOMPARE(loaded.at(1).at(1).value<QImage>().size(), QSize(24, 24));
    QCOMPARE(loader.decodesStarted(), decodesBefore);
}

void TestImageLoader::the_picture_just_left_is_held_without_being_read_again()
{
    const QString first = writePicture(QStringLiteral("first.png"), 20, 20);
    const QString second = writePicture(QStringLiteral("second.png"), 22, 22);
    QVERIFY(!first.isEmpty());
    QVERIFY(!second.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);
    loader.show(justThePath(first));
    QTRY_COMPARE(loaded.count(), 1);

    loader.show(justThePath(second));
    QTRY_COMPARE(loaded.count(), 2);

    // Now the first picture stands one behind, and it is already in hand:
    // the previous two are kept (8.6), and it was never read twice.
    PictureWanted behind = justThePath(first);
    behind.distance = -1;
    const int decodesBefore = loader.decodesStarted();
    loader.readAhead({behind});

    QVERIFY(loader.held().holds(first, 0, QDateTime()));
    QCOMPARE(loader.decodesStarted(), decodesBefore);

    // So stepping straight back to it is immediate.
    loader.show(justThePath(first));
    QCOMPARE(loaded.count(), 3);
    QCOMPARE(loader.decodesStarted(), decodesBefore);
}

void TestImageLoader::the_one_on_the_screen_is_not_counted_against_what_is_held()
{
    const QString first = writePicture(QStringLiteral("first.png"), 20, 20);
    const QString second = writePicture(QStringLiteral("second.png"), 22, 22);
    QVERIFY(!first.isEmpty());
    QVERIFY(!second.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);
    loader.show(justThePath(first));
    QTRY_COMPARE(loaded.count(), 1);

    PictureWanted next = justThePath(second);
    next.distance = 1;
    loader.readAhead({next});
    QTRY_VERIFY(loader.held().holds(second, 0, QDateTime()));

    // Move onto it: what is held counts the pictures kept against a later
    // need, not the one on the screen, which the window holds itself
    // (8.6.1).
    loader.show(justThePath(second));
    PictureWanted behind = justThePath(first);
    behind.distance = -1;
    loader.readAhead({behind});

    QVERIFY(!loader.held().holds(second, 0, QDateTime()));
    QVERIFY(loader.held().holds(first, 0, QDateTime()));
}

void TestImageLoader::a_picture_too_large_to_ever_hold_is_not_read_ahead_at_all()
{
    // 12000 x 12000 at four bytes a pixel is about 576 MB: small enough for
    // this machine to show, and larger than the whole 512 MB store. Reading
    // it ahead could only ever be work thrown away, so it is not begun
    // (8.6).
    const QString here = writePicture(QStringLiteral("here.png"), 20, 20);
    const QString enormous = write(QStringLiteral("enormous.png"), pngHeaderOf(12000, 12000));
    QVERIFY(!here.isEmpty());
    QVERIFY(!enormous.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);
    loader.show(justThePath(here));
    QTRY_COMPARE(loaded.count(), 1);

    const int decodesBefore = loader.decodesStarted();

    PictureWanted next = justThePath(enormous);
    next.distance = 1;
    loader.readAhead({next});

    // Long enough that a decode would have begun if it were going to. This
    // can only fail when the check is gone: a decode that is never begun
    // cannot show up late. On a machine with less than about a gigabyte
    // free this says less than it looks, because the limit of 14.3.1.1
    // refuses the picture before the store ever comes into it.
    QTest::qWait(400);

    QCOMPARE(loader.decodesStarted(), decodesBefore);
    QVERIFY(!loader.held().holds(enormous, 0, QDateTime()));
}

void TestImageLoader::a_file_that_cannot_be_opened_carries_the_systems_own_reason()
{
#ifdef Q_OS_WIN
    QSKIP("What may be read is another matter on this system");
#else
    // The program's own sentence is always the same and the system's words
    // follow it as a second string, so the sentence is translated once
    // however many reasons there turn out to be (14.4). Here the reason is
    // the file's: it is there, and it may not be read.
    const QString path = writePicture(QStringLiteral("locked.png"), 16, 16);
    QVERIFY(!path.isEmpty());
    QVERIFY(QFile::setPermissions(path, QFile::Permissions()));

    QFile shouldNotOpen(path);
    if (shouldNotOpen.open(QIODevice::ReadOnly)) {
        // This account may read whatever it likes, so there is nothing to
        // show. Said out loud rather than passed off as a green mark.
        shouldNotOpen.close();
        QVERIFY(QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner));
        QSKIP("This account may read a file whatever its permissions say");
    }

    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(path));

    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1).value<LoadFailure>(), LoadFailure::CouldNotBeRead);
    QVERIFY(!failed.at(0).at(2).toString().isEmpty());

    // Put back, so that the test leaves nothing behind (OR-11).
    QVERIFY(QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner));
#endif
}

void TestImageLoader::a_damaged_picture_carries_the_readers_own_words()
{
    // The file opens perfectly well and it is the picture inside that is the
    // trouble, so the reason is the picture reader's own words and not the
    // file's. They are Qt's to write, so the test asks Qt the same question
    // rather than writing an English sentence of its own into itself.
    const QString path = write(QStringLiteral("notapicture.png"), "nothing of a picture here\n");
    QVERIFY(!path.isEmpty());

    QImageReader asking(path);
    asking.setAutoTransform(true);
    asking.size();
    const QString whatQtSays = asking.errorString();

    ImageLoader loader;
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(path));

    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(failed.at(0).at(1).value<LoadFailure>(), LoadFailure::CouldNotBeRead);
    QCOMPARE(failed.at(0).at(2).toString(), whatQtSays);
}

void TestImageLoader::a_picture_that_was_read_carries_no_reason_at_all()
{
    // Nothing went wrong, so there is nothing for the system to say.
    const QString path = writePicture(QStringLiteral("fine.png"), 20, 20);
    QVERIFY(!path.isEmpty());

    ImageLoader loader;
    QSignalSpy loaded(&loader, &ImageLoader::loaded);
    QSignalSpy failed(&loader, &ImageLoader::failed);

    loader.show(justThePath(path));

    QTRY_COMPARE(loaded.count(), 1);
    QCOMPARE(failed.count(), 0);
}

QTEST_GUILESS_MAIN(TestImageLoader)

#include "test_image_loader.moc"
