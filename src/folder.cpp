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

#include "folder.h"

// --- Version ------------------------------------------------------------
// folder.cpp 1.0.7

// --- Version history ----------------------------------------------------
// v1.0.7: The sizes in pixels, for the fifth order (9.0.4.2)
// v1.0.6: Ten on does nothing where one step does nothing
// v1.0.5: A position past the end of the list is the end, not the last picture
// v1.0.4: The place in the folder is a position, and one step is one step
// v1.0.3: The number of any picture, not only the one the person moved to
// v1.0.2: A picture stepped to counts as listed, so its going is said
// v1.0.1: A deleted picture keeps its date and size; an exact step of its own
// v1.0.0: Initial release

bool Folder::hasBeenListed() const
{
    return m_listed;
}

int Folder::count() const
{
    return int(m_entries.size());
}

QString Folder::current() const
{
    return m_current;
}

int Folder::currentNumber() const
{
    if (!m_currentIsListed || m_currentIndex < 0)
        return 0;
    return m_currentIndex + 1;
}

int Folder::numberOf(const QString &path) const
{
    const int found = indexOf(path);
    return found < 0 ? 0 : found + 1;
}

const QList<FolderEntry> &Folder::entries() const
{
    return m_entries;
}

FolderSort Folder::sort() const
{
    return m_sort;
}

SortDirection Folder::direction() const
{
    return m_direction;
}

QString Folder::folderPath() const
{
    return m_folder;
}

void Folder::showing(const QString &path)
{
    m_current = path;
    findTheCurrentPicture();
}

void Folder::setOrder(FolderSort sort, SortDirection direction)
{
    m_sort = sort;
    m_direction = direction;
    if (!m_listed)
        return; // remembered, and used the moment the listing is there

    putInOrder();
    findTheCurrentPicture();
}

void Folder::take(const QString &folder, const QList<FolderEntry> &entries)
{
    m_folder = folder;
    m_entries = entries;
    m_listed = true;
    putInOrder();

    // The picture being shown keeps being shown, whatever happened to the
    // folder around it (8.7), and the position keeps pointing where it
    // pointed. Nothing here works out what became of anything: if the
    // picture is in the new listing the position is its place, and if it is
    // not, the position stands where it stood and the entry that took that
    // slot is simply the next one along.
    findTheCurrentPicture();
}

void Folder::takeThePixels(const QHash<QString, qint64> &pixels)
{
    for (FolderEntry &entry : m_entries)
        entry.pixels = pixels.value(entry.path, 0);
    if (m_sort != FolderSort::Dimensions || !m_listed)
        return;
    putInOrder();
    findTheCurrentPicture();
}

void Folder::putInOrder()
{
    sortEntries(m_entries, m_sort, m_direction);
}

void Folder::findTheCurrentPicture()
{
    if (!m_listed) {
        m_currentIsListed = false;
        m_currentIndex = -1;
        return;
    }

    const int found = indexOf(m_current);
    m_currentIsListed = found >= 0;
    if (m_currentIsListed)
        m_currentIndex = found;
    else if (m_currentIndex > m_entries.size())
        // The list has shrunk past the gap this picture left. A position runs
        // from nothing to one past the last entry — one past the last **is**
        // the end of the folder — so that is where it is held. Held to the
        // last entry instead, a step forward would land on the picture
        // *before* the one that went, which is backwards.
        m_currentIndex = int(m_entries.size());
}

int Folder::indexOf(const QString &path) const
{
    if (path.isEmpty())
        return -1;
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).path == path)
            return i;
    }
    return -1;
}

int Folder::oneStep(int from, bool forward) const
{
    // **The one step.** Everything that moves through the folder is built
    // from this, so there is one place where the ends of the folder are
    // answered: nothing beyond them, and no wrapping round (8.5.4).
    const int to = forward ? from + 1 : from - 1;
    if (to < 0 || to >= m_entries.size())
        return -1;
    return to;
}

int Folder::whereAStepStarts(bool forward) const
{
    // When the picture being shown is in the listing, a step starts at that
    // picture. When it is not — it was deleted, or the folder never listed
    // it — the picture does not exist for this folder, so the position
    // stands in the gap where it used to be, and a step forward lands on
    // whatever took that slot while a step back goes to the one before it.
    if (m_currentIsListed || m_currentIndex < 0)
        return m_currentIndex;
    return forward ? m_currentIndex - 1 : m_currentIndex;
}

QString Folder::atPosition(int position) const
{
    if (position < 0 || position >= m_entries.size())
        return QString();
    const QString there = m_entries.at(position).path;
    return there == m_current ? QString() : there;
}

bool Folder::isAtFirst() const
{
    if (!m_listed || m_entries.isEmpty())
        return true;
    return previous().isEmpty();
}

bool Folder::isAtLast() const
{
    if (!m_listed || m_entries.isEmpty())
        return true;
    return next().isEmpty();
}

QString Folder::next() const
{
    return neighbour(1);
}

QString Folder::previous() const
{
    return neighbour(-1);
}

QString Folder::neighbour(int distance) const
{
    if (!m_listed || m_entries.isEmpty() || distance == 0)
        return QString();

    const bool forward = distance > 0;
    int where = whereAStepStarts(forward);
    for (int taken = qAbs(distance); taken > 0; --taken) {
        where = oneStep(where, forward);
        if (where < 0)
            return QString(); // the end of the folder, exactly that many on
    }
    return atPosition(where);
}

QString Folder::first() const
{
    return atPosition(m_entries.isEmpty() ? -1 : 0);
}

QString Folder::last() const
{
    return atPosition(int(m_entries.size()) - 1);
}

QString Folder::onFrom(int howMany) const
{
    if (!m_listed || m_entries.isEmpty() || howMany == 0)
        return QString();

    // **Ten on is the step taken ten times**, which is what pressing the key
    // ten times would do: four before the end, four of them move and the
    // other six do nothing (8.5.3). Ten back from there is ten steps back
    // and does not land where it started, which is where ten forward and ten
    // back puts a person.
    const bool forward = howMany > 0;
    int where = whereAStepStarts(forward);
    bool anyOfThemMoved = false;
    for (int taken = qAbs(howMany); taken > 0; --taken) {
        const int next = oneStep(where, forward);
        if (next < 0)
            break; // the rest of the steps do nothing
        where = next;
        anyOfThemMoved = true;
    }

    // **If not one of the ten moved, there is nowhere to go**, exactly as
    // pressing the key ten times would do nothing. Without this, a step that
    // starts from the gap a picture left would answer with the entry
    // standing at the gap itself — which is the picture *before* it going
    // forward, and the one after it going back.
    return anyOfThemMoved ? atPosition(where) : QString();
}

QString Folder::numbered(int number) const
{
    if (!m_listed || number < 1 || number > m_entries.size())
        return QString();
    return atPosition(number - 1);
}
