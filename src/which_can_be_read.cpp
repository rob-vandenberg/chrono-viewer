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

#include "which_can_be_read.h"

#include <QImage>
#include <QImageReader>

// --- Version ------------------------------------------------------------
// which_can_be_read.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

QStringList whichCanBeRead(const QStringList &files)
{
    QStringList answers;
    answers.reserve(files.size());
    for (const QString &file : files) {
        QImageReader reader(file);
        const QImage picture = reader.read();
        const bool itWasRead = !picture.isNull();
        answers.append((itWasRead ? QStringLiteral("yes\t") : QStringLiteral("no\t")) + file);
    }
    return answers;
}
