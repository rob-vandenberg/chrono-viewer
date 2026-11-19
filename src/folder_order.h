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

#include <QDateTime>
#include <QList>
#include <QMetaType>
#include <QString>

// --- Version ------------------------------------------------------------
// folder_order.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: Nothing is remembered about a picture the folder does not list
// v1.0.1: The fifth order, by the size in pixels (9.0.4.2)
// v1.0.0: Initial release

// One picture of the folder being browsed, as the folder listing itself
// gives it. Everything here comes from the listing, so a folder of twenty
// thousand pictures is reordered at once and nothing is opened to do it
// (8.2.0.2). The size in pixels is not here: it means opening every file,
// and it comes with the column of 9.0.4.
struct FolderEntry
{
    QString path;          // the whole path, as this machine writes one
    QString name;          // the file's name alone
    QString ending;        // the ending of the name, without its dot, lower case
    QDateTime changed;     // when the file was last changed
    qint64 size = 0;       // its size on disk

    // **Its size in pixels**, width times height, known only while the
    // Dimensions column is on (9.0.4); 0 or less while it is not known or
    // could not be read at all.
    qint64 pixels = 0;
};

Q_DECLARE_METATYPE(FolderEntry)

// What the folder is sorted on. The person chooses, and it is remembered
// (8.2). By name, upwards, is what a machine that has never run this
// program starts with (8.2.0).
enum class FolderSort
{
    Name,
    DateModified,
    Type,
    Size,

    // **The fifth order** (9.0.4.2), by the number of pixels, which exists
    // only while the Dimensions column is on.
    Dimensions
};

// Which way round.
enum class SortDirection
{
    Ascending,
    Descending
};

// The words these are kept under in the settings. A machine reads them, so
// they are deliberately not translatable (16.7.4).
QString nameOfSort(FolderSort sort);
FolderSort sortFromName(const QString &name, FolderSort fallback = FolderSort::Name);
QString nameOfDirection(SortDirection direction);
SortDirection directionFromName(const QString &name,
                                SortDirection fallback = SortDirection::Ascending);

// By name: numbers in a name count as numbers, capitals do not matter, a
// letter with an accent sorts beside the plain letter, and it is compared as
// English — the program's only language — so that the same folder is in the
// same order on every machine (8.2.1, 8.2.1.1). Two names that compare
// equal are still put in a fixed order, letter by letter as they are
// written, so the same folder always gives the same list (8.2.1.2).
// Negative when the first comes before the second, as a comparison does.
int compareNames(const QString &first, const QString &second);

// Puts the entries in the order asked for. Where two are equal by what is
// being sorted on, their names decide, so the order never wobbles between
// one listing and the next (8.2.0.3).
void sortEntries(QList<FolderEntry> &entries, FolderSort sort, SortDirection direction);
