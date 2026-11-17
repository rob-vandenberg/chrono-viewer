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
#include <QDirIterator>
#include <QFileSystemWatcher>
#include <QFileInfo>
#include <QImageReader>
#include <QSet>

// --- Version ------------------------------------------------------------
// folder_lister.cpp 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: A folder may be opened with everything below it, and every folder walked is watched
// v1.0.2: Two passes where the names come free and the rest does not, and the watching
// v1.0.1: A folder that has gone is told apart from one that is empty (8.8)
// v1.0.0: Initial release

// How many folders are ever watched at once. A machine has a limit of its
// own on this, and a tree of thousands of folders would use it all up and
// leave nothing for anything else, so the watching simply stops at a number
// no ordinary folder of pictures reaches. The pictures are all listed
// either way; only a change deep in a very large tree goes unnoticed until
// the folder is opened again.
constexpr int kAsManyFoldersAsWeWatch = 200;

QStringList endingsWeCanOpen()
{
    // Asked of Qt once: the formats are the readers that really shipped
    // with this copy (4.1), and they cannot change while it runs.
    static const QStringList endings = [] {
        QStringList found;
        const QList<QByteArray> formats = QImageReader::supportedImageFormats();
        found.reserve(formats.size() + 4);
        for (const QByteArray &format : formats)
            found.append(QString::fromLatin1(format).toLower());

        // Endings people really use that Qt names differently or not at
        // all. `REQUIREMENTS.md` 4.2 asks for all four of these by name.
        for (const QLatin1String also : {QLatin1String("jpeg"),
                                         QLatin1String("jpe"),
                                         QLatin1String("jfif"),
                                         QLatin1String("tif")}) {
            if (!found.contains(QString(also)))
                found.append(QString(also));
        }

        found.removeDuplicates();
        return found;
    }();
    return endings;
}

FolderListerWorker::FolderListerWorker(const std::atomic<quint64> *wanted,
                                       const std::atomic<bool> *alsoBelow)
    : m_wanted(wanted)
    , m_alsoBelow(alsoBelow)
{
}

void FolderListerWorker::list(const QString &folder, quint64 request)
{
    if (m_wanted->load() != request)
        return; // another folder was asked for meanwhile

    static const QSet<QString> endings = [] {
        QSet<QString> set;
        for (const QString &ending : endingsWeCanOpen())
            set.insert(ending);
        return set;
    }();

    // A folder that is not there at all is a different thing from an empty
    // one: a drive pulled out leaves the picture on the screen and says so
    // (8.8), while an empty folder has nothing to show (5.2.1).
    const QDir asked(folder);
    if (!asked.exists()) {
        // **What the last listing walked through is no longer true**, so it
        // is dropped here too: left standing, a watch put on afterwards
        // would watch the folders of the folder before this one.
        m_foldersWalked.clear();
        m_walkedFor = folder;
        putTheWatchWhereTheListingSays();

        emit listed(request, folder, QList<FolderEntry>(), false);
        return;
    }

    QList<FolderEntry> entries;

    // Hidden files are not listed. **Sub-folders are walked through only
    // when the person asked for it** in the folder picker (8.3 as the owner
    // changed it on 17 November 2026); otherwise this folder alone, as
    // before.
    //
    // A link to a plain picture file is a picture like any other; what is
    // left out is a link to a folder, a pipe or a device, which the check
    // below settles because it asks what the link really points at (4.1.2).
    const bool alsoBelow = m_alsoBelow != nullptr && m_alsoBelow->load();
    m_foldersWalked.clear();
    m_foldersWalked.append(folder);
    m_walkedFor = folder;

    // **The folders themselves are asked for as well as the files** when
    // everything below is being shown. A folder is watched because a
    // picture may yet appear in it: one that holds none today, and one made
    // while the program is running, both have to be watched, or a picture
    // dropped into them is never noticed.
    QDirIterator walker(folder,
                        alsoBelow ? (QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)
                                  : (QDir::Files | QDir::NoDotAndDotDot),
                        alsoBelow ? QDirIterator::Subdirectories
                                  : QDirIterator::NoIteratorFlags);
    while (walker.hasNext()) {
        // **Given up on the moment another folder is asked for**, whatever
        // this step turns out to hold. Checked only after a picture was
        // found, a walk through a large tree that holds few pictures — a
        // whole home folder, a drive, a network share — went on to its end
        // with the person already waiting on the next folder behind it.
        if (m_wanted->load() != request)
            return;

        walker.next();
        const QFileInfo info = walker.fileInfo();

        // A folder is not a picture; it is somewhere a picture may be, so
        // it is noted and walked past.
        if (info.isDir()) {
            // **A link to a folder is not walked into**, so there is
            // nothing of it in this listing and watching it would watch
            // something that is not being shown — somewhere else on the
            // disk, or a folder of this tree a second time — and spend one
            // of the few watches a machine allows at all.
            if (alsoBelow && !info.isSymLink()
                && m_foldersWalked.size() < kAsManyFoldersAsWeWatch) {
                const QString itsPath = info.absoluteFilePath();
                if (!m_foldersWalked.contains(itsPath))
                    m_foldersWalked.append(itsPath);
            }
            continue;
        }

        // Only a plain file is ever listed. Anything else that happens to
        // carry a picture's ending is left alone, because reading one can
        // hold a thread for ever (4.1.2, 14.9).
        if (!info.isFile())
            continue;

        // Capitals in an ending never matter (4.1.1).
        const QString ending = info.suffix().toLower();
        if (!endings.contains(ending))
            continue;

        FolderEntry entry;
        entry.path = info.absoluteFilePath();
        entry.name = info.fileName();
        entry.ending = ending;

#ifdef Q_OS_WIN
        // On Windows the record a directory read hands back already carries
        // the size and the times, so taking them here costs nothing and the
        // second pass below is not needed at all.
        entry.changed = info.lastModified();
        entry.size = info.size();
#endif
        entries.append(entry);

        // A folder that is being listed while the person asks for another
        // one is dropped where it stands, rather than read to its end.
        if (m_wanted->load() != request)
            return;
    }

    // **The watch follows the listing**, every time: a folder opened again
    // because something in it changed may have gained or lost a sub-folder,
    // and a watch left on the folders of the listing before this one would
    // miss it.
    putTheWatchWhereTheListingSays();

    // **The names first.** A folder of thirty thousand pictures is usable
    // from here on: the person can move through it, and the order by name —
    // which is what a machine that has never run this program starts with —
    // is already right (8.2.0).
    emit listed(request, folder, entries, true);

#ifndef Q_OS_WIN
    // Then the dates and the sizes, which on this system are not part of
    // what a directory read gives back and cost a question per file. Nobody
    // is waiting for them: the folder is already in use, and the order
    // settles when they are all in (13.3's orders by date and by size).
    if (entries.isEmpty())
        return; // there is nothing to fill in, so there is nothing to say

    fillInTheRest(entries, request);
    if (m_wanted->load() != request)
        return;
    emit listed(request, folder, entries, true);
#endif
}

void FolderListerWorker::fillInTheRest(QList<FolderEntry> &entries, quint64 request) const
{
    for (FolderEntry &entry : entries) {
        const QFileInfo info(entry.path);
        entry.changed = info.lastModified();
        entry.size = info.size();

        // Dropped where it stands the moment somebody asks for another
        // folder, rather than read to its end.
        if (m_wanted->load() != request)
            return;
    }
}

void FolderListerWorker::watch(const QString &folder)
{
    m_whatWeWatch = folder;
    putTheWatchWhereTheListingSays();
}

void FolderListerWorker::putTheWatchWhereTheListingSays()
{
    if (m_whatWeWatch.isEmpty())
        return;

    // Made here, on this thread, so that the watcher and the thread it keeps
    // of its own belong to the worker and never to the window.
    if (!m_watcher) {
        m_watcher = new QFileSystemWatcher(this);
        connect(m_watcher,
                &QFileSystemWatcher::directoryChanged,
                this,
                &FolderListerWorker::folderChanged);
    }

    // **Every folder the listing walked through**, which is the folder
    // itself unless everything below it was asked for. Where the last
    // listing was of another folder, there is nothing to go on but the
    // folder asked for.
    QStringList wanted = m_walkedFor == m_whatWeWatch ? m_foldersWalked : QStringList();
    if (wanted.isEmpty())
        wanted.append(m_whatWeWatch);

    // Asking again for exactly what is already watched changes nothing. A
    // folder that went away took its watch with it, so one that is asked
    // for again and is no longer in the list is simply added again
    // (8.7, 8.8).
    //
    // **The two are compared as sets, not as lists.** A watcher gives its
    // folders back in whatever order it holds them, which is not the order
    // the walk found them in, so comparing them as lists said "different"
    // nearly every time: every listing would then have taken every watch
    // off and put it back, and a change landing in between would have gone
    // unnoticed.
    const QStringList watched = m_watcher->directories();
    const QSet<QString> watchedNow(watched.begin(), watched.end());
    const QSet<QString> wantedNow(wanted.begin(), wanted.end());
    if (watchedNow == wantedNow)
        return;

    // Only what changed is touched, for the same reason.
    QStringList goneFrom;
    for (const QString &one : watched) {
        if (!wantedNow.contains(one))
            goneFrom.append(one);
    }
    QStringList added;
    for (const QString &one : wanted) {
        if (!watchedNow.contains(one))
            added.append(one);
    }
    if (!goneFrom.isEmpty())
        m_watcher->removePaths(goneFrom);
    if (!added.isEmpty())
        m_watcher->addPaths(added);
}

FolderLister::FolderLister(QObject *parent)
    : QObject(parent)
    , m_worker(new FolderListerWorker(&m_wanted, &m_alsoBelow))
{
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &FolderLister::askWorker, m_worker, &FolderListerWorker::list);
    connect(this, &FolderLister::askWorkerToWatch, m_worker, &FolderListerWorker::watch);
    connect(m_worker, &FolderListerWorker::listed, this, &FolderLister::onWorkerListed);
    connect(m_worker,
            &FolderListerWorker::folderChanged,
            this,
            &FolderLister::folderChanged);
    m_thread.start();
}

FolderLister::~FolderLister()
{
    m_wanted.store(0);
    m_thread.quit();
    m_thread.wait();
}

void FolderLister::watch(const QString &folder)
{
    emit askWorkerToWatch(folder);
}

void FolderLister::list(const QString &folder)
{
    const quint64 request = ++m_nextRequest;
    m_wanted.store(request);
    emit askWorker(folder, request);
}

void FolderLister::onWorkerListed(quint64 request,
                                  const QString &folder,
                                  const QList<FolderEntry> &entries,
                                  bool theFolderIsThere)
{
    if (request != m_wanted.load())
        return;
    emit listed(folder, entries, theFolderIsThere);
}

void FolderLister::setAlsoBelow(bool alsoBelow)
{
    // Set before the asking, read by the worker when it begins: the same
    // way the request number crosses the two threads.
    m_alsoBelow.store(alsoBelow);
}
