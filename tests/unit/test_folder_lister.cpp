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

#include "folder_lister.h"

#include <QDir>
#include <QFile>
#include <QFileSystemWatcher>
#include <QImage>
#include <QScopeGuard>
#include <QThread>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#ifndef Q_OS_WIN
#include <sys/stat.h>
#include <unistd.h>
#endif

// --- Version ------------------------------------------------------------
// test_folder_lister.cpp 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: Walking below the folder, and what is watched
// v1.0.3: The thread given back whatever happens, and a watch really put back
// v1.0.2: The worker driven directly: the watcher's own thread, exact counts, the giving up
// v1.0.1: The two passes of the listing, and the watching on the worker
// v1.0.0: Initial release

class TestFolderLister : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void asking_for_a_listing_returns_before_the_answer_does();
    void the_pictures_of_the_folder_are_listed();
    void capitals_in_an_ending_never_matter();
    void what_is_not_listed();
    void a_link_to_a_picture_is_a_picture();
    void a_pipe_named_like_a_picture_is_not_listed();
    void an_empty_folder_gives_an_empty_listing();
    void a_folder_that_is_gone_is_told_apart_from_an_empty_one();
    void the_endings_we_can_open_are_the_readers_that_shipped();

    // The names first and the dates and sizes after, where a directory read
    // does not carry them (8.2.0.2, D-009), and the watching done by the
    // thread that reads the folder (1.4.2, OR-5).
    void the_names_come_first_and_the_dates_and_sizes_follow();
    void a_second_folder_asked_for_throws_the_first_ones_passes_away();
    void a_change_in_the_folder_being_watched_is_said();
    void only_the_folder_last_asked_for_is_watched();

    // The worker itself, driven directly, where its signals come back in
    // the same breath and a count is therefore exact.
    void the_watcher_belongs_to_the_worker_and_its_own_thread();
    void an_empty_folder_is_listed_once_and_once_only();
    void a_folder_with_pictures_in_it_is_listed_exactly_twice();
    void a_picture_below_the_folder_is_left_out_unless_it_was_asked_for();
    void every_folder_the_listing_walked_is_watched();
    void a_folder_below_with_no_pictures_in_it_is_watched_too();
    void a_link_to_a_folder_is_not_walked_into_and_not_watched();
    void a_folder_made_below_while_we_watch_is_watched_from_the_next_listing();
    void a_folder_that_is_gone_takes_the_folders_below_it_with_it();
    void a_folder_nobody_is_waiting_for_any_more_is_not_read_at_all();
    void the_second_pass_is_given_up_the_moment_another_folder_is_asked_for();
    void a_folder_that_went_away_and_came_back_is_watched_again();

private:
    QString write(const QString &name, const QByteArray &what) const;
    QString writePicture(const QString &name) const;

    QTemporaryDir m_folder;
    QString m_where;   // a folder of its own for each test (OR-11)
    int m_number = 0;
};

QString TestFolderLister::write(const QString &name, const QByteArray &what) const
{
    const QString path = m_where + QLatin1Char('/') + name;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return QString();
    file.write(what);
    file.close();
    return path;
}

QString TestFolderLister::writePicture(const QString &name) const
{
    const QString path = m_where + QLatin1Char('/') + name;
    QImage made(8, 8, QImage::Format_RGB32);
    made.fill(Qt::red);
    return made.save(path, "PNG") ? path : QString();
}

void TestFolderLister::init()
{
    QVERIFY(m_folder.isValid());
    // Each test gets a folder of its own, so that none of them ever depends
    // on what another one left behind (OR-11).
    m_where = m_folder.filePath(QStringLiteral("t%1").arg(++m_number));
    QVERIFY(QDir().mkpath(m_where));
}

void TestFolderLister::asking_for_a_listing_returns_before_the_answer_does()
{
    QVERIFY(!writePicture(QStringLiteral("one.png")).isEmpty());

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);

    lister.list(m_where);

    // Reading the folder never delays the picture (8.4): asking for it
    // returns before the answer, which is what the window needs of it. That
    // the reading itself happens on another thread is the design — the
    // worker is moved to one — and is not what this shows.
    QCOMPARE(listed.count(), 0);

    QTRY_VERIFY(!listed.isEmpty());
}

void TestFolderLister::the_pictures_of_the_folder_are_listed()
{
    QVERIFY(!writePicture(QStringLiteral("b.png")).isEmpty());
    QVERIFY(!writePicture(QStringLiteral("a.png")).isEmpty());

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.list(m_where);

    // A folder is listed **twice** where a directory read does not carry the
    // dates and the sizes: the names first, so the folder can be used at
    // once, and again when the rest has been filled in (8.2.0.2). What is
    // asked for here is the folder as it finally stands.
    QTRY_VERIFY(!listed.isEmpty());
    QTRY_VERIFY(listed.last().at(1).value<QList<FolderEntry>>().constFirst().size > 0);

    const QList<FolderEntry> entries = listed.last().at(1).value<QList<FolderEntry>>();
    QCOMPARE(entries.size(), 2);
    for (const FolderEntry &one : entries) {
        QVERIFY(!one.path.isEmpty());
        QVERIFY(!one.name.isEmpty());
        QCOMPARE(one.ending, QStringLiteral("png"));
        QVERIFY(one.size > 0);
        QVERIFY(one.changed.isValid());
    }
}

void TestFolderLister::capitals_in_an_ending_never_matter()
{
    // IMG_0001.JPG straight off a camera is a picture like any other, and a
    // folder of them is not an empty folder (4.1.1).
    const QString path = m_where + QLatin1String("/IMG_0001.JPG");
    QImage made(8, 8, QImage::Format_RGB32);
    made.fill(Qt::green);
    QVERIFY(made.save(path, "JPEG"));

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());

    const QList<FolderEntry> entries = listed.last().at(1).value<QList<FolderEntry>>();
    QCOMPARE(entries.size(), 1);
    QCOMPARE(entries.first().name, QStringLiteral("IMG_0001.JPG"));
    QCOMPARE(entries.first().ending, QStringLiteral("jpg"));
}

void TestFolderLister::what_is_not_listed()
{
    QVERIFY(!writePicture(QStringLiteral("kept.png")).isEmpty());
    QVERIFY(!write(QStringLiteral("notes.txt"), "words").isEmpty());
    QVERIFY(!writePicture(QStringLiteral(".hidden.png")).isEmpty());
    QVERIFY(QDir().mkpath(m_where + QLatin1String("/inside.png")));
    QVERIFY(!writePicture(QStringLiteral("inside.png/deeper.png")).isEmpty());

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());

    const QList<FolderEntry> entries = listed.last().at(1).value<QList<FolderEntry>>();
    QStringList names;
    for (const FolderEntry &one : entries)
        names.append(one.name);

    // Only the plain files whose ending a reader we ship can read; hidden
    // files and sub-folders are not listed, and the program never goes into
    // a sub-folder (8.1, 8.3).
    QCOMPARE(names, QStringList({QStringLiteral("kept.png")}));
}

void TestFolderLister::a_link_to_a_picture_is_a_picture()
{
#ifdef Q_OS_WIN
    QSKIP("Links are another matter on this system");
#else
    const QString real = writePicture(QStringLiteral("real.png"));
    QVERIFY(!real.isEmpty());
    const QString link = m_where + QLatin1String("/linked.png");
    QVERIFY(::symlink(real.toLocal8Bit().constData(), link.toLocal8Bit().constData()) == 0);

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());

    const QList<FolderEntry> entries = listed.last().at(1).value<QList<FolderEntry>>();
    QCOMPARE(entries.size(), 2);
#endif
}

void TestFolderLister::a_pipe_named_like_a_picture_is_not_listed()
{
#ifdef Q_OS_WIN
    QSKIP("A pipe is not a file on this system");
#else
    QVERIFY(!writePicture(QStringLiteral("real.png")).isEmpty());
    const QString pipe = m_where + QLatin1String("/pipe.png");
    QVERIFY(mkfifo(pipe.toLocal8Bit().constData(), 0600) == 0);

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());

    // Reading one of these can hold a thread until the machine is
    // restarted, and a folder of them would take every thread the program
    // has (4.1.2, 14.9).
    const QList<FolderEntry> entries = listed.last().at(1).value<QList<FolderEntry>>();
    QCOMPARE(entries.size(), 1);
    QCOMPARE(entries.first().name, QStringLiteral("real.png"));
#endif
}

void TestFolderLister::an_empty_folder_gives_an_empty_listing()
{
    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());

    QVERIFY(listed.last().at(1).value<QList<FolderEntry>>().isEmpty());
}

void TestFolderLister::a_folder_that_is_gone_is_told_apart_from_an_empty_one()
{
    // A drive pulled out, or a folder deleted: the picture stays on the
    // screen and the status bar says the folder is gone, which is a
    // different thing from a folder with nothing in it (8.8, 5.2.1).
    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);

    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());
    QCOMPARE(listed.last().at(2).toBool(), true);

    QVERIFY(QDir(m_where).removeRecursively());
    listed.clear();
    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());
    QCOMPARE(listed.last().at(2).toBool(), false);
    QVERIFY(listed.last().at(1).value<QList<FolderEntry>>().isEmpty());
}

void TestFolderLister::the_endings_we_can_open_are_the_readers_that_shipped()
{
    const QStringList endings = endingsWeCanOpen();

    // These must open on any machine, because they are what people keep
    // pictures in (4.2).
    for (const QLatin1String must : {QLatin1String("jpg"),
                                     QLatin1String("jpeg"),
                                     QLatin1String("png"),
                                     QLatin1String("bmp"),
                                     QLatin1String("gif"),
                                     QLatin1String("tif"),
                                     QLatin1String("tiff")}) {
        QVERIFY2(endings.contains(QString(must)), must.data());
    }

    // Every one of them is lower case and without its dot.
    for (const QString &ending : endings) {
        QCOMPARE(ending, ending.toLower());
        QVERIFY(!ending.startsWith(QLatin1Char('.')));
    }
}

void TestFolderLister::the_names_come_first_and_the_dates_and_sizes_follow()
{
    QVERIFY(!writePicture(QStringLiteral("one.png")).isEmpty());

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.list(m_where);

#ifdef Q_OS_WIN
    // The record a directory read hands back already carries the size and
    // the times, so one pass does everything.
    QTRY_VERIFY(!listed.isEmpty());
    const QList<FolderEntry> only = listed.at(0).at(1).value<QList<FolderEntry>>();
    QCOMPARE(only.size(), 1);
    QVERIFY(only.first().size > 0);
    QVERIFY(only.first().changed.isValid());
#else
    // Here it does not, and asking per file is what makes a folder of
    // thirty thousand pictures over a share take minutes. So the names come
    // first — the folder is usable from that moment — and the dates and
    // sizes follow on the worker (8.2.0.2).
    QTRY_COMPARE(listed.count(), 2);

    const QList<FolderEntry> names = listed.at(0).at(1).value<QList<FolderEntry>>();
    QCOMPARE(names.size(), 1);
    QCOMPARE(names.first().name, QStringLiteral("one.png"));
    QCOMPARE(names.first().ending, QStringLiteral("png"));
    QCOMPARE(names.first().size, 0);
    QVERIFY(!names.first().changed.isValid());

    const QList<FolderEntry> andTheRest = listed.at(1).at(1).value<QList<FolderEntry>>();
    QCOMPARE(andTheRest.size(), 1);
    QCOMPARE(andTheRest.first().path, names.first().path);
    QVERIFY(andTheRest.first().size > 0);
    QVERIFY(andTheRest.first().changed.isValid());

    // Both passes say the folder is there (8.8).
    QCOMPARE(listed.at(0).at(0).toString(), m_where);
    QCOMPARE(listed.at(1).at(0).toString(), m_where);
    QCOMPARE(listed.at(0).at(2).toBool(), true);
    QCOMPARE(listed.at(1).at(2).toBool(), true);
#endif
}

void TestFolderLister::a_second_folder_asked_for_throws_the_first_ones_passes_away()
{
    // Opening two folders quickly means two listings on their way, and
    // neither pass of the folder we have left may reach the window.
    QVERIFY(!writePicture(QStringLiteral("one.png")).isEmpty());
    const QString second = m_where + QLatin1String("/inside");
    QVERIFY(QDir().mkpath(second));
    QImage made(8, 8, QImage::Format_RGB32);
    made.fill(Qt::blue);
    QVERIFY(made.save(second + QLatin1String("/two.png"), "PNG"));

    FolderLister lister;
    QSignalSpy listed(&lister, &FolderLister::listed);

    lister.list(m_where);
    lister.list(second);

    QTRY_VERIFY(!listed.isEmpty());
    for (int which = 0; which < listed.count(); ++which)
        QCOMPARE(listed.at(which).at(0).toString(), second);
}

void TestFolderLister::a_change_in_the_folder_being_watched_is_said()
{
    QVERIFY(!writePicture(QStringLiteral("one.png")).isEmpty());

    FolderLister lister;
    QSignalSpy changed(&lister, &FolderLister::folderChanged);
    QSignalSpy listed(&lister, &FolderLister::listed);

    // **Waiting for the listing is what makes this test unambiguous**
    // (OR-11). Watching and listing are both asked of the one worker, which
    // takes them in the order they were asked, so a listing that has arrived
    // means the watching asked for before it is already in place. Changing
    // the folder without that wait is a race the test would lose on a fast
    // machine and win on a slow one.
    lister.watch(m_where);
    lister.list(m_where);
    QTRY_VERIFY(!listed.isEmpty());

    // Watching tells the program only that something changed, never what,
    // so what comes back is the folder's own name and nothing else (8.7.2).
    QVERIFY(!writePicture(QStringLiteral("two.png")).isEmpty());

    QTRY_VERIFY(!changed.isEmpty());
    QCOMPARE(changed.at(0).at(0).toString(), m_where);
}

void TestFolderLister::only_the_folder_last_asked_for_is_watched()
{
    // One folder is watched at a time: the program never browses more than
    // one (8.1), and a folder it has left must not keep sending word.
    const QString left = m_where + QLatin1String("/left");
    const QString now = m_where + QLatin1String("/now");
    QVERIFY(QDir().mkpath(left));
    QVERIFY(QDir().mkpath(now));

    FolderLister lister;
    QSignalSpy changed(&lister, &FolderLister::folderChanged);
    QSignalSpy listed(&lister, &FolderLister::listed);
    lister.watch(left);
    lister.watch(now);

    // Both watches are in place once a listing asked for after them has
    // arrived, as above.
    lister.list(now);
    QTRY_VERIFY(!listed.isEmpty());

    QImage made(8, 8, QImage::Format_RGB32);
    made.fill(Qt::blue);
    QVERIFY(made.save(left + QLatin1String("/one.png"), "PNG"));
    QVERIFY(made.save(now + QLatin1String("/one.png"), "PNG"));

    // The folder we have left is not watched any more, so the first word
    // that comes — and every word that comes — is about this one. The
    // writes are in that order and so are the system's words about them, so
    // a watch still standing on the folder we left would be the first word
    // here and would fail this.
    QTRY_VERIFY(!changed.isEmpty());

    // And one more change here, so that a word about the folder we left has
    // had its chance to arrive before the counting is done.
    QVERIFY(made.save(now + QLatin1String("/two.png"), "PNG"));
    QTRY_VERIFY(changed.count() >= 2);
    for (int which = 0; which < changed.count(); ++which)
        QCOMPARE(changed.at(which).at(0).toString(), now);
}

void TestFolderLister::the_watcher_belongs_to_the_worker_and_its_own_thread()
{
    // Asking the system to watch a folder is a call about a folder, so it
    // belongs on the thread that reads folders and not on the thread that
    // draws (1.4.2, OR-5, D-009). What this holds is that the worker makes
    // the watcher **where it is asked**, as a child of itself and on its own
    // thread — not on whichever thread happens to call it.
    std::atomic<quint64> wanted = 1;
    std::atomic<bool> alsoBelow = false;
    QThread itsOwnThread;
    auto *worker = new FolderListerWorker(&wanted, &alsoBelow);
    worker->moveToThread(&itsOwnThread);

    // The worker, and the watcher it makes, are deleted **on their own
    // thread**, as the program itself does it — and the thread is given
    // back whatever happens below, so that a test which fails half way
    // cannot take the whole run down with a thread still running (OR-11).
    QObject::connect(&itsOwnThread, &QThread::finished, worker, &QObject::deleteLater);
    const auto giveTheThreadBack = qScopeGuard([&itsOwnThread] {
        itsOwnThread.quit();
        itsOwnThread.wait();
    });
    itsOwnThread.start();

    // Asked and answered before this returns, so nothing here waits on a
    // timer (OR-11).
    QVERIFY(QMetaObject::invokeMethod(worker,
                                      [worker, this] { worker->watch(m_where); },
                                      Qt::BlockingQueuedConnection));

    const QList<QFileSystemWatcher *> watchers = worker->findChildren<QFileSystemWatcher *>();
    QCOMPARE(watchers.size(), 1);
    QCOMPARE(watchers.first()->thread(), &itsOwnThread);
    QVERIFY(watchers.first()->thread() != QThread::currentThread());
    QCOMPARE(watchers.first()->directories(), QStringList({m_where}));
}

void TestFolderLister::an_empty_folder_is_listed_once_and_once_only()
{
    // Driven here rather than on its own thread, the worker's answers come
    // back in the same breath, so the count is exact and not merely what
    // had arrived by the time the test looked.
    std::atomic<quint64> wanted = 7;
    std::atomic<bool> alsoBelow = false;
    FolderListerWorker worker(&wanted, &alsoBelow);
    QSignalSpy listed(&worker, &FolderListerWorker::listed);

    worker.list(m_where, 7);

    QCOMPARE(listed.count(), 1);
    QVERIFY(listed.at(0).at(2).value<QList<FolderEntry>>().isEmpty());
}

void TestFolderLister::a_picture_below_the_folder_is_left_out_unless_it_was_asked_for()
{
    QVERIFY(!writePicture(QStringLiteral("here.png")).isEmpty());

    // A picture one folder down, which is what the tick box is about.
    const QString below = m_where + QStringLiteral("/below");
    QVERIFY(QDir().mkpath(below));
    QImage picture(8, 8, QImage::Format_RGB32);
    picture.fill(Qt::darkGreen);
    QVERIFY(picture.save(below + QStringLiteral("/deeper.png"), "PNG"));

    {
        std::atomic<quint64> wanted = 1;
        std::atomic<bool> alsoBelow = false;
        FolderListerWorker worker(&wanted, &alsoBelow);
        QSignalSpy listed(&worker, &FolderListerWorker::listed);
        worker.list(m_where, 1);

        QVERIFY(listed.count() >= 1);
        const QList<FolderEntry> entries = listed.last().at(2).value<QList<FolderEntry>>();
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().name, QStringLiteral("here.png"));
    }

    {
        // **Asked for, the tree is walked**: the picture below stands in
        // the same list as the one above it.
        std::atomic<quint64> wanted = 2;
        std::atomic<bool> alsoBelow = true;
        FolderListerWorker worker(&wanted, &alsoBelow);
        QSignalSpy listed(&worker, &FolderListerWorker::listed);
        worker.list(m_where, 2);

        QVERIFY(listed.count() >= 1);
        const QList<FolderEntry> entries = listed.last().at(2).value<QList<FolderEntry>>();
        QCOMPARE(entries.size(), 2);

        QStringList names;
        for (const FolderEntry &one : entries)
            names << one.name;
        names.sort();
        QCOMPARE(names, QStringList({QStringLiteral("deeper.png"), QStringLiteral("here.png")}));
    }
}

void TestFolderLister::a_link_to_a_folder_is_not_walked_into_and_not_watched()
{
#ifdef Q_OS_WIN
    QSKIP("a link to a folder is made differently on Windows");
#else
    QVERIFY(!writePicture(QStringLiteral("here.png")).isEmpty());

    // A folder somewhere else, with a picture in it, and a link to it
    // inside the folder being listed.
    const QString elsewhere = m_folder.filePath(QStringLiteral("elsewhere"));
    QVERIFY(QDir().mkpath(elsewhere));
    QImage picture(8, 8, QImage::Format_RGB32);
    picture.fill(Qt::darkRed);
    QVERIFY(picture.save(elsewhere + QStringLiteral("/away.png"), "PNG"));

    const QString link = m_where + QStringLiteral("/a-link");
    QVERIFY(QFile::link(elsewhere, link));

    std::atomic<quint64> wanted = 1;
    std::atomic<bool> alsoBelow = true;
    FolderListerWorker worker(&wanted, &alsoBelow);
    QSignalSpy listed(&worker, &FolderListerWorker::listed);
    worker.list(m_where, 1);
    worker.watch(m_where);

    // The walk does not follow it, so its picture is not in the listing —
    // and a watch on it would watch something that is not being shown and
    // spend one of the few watches a machine allows at all.
    const QList<FolderEntry> entries = listed.last().at(2).value<QList<FolderEntry>>();
    QCOMPARE(entries.size(), 1);
    QCOMPARE(entries.first().name, QStringLiteral("here.png"));

    const QList<QFileSystemWatcher *> watchers = worker.findChildren<QFileSystemWatcher *>();
    QCOMPARE(watchers.size(), 1);
    QVERIFY2(!watchers.first()->directories().contains(link),
             "a link to a folder was watched although nothing of it is shown");
#endif
}

void TestFolderLister::a_folder_below_with_no_pictures_in_it_is_watched_too()
{
    // A picture dropped into an empty folder below has to be noticed as
    // one dropped here is (8.1.1), so watching cannot wait for a folder to
    // hold a picture first.
    QVERIFY(!writePicture(QStringLiteral("here.png")).isEmpty());
    const QString empty = m_where + QStringLiteral("/empty");
    QVERIFY(QDir().mkpath(empty));

    std::atomic<quint64> wanted = 1;
    std::atomic<bool> alsoBelow = true;
    FolderListerWorker worker(&wanted, &alsoBelow);
    worker.list(m_where, 1);
    worker.watch(m_where);

    const QList<QFileSystemWatcher *> watchers = worker.findChildren<QFileSystemWatcher *>();
    QCOMPARE(watchers.size(), 1);
    QVERIFY2(watchers.first()->directories().contains(empty),
             "a folder below with no pictures in it was not watched");
}

void TestFolderLister::a_folder_made_below_while_we_watch_is_watched_from_the_next_listing()
{
    QVERIFY(!writePicture(QStringLiteral("here.png")).isEmpty());

    std::atomic<quint64> wanted = 1;
    std::atomic<bool> alsoBelow = true;
    FolderListerWorker worker(&wanted, &alsoBelow);
    worker.list(m_where, 1);
    worker.watch(m_where);

    // The person makes a folder below while the program is running, and
    // the folder is read again because something in it changed.
    const QString later = m_where + QStringLiteral("/later");
    QVERIFY(QDir().mkpath(later));
    wanted.store(2);
    worker.list(m_where, 2);

    // **The watch follows the listing.** Left on what the first listing
    // found, a picture dropped into the new folder would never be noticed.
    const QList<QFileSystemWatcher *> watchers = worker.findChildren<QFileSystemWatcher *>();
    QCOMPARE(watchers.size(), 1);
    QVERIFY2(watchers.first()->directories().contains(later),
             "a folder made below after the first listing was never watched");
}

void TestFolderLister::a_folder_that_is_gone_takes_the_folders_below_it_with_it()
{
    QVERIFY(!writePicture(QStringLiteral("here.png")).isEmpty());
    const QString below = m_where + QStringLiteral("/below");
    QVERIFY(QDir().mkpath(below));

    std::atomic<quint64> wanted = 1;
    std::atomic<bool> alsoBelow = true;
    FolderListerWorker worker(&wanted, &alsoBelow);
    worker.list(m_where, 1);
    worker.watch(m_where);

    // Another folder is asked for, and it is not there at all — a drive
    // pulled out, say (8.8). What the listing before it walked through is
    // not true of this one.
    const QString gone = m_where + QStringLiteral("/gone");
    wanted.store(2);
    worker.list(gone, 2);
    worker.watch(gone);

    const QList<QFileSystemWatcher *> watchers = worker.findChildren<QFileSystemWatcher *>();
    QCOMPARE(watchers.size(), 1);
    QVERIFY2(!watchers.first()->directories().contains(below),
             "the folders of the folder before this one were still being watched");
}

void TestFolderLister::every_folder_the_listing_walked_is_watched()
{
    QVERIFY(!writePicture(QStringLiteral("here.png")).isEmpty());
    const QString below = m_where + QStringLiteral("/below");
    QVERIFY(QDir().mkpath(below));
    QImage picture(8, 8, QImage::Format_RGB32);
    picture.fill(Qt::darkGreen);
    QVERIFY(picture.save(below + QStringLiteral("/deeper.png"), "PNG"));

    std::atomic<quint64> wanted = 1;
    std::atomic<bool> alsoBelow = true;
    FolderListerWorker worker(&wanted, &alsoBelow);
    worker.list(m_where, 1);
    worker.watch(m_where);

    // A picture added below has to be noticed as one added here is, so
    // every folder the listing walked through is watched.
    const QList<QFileSystemWatcher *> watchers = worker.findChildren<QFileSystemWatcher *>();
    QCOMPARE(watchers.size(), 1);
    QStringList watched = watchers.first()->directories();
    watched.sort();
    QStringList expected{m_where, below};
    expected.sort();
    QCOMPARE(watched, expected);
}

void TestFolderLister::a_folder_with_pictures_in_it_is_listed_exactly_twice()
{
    QVERIFY(!writePicture(QStringLiteral("one.png")).isEmpty());

    std::atomic<quint64> wanted = 7;
    std::atomic<bool> alsoBelow = false;
    FolderListerWorker worker(&wanted, &alsoBelow);
    QSignalSpy listed(&worker, &FolderListerWorker::listed);

    worker.list(m_where, 7);

#ifdef Q_OS_WIN
    // There the dates and sizes come free with the directory read.
    QCOMPARE(listed.count(), 1);
#else
    // The names, and then the dates and sizes (8.2.0.2).
    QCOMPARE(listed.count(), 2);
    const QList<FolderEntry> names = listed.at(0).at(2).value<QList<FolderEntry>>();
    const QList<FolderEntry> andTheRest = listed.at(1).at(2).value<QList<FolderEntry>>();
    QCOMPARE(names.size(), 1);
    QCOMPARE(names.first().size, 0);
    QVERIFY(andTheRest.first().size > 0);
#endif
}

void TestFolderLister::a_folder_nobody_is_waiting_for_any_more_is_not_read_at_all()
{
    // Somebody who has already asked for another folder is not waiting for
    // this one, so it is not read: a folder of thirty thousand pictures is
    // never walked to its end for nobody (8.4, 1.4.2).
    QVERIFY(!writePicture(QStringLiteral("one.png")).isEmpty());

    std::atomic<quint64> wanted = 9; // another folder has been asked for since
    std::atomic<bool> alsoBelow = false;
    FolderListerWorker worker(&wanted, &alsoBelow);
    QSignalSpy listed(&worker, &FolderListerWorker::listed);

    worker.list(m_where, 7);

    QCOMPARE(listed.count(), 0);
}

void TestFolderLister::the_second_pass_is_given_up_the_moment_another_folder_is_asked_for()
{
#ifdef Q_OS_WIN
    QSKIP("There is only one pass on this system");
#else
    // The dates and sizes cost a question per file, and the moment another
    // folder is asked for the rest of them are nobody's business. The names
    // that were already sent stand; nothing further comes.
    QVERIFY(!writePicture(QStringLiteral("one.png")).isEmpty());
    QVERIFY(!writePicture(QStringLiteral("two.png")).isEmpty());

    std::atomic<quint64> wanted = 7;
    std::atomic<bool> alsoBelow = false;
    FolderListerWorker worker(&wanted, &alsoBelow);
    QSignalSpy listed(&worker, &FolderListerWorker::listed);

    // The answer comes back in the same breath, so this is where another
    // folder is asked for: in the middle of the one being read.
    QObject::connect(&worker,
                     &FolderListerWorker::listed,
                     &worker,
                     [&wanted] { wanted.store(8); });

    worker.list(m_where, 7);

    QCOMPARE(listed.count(), 1);
    QCOMPARE(listed.at(0).at(2).value<QList<FolderEntry>>().size(), 2);
#endif
}

void TestFolderLister::a_folder_that_went_away_and_came_back_is_watched_again()
{
    // A drive pulled out and plugged back in, or a folder deleted and made
    // again: a folder that went away took its watch with it, so asking for
    // it again has to put the watch back (8.7, 8.8).
    std::atomic<quint64> wanted = 1;
    std::atomic<bool> alsoBelow = false;
    FolderListerWorker worker(&wanted, &alsoBelow);
    QSignalSpy changed(&worker, &FolderListerWorker::folderChanged);

    worker.watch(m_where);
    QVERIFY(QDir(m_where).removeRecursively());

    // **The folder going away is itself a change**, and that word has to be
    // waited out and cleared before anything else is asked. Without this the
    // test would pass on that word alone, and would say nothing about
    // whether the watch was put back.
    QTRY_VERIFY(!changed.isEmpty());
    changed.clear();

    QVERIFY(QDir().mkpath(m_where));
    worker.watch(m_where);
    QVERIFY(!writePicture(QStringLiteral("back.png")).isEmpty());

    // Only a watch that is really in place on the folder as it is now can
    // answer this.
    QTRY_VERIFY(!changed.isEmpty());
    QCOMPARE(changed.at(0).at(0).toString(), m_where);
}

QTEST_GUILESS_MAIN(TestFolderLister)

#include "test_folder_lister.moc"
