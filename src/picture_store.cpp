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

#include "picture_store.h"

#include <QList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// picture_store.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A picture too large to ever be held is remembered as such
// v1.0.0: Initial release

namespace {

quint64 bytesOf(const QImage &picture)
{
    return picture.isNull() ? 0 : quint64(picture.sizeInBytes());
}

} // namespace

void PictureStore::keep(const QString &path,
                        qint64 fileSize,
                        const QDateTime &changed,
                        const QImage &picture,
                        int distance)
{
    if (path.isEmpty() || picture.isNull())
        return;
    if (qAbs(distance) > kHowFarIsKept)
        return; // it is already further away than anything worth keeping

    forget(path);

    Kept kept;
    kept.picture = picture;
    kept.fileSize = fileSize;
    kept.changed = changed;
    kept.bytes = bytesOf(picture);
    kept.distance = distance;

    // One picture larger than the whole store is not kept at all: keeping it
    // would throw away everything else for nothing. It is remembered as such
    // so that nothing reads it ahead a second time.
    if (kept.bytes > kMostItMayHold) {
        m_tooLarge.insert(path);
        return;
    }

    m_bytes += kept.bytes;
    m_kept.insert(path, kept);
    trim();
}

bool PictureStore::holds(const QString &path, qint64 fileSize, const QDateTime &changed) const
{
    const auto found = m_kept.constFind(path);
    if (found == m_kept.constEnd())
        return false;
    return found->fileSize == fileSize && found->changed == changed;
}

QImage PictureStore::take(const QString &path, qint64 fileSize, const QDateTime &changed) const
{
    const auto found = m_kept.constFind(path);
    if (found == m_kept.constEnd())
        return QImage();
    if (found->fileSize != fileSize || found->changed != changed)
        return QImage(); // the file changed, so what is kept is not it any more
    return found->picture;
}

void PictureStore::setDistances(const QHash<QString, int> &distances)
{
    // Anything the person has moved away from is dropped as soon as it is
    // more than two away (8.6).
    for (auto it = m_kept.begin(); it != m_kept.end();) {
        const auto how = distances.constFind(it.key());
        const int distance = how == distances.constEnd() ? kHowFarIsKept + 1 : how.value();
        if (qAbs(distance) > kHowFarIsKept) {
            m_bytes -= it->bytes;
            it = m_kept.erase(it);
            continue;
        }
        it->distance = distance;
        ++it;
    }
    trim();
}

void PictureStore::forget(const QString &path)
{
    const auto found = m_kept.find(path);
    if (found == m_kept.end())
        return;
    m_bytes -= found->bytes;
    m_kept.erase(found);
}

bool PictureStore::tooLargeToEverKeep(const QString &path) const
{
    return m_tooLarge.contains(path);
}

void PictureStore::forgetEverything()
{
    m_kept.clear();
    m_tooLarge.clear();
    m_bytes = 0;
}

quint64 PictureStore::bytesHeld() const
{
    return m_bytes;
}

int PictureStore::countHeld() const
{
    return int(m_kept.size());
}

void PictureStore::trim()
{
    if (m_bytes <= kMostItMayHold)
        return;

    // Above the size it may hold, the furthest is dropped first (8.6).
    QList<QString> byDistance = m_kept.keys();
    std::sort(byDistance.begin(), byDistance.end(), [this](const QString &a, const QString &b) {
        const int far = qAbs(m_kept.value(a).distance);
        const int other = qAbs(m_kept.value(b).distance);
        if (far != other)
            return far > other;
        return a < b; // the same distance: a fixed order, so it never wobbles
    });

    for (const QString &path : byDistance) {
        if (m_bytes <= kMostItMayHold)
            return;
        forget(path);
    }
}
