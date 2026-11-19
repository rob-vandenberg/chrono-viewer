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

#include "image_limits.h"

#include <QFileInfo>
#include <QImageReader>
#include <QMetaObject>
#include <QPointer>
#include <QThread>

// --- Version ------------------------------------------------------------
// thumbnail_maker.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

int bitsOf(QImage::Format format)
{
    if (format == QImage::Format_Invalid)
        return 32;
    return QImage::toPixelFormat(format).bitsPerPixel();
}

// A picture that does not fit beside what the other threads are decoding
// waits this long and is tried again; one alone always fits (DecodeBudget).
constexpr int kWaitForRoomMilliseconds = 20;

// How many thumbnails are made between two writes of the record of use.
constexpr int kUsesBetweenWrites = 64;

} // namespace

ThumbnailMaker::ThumbnailMaker(ThumbnailCache *cache, QObject *parent)
    : QObject(parent)
    , m_cache(cache)
    , m_shared(std::make_shared<Shared>())
{
    m_threads.setMaxThreadCount(howManyThreads());
}

ThumbnailMaker::~ThumbnailMaker()
{
    m_shared->stopping.store(true);
    {
        std::lock_guard<std::mutex> hold(m_shared->lock);
        m_shared->waiting.clear();
    }
    m_threads.waitForDone();
    if (m_cache != nullptr)
        m_cache->writeTheUses();
}

int ThumbnailMaker::howManyThreads()
{
    return qMax(1, QThread::idealThreadCount() - 1);
}

int ThumbnailMaker::howManyAreWaiting() const
{
    std::lock_guard<std::mutex> hold(m_shared->lock);
    return int(m_shared->waiting.size());
}

void ThumbnailMaker::want(const QList<ThumbnailWanted> &inOrder)
{
    {
        std::lock_guard<std::mutex> hold(m_shared->lock);
        m_shared->waiting.assign(inOrder.cbegin(), inOrder.cend());
    }
    startEnoughWorkers();
}

void ThumbnailMaker::wantNothing()
{
    std::lock_guard<std::mutex> hold(m_shared->lock);
    m_shared->waiting.clear();
}

void ThumbnailMaker::startEnoughWorkers()
{
    int toStart = 0;
    {
        std::lock_guard<std::mutex> hold(m_shared->lock);
        const int wanted = qMin(int(m_shared->waiting.size()), m_threads.maxThreadCount());
        toStart = wanted - m_shared->working;
        if (toStart > 0)
            m_shared->working += toStart;
    }
    for (int one = 0; one < toStart; ++one)
        m_threads.start([this] { work(); });
}

void ThumbnailMaker::work()
{
    // The maker outlives every worker (its destructor waits for them), so
    // `this` is safe here; the answers go back to the window's thread
    // through the event loop, and a maker that has gone receives none.
    const std::shared_ptr<Shared> shared = m_shared;
    QPointer<ThumbnailMaker> self(this);
    int sinceTheUsesWereWritten = 0;

    forever {
        ThumbnailWanted wanted;
        {
            std::lock_guard<std::mutex> hold(shared->lock);
            if (shared->stopping.load() || shared->waiting.empty()) {
                --shared->working;
                break;
            }
            wanted = shared->waiting.front();
            shared->waiting.pop_front();
        }

        if (!wanted.handBack
            && (m_cache == nullptr
                || m_cache->has(wanted.path, wanted.fileSize, wanted.changed, wanted.realEdge)))
            continue;

        bool noRoomYet = false;
        const QImage thumbnail = make(m_cache, wanted, &m_budget, &noRoomYet);
        if (noRoomYet && !shared->stopping.load()) {
            // Not refused: there was no room beside the others yet. It goes
            // to the back and is tried again (14.3.2).
            {
                std::lock_guard<std::mutex> hold(shared->lock);
                shared->waiting.push_back(wanted);
            }
            // **Never while holding the queue**: the window asks it for
            // what to make next as the person scrolls (OR-5).
            QThread::msleep(kWaitForRoomMilliseconds);
            continue;
        }

        if (++sinceTheUsesWereWritten >= kUsesBetweenWrites && m_cache != nullptr) {
            m_cache->writeTheUses();
            sinceTheUsesWereWritten = 0;
        }

        if (shared->stopping.load() || !wanted.handBack)
            continue;

        QMetaObject::invokeMethod(
            this,
            [self, wanted, thumbnail] {
                if (self.isNull())
                    return;
                if (thumbnail.isNull())
                    emit self->couldNotBeMade(wanted.path, wanted.realEdge);
                else
                    emit self->made(wanted.path, wanted.realEdge, thumbnail);
            },
            Qt::QueuedConnection);
    }
}

QImage ThumbnailMaker::make(ThumbnailCache *cache,
                            const ThumbnailWanted &wanted,
                            DecodeBudget *budget,
                            bool *noRoomYet)
{
    if (noRoomYet != nullptr)
        *noRoomYet = false;
    if (wanted.realEdge <= 0)
        return {};

    if (cache != nullptr) {
        const QImage kept = cache->read(wanted.path, wanted.fileSize, wanted.changed, wanted.realEdge);
        if (!kept.isNull())
            return kept;
    }

    // **Only plain files are read** (14.9): reading anything else can hold a
    // thread until the machine is restarted.
    const QFileInfo info(wanted.path);
    if (!info.isFile())
        return {};

    QImageReader reader(wanted.path);
    reader.setAutoTransform(true); // the right way up, as the picture itself is shown (4.7)

    // A reader that cannot say how large the picture is has it refused
    // before anything is made for it (14.3.1.2).
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty())
        return {};

    const QSize fits = size.scaled(wanted.realEdge, wanted.realEdge, Qt::KeepAspectRatio);
    const bool aJpeg = reader.format() == "jpeg" || reader.format() == "jpg";

    // **A JPEG is asked for already scaled down** (9.8), which is several
    // times faster and never holds the whole picture. The size is that of
    // the stored picture, before any turning, and the square it fits in is
    // the same either way round.
    quint64 wouldTake = 0;
    if (aJpeg && fits.width() < size.width()) {
        reader.setScaledSize(fits.expandedTo(QSize(1, 1)));
        wouldTake = roomForPicture(fits.width(), fits.height(), 32);
    } else {
        // Every other format is decoded whole, **within the limits of
        // chapter 14**, and reduced at once.
        const int bits = bitsOf(reader.imageFormat());
        if (!pictureIsSmallEnough(size.width(), size.height(), bits, availableMemoryBytes()))
            return {};
        wouldTake = roomForPicture(size.width(), size.height(), bits);
    }

    if (budget != nullptr && !budget->takeIfItFits(wouldTake)) {
        if (noRoomYet != nullptr)
            *noRoomYet = true;
        return {};
    }
    QImage whole = reader.read();
    if (budget != nullptr)
        budget->giveBack(wouldTake);
    if (whole.isNull())
        return {};

    QImage thumbnail = (whole.width() > wanted.realEdge || whole.height() > wanted.realEdge)
                           ? whole.scaled(wanted.realEdge, wanted.realEdge, Qt::KeepAspectRatio,
                                          Qt::SmoothTransformation)
                           : whole;
    whole = QImage();
    thumbnail = thumbnail.hasAlphaChannel() ? thumbnail.convertToFormat(QImage::Format_ARGB32_Premultiplied)
                                            : thumbnail.convertToFormat(QImage::Format_RGB32);

    if (cache != nullptr)
        cache->write(wanted.path, wanted.fileSize, wanted.changed, wanted.realEdge, thumbnail);
    return thumbnail;
}
