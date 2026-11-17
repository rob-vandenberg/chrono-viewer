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

#include "display_text.h"

// --- Version ------------------------------------------------------------
// display_text.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

bool movesTheTextAbout(char32_t c)
{
    if (c < 0x20 || c == 0x7F)
        return true;                       // line breaks, tabs, and the rest
    if (c >= 0x80 && c <= 0x9F)
        return true;
    if (c == 0x200E || c == 0x200F)
        return true;                       // left to right, right to left
    if (c >= 0x202A && c <= 0x202E)
        return true;                       // the embedding and override marks
    if (c >= 0x2066 && c <= 0x2069)
        return true;                       // the isolate marks
    if (c == 0x2028 || c == 0x2029)
        return true;                       // the line and paragraph separators
    return false;
}

} // namespace

QString textForDisplay(const QString &fromOutside)
{
    QString kept;
    kept.reserve(fromOutside.size());

    for (const QChar c : fromOutside) {
        if (!movesTheTextAbout(c.unicode()))
            kept.append(c);
    }

    if (kept.size() > kLongestShownText) {
        kept.truncate(kLongestShownText - 1);
        kept.append(QChar(0x2026));
    }
    return kept;
}
