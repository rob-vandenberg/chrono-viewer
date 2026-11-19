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

#include "folder_order.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QSize>
#include <QString>
#include <QThreadPool>

#include <atomic>
#include <memory>

// --- Version ------------------------------------------------------------
// pixel_sizes.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **The size in pixels of every picture of a folder** (9.0.4), read in the
// background and handed up as it comes, so that the rows of Details fill in
// and the window never waits.
//
// It reads only what the picture's own header says, the right way up (4.7).
// **Nothing at all is read until it is asked**, which happens only while
// the Dimensions column is on (9.0.4). What it found is kept for the rest of
// the run by the path together with the file's size and moment of last
// change, so a folder read before is known at once and a changed file is
// read again.
//
// A size that could not be read is known too, as an empty size: a picture
// whose size could not be read sorts last (9.0.4.2).
class PixelSizes : public QObject
{
    Q_OBJECT

public:
    explicit PixelSizes(QObject *parent = nullptr);
    ~PixelSizes() override;

    // Every picture of this folder; what is not known yet is read. Asking
    // again replaces the list. Where everything is known already nothing is
    // read and nothing is signalled: ask `allAreKnown` first.
    void want(const QList<FolderEntry> &entries);

    // Nothing more is read; what was found stays known.
    void stop();

    // Whether this picture's size is known, and what it is. An empty size
    // that is known means it could not be read.
    bool isKnown(const FolderEntry &entry) const;
    QSize sizeOf(const FolderEntry &entry) const;

    // Whether every one of these is known.
    bool allAreKnown(const QList<FolderEntry> &entries) const;

    // For the tests: how many files were really opened.
    int howManyWereRead() const;

    // What a picture's header says, the right way up, or an empty size.
    static QSize readTheSize(const QString &path);

signals:
    // Some more are known.
    void found();

    // Every picture of the last list asked for is known.
    void allFound();

private:
    static QString theKeyOf(const FolderEntry &entry);
    void take(quint64 generation, const QHash<QString, QSize> &batch, bool theLast);

    QHash<QString, QSize> m_known;
    std::shared_ptr<std::atomic<quint64>> m_generation;
    std::shared_ptr<std::atomic<int>> m_read;
    QThreadPool m_thread;
};
