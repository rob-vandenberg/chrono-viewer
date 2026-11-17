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

#include "image_limits.h"

#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QPixelFormat>

// --- Version ------------------------------------------------------------
// image_loader.cpp 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: A failed read carries the system's own reason
// v1.0.3: The picture just left is kept, and the one on screen is not counted (8.6.1)
// v1.0.2: Reads the pictures around the one being shown, and holds them (8.6)
// v1.0.1: A folder is told apart from anything else that is not a plain file
// v1.0.0: Initial release

namespace {

int bitsForFormat(QImage::Format format)
{
    if (format == QImage::Format_Invalid)
        return 32;
    return QImage::toPixelFormat(format).bitsPerPixel();
}

// Reading ahead stops altogether while the machine is short of memory
// (8.6.2). "Short" is: what the picture would take is more than a quarter of
// what is free. The picture the person asked for is held to the half of
// 14.3.1.1 and not to this: this is only about what nobody has asked for
// yet, and it gives way long before the machine begins to swap.
bool enoughRoomToReadAhead(quint64 wouldTake)
{
    const quint64 free = availableMemoryBytes();
    if (free == 0)
        return true; // this machine does not say; the other limits still hold
    return wouldTake * 4 <= free;
}

} // namespace

ImageWorker::ImageWorker(const std::atomic<quint64> *wanted,
                         std::atomic<int> *decodesStarted,
                         DecodeBudget *budget,
                         bool readingAhead)
    : m_wanted(wanted)
    , m_decodesStarted(decodesStarted)
    , m_budget(budget)
    , m_readingAhead(readingAhead)
{
}

namespace {

// Why the picture could not be read, in the system's own words, or nothing
// where there are none. The file itself is asked first, because that is what
// says "Permission denied"; the picture reader's own words are used when the
// file opens perfectly well and it is the picture inside that is the trouble.
//
// This runs on the worker and only on the failing path, so it costs nothing
// that anybody waits for (1.4.2).
QString whyItCouldNotBeRead(const QString &path, const QImageReader &reader)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return file.errorString();
    return reader.errorString();
}

} // namespace

void ImageWorker::load(const QString &path, quint64 request)
{
    const auto stillWanted = [this, request] { return m_wanted->load() == request; };
    const auto answer = [this, request, &path](LoadFailure failure,
                                              const QString &reason = QString()) {
        emit done(request, path, QImage(), static_cast<int>(failure), reason);
    };

    // Somebody who has already asked for another picture is not waiting for
    // this one, so nothing is read for it at all (7.7.2).
    if (!stillWanted())
        return;

    const QFileInfo info(path);
    if (!info.exists()) {
        answer(LoadFailure::NotThere);
        return;
    }
    // A folder is told apart from the rest, because it is the one a person
    // really hits and it deserves words of its own.
    if (info.isDir()) {
        answer(LoadFailure::IsAFolder);
        return;
    }
    // Everything else that is not a plain file is left alone, because
    // reading one can hold a thread until the machine is restarted
    // (4.1.2, 14.9).
    if (!info.isFile()) {
        answer(LoadFailure::NotAPlainFile);
        return;
    }

    QImageReader reader(path);
    reader.setAutoTransform(true); // shown the right way up (4.7)

    // A reader that cannot say how large the picture is before decoding has
    // its picture refused (14.3.1.2). That is the gate.
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty()) {
        answer(LoadFailure::CouldNotBeRead, whyItCouldNotBeRead(path, reader));
        return;
    }

    const int bits = bitsForFormat(reader.imageFormat());
    if (!pictureIsSmallEnough(size.width(), size.height(), bits, availableMemoryBytes())) {
        answer(LoadFailure::TooLargeForThisMachine);
        return;
    }

    const quint64 wouldTake = roomForPicture(size.width(), size.height(), bits);

    // Reading ahead gives way to everything else: it never takes the room
    // that showing the picture asked for needs (8.6.2, 14.3.2.3). The
    // picture the person is looking at takes what it needs without asking.
    if (m_readingAhead) {
        // One larger than the whole store could never be kept, so decoding
        // it would be work thrown away on every step (8.6).
        if (wouldTake > PictureStore::kMostItMayHold)
            return;
        if (!enoughRoomToReadAhead(wouldTake))
            return;
        if (!m_budget->takeIfItFits(wouldTake))
            return;
    } else {
        m_budget->takeWhateverIsNeeded(wouldTake);
    }

    // The last look before the expensive part: by now the person may have
    // asked for another picture.
    if (!stillWanted()) {
        m_budget->giveBack(wouldTake);
        return;
    }

    m_decodesStarted->fetch_add(1);
    const QImage image = reader.read();
    m_budget->giveBack(wouldTake);

    if (image.isNull()) {
        answer(LoadFailure::CouldNotBeRead, whyItCouldNotBeRead(path, reader));
        return;
    }

    emit done(request, path, image, -1, QString());
}

ImageLoader::ImageLoader(QObject *parent)
    : QObject(parent)
    , m_shownWorker(new ImageWorker(&m_wantedShown, &m_decodesStarted, &m_budget, false))
    , m_aheadWorker(new ImageWorker(&m_wantedAhead, &m_decodesStarted, &m_budget, true))
{
    m_shownWorker->moveToThread(&m_shownThread);
    connect(&m_shownThread, &QThread::finished, m_shownWorker, &QObject::deleteLater);
    connect(this, &ImageLoader::askForShown, m_shownWorker, &ImageWorker::load);
    connect(m_shownWorker, &ImageWorker::done, this, &ImageLoader::onShownDone);
    m_shownThread.start();

    m_aheadWorker->moveToThread(&m_aheadThread);
    connect(&m_aheadThread, &QThread::finished, m_aheadWorker, &QObject::deleteLater);
    connect(this, &ImageLoader::askForAhead, m_aheadWorker, &ImageWorker::load);
    connect(m_aheadWorker, &ImageWorker::done, this, &ImageLoader::onAheadDone);
    m_aheadThread.start();
}

ImageLoader::~ImageLoader()
{
    // Nothing is wanted any more, so a decode that has not begun never
    // begins and the threads end as soon as the ones in hand are finished.
    m_wantedShown.store(0);
    m_wantedAhead.store(0);
    m_aheadThread.quit();
    m_aheadThread.wait();
    m_shownThread.quit();
    m_shownThread.wait();
}

int ImageLoader::decodesStarted() const
{
    return m_decodesStarted.load();
}

const PictureStore &ImageLoader::held() const
{
    return m_store;
}

quint64 ImageLoader::bytesHeld() const
{
    return m_store.bytesHeld();
}

void ImageLoader::forgetWhatIsHeld()
{
    m_store.forgetEverything();
    m_wasShown = PictureWanted();
    m_wasShownImage = QImage();
}

void ImageLoader::show(const PictureWanted &picture)
{
    // The picture being left is remembered, so that stepping straight back
    // to it is instant rather than a second reading of the same file
    // (8.6, 15.3).
    if (m_shown.path != picture.path && !m_shownImage.isNull()) {
        m_wasShown = m_shown;
        m_wasShownImage = m_shownImage;
    }

    m_shown = picture;
    m_shownImage = QImage();

    // Moving to a picture that was read ahead shows it at once (15.3).
    const QImage already = m_store.take(picture.path, picture.fileSize, picture.changed);
    if (!already.isNull()) {
        // Nothing is being waited for any more, so an answer still on its
        // way is given to nobody (7.7.2).
        m_wantedShown.store(++m_nextRequest);
        m_shownImage = already;
        emit loaded(picture.path, already);
        return;
    }

    const quint64 request = ++m_nextRequest;
    m_wantedShown.store(request);
    emit askForShown(picture.path, request);
}

void ImageLoader::readAhead(const QList<PictureWanted> &around)
{
    // Whatever was being read ahead for the place the person has left is
    // dropped where it stands (8.6).
    const quint64 generation = ++m_nextRequest;
    m_wantedAhead.store(generation);
    m_aheadAsked.clear();

    QHash<QString, int> distances;
    for (const PictureWanted &picture : around)
        distances.insert(picture.path, picture.distance);
    m_store.setDistances(distances);

    // What the store holds is the pictures kept against a later need, not
    // the one on the screen, which the window holds itself and which is
    // always kept however large it is (8.6.1).
    m_store.forget(m_shown.path);

    // The picture just left is one of the ones around, so it goes into the
    // store rather than being read a second time.
    if (!m_wasShownImage.isNull()) {
        for (const PictureWanted &picture : around) {
            if (picture.path != m_wasShown.path)
                continue;
            if (!m_store.holds(picture.path, picture.fileSize, picture.changed)) {
                m_store.keep(picture.path,
                             picture.fileSize,
                             picture.changed,
                             m_wasShownImage,
                             picture.distance);
            }
            break;
        }
        m_wasShownImage = QImage();
        m_wasShown = PictureWanted();
    }

    for (const PictureWanted &picture : around) {
        if (picture.path.isEmpty() || picture.path == m_shown.path)
            continue;
        if (m_store.holds(picture.path, picture.fileSize, picture.changed))
            continue;
        // One too large to ever be held is not asked for again (8.6).
        if (m_store.tooLargeToEverKeep(picture.path))
            continue;
        m_aheadAsked.insert(picture.path, picture);
        emit askForAhead(picture.path, generation);
    }
}

void ImageLoader::onShownDone(quint64 request,
                              const QString &path,
                              const QImage &image,
                              int failure,
                              const QString &reason)
{
    // An answer nobody is waiting for any more is given to nobody (7.7.2).
    if (request != m_wantedShown.load())
        return;

    if (failure >= 0) {
        emit failed(path, static_cast<LoadFailure>(failure), reason);
        return;
    }
    m_shownImage = image;
    emit loaded(path, image);
}

void ImageLoader::onAheadDone(quint64 generation,
                              const QString &path,
                              const QImage &image,
                              int failure,
                              const QString &reason)
{
    Q_UNUSED(reason) // nobody asked for this picture, so nothing is said
    if (generation != m_wantedAhead.load())
        return;

    // A picture read ahead that cannot be read says nothing at all: nobody
    // asked for it. It is simply not held, and the person hears about it if
    // and when they ask for it.
    if (failure >= 0)
        return;

    const auto asked = m_aheadAsked.constFind(path);
    if (asked == m_aheadAsked.constEnd())
        return;

    m_store.keep(path, asked->fileSize, asked->changed, image, asked->distance);
}
