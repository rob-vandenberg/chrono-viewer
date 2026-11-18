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
// languages.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: US English is the program's own, UK English a translation; a language switches at once
// v1.0.1: The languages are inside the program, with Qt's own words beside each
// v1.0.0: Initial release

// **The language the program speaks**, chosen on the General page (13.3), by
// the owner's word of 17 November 2026. **US English is the program's own**
// (2.12, 16.7.8): it is written in the source and always there. Every other
// language — UK English among them — is a translation of it; every other
// language is a translation built into the program
// itself, among its resources under /translations, named
// chrono-viewer_<code>.qm, with Qt's own words in that language beside it as
// qtbase_<code>.qm. A different choice takes effect the next time the program
// is chosen: it takes effect at once, in every window that is open.

// The code of the program's own language: US English.
inline constexpr auto kEnglish = "en_US";

// The code a settings file of before 1.1.38 wrote for English, which is read
// as US English.
inline constexpr auto kEnglishOfBefore = "en";

// Every language whose translation file stands in this folder, US English
// always among them, **in the alphabetical order of their names**, so the two
// Englishes stand side by side (13.3). Asked once at start, before any window
// exists (OR-5).
QStringList languagesFoundIn(const QString &folder);

// Where the translations are: inside the program (2.12).
QString whereTheTranslationsAre();

// **Puts a language in use, at once** (13.3): the program's own words and
// Qt's own words in it — the pickers, the standard buttons — take the place
// of the ones in use, and every window says its words again. US English needs
// neither and puts the program back in its own words. False, with the
// language in use left as it was, when the program's own translation is not
// there; Qt's is then not wanted either, so a person never sees a
// half-translated program.
bool switchToTheLanguage(const QString &code);

// A translator that must keep answering before the language's own — the one
// that calls the whole machine "This PC" on Windows — is put back on top of
// them after every switch.
void keepThisTranslatorOnTop(QTranslator *translator);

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
