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

#include <QLocale>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// languages.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **The language the program speaks**, chosen on the General page (13.3), by
// the owner's word of 17 November 2026. English is the program's own and is
// always there; every other language is a translation file that ships beside
// the program, in its translations folder, named chrono-viewer_<code>.qm. A
// different choice takes effect the next time the program starts.

// The code of the program's own language.
inline constexpr auto kEnglish = "en";

// Every language whose translation file stands in this folder, English
// first and always, then the others by their code. Reads the folder, so it
// is asked once at start, before any window exists (OR-5).
QStringList languagesFoundIn(const QString &folder);

// The folder the translation files ship in: beside the program.
QString whereTheTranslationsAre();

// What was found at start, kept for the settings window, which never reads
// the disk itself. Until something is kept, English alone.
void keepTheLanguagesThatShip(const QStringList &codes);
QStringList theLanguagesThatShip();

// The language a person starts with: **the system's own when we ship it**,
// and English otherwise.
QString theLanguageToBeginWith(const QStringList &shipped, const QLocale &system);

// The language this run speaks, kept at start, so the page can say when a
// choice will only take effect at the next start.
void keepTheLanguageInUse(const QString &code);
QString theLanguageInUse();

// A language's name in that language itself ("English", "Nederlands"), the
// way every program lists them, so a person finds their own language
// whichever one the program is speaking.
QString theNameOfTheLanguage(const QString &code);
