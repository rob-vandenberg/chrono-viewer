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

#include "data_size.h"

#include <QLocale>

// --- Version ------------------------------------------------------------
// data_size.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Initial release: a size in units of 1024, written KB, MB, GB and TB

QString sizeInWords(qint64 bytes)
{
    // Qt's traditional format counts in 1024s and writes the thousand as
    // "kB"; the requirements write it "KB". A point, whatever the machine
    // would use (16.7).
    QString words = QLocale::c().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
    if (words.endsWith(QLatin1String(" kB")))
        words.replace(words.size() - 2, 1, QLatin1Char('K'));
    return words;
}
