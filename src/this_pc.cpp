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

#include "this_pc.h"

#include <QCoreApplication>

// --- Version ------------------------------------------------------------
// this_pc.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

bool ThisPc::isEmpty() const
{
    // It holds one word, so Qt must always ask it.
    return false;
}

QString ThisPc::translate(const char *context,
                          const char *sourceText,
                          const char *disambiguation,
                          int n) const
{
    Q_UNUSED(disambiguation)
    Q_UNUSED(n)

    // Qt's file model asks for its own word for the whole machine, and
    // which word it asks for differs between systems, so both are answered.
    // The answer is this program's own word, looked up like every other
    // word it shows (16.7).
    const QByteArray asking(context);
    const QByteArray word(sourceText);
    if (asking == "QFileSystemModel" && (word == "Computer" || word == "My Computer"))
        return QCoreApplication::translate("FilePickers", "This PC");
    return QString();
}
