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

#include <QList>
#include <QString>
#include <QUrl>

// --- Version ------------------------------------------------------------
// places_here.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The list of places opens as wide as its widest entry
// v1.0.1: This PC and the drives on Windows, and / on Linux, at the top of the list
// v1.0.0: Initial release

// **The places a picker shows down its left side.**
//
// Qt's own picker puts two there of its own accord — the machine and the
// person's home folder — and the desktop's file manager shows a dozen: the
// usual folders, and the ones the person added themselves. The desktop
// keeps that list in a file of its own, so this reads it and the pickers of
// this program show what the person's own file manager shows them.
//
// **Nothing here asks a disk whether a folder is there.** A place may be a
// folder on a drive that has gone away or a share that is not answering,
// and one `exists()` on such a path can hold the window for a long time
// (OR-5, 14.9). The list is taken as it is written; a place that is no
// longer there is Qt's own business when the person clicks it.
class QFileDialog;

namespace PlacesHere {

// What the pickers are given (6.5.1.1). **On Windows**: This PC first,
// then the usual folders, then every drive on the machine. **On Linux**: /
// first, then the desktop's own list where there is one and the usual
// folders where there is not.
QList<QUrl> everyPlaceAPickerShows();

// **The entry for the whole machine**, which Qt's picker opens as the list
// of every drive. Qt names it itself; on Windows it is called This PC.
QUrl theWholeComputer();

// **Every drive Windows knows of**, asked each time a picker opens, so that
// a stick plugged in since the last one is there too. Windows answers from
// its list of drive letters; no drive is read for it (OR-5).
QList<QUrl> theDrives();

// **The list of places opens as wide as its widest entry** (by the owner's
// word of 17 November 2026), so that no name in it is cut off, but never
// wider than a third of the picker. Called once the picker has its places
// and its size; the person can still drag it, and every picker opens at
// this width again.
void showEveryPlaceWhole(QFileDialog &picker);

// **Where the desktop keeps its list**, named here so that a test can write
// a file of its own and nothing has to guess the path. Empty on a system
// that keeps no such list.
QString whereTheDesktopKeepsItsPlaces();

// The places in one such file, in the order it holds them. A file that is
// not there, cannot be read, is far too large to be anybody's list of
// places, or holds nothing of the kind gives nothing at all.
//
// **Only a place that is a folder on this machine is kept**, which is what
// a window asking for a folder can hand back: a folder of the person's own
// under their home, and equally one that is mounted there from somewhere
// else, a cloud drive among them. The rest of what such a file holds — the
// trash, the recently used, a machine on the network named by a protocol of
// the desktop's own — is not a folder this program can open, and is left
// out rather than standing there doing nothing.
QList<QUrl> thePlacesInThisFile(const QString &file);

// **What a machine with no such list shows**: the folders every system has
// for this person. Windows is one such machine.
QList<QUrl> theUsualPlaces();

} // namespace PlacesHere
