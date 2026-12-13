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

#include <QWidget>

class QLabel;
class QVBoxLayout;

// --- Version ------------------------------------------------------------
// settings_page.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Initial release: the groups of a page, copied from Chrono IP Scanner 1.5.152's settings_section

// A page of the Settings window: a column of groups, each a heading with a
// frame under it (application-requirements.md, section 4).
class SettingsPage : public QWidget
{
public:
    explicit SettingsPage(QWidget *parent = nullptr);

    // Starts a group: its heading, in the language in use and again after
    // every change of it (the words are marked with QT_TRANSLATE_NOOP under
    // "SettingsWindow"), and a frame that holds the rows added after it.
    QLabel *addHeading(const char *words);

    // Where the rows of the last group go.
    QVBoxLayout *rows() const { return m_rows; }

private:
    QVBoxLayout *m_page;
    QVBoxLayout *m_rows;
    int m_groups = 0;
};

namespace settings_spacing {
// The gaps of a page, at 100% (application-requirements.md, section 4 item 3).
inline constexpr int kInsideFrame = 12;     // C
inline constexpr int kBetweenControls = 6;  // D and E
inline constexpr int kHeadingToFrame = 6;   // A
inline constexpr int kBetweenGroups = 18;   // B
inline constexpr int kSliderToPercentage = 12; // F
} // namespace settings_spacing
