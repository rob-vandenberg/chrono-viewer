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

#include "folder_order.h"

#include <QCollator>
#include <QLocale>

#include <algorithm>

// --- Version ------------------------------------------------------------
// folder_order.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The fifth order, by the size in pixels, with an unknown size last (9.0.4.2)
// v1.0.0: Initial release

namespace {

// English, numbers counted as numbers, capitals ignored. It is made once:
// building one is not cheap, and a folder of twenty thousand pictures asks
// for a great many comparisons (8.2.0.2).
const QCollator &englishCollator()
{
    static const QCollator collator = [] {
        QCollator made(QLocale(QLocale::English, QLocale::UnitedStates));
        made.setNumericMode(true);
        made.setCaseSensitivity(Qt::CaseInsensitive);
        return made;
    }();
    return collator;
}

} // namespace

QString nameOfSort(FolderSort sort)
{
    switch (sort) {
    case FolderSort::DateModified:
        return QStringLiteral("date_modified");
    case FolderSort::Type:
        return QStringLiteral("type");
    case FolderSort::Size:
        return QStringLiteral("size");
    case FolderSort::Dimensions:
        return QStringLiteral("dimensions");
    case FolderSort::Name:
        break;
    }
    return QStringLiteral("name");
}

FolderSort sortFromName(const QString &name, FolderSort fallback)
{
    if (name == QLatin1String("name"))
        return FolderSort::Name;
    if (name == QLatin1String("date_modified"))
        return FolderSort::DateModified;
    if (name == QLatin1String("type"))
        return FolderSort::Type;
    if (name == QLatin1String("size"))
        return FolderSort::Size;
    if (name == QLatin1String("dimensions"))
        return FolderSort::Dimensions;
    return fallback;
}

QString nameOfDirection(SortDirection direction)
{
    return direction == SortDirection::Descending ? QStringLiteral("descending")
                                                  : QStringLiteral("ascending");
}

SortDirection directionFromName(const QString &name, SortDirection fallback)
{
    if (name == QLatin1String("ascending"))
        return SortDirection::Ascending;
    if (name == QLatin1String("descending"))
        return SortDirection::Descending;
    return fallback;
}

int compareNames(const QString &first, const QString &second)
{
    const int byLanguage = englishCollator().compare(first, second);
    if (byLanguage != 0)
        return byLanguage;

    // They are the same name as far as English is concerned — Album.jpg and
    // album.jpg, which can both stand in one folder on Linux. The order may
    // never depend on which was found first (8.2.1.2).
    return QString::compare(first, second, Qt::CaseSensitive);
}

void sortEntries(QList<FolderEntry> &entries, FolderSort sort, SortDirection direction)
{
    const auto byName = [](const FolderEntry &a, const FolderEntry &b) {
        return compareNames(a.name, b.name) < 0;
    };

    const bool downwards = direction == SortDirection::Descending;

    // The direction turns round the thing being sorted on, and nothing else.
    // Where two are equal by it, their names decide and they decide the same
    // way round either way (8.2.0.3): a folder sorted by date with the
    // newest first still has A before B within one date, which is what a
    // person reading the list expects.
    const auto comesBefore = [&](const FolderEntry &a, const FolderEntry &b) {
        switch (sort) {
        case FolderSort::DateModified:
            if (a.changed != b.changed)
                return downwards ? b.changed < a.changed : a.changed < b.changed;
            break;
        case FolderSort::Type:
            if (a.ending != b.ending) {
                const int byEnding = compareNames(a.ending, b.ending);
                return downwards ? byEnding > 0 : byEnding < 0;
            }
            break;
        case FolderSort::Size:
            if (a.size != b.size)
                return downwards ? b.size < a.size : a.size < b.size;
            break;
        case FolderSort::Dimensions: {
            // **A picture whose size could not be read sorts last**, either
            // way round (9.0.4.2): it has no place in an order of sizes.
            const bool aKnown = a.pixels > 0;
            const bool bKnown = b.pixels > 0;
            if (aKnown != bKnown)
                return aKnown;
            if (aKnown && a.pixels != b.pixels)
                return downwards ? b.pixels < a.pixels : a.pixels < b.pixels;
            break;
        }
        case FolderSort::Name:
            return downwards ? compareNames(b.name, a.name) < 0 : byName(a, b);
        }
        return byName(a, b);
    };

    std::stable_sort(entries.begin(), entries.end(), comesBefore);
}
