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

#include <QString>

// --- Version ------------------------------------------------------------
// display_text.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// The longest a thing written by somebody else is ever shown (14.10).
constexpr int kLongestShownText = 300;

// Words that came from outside are shown as words, never as instructions
// (14.10): characters that would move the text about are dropped, and
// anything longer than 300 characters is cut with an ellipsis. The place
// that shows it is told to treat it as plain text as well.
QString textForDisplay(const QString &fromOutside);
