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

#include "start_request.h"

#include <QFileInfo>

// --- Version ------------------------------------------------------------
// start_request.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A path arriving from outside is made whole and absolute
// v1.0.0: Initial release

QString theWholePath(const QString &given)
{
    if (given.isEmpty())
        return QString();
    return QFileInfo(given).absoluteFilePath();
}

StartRequest requestFromPaths(const QStringList &paths)
{
    StartRequest request;
    if (paths.isEmpty())
        return request;

    request.path = theWholePath(paths.first());
    request.othersLeft = paths.size() - 1;
    return request;
}
