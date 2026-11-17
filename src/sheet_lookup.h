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

#include "sheet_block.h"

#include <QDateTime>
#include <QMetaType>
#include <QObject>
#include <QPointF>
#include <QSize>
#include <QString>
#include <QThread>

#include <atomic>
#include <memory>

// --- Version ------------------------------------------------------------
// sheet_lookup.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The block is read as the picture opens as well as on a double-click
// v1.0.1: The video, not the film
// v1.0.0: Initial release

// The carried-over reader's answer crosses a thread, so Qt is told what it
// is. The two classes themselves are not touched for it (12.5.3).
Q_DECLARE_METATYPE(SheetFrame)
Q_DECLARE_METATYPE(SheetData)

/**
 * The same point, in the pixels of the picture as the file stores them.
 *
 * The view hands up a point in the pixels of the picture **as it is shown**: the zoom, the pan and the
 * quarter turns the person made are already undone (12.4.1.1). What is left is the turning the reader did
 * for an EXIF orientation (4.7), and the rectangles in a block are written in the file's own grid with the
 * file's top left pixel as (0, 0) — so that last step is undone here.
 *
 * `storedSize` is the size of the picture as the file holds it, before any such turning.
 * `transformation` is `QImageIOHandler::Transformation` as the reader reported it.
 *
 * Nothing is read and nothing is touched: it is arithmetic (OR-5).
 */
QPointF theSamePointInTheStoredPicture(const QPointF &inTheShownPicture,
                                       const QSize &storedSize,
                                       int transformation);

/**
 * Which thumbnail of this sheet was clicked, or -1 for none: the margin of a sheet, the gap between two
 * thumbnails, a point outside the picture, or a picture that carries no block at all (12.4.2, 12.4.3).
 *
 * The point is the one the view hands up, in the pixels of the picture as it is shown; it is put into the
 * file's own grid here, which is the grid the block's rectangles are written in (12.4.1).
 */
int whichFrameWasClicked(const SheetData &sheet,
                         const QPointF &inTheShownPicture,
                         const QSize &storedSize,
                         int transformation);

/**
 * Reads the block behind a picture, away from the thread that draws the window.
 *
 * **It happens as the picture opens, and on a double-click** (12.3.1, 12.11.1): the mark that says a picture
 * carries a video cannot wait for a double-click. The picture is shown first and never waits on this (4.2).
 * Reading touches a disk, so it is done here and not on the window's thread (12.3.1.1, OR-5), and only the end
 * of the file is read: the picture itself is never read again (12.3.3).
 *
 * The answer is kept for that one picture, so a second double-click does not read the file again. It is kept
 * by the path **together with the file's size and its moment of last change**, so a file that changed is
 * read again (12.3.2).
 *
 * Any failure of any kind means "no block", and nothing is ever said on the screen about it (12.6.3).
 */
class SheetLookup : public QObject
{
    Q_OBJECT

public:
    explicit SheetLookup(QObject *parent = nullptr);
    ~SheetLookup() override;

    /**
     * What the sheet in this file says. The answer comes back in `answered` with the request it belongs to,
     * so that an answer the person has moved past is thrown away (12.3.1.2).
     *
     * A kept answer is given back at once, in this same call.
     *
     * **A second ask while one is still being answered is ignored** (12.3.1.1): it is never answered, so
     * nothing happens at all, which is what a second double-click in that moment asks for.
     */
    void ask(const QString &path, qint64 fileSize, const QDateTime &changed, quint64 request);

    /** Whether an ask is still being answered, for the tests. */
    bool oneIsStillBeingAnswered() const;

    /** How many times a file was really read, for the tests: a kept answer never reaches the worker. */
    int howManyTimesAFileWasRead() const;

    /** Nothing is kept any more. */
    void forgetWhatIsKept();

signals:
    void answered(quint64 request,
                  const QString &path,
                  const SheetData &data,
                  int transformation,
                  const QSize &storedSize);

    void askTheWorker(const QString &path, quint64 request);

private:
    void onWorkerAnswered(quint64 request,
                          const QString &path,
                          const SheetData &data,
                          int transformation,
                          const QSize &storedSize);

    // **The thread is held by a pointer and not as a member**, for the reason the destructor gives: a
    // worker stuck reading a file on a drive that is not answering must not hold the program open.
    QThread *m_thread = nullptr;
    class SheetLookupWorker *m_worker = nullptr;

    // The request the worker is reading for, which it checks before it answers. Nought means none. It is
    // held where both threads can own it, because a worker stuck reading a drive that is not answering
    // outlives this object (see the destructor) and would otherwise read memory that is gone.
    std::shared_ptr<std::atomic<quint64>> m_wanted = std::make_shared<std::atomic<quint64>>(0);

    // **A read that does not come back must not kill the double-click for the rest of the session.** A
    // picture on a drive that has gone can hold a read for minutes, and until it answered, every later
    // double-click — the plain full-screen toggle of 12.2.2 among them — was being ignored as the "second
    // double-click" of 12.3.1.1. So the reading is given a moment, and then answered as what it is: **a
    // read that failed, which means no block** (12.6.3), so the double-click is the toggle. The thread is
    // suspect from then on, exactly as the video's is, and answers so at once.
    class QTimer *m_givingUp = nullptr;
    quint64 m_waitingFor = 0;
    QString m_waitingForThePicture;
    bool m_theThreadIsSuspect = false;

    // What is kept, for one picture: the picture it belongs to, and what the file was when it was read.
    QString m_keptFor;
    qint64 m_keptSize = 0;
    QDateTime m_keptChanged;
    SheetData m_kept;
    int m_keptTransformation = 0;
    QSize m_keptStoredSize;
    bool m_thereIsAKeptAnswer = false;
    int m_reads = 0;
};

/** Does the reading, on a thread of its own. */
class SheetLookupWorker : public QObject
{
    Q_OBJECT

public:
    explicit SheetLookupWorker(std::shared_ptr<std::atomic<quint64>> wanted);

public slots:
    void read(const QString &path, quint64 request);

signals:
    void answered(quint64 request,
                  const QString &path,
                  const SheetData &data,
                  int transformation,
                  const QSize &storedSize);

private:
    std::shared_ptr<std::atomic<quint64>> m_wanted;
};
