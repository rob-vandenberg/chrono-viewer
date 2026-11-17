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

#include <QTranslator>

// --- Version ------------------------------------------------------------
// this_pc.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **The entry for the whole machine is called "This PC" on Windows**, as
// Windows itself calls it, in the list down the left of every picker and in
// its "Look in" line (6.5.1.1). Qt names that entry itself; this answers
// that one word of Qt's when it asks for its translation, and nothing else,
// so every other word goes on to the translations behind it.
class ThisPc : public QTranslator
{
public:
    bool isEmpty() const override;
    QString translate(const char *context,
                      const char *sourceText,
                      const char *disambiguation = nullptr,
                      int n = -1) const override;
};
