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
// license_path.h 2.0.81

// --- Version history ----------------------------------------------------
// v2.0.81: Initial release: where the file LICENSE of the installation package is

namespace chrono_viewer {

// The full path of the file LICENSE that the About window shows (application-requirements.md 16.5, 18.2), found
// from the folder the program runs from: beside the program (the Windows installation); the project's own when the
// program runs from a build folder inside its source; in the package's documentation folder (Linux). Empty when
// none is there.
QString licenseFilePath(const QString &programFolder);

} // namespace chrono_viewer
