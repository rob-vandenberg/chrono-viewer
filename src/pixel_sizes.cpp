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

#include "pixel_sizes.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QImageIOHandler>
#include <QImageReader>
#include <QMetaObject>
#include <QPointer>

// --- Version ------------------------------------------------------------
// pixel_sizes.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// Found sizes are handed up in small batches, so that the rows fill in as
// they come without the window being told about every single one.
constexpr int kHandUpEveryMilliseconds = 150;

} // namespace

PixelSizes::PixelSizes(QObject *parent)
    : QObject(parent)
    , m_generation(std::make_shared<std::atomic<quint64>>(0))
    , m_read(std::make_shared<std::atomic<int>>(0))
{
    m_thread.setMaxThreadCount(1);
}

PixelSizes::~PixelSizes()
{
    m_generation->fetch_add(1);
    m_thread.waitForDone();
}

QString PixelSizes::theKeyOf(const FolderEntry &entry)
{
    return entry.path + QLatin1Char('\x1f') + QString::number(entry.size) + QLatin1Char('\x1f')
           + QString::number(entry.changed.isValid() ? entry.changed.toMSecsSinceEpoch() : 0);
}

QSize PixelSizes::readTheSize(const QString &path)
{
    // Only plain files (14.9).
    if (!QFileInfo(path).isFile())
        return {};
    QImageReader reader(path);
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty())
        return {};

    // The right way up, as the picture is shown (4.7): a picture its own
    // header says is turned a quarter has its width and height swapped.
    if (reader.transformation() & QImageIOHandler::TransformationRotate90)
        return size.transposed();
    return size;
}

void PixelSizes::want(const QList<FolderEntry> &entries)
{
    const quint64 generation = m_generation->fetch_add(1) + 1;

    QList<FolderEntry> toRead;
    for (const FolderEntry &entry : entries) {
        if (!m_known.contains(theKeyOf(entry)))
            toRead.append(entry);
    }
    // **Nothing to read, nothing said**: the one asking looks at
    // `allAreKnown` first, and an answer given inside the asking would come
    // back into whoever asked.
    if (toRead.isEmpty())
        return;

    const std::shared_ptr<std::atomic<quint64>> current = m_generation;
    const std::shared_ptr<std::atomic<int>> read = m_read;
    QPointer<PixelSizes> self(this);
    m_thread.start([self, current, read, generation, toRead] {
        QHash<QString, QSize> found;
        QElapsedTimer sinceHandedUp;
        sinceHandedUp.start();
        for (const FolderEntry &entry : toRead) {
            if (current->load() != generation)
                return; // somebody asked for something else, or for nothing
            found.insert(theKeyOf(entry), readTheSize(entry.path));
            read->fetch_add(1);
            if (sinceHandedUp.elapsed() >= kHandUpEveryMilliseconds) {
                QMetaObject::invokeMethod(
                    self.data(), [self, generation, found] {
                        if (self)
                            self->take(generation, found, false);
                    },
                    Qt::QueuedConnection);
                found.clear();
                sinceHandedUp.restart();
            }
        }
        QMetaObject::invokeMethod(
            self.data(), [self, generation, found] {
                if (self)
                    self->take(generation, found, true);
            },
            Qt::QueuedConnection);
    });
}

void PixelSizes::take(quint64 generation, const QHash<QString, QSize> &batch, bool theLast)
{
    // What was found is true whoever asked for it, so it is kept even when
    // the list has changed since.
    for (auto one = batch.constBegin(); one != batch.constEnd(); ++one)
        m_known.insert(one.key(), one.value());
    if (generation != m_generation->load())
        return;
    if (!batch.isEmpty())
        emit found();
    if (theLast)
        emit allFound();
}

void PixelSizes::stop()
{
    m_generation->fetch_add(1);
}

bool PixelSizes::isKnown(const FolderEntry &entry) const
{
    return m_known.contains(theKeyOf(entry));
}

QSize PixelSizes::sizeOf(const FolderEntry &entry) const
{
    return m_known.value(theKeyOf(entry));
}

bool PixelSizes::allAreKnown(const QList<FolderEntry> &entries) const
{
    for (const FolderEntry &entry : entries) {
        if (!m_known.contains(theKeyOf(entry)))
            return false;
    }
    return true;
}

int PixelSizes::howManyWereRead() const
{
    return m_read->load();
}
