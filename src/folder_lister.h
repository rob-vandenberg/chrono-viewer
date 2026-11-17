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

#pragma once

#include "folder_order.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>

#include <atomic>

// --- Version ------------------------------------------------------------
// folder_lister.h 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: A folder may be opened with everything below it, and every folder walked is watched
// v1.0.2: Two passes where the names come free and the rest does not, and the watching
// v1.0.1: A folder that has gone is told apart from one that is empty (8.8)
// v1.0.0: Initial release

// The endings this copy of the program can open, asked of Qt once at
// start-up, so the list is always what is really there on this machine in
// this version (4.1). Every one is lower case and without its dot.
QStringList endingsWeCanOpen();

// Does the work of listing, on a thread of its own.
class FolderListerWorker : public QObject
{
    Q_OBJECT

public:
    FolderListerWorker(const std::atomic<quint64> *wanted, const std::atomic<bool> *alsoBelow);

public slots:
    void list(const QString &folder, quint64 request);

    // Watching a folder is asking the system to watch it, and that is a call
    // about a folder, so it belongs here with everything else that touches a
    // disk and not on the thread that draws (1.4.2, OR-5).
    void watch(const QString &folder);

signals:
    // Sent **twice** for one folder on a system where a directory read does
    // not carry the dates and the sizes: once with the names, so the folder
    // can be used at all, and once more when the dates and sizes have been
    // filled in. On a system where they come free with the read, once.
    void listed(quint64 request,
                const QString &folder,
                const QList<FolderEntry> &entries,
                bool theFolderIsThere);

    void folderChanged(const QString &folder);

private:
    void fillInTheRest(QList<FolderEntry> &entries, quint64 request) const;

    const std::atomic<quint64> *m_wanted;

    // **Whether a folder is opened with everything below it.** Shared with
    // the window the same way the request number is: set there before the
    // asking, read here, so nothing of it crosses a thread unguarded.
    const std::atomic<bool> *m_alsoBelow;

    // Every folder the last listing walked through, which is what has to be
    // watched when everything below is being shown, and the folder that
    // walk belongs to.
    QStringList m_foldersWalked;
    QString m_walkedFor;

    // The folder somebody asked to have watched, kept so that every later
    // listing can put the watch on whatever that listing found.
    QString m_whatWeWatch;

    void putTheWatchWhereTheListingSays();

    // Made on this thread the first time it is needed, so that it and its
    // own thread belong here and never to the window's.
    class QFileSystemWatcher *m_watcher = nullptr;
};

// Reading a folder never delays the picture: the picture the person asked
// for is shown first and the folder is read after that or beside it (8.4),
// away from the thread that draws the window (1.4.2, 15.6). Asking again
// while an answer is on its way throws the older answer away.
class FolderLister : public QObject
{
    Q_OBJECT

public:
    explicit FolderLister(QObject *parent = nullptr);
    ~FolderLister() override;

    void list(const QString &folder);

    // **Whether a folder is shown with everything below it** (the folder
    // picker's own tick box). Set before the asking; it holds until it is
    // set again.
    void setAlsoBelow(bool alsoBelow);

    // Watch this one folder, and no other. Asking again for the folder
    // already being watched changes nothing.
    void watch(const QString &folder);

signals:
    // `theFolderIsThere` is false when the folder itself has gone — a drive
    // pulled out, a folder deleted. An empty folder is a different thing
    // from one that is not there at all (8.8, 5.2.1).
    void listed(const QString &folder, const QList<FolderEntry> &entries, bool theFolderIsThere);

    // Something in the folder being watched changed. What changed is never
    // said, so the folder is read again (8.7.2).
    void folderChanged(const QString &folder);

    void askWorker(const QString &folder, quint64 request);
    void askWorkerToWatch(const QString &folder);

private:
    void onWorkerListed(quint64 request,
                        const QString &folder,
                        const QList<FolderEntry> &entries,
                        bool theFolderIsThere);

    QThread m_thread;
    FolderListerWorker *m_worker = nullptr;
    quint64 m_nextRequest = 0;
    std::atomic<quint64> m_wanted = 0;
    std::atomic<bool> m_alsoBelow = false;
};
