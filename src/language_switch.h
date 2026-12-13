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

#include <functional>

// --- Version ------------------------------------------------------------
// language_switch.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Copied whole from Chrono IP Scanner 1.5.152 (application-requirements.md 9.3, 10.3)
// v1.3.111: Initial release: the language changes at once (changelist BW)

class QTranslator;
class QWidget;

namespace chrono_viewer {

// Puts this language in use ("nl", "en_US"): the program's texts and Qt's own (buttons, the file and print windows,
// key names). US English, installed by setUpApplication, stays underneath. Every open window is told, and shows its
// texts again in the new language.
void showLanguage(const QString& code);

// Sets texts now, and again whenever the language changes, for as long as the owner lives. The owner is the widget
// the texts belong to, or one that lives as long as they do.
void showTranslated(QWidget* owner, std::function<void()> setTexts);
// Keeps this translator above every language shown, now and after each switch, so it is asked first.
void keepOnTop(QTranslator* translator);

} // namespace chrono_viewer
