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

class QComboBox;
class QListWidget;
class QObject;

// --- Version ------------------------------------------------------------
// said_again.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **A language chosen takes effect at once** (13.3): every text a person can
// see is said again in it, in every window that is open, the moment it is
// chosen. A text that stands for long — a menu entry, a button, a label, a
// window's title — is therefore set through here, which remembers the
// English it was written in and the class it was written in, so that it can
// be asked for again in whatever language is in use. A message that comes
// and goes is simply said the next time in the new language.
//
// The source is given marked with QT_TR_NOOP where it is written, so that the
// words are gathered for the translator like any other (16.7).
namespace SaidAgain {

enum class Where {
    Text,        // a label's or a button's text, a menu's or a group's title
    ToolTip,
    WindowTitle,
};

// Says the words now, in the language in use, and remembers them.
void say(QObject *object, const char *context, const char *source, Where where = Where::Text);

// The same for one line of a dropdown or of a list.
void sayItem(QComboBox *box, int index, const char *context, const char *source);
void sayItem(QListWidget *list, int row, const char *context, const char *source);

// Says again everything remembered in this object and every object under it.
void sayEverythingAgain(QObject *top);

} // namespace SaidAgain
