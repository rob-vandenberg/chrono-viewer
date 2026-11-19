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

#include "folder_order.h"

#include <QHash>
#include <QList>
#include <QString>

// --- Version ------------------------------------------------------------
// folder.h 1.0.5

// --- Version history ----------------------------------------------------
// v1.0.5: The sizes in pixels, for the fifth order (9.0.4.2)
// v1.0.4: The place in the folder is a position, and one step is one step
// v1.0.3: The number of any picture, not only the one the person moved to
// v1.0.2: A picture stepped to counts as listed, so its going is said
// v1.0.1: A deleted picture keeps its date and size; an exact step of its own
// v1.0.0: Initial release

// The folder being browsed: the pictures of one folder in the order the
// person chose, and the place in it. The program never browses more than one
// folder at a time and never goes into sub-folders (8.1).
//
// It holds no thread and touches no disk: it is given a listing and asked
// questions about it, so every answer here is instant and the window may ask
// it anything (15.6).
class Folder
{
public:
    // How many pictures there are. Nothing moves through a folder that has
    // not been listed yet (8.4), and `hasBeenListed` says which it is.
    bool hasBeenListed() const;
    int count() const;

    // The picture being shown, and its place: 1 for the first. The place is
    // 0 when the folder does not list that picture — it was deleted, or the
    // folder never listed it — and then **the folder knows nothing about
    // it**: it is a picture the program is showing because it can, and it is
    // no member of this folder.
    QString current() const;
    int currentNumber() const;

    // The place this picture holds in the order being used, 1 for the
    // first, or 0 when the folder does not list it. The title bar asks this
    // of the picture on the screen, which is not always the place the person
    // has moved to: stepping onto a damaged picture moves the place while
    // the picture that can be seen stays (7.7.1, 14.2).
    int numberOf(const QString &path) const;

    const QList<FolderEntry> &entries() const;
    FolderSort sort() const;
    SortDirection direction() const;

    // A listing has arrived for this folder. The picture being shown keeps
    // being shown, whatever happened to the folder around it, and the
    // position keeps pointing where it pointed (8.7).
    void take(const QString &folder, const QList<FolderEntry> &entries);

    // The folder this picture stands in becomes the folder being browsed.
    // Called before the listing arrives, so that the window knows what it is
    // waiting for.
    void showing(const QString &path);

    // Changing the order changes nothing but the order: the picture being
    // shown stays, and only its number and what comes next and before are
    // worked out again (8.2.0.1). Asked for before the listing arrives, it
    // is remembered and used the moment it is there.
    void setOrder(FolderSort sort, SortDirection direction);

    // **The sizes in pixels**, by path, for the fifth order (9.0.4.2): a
    // path not in it has no known size. Sorted by size in pixels, the folder
    // is put in order again, with the picture being shown kept as it is
    // (8.2.0.1).
    void takeThePixels(const QHash<QString, qint64> &pixels);

    QString folderPath() const;

    // Where next, previous and the rest lead. Each gives an empty string
    // when there is nowhere to go: the folder does not wrap round (8.5.4).
    //
    // **Everything here is built from one step.** `onFrom` is that step
    // taken ten times (8.5.3), so ten on from four before the end lands on
    // the last picture and the other six do nothing, exactly as pressing the
    // key ten times would.
    QString next() const;
    QString previous() const;
    QString first() const;
    QString last() const;
    QString neighbour(int distance) const;
    QString onFrom(int howMany) const;
    QString numbered(int number) const;  // Go to a number (8.5.5): 1 for the first

    bool isAtFirst() const;
    bool isAtLast() const;

private:
    int indexOf(const QString &path) const;
    void putInOrder();
    void findTheCurrentPicture();

    // One step from a position, and the position a step starts from. Every
    // mover in the program goes through these two.
    int oneStep(int from, bool forward) const;
    int whereAStepStarts(bool forward) const;
    QString atPosition(int position) const;

    QString m_folder;
    QList<FolderEntry> m_entries;
    bool m_listed = false;

    // What the window is showing, and the position in the list. The two do
    // not have to agree: the screen shows whatever picture was opened, the
    // folder keeps a place in its own list, and `m_currentIsListed` is
    // simply whether the one is in the other.
    QString m_current;
    int m_currentIndex = -1;
    bool m_currentIsListed = false;

    FolderSort m_sort = FolderSort::Name;
    SortDirection m_direction = SortDirection::Ascending;
};
