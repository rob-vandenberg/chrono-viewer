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
// data_size.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Initial release: a size in units of 1024, written KB, MB, GB and TB

// **A size as every Chrono program writes it** (application-requirements.md
// 13.4 item 3): counted in units of 1024, one figure after the point, and
// written KB, MB, GB and TB — never kB, and never KiB.
QString sizeInWords(qint64 bytes);
