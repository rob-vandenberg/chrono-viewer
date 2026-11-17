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
// file_pickers.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class QWidget;
class Settings;

// **The windows that ask for a file or a folder, and they are Qt's own.**
//
// Qt's plain call asks the desktop first, and where the desktop has a
// picker of its own — KDE on Linux, Explorer on Windows — that one appears
// instead. It is then the desktop's window, not ours: it does not remember
// where it was left, we cannot put anything in it, and it is drawn to the
// desktop's own measurements rather than the ones this program uses
// everywhere else.
//
// So these ask Qt not to, and every picker of this program is the same
// window on both systems, in this program's theme and at this program's
// size, remembering where it was left.
namespace FilePickers {

// What the folder picker came back with.
struct FolderChosen
{
    QString folder;                      // empty when the person cancelled
    bool includingSubFolders = false;    // the tick box in the picker
};

// **Open folder**, with the tick box of its own. `startIn` is where it
// opens — the folder of the picture on the screen, or nothing. With
// nothing, it opens at the last folder the person picked, which is what a
// program started from the menu has to go on.
FolderChosen askForAFolder(QWidget *parent, Settings &settings, const QString &startIn);

// **Open picture**, opening in the same place by the same rule.
QString askForAPicture(QWidget *parent, Settings &settings, const QString &startIn);

// **Choose a player**, which opens where the programs of this machine are:
// `/usr/bin` on Linux, which is the nearest thing it has to Program Files,
// and Program Files itself on Windows.
QString askForAProgram(QWidget *parent, Settings &settings);

// Where that is, named here so a test can ask the same question.
QString whereTheProgramsAre();

} // namespace FilePickers
