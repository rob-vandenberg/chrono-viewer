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

#include <QByteArray>
#include <QStringList>

#include <vector>

// --- Version ------------------------------------------------------------
// qt_arguments.h 2.0.77

// --- Version history ----------------------------------------------------
// v2.0.77: Initial release: -nograb for Qt, and the program's own arguments without it (C++ rule L-9)

// **No dropdown or menu ever takes the keyboard** (C++ rule L-9): on X11 Qt
// grabs the keyboard and mouse of the whole desktop while a dropdown, menu or
// pop-up is open, unless it is given -nograb. These are the arguments Qt is
// given: the program's own, with -nograb right after the program's name. On
// Windows the switch means nothing, and changed arguments would make Qt read
// the file names from the 8-bit form, so there they are passed on unchanged.
class QtArguments
{
public:
    QtArguments(int argc, char *argv[]);

    // For QApplication, which keeps them for as long as it lives.
    int &count() { return m_count; }
    char **values() { return m_values.data(); }

    QtArguments(const QtArguments &) = delete;
    QtArguments &operator=(const QtArguments &) = delete;

private:
    QByteArray m_noGrab{"-nograb"};
    std::vector<char *> m_values;
    int m_count = 0;
};

// The program's own arguments, after its name, as Qt hands them back: the
// -nograb put in above is taken out where Qt left it (it does on Wayland, which
// does not know the switch), so it is never read as a picture.
QStringList theProgramsOwnArguments(const QStringList &fromQt);
