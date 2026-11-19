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

#include <QDateTime>
#include <QHash>
#include <QImage>
#include <QString>

#include <mutex>

// --- Version ------------------------------------------------------------
// thumbnail_cache.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **The thumbnails kept on disk** (9.7), so that the second visit to a
// folder is immediate.
//
// An entry belongs to a picture's path **together with its size, its moment
// of last change and the size in real pixels it was made for** (9.7.1): a
// file that changed gets a new thumbnail, and one made small is never shown
// large. Every write is made whole beside the entry and put in place in one
// move, so nothing ever reads half an entry (9.7.4). Which entry was used
// least recently is the program's own record, never the time the machine
// keeps on a file (9.7.2.1).
//
// **It deletes only its own thumbnail files**, by their own shape of name,
// inside its own folder, and never follows a link out of it (9.7.6). A folder
// is ours when it holds the mark this class leaves in every folder it makes;
// one that does not is left alone altogether.
//
// Everything here touches the disk, so none of it is ever called on the
// thread that draws the window (OR-5). It may be called from several threads
// at once.
class ThumbnailCache
{
public:
    // The machine's own cache place for this program, with a folder of its
    // own under it (9.7).
    static QString theUsualFolder();

    explicit ThumbnailCache(const QString &folder = theUsualFolder());
    ~ThumbnailCache();

    ThumbnailCache(const ThumbnailCache &) = delete;
    ThumbnailCache &operator=(const ThumbnailCache &) = delete;

    QString folder() const;

    // The name an entry is kept under. Nothing of the path can be read back
    // out of it.
    static QString theNameFor(const QString &path, qint64 fileSize, const QDateTime &changed, int realEdge);

    // Whether a file name is one of ours (9.7.6): a thumbnail, a thumbnail
    // being written, or the record of use.
    static bool isOneOfOurs(const QString &fileName);

    // The thumbnail, or a null image when there is none. **A damaged entry
    // is thrown away** so that it is made again (9.7.3).
    QImage read(const QString &path, qint64 fileSize, const QDateTime &changed, int realEdge);

    // Whether there is an entry, without reading it.
    bool has(const QString &path, qint64 fileSize, const QDateTime &changed, int realEdge) const;

    // Kept for next time. False when it could not be written, which costs a
    // thumbnail made again next time and nothing more.
    bool write(const QString &path,
               qint64 fileSize,
               const QDateTime &changed,
               int realEdge,
               const QImage &thumbnail);

    // The uses noted since the last time, added to the record on disk.
    void writeTheUses();

    // What the folder holds now.
    struct Measured
    {
        bool there = false;   // the folder exists
        bool ours = false;    // and it carries our mark
        qint64 bytes = 0;     // our thumbnails together
        int entries = 0;
    };
    Measured measure() const;

    // **Measured once, and trimmed when it is over the size** (9.7.2): the
    // least recently used entries go until it is under four fifths of it.
    enum class Trimmed
    {
        NothingToDo,
        Trimmed,
        NotOurs
    };
    Trimmed trimTo(qint64 mostBytes);

    // **Settings > Thumbnails empties it** (9.7.5). Only our own files go.
    enum class Emptied
    {
        Emptied,
        NotThere,
        NotOurs
    };
    Emptied empty(qint64 *bytesFreed = nullptr);

private:
    bool theFolderIsOurs() const;
    bool makeTheFolderIfNeeded();
    QString thePathOf(const QString &name) const;
    QHash<QString, qint64> theRecordOfUse() const;
    void writeTheRecordAgain(const QHash<QString, qint64> &record);

    QString m_folder;
    mutable std::mutex m_lock;

    // The folder and its mark are made by one thread at a time: the first
    // thumbnails of a first visit are written by several at once.
    std::mutex m_making;
    QHash<QString, qint64> m_usesNotWritten;
};

// **The size in real pixels a thumbnail is made at** (9.7.1): the size of
// its view at 100%, times the program's own scale of 6.9, times what the
// machine itself scales by (6.8), rounded up to the next multiple of 32 so
// that a scale moved across its range leaves a handful of sizes in the cache
// and not three hundred.
int theRealEdgeFor(int edgeAtOneHundred, int programScalePercent, qreal devicePixelRatio);
