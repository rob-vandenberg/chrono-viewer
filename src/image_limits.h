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

#include <QtGlobal>

// --- Version ------------------------------------------------------------
// image_limits.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// "Too large" is a number, not a guess, and the program works it out itself
// from the width and height the file declares, before anything at all is
// made for that picture (14.3.1).

// A picture is refused when it would take more than this.
constexpr quint64 kMostRoomForOnePicture = 2ULL * 1024 * 1024 * 1024;

// How much memory the machine has free at this moment, or 0 when this
// machine does not say. The half-of-free rule is then not applied; the
// 2 GB one still is.
quint64 availableMemoryBytes();

// The room a picture would take: four bytes for every pixel, or eight where
// the file says it holds more than eight bits a colour (14.3.1.1). It
// answers 0 when the size is not knowable, which is itself a refusal
// (14.3.1.2).
quint64 roomForPicture(int width, int height, int bitsPerPixel);

// Whether a picture of this declared size may be made at all (14.3.1.1).
bool pictureIsSmallEnough(int width, int height, int bitsPerPixel, quint64 availableMemory);
