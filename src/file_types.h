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
#include <QStringList>

// --- Version ------------------------------------------------------------
// file_types.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Each kind of picture carries the program's own icon
// v1.0.1: The open command is built where it can be held to the brief on either machine
// v1.0.0: Initial release

// **The File types page** (13.6), which is there on Windows alone: the list
// of picture types, with a button that registers Chrono Viewer for the
// ticked ones, so that it stands in Windows' own Open with and Default apps
// lists.
//
// **Windows itself guards which program actually opens a type, and no
// program may take that over**: registering says this program can open
// them, and the person chooses in Windows which one does.

// Whether this machine has such a page at all (13.6): on Linux the desktop
// settles it itself.
bool thereIsAFileTypesPage();

// The picture types the page offers, as endings without the dot, in the
// order a person reads them. It is what this copy can really open (4.1).
QStringList thePictureTypesOffered();

// **The command Windows is given for opening a picture with this program**:
// the program in quotes, and Windows' own place marker for the file after
// it. It is built here, where it can be held to the brief on either
// machine, because getting it wrong would have Windows hand the program its
// own name instead of the picture.
QString theOpenCommandFor(const QString &program);

// **The icon Windows shows for the program in Open with** (17.2.1): the
// program's own, the first icon in the program file. Without it Windows
// shows its own blank one for every kind of picture this program writes.
QString theIconOfAKindFor(const QString &program);

// Registers this program for these types, now (13.7.1): it happens the
// moment the button is pressed and Cancel does not undo it.
//
// False, with `why` in the system's own words where it has any, when
// nothing could be written. Nothing is half done: a type that could not be
// registered leaves nothing of itself behind.
bool registerTheseTypes(const QStringList &endings, QString *why);
