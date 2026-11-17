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
#include <QSet>
#include <QString>

// --- Version ------------------------------------------------------------
// picture_store.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A picture too large to ever be held is not read ahead again
// v1.0.0: Initial release

// The next two and the previous two pictures are decoded in the background
// and kept, so that going through a folder is instant (8.6, 15.3). This is
// where they are kept.
//
// The kept pictures are dropped when they are more than two away, and the
// whole store never holds more than 512 MB; above that the furthest is
// dropped first. It counts the pictures kept against a later need, not the
// one on the screen, which the window holds itself and which is always kept
// however large it is (8.6.1).
class PictureStore
{
public:
    // What the whole store may hold (8.6).
    static constexpr quint64 kMostItMayHold = 512ULL * 1024 * 1024;

    // How far from the picture being shown a picture is still kept (8.6).
    static constexpr int kHowFarIsKept = 2;

    // A kept picture belongs to a path together with the file's size and its
    // moment of last change, so a file that changed is read again rather
    // than shown as it was.
    void keep(const QString &path,
              qint64 fileSize,
              const QDateTime &changed,
              const QImage &picture,
              int distance);

    // The picture for this path, or a null picture when it is not kept or
    // the file has changed since.
    QImage take(const QString &path, qint64 fileSize, const QDateTime &changed) const;

    bool holds(const QString &path, qint64 fileSize, const QDateTime &changed) const;

    // Said whenever the person moves: everything further than two away is
    // dropped, and what is left is trimmed to the size the store may hold,
    // furthest first.
    void setDistances(const QHash<QString, int> &distances);

    // A picture larger than the whole store can never be held, so it is
    // worth nothing to read it ahead: it would be decoded on every step and
    // thrown away every time.
    bool tooLargeToEverKeep(const QString &path) const;

    void forget(const QString &path);
    void forgetEverything();

    quint64 bytesHeld() const;
    int countHeld() const;

private:
    struct Kept
    {
        QImage picture;
        qint64 fileSize = 0;
        QDateTime changed;
        quint64 bytes = 0;
        int distance = 0;
    };

    void trim();

    QHash<QString, Kept> m_kept;
    QSet<QString> m_tooLarge;
    quint64 m_bytes = 0;
};
