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

#include <QPalette>
#include <QString>

// --- Version ------------------------------------------------------------
// theme.h 1.2.73

// --- Version history ----------------------------------------------------
// v1.2.73: The icon set follows the theme too
// v1.0.0: Initial release

class QApplication;

// The person chooses the theme, and the program never chooses for them
// (6.7). Three choices, and no more.
enum class Theme
{
    Light,          // always light, whatever the machine is set to (6.7.1)
    Dark,           // always dark, whatever the machine is set to (6.7.2)
    FollowTheSystem // what the machine says it is set to, and it changes with it (6.7.3)
};

// The words these are kept under in the settings. A machine reads them, so
// they are deliberately not translatable (16.7.4).
QString nameOfTheme(Theme theme);
Theme themeFromName(const QString &name, Theme fallback = Theme::FollowTheSystem);

// Which of the two looks a choice comes to, now. With Follow the system this
// asks the machine; a machine that does not say which it is set to means
// light, and that is not a fault (6.7.3).
bool theLookIsDark(Theme chosen);

// The two palettes, built for light and for dark from Qt's own (6.7.7).
QPalette theLightPalette();
QPalette theDarkPalette();

// Puts a theme in use, at once, on every window of the program (6.7.5).
//
// Underneath it is **Qt's own style that can be coloured**, not the one the
// system itself draws with: on Windows the system's style ignores colours
// given to it, and on this machine — measured on 15 November 2026 with
// Qt 6.10.2 on X11 — asking Qt to be light or dark does nothing at all. The
// colours are therefore ours, as they are in the owner's other chrono
// programs, and there are no stylesheets of our own to maintain.
//
// **The icons follow the theme too** (6.7.8): with a desktop whose icon set
// has a light and a dark version ("breeze" and "breeze-dark"), the version
// that matches the program's look is put in use, so an icon on a button is
// never near white on a light button, nor near black on a dark one.
void putTheThemeInUse(QApplication *application, Theme chosen);
