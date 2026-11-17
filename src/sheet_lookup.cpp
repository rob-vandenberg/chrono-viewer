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

#include "sheet_lookup.h"

#include <QImageIOHandler>
#include <QImageReader>
#include <QTimer>

#include <cmath>

// --- Version ------------------------------------------------------------
// sheet_lookup.cpp 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: The block is read as the picture opens as well as on a double-click
// v1.0.2: The video, not the film
// v1.0.1: A turned side reflects the middle of the pixel the click was in
// v1.0.0: Initial release

namespace {

// How long the one thread is given to stop when the program closes. A
// thread stuck on a drive that is not answering is let go instead of the
// program being held open.
constexpr int kTheThreadIsGivenMillisecondsToStop = 500;

// How long the reading of a block is given before it is answered as what a
// read that does not come back is: no block (12.6.3). The whole
// double-click is meant to be done in 200 milliseconds (15.7), so this is
// generous five times over and only a drive that is not answering reaches
// it.
constexpr int kTheReadingIsGivenMilliseconds = 1000;

} // namespace

QPointF theSamePointInTheStoredPicture(const QPointF &inTheShownPicture,
                                       const QSize &storedSize,
                                       int transformation)
{
    const qreal x = inTheShownPicture.x();
    const qreal y = inTheShownPicture.y();
    const qreal across = storedSize.width();
    const qreal down = storedSize.height();

    // **A click is a place inside a pixel, not a place between two.** Where
    // a side is turned round, the pixel it was in is turned round with it,
    // so what is reflected is the middle of that pixel: reflecting the
    // click as it stands would put a click that landed exactly on a pixel's
    // own edge one pixel out, and a click on the picture's first row or
    // column one pixel outside the picture altogether.
    //
    // A side that is not turned round keeps the click exactly as it came,
    // so a picture the right way up is untouched by any of this.
    const qreal middleAcross = std::floor(x) + 0.5;
    const qreal middleDown = std::floor(y) + 0.5;

    // The forward way is: the file's pixels are mirrored or flipped first and
    // then turned a quarter clockwise, which is what the orientation of 4.7
    // means. These are those eight ways read backwards. A turn of a quarter
    // or three quarters swaps the two sides, so the shown picture's width is
    // the stored height.
    switch (transformation) {
    case QImageIOHandler::TransformationNone:
        return QPointF(x, y);
    case QImageIOHandler::TransformationMirror:
        return QPointF(across - middleAcross, y);
    case QImageIOHandler::TransformationFlip:
        return QPointF(x, down - middleDown);
    case QImageIOHandler::TransformationRotate180:
        return QPointF(across - middleAcross, down - middleDown);
    case QImageIOHandler::TransformationRotate90:
        return QPointF(y, down - middleAcross);
    case QImageIOHandler::TransformationRotate270:
        return QPointF(across - middleDown, x);
    case QImageIOHandler::TransformationMirrorAndRotate90:
        return QPointF(across - middleDown, down - middleAcross);
    case QImageIOHandler::TransformationFlipAndRotate90:
        return QPointF(y, x);
    default:
        break;
    }

    // Something this version of Qt knows and we do not. The picture is
    // shown as it was, so the point is taken as it stands: it is the only
    // answer that cannot be worse than guessing (OR-4).
    return QPointF(x, y);
}

int whichFrameWasClicked(const SheetData &sheet,
                         const QPointF &inTheShownPicture,
                         const QSize &storedSize,
                         int transformation)
{
    if (sheet.isEmpty())
        return -1;

    const QPointF inTheFile =
            theSamePointInTheStoredPicture(inTheShownPicture, storedSize, transformation);

    // A point outside the picture is no hit, and the double-click falls
    // through to the full-screen toggle (12.4.3). The rectangles are inside
    // the picture, so a point outside it is on none of them and the reader
    // answers so by itself; this is here because a picture whose size we
    // never learnt would otherwise be judged on its rectangles alone.
    if (storedSize.isValid()
        && (inTheFile.x() < 0.0 || inTheFile.y() < 0.0 || inTheFile.x() >= storedSize.width()
            || inTheFile.y() >= storedSize.height()))
        return -1;

    // The first rectangle containing the point wins (12.4.2).
    return sheet.frameAt(inTheFile);
}

// --- The worker ---------------------------------------------------------

SheetLookupWorker::SheetLookupWorker(std::shared_ptr<std::atomic<quint64>> wanted)
    : m_wanted(std::move(wanted))
{
}

void SheetLookupWorker::read(const QString &path, quint64 request)
{
    // The person has moved on already, so the file is never opened at all
    // (12.3.1.2).
    if (m_wanted->load() != request)
        return;

    // Only the end of the file is read: the block stands after the
    // picture's own end marker (12.3.3). Any failure of any kind gives an
    // empty answer and says nothing (12.6.3).
    const SheetData data = SheetBlock::read(path);

    // What the reader did for an EXIF orientation, and the size of the
    // picture as the file holds it, so that the point of a double-click can
    // be put into the grid the block's rectangles are written in
    // (12.4.1.1). Asked with the turning switched off, so both answers are
    // about the file and not about what was shown.
    QImageReader reader(path);
    reader.setAutoTransform(false);
    const int transformation = int(reader.transformation());
    const QSize storedSize = reader.size();

    emit answered(request, path, data, transformation, storedSize);
}

// --- The one the window talks to ----------------------------------------

SheetLookup::SheetLookup(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<SheetFrame>();
    qRegisterMetaType<SheetData>();

    m_thread = new QThread;
    m_worker = new SheetLookupWorker(m_wanted);
    m_worker->moveToThread(m_thread);

    connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &SheetLookup::askTheWorker, m_worker, &SheetLookupWorker::read);
    connect(m_worker, &SheetLookupWorker::answered, this, &SheetLookup::onWorkerAnswered);

    m_givingUp = new QTimer(this);
    m_givingUp->setObjectName(QStringLiteral("givingUpOnTheSheet"));
    m_givingUp->setSingleShot(true);
    m_givingUp->setInterval(kTheReadingIsGivenMilliseconds);
    connect(m_givingUp, &QTimer::timeout, this, [this] {
        const quint64 given = m_waitingFor;
        if (given == 0)
            return;

        // **One atomic step**, as the video's give-up is: if the worker has
        // just answered, it has won and this says nothing.
        quint64 claiming = given;
        if (!m_wanted->compare_exchange_strong(claiming, 0))
            return;

        m_waitingFor = 0;
        m_theThreadIsSuspect = true;

        // A read that does not come back is a read that failed, and any
        // failure of any kind means "no block" (12.6.3). Nothing is said;
        // the double-click becomes the toggle of 12.2.2.
        emit answered(given, m_waitingForThePicture, SheetData(), 0, QSize());
    });

    m_thread->start();
}

SheetLookup::~SheetLookup()
{
    *m_wanted = 0;
    m_thread->quit();

    // **A program must always close.** The worker may be inside a read of a
    // file on a drive that is not answering, and no flag of ours can
    // interrupt an operating system that is not coming back: waiting for it
    // would hold the window open for ever. So it is given a moment, and a
    // thread that does not come back in that moment is let go, worker and
    // all. It touches nothing of ours and the program is on its way out.
    if (!m_thread->wait(kTheThreadIsGivenMillisecondsToStop)) {
        m_thread->disconnect();
        m_worker->disconnect();
        m_thread = nullptr;
        m_worker = nullptr;
        return;
    }

    delete m_thread;
    m_thread = nullptr;
    m_worker = nullptr;
}

bool SheetLookup::oneIsStillBeingAnswered() const
{
    return m_waitingFor != 0;
}

int SheetLookup::howManyTimesAFileWasRead() const
{
    return m_reads;
}

void SheetLookup::ask(const QString &path,
                      qint64 fileSize,
                      const QDateTime &changed,
                      quint64 request)
{
    // A second double-click while the first is still being answered is
    // ignored (12.3.1.1).
    if (oneIsStillBeingAnswered())
        return;

    // The thread is stuck on a drive that did not answer in a second and
    // may never answer. The picture carries no block as far as this program
    // can tell, which is said at once rather than queued behind that thread
    // (12.6.3).
    if (m_theThreadIsSuspect) {
        emit answered(request, path, SheetData(), 0, QSize());
        return;
    }

    // The answer is kept for one picture, by its path together with what
    // the file was: a file that changed is read again (12.3.2).
    if (m_thereIsAKeptAnswer && m_keptFor == path && m_keptSize == fileSize
        && m_keptChanged == changed) {
        emit answered(request, path, m_kept, m_keptTransformation, m_keptStoredSize);
        return;
    }

    // What the file was when it was asked about, so that the answer can be
    // kept by it (12.3.2).
    m_keptFor = path;
    m_keptSize = fileSize;
    m_keptChanged = changed;
    m_thereIsAKeptAnswer = false;

    *m_wanted = request;
    m_waitingFor = request;
    m_waitingForThePicture = path;
    m_givingUp->start();
    emit askTheWorker(path, request);
}

void SheetLookup::forgetWhatIsKept()
{
    m_thereIsAKeptAnswer = false;
    m_keptFor.clear();
    m_kept = SheetData();
}

void SheetLookup::onWorkerAnswered(quint64 request,
                                   const QString &path,
                                   const SheetData &data,
                                   int transformation,
                                   const QSize &storedSize)
{
    // The thread came back, so it is not suspect any more.
    m_theThreadIsSuspect = false;

    // **One atomic step**, as the give-up is: a read that was given up on
    // has already been answered as "no block", and this answer belongs to
    // nobody. The kept answer is not written from it either, since the
    // person has been told something else about that picture.
    quint64 claiming = request;
    if (!m_wanted->compare_exchange_strong(claiming, 0))
        return;

    m_waitingFor = 0;
    m_givingUp->stop();
    ++m_reads;

    m_kept = data;
    m_keptTransformation = transformation;
    m_keptStoredSize = storedSize;
    m_thereIsAKeptAnswer = true;

    emit answered(request, path, data, transformation, storedSize);
}
