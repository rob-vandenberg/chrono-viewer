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

#include "decode_budget.h"
#include "thumbnail_cache.h"

#include <QDateTime>
#include <QImage>
#include <QList>
#include <QObject>
#include <QString>
#include <QThreadPool>

#include <atomic>
#include <deque>
#include <memory>
#include <mutex>

// --- Version ------------------------------------------------------------
// thumbnail_maker.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// One thumbnail asked for: the picture, as the folder listed it, and the
// size in real pixels it is to be made at (9.7.1).
struct ThumbnailWanted
{
    QString path;
    qint64 fileSize = 0;
    QDateTime changed;
    int realEdge = 0;

    // **Far from the screen it is only put in the cache** for the next
    // visit (9.7): one already there is not made again, and nothing is
    // handed back to the window for it.
    bool handBack = true;
};

// **Making the thumbnails never blocks the window** (9.5). They are made in
// the background, on as many threads as the machine has cores less one and
// never fewer than one, and each is handed up the moment it is ready.
//
// **What is asked for last replaces what was asked before**, in the order it
// is given: the folder view asks for what is on the screen first and the
// rest after it, and asks again whenever that changes, so what the person is
// looking at is always made first. A thumbnail already being made is
// finished; nothing else of an old list is made.
//
// A JPEG is read already scaled down; every other format is decoded whole
// within the limits of chapter 14 and reduced at once (9.8). What was made
// is kept in the cache, and the cache is asked first.
class ThumbnailMaker : public QObject
{
    Q_OBJECT

public:
    explicit ThumbnailMaker(ThumbnailCache *cache, QObject *parent = nullptr);
    ~ThumbnailMaker() override;

    void want(const QList<ThumbnailWanted> &inOrder);
    void wantNothing();

    // How many threads make thumbnails (9.5).
    static int howManyThreads();

    // For the tests: how many are still waiting to be made.
    int howManyAreWaiting() const;

    // The thumbnail of a picture, made here and now on the thread that asks:
    // the cache first, then the picture itself. Never call it on the thread
    // that draws the window (OR-5).
    // `noRoomYet` is set when the picture was not refused but did not fit
    // beside what the other threads are decoding (14.3.2).
    static QImage make(ThumbnailCache *cache,
                       const ThumbnailWanted &wanted,
                       DecodeBudget *budget,
                       bool *noRoomYet = nullptr);

signals:
    void made(const QString &path, int realEdge, const QImage &thumbnail);
    void couldNotBeMade(const QString &path, int realEdge);

private:
    void startEnoughWorkers();
    void work();

    // Shared with the workers, so that a worker still finishing its last
    // thumbnail when the maker goes finds the queue gone and stops.
    struct Shared
    {
        std::mutex lock;
        std::deque<ThumbnailWanted> waiting;
        int working = 0;
        std::atomic<bool> stopping{false};
    };

    ThumbnailCache *m_cache;
    std::shared_ptr<Shared> m_shared;
    DecodeBudget m_budget;
    QThreadPool m_threads;
};
