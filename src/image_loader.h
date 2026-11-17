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
#include "picture_store.h"

#include <QDateTime>
#include <QHash>
#include <QImage>
#include <QList>
#include <QObject>
#include <QString>
#include <QThread>

#include <atomic>

// --- Version ------------------------------------------------------------
// image_loader.h 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: A failed read carries the system's own reason
// v1.0.3: The picture just left is kept, and the one on screen is not counted (8.6.1)
// v1.0.2: Reads the pictures around the one being shown, and holds them (8.6)
// v1.0.1: A folder is told apart from anything else that is not a plain file
// v1.0.0: Initial release

// Why a picture is not on the screen. The previous picture stays where it
// is, and the reason is said once (5.4, 14.2, 14.3).
enum class LoadFailure
{
    NotThere,
    IsAFolder,
    NotAPlainFile,
    CouldNotBeRead,
    TooLargeForThisMachine
};

Q_DECLARE_METATYPE(LoadFailure)

// A picture the window wants: where it is, what the folder listing said
// about it, and how far it stands from the one being shown. Nought is the
// one being shown.
struct PictureWanted
{
    QString path;
    qint64 fileSize = 0;
    QDateTime changed;
    int distance = 0;
};

// The one that does the reading, on a thread of its own. Everything that
// touches the disk happens here: whether the path is there, whether it is a
// plain file, how large the picture says it is, and the decoding itself.
class ImageWorker : public QObject
{
    Q_OBJECT

public:
    ImageWorker(const std::atomic<quint64> *wanted,
                std::atomic<int> *decodesStarted,
                DecodeBudget *budget,
                bool readingAhead);

public slots:
    void load(const QString &path, quint64 request);

signals:
    void done(quint64 request,
              const QString &path,
              const QImage &image,
              int failure,
              const QString &reason);

private:
    const std::atomic<quint64> *m_wanted;
    std::atomic<int> *m_decodesStarted;
    DecodeBudget *m_budget;
    bool m_readingAhead;
};

// Reads a picture away from the thread that draws the window (1.4.2, 15.6),
// and reads the two either side of it in the background so that going
// through a folder is instant (8.6, 15.3).
//
// The last thing asked for wins: one that has been passed over is dropped
// before it is decoded where it has not begun, and where it has begun its
// answer is given to nobody (7.7.2).
class ImageLoader : public QObject
{
    Q_OBJECT

public:
    explicit ImageLoader(QObject *parent = nullptr);
    ~ImageLoader() override;

    // The picture the person asked for. It comes from what is already held
    // if it is there, and then the answer is immediate (15.3).
    void show(const PictureWanted &picture);

    // The ones around it. Anything already held is not read again, and a
    // reading the person has moved away from is dropped (8.6).
    void readAhead(const QList<PictureWanted> &around);

    // Nothing is held any more.
    void forgetWhatIsHeld();

    // For the tests: how many pictures were really decoded, and what is held.
    int decodesStarted() const;
    const PictureStore &held() const;
    quint64 bytesHeld() const;

signals:
    void loaded(const QString &path, const QImage &image);
    // The reason is the system's own words for why it could not be read —
    // "Permission denied" and the like — or nothing where there are none. It
    // is said after the program's own sentence (14.4), so the sentence is
    // translated once however many reasons there turn out to be.
    void failed(const QString &path, LoadFailure failure, const QString &reason);

    void askForShown(const QString &path, quint64 request);
    void askForAhead(const QString &path, quint64 generation);

private:
    void onShownDone(quint64 request,
                     const QString &path,
                     const QImage &image,
                     int failure,
                     const QString &reason);
    void onAheadDone(quint64 generation,
                     const QString &path,
                     const QImage &image,
                     int failure,
                     const QString &reason);

    QThread m_shownThread;
    QThread m_aheadThread;
    ImageWorker *m_shownWorker = nullptr;
    ImageWorker *m_aheadWorker = nullptr;

    DecodeBudget m_budget;
    PictureStore m_store;

    quint64 m_nextRequest = 0;
    std::atomic<quint64> m_wantedShown = 0;
    std::atomic<quint64> m_wantedAhead = 0;
    std::atomic<int> m_decodesStarted = 0;

    PictureWanted m_shown;
    QImage m_shownImage;
    PictureWanted m_wasShown;
    QImage m_wasShownImage;
    QHash<QString, PictureWanted> m_aheadAsked;
};
