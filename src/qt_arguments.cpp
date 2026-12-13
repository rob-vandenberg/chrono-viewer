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

#include "qt_arguments.h"

// --- Version ------------------------------------------------------------
// qt_arguments.cpp 2.0.77

// --- Version history ----------------------------------------------------
// v2.0.77: Initial release: -nograb for Qt, and the program's own arguments without it (C++ rule L-9)

QtArguments::QtArguments(int argc, char *argv[])
{
    for (int index = 0; index < argc; ++index) {
        m_values.push_back(argv[index]);
#ifndef Q_OS_WIN
        if (index == 0)
            m_values.push_back(m_noGrab.data());
#endif
    }
    m_count = int(m_values.size());
    // Qt reads up to the count, and some platforms expect the end marked too.
    m_values.push_back(nullptr);
}

QStringList theProgramsOwnArguments(const QStringList &fromQt)
{
    QStringList own = fromQt.mid(1);
#ifndef Q_OS_WIN
    if (!own.isEmpty() && own.first() == QLatin1String("-nograb"))
        own.removeFirst();
#endif
    return own;
}
