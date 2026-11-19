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

#include <QLatin1String>
#include <QString>

// --- Version ------------------------------------------------------------
// folder_shape.h 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
// v1.0.1: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.0: Initial release

// **The four views of the folder** (9.0.1), in the order Ctrl+wheel steps
// through them and the View menu lists them.
enum class FolderShape
{
    LargeIcons,
    MediumIcons,
    SmallIcons,
    Details
};

// What a machine that has never run this program starts with (9.0.1.2).
constexpr FolderShape kFolderShapeToBeginWith = FolderShape::LargeIcons;

// **How large a thumbnail is in each**, at a scale of 100% (9.0.1.3.1).
// Details shows the Small icons size (9.10.4), so the two share what the
// cache holds.
constexpr int kLargeIconsEdge = 256;
constexpr int kMediumIconsEdge = 128;
constexpr int kSmallIconsEdge = 64;

inline int theEdgeAtOneHundredOf(FolderShape shape)
{
    switch (shape) {
    case FolderShape::LargeIcons:
        return kLargeIconsEdge;
    case FolderShape::MediumIcons:
        return kMediumIconsEdge;
    case FolderShape::SmallIcons:
    case FolderShape::Details:
        break;
    }
    return kSmallIconsEdge;
}

// The names the settings file keeps them under: a machine reads them, so
// they are deliberately not translatable (16.7.4).
inline QString nameOfShape(FolderShape shape)
{
    switch (shape) {
    case FolderShape::LargeIcons:
        return QStringLiteral("large_icons");
    case FolderShape::SmallIcons:
        return QStringLiteral("small_icons");
    case FolderShape::Details:
        return QStringLiteral("details");
    case FolderShape::MediumIcons:
        break;
    }
    return QStringLiteral("medium_icons");
}

inline FolderShape shapeFromName(const QString &name, FolderShape fallback = kFolderShapeToBeginWith)
{
    if (name == QLatin1String("large_icons"))
        return FolderShape::LargeIcons;
    if (name == QLatin1String("medium_icons"))
        return FolderShape::MediumIcons;
    if (name == QLatin1String("small_icons"))
        return FolderShape::SmallIcons;
    if (name == QLatin1String("details"))
        return FolderShape::Details;
    return fallback;
}

// **One step of Ctrl+wheel** (9.0.1): towards Large icons, or towards
// Details, and no further than either end.
inline FolderShape theShapeOneStepOn(FolderShape from, bool towardsLarger)
{
    const int now = int(from);
    const int next = towardsLarger ? now - 1 : now + 1;
    if (next < int(FolderShape::LargeIcons) || next > int(FolderShape::Details))
        return from;
    return FolderShape(next);
}
