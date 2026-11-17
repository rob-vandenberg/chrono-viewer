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
// which_can_be_read.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **One of the two ways in that only the release checks and the tests use**
// (17.1.3.3): `chrono-viewer --which-can-be-read <files>` says, for every file
// it is given, whether this copy of the program can read it, and stops. A
// bare container has no screen and no person, and this is how the release
// build finds a picture reader left out of a package (17.1.3.2.3). It is in
// no menu and not in chapter 11.

// The word on the command line that asks for it.
inline constexpr auto kWhichCanBeRead = "--which-can-be-read";

// One line for every file, in the order given: "yes" or "no", a tab, and the
// file as it was given. A file counts as read only when a whole picture came
// out of it, so a reader that is there but cannot load what it needs says no.
QStringList whichCanBeRead(const QStringList &files);
