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

#include "image_limits.h"

#include <QByteArray>
#include <QFile>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// --- Version ------------------------------------------------------------
// image_limits.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

quint64 availableMemoryBytes()
{
#ifdef Q_OS_WIN
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status))
        return static_cast<quint64>(status.ullAvailPhys);
    return 0;
#else
    QFile file(QStringLiteral("/proc/meminfo"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return 0;

    // This file says its size is nothing, so the usual "until the end"
    // never begins: it is read line by line until a line comes back empty.
    forever {
        const QByteArray line = file.readLine();
        if (line.isEmpty())
            break;
        if (!line.startsWith("MemAvailable:"))
            continue;

        const QList<QByteArray> parts = line.simplified().split(' ');
        if (parts.size() < 2)
            return 0;

        bool ok = false;
        const quint64 kilobytes = parts.at(1).toULongLong(&ok);
        return ok ? kilobytes * 1024 : 0;
    }
    return 0;
#endif
}

quint64 roomForPicture(int width, int height, int bitsPerPixel)
{
    if (width <= 0 || height <= 0)
        return 0;

    const quint64 bytesEachPixel = bitsPerPixel > 32 ? 8 : 4;
    return static_cast<quint64>(width) * static_cast<quint64>(height) * bytesEachPixel;
}

bool pictureIsSmallEnough(int width, int height, int bitsPerPixel, quint64 availableMemory)
{
    const quint64 room = roomForPicture(width, height, bitsPerPixel);
    if (room == 0)
        return false;
    if (room > kMostRoomForOnePicture)
        return false;

    // Showing a picture also costs a copy of it while it is being drawn, so
    // a machine with a gigabyte free must not be pushed into swapping for a
    // picture (14.3.1.1).
    if (availableMemory > 0 && room > availableMemory / 2)
        return false;

    return true;
}
