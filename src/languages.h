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

class QTranslator;

// --- Version ------------------------------------------------------------
// languages.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The languages are inside the program, with Qt's own words beside each
// v1.0.0: Initial release

// **The language the program speaks**, chosen on the General page (13.3), by
// the owner's word of 17 November 2026. English is the program's own and is
// always there; every other language is a translation built into the program
// itself, among its resources under /translations, named
// chrono-viewer_<code>.qm, with Qt's own words in that language beside it as
// qtbase_<code>.qm. A different choice takes effect the next time the program
// starts.

// The code of the program's own language.
inline constexpr auto kEnglish = "en";

// Every language whose translation file stands in this folder, English
// first and always, then the others by their code. Reads the folder, so it
// is asked once at start, before any window exists (OR-5).
QStringList languagesFoundIn(const QString &folder);

// Where the translations are: inside the program (2.12).
QString whereTheTranslationsAre();

// **Puts a language in use**: the program's own words into `ours` and Qt's
// own words — the pickers, the standard buttons — into `qts`, both installed.
// English needs neither and is never looked for. False, with nothing
// installed, when the program's own translation is not there; Qt's is then
// not wanted either, so a person never sees a half-translated program.
bool putTheLanguageInUse(const QString &code, QTranslator &ours, QTranslator &qts);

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
