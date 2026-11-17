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
// remembered_window.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class QWidget;
class Settings;

// **Every window of this program comes back where it was left**, and at the
// size it was left, not only the picture window of 6.6. A window names
// itself here with a short name of its own, and that name is what its
// location and size are kept under.
//
// The tick box of 13.3 is about the picture window alone: these windows
// remember whatever it says, because a person who turns that off is
// thinking of the window the pictures are in.
namespace RememberedWindow {

// The names, in one place, so that no two windows can quietly share one.
inline constexpr char kTheSettings[] = "settings";
inline constexpr char kTheAboutBox[] = "about";
inline constexpr char kThePicturePicker[] = "open_picture";
inline constexpr char kTheFolderPicker[] = "open_folder";
inline constexpr char kThePlayerPicker[] = "choose_a_player";

// Puts the window back where it was. It does nothing at all the first time
// a window is ever opened, so the window keeps the size it worked out for
// itself. A remembered size larger than the monitor in front of the person
// now — a smaller screen than last time, or a larger scale — is held to
// that monitor, and a window that would hang off the edge is pulled inside
// it, so a window can never come back out of reach (6.6.1.1).
void putItBack(QWidget *window, const Settings &settings, const QString &name);

// Remembers where it is now. A window that is maximised or in full screen
// is remembered at the size it had before that, as Qt's own `saveGeometry`
// does of itself.
void rememberIt(const QWidget *window, Settings &settings, const QString &name);

} // namespace RememberedWindow
