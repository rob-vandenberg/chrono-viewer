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

#include "folder_model.h"
#include "data_size.h"

#include "display_text.h"

#include <QLocale>

// --- Version ------------------------------------------------------------
// folder_model.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Sizes in units of 1024, written KB, MB, GB
// v1.0.0: Initial release

namespace {

// **A failure belongs to the file as it was**: a picture still being copied
// when it was asked for is asked for again once it has changed (9.7.1).
QString theFileAsItIs(const FolderEntry &entry)
{
    return entry.path + QLatin1Char('\x1f') + QString::number(entry.size) + QLatin1Char('\x1f')
           + QString::number(entry.changed.isValid() ? entry.changed.toMSecsSinceEpoch() : 0);
}

} // namespace

FolderModel::FolderModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void FolderModel::takeTheEntries(const QList<FolderEntry> &entries)
{
    beginResetModel();
    m_entries = entries;
    m_rows.clear();
    m_rows.reserve(entries.size());
    for (int row = 0; row < entries.size(); ++row)
        m_rows.insert(entries.at(row).path, row);

    // A thumbnail is kept by row, and the rows have changed: what was made
    // is in the cache and comes back from there at once (9.7). Which files
    // could not be read is kept by the file as it was, so it survives a new
    // order and is forgotten the moment the file changes.
    m_thumbnails.clear();
    endResetModel();
}

const QList<FolderEntry> &FolderModel::entries() const
{
    return m_entries;
}

int FolderModel::rowOf(const QString &path) const
{
    return m_rows.value(path, -1);
}

QString FolderModel::pathAt(int row) const
{
    if (row < 0 || row >= m_entries.size())
        return {};
    return m_entries.at(row).path;
}

FolderSort FolderModel::theOrderOf(int column)
{
    switch (column) {
    case DateModifiedColumn:
        return FolderSort::DateModified;
    case TypeColumn:
        return FolderSort::Type;
    case SizeColumn:
        return FolderSort::Size;
    case DimensionsColumn:
        return FolderSort::Dimensions;
    default:
        break;
    }
    return FolderSort::Name;
}

int FolderModel::theColumnOf(FolderSort sort)
{
    switch (sort) {
    case FolderSort::DateModified:
        return DateModifiedColumn;
    case FolderSort::Type:
        return TypeColumn;
    case FolderSort::Size:
        return SizeColumn;
    case FolderSort::Dimensions:
        return DimensionsColumn;
    case FolderSort::Name:
        break;
    }
    return NameColumn;
}

void FolderModel::takeTheThumbnail(int row, const QPixmap &thumbnail, int realEdge)
{
    if (row < 0 || row >= m_entries.size())
        return;
    m_thumbnails.insert(row, {thumbnail, realEdge});
    m_couldNotBeRead.remove(theFileAsItIs(m_entries.at(row)));
    const QModelIndex changed = index(row, NameColumn);
    emit dataChanged(changed, changed, {ThumbnailRole, CouldNotBeReadRole});
}

void FolderModel::noThumbnailCanBeMade(int row)
{
    if (row < 0 || row >= m_entries.size())
        return;
    m_couldNotBeRead.insert(theFileAsItIs(m_entries.at(row)));
    m_thumbnails.remove(row);
    const QModelIndex changed = index(row, NameColumn);
    emit dataChanged(changed, changed, {ThumbnailRole, CouldNotBeReadRole});
}

bool FolderModel::holdsAThumbnail(int row, int realEdge) const
{
    const auto held = m_thumbnails.constFind(row);
    return held != m_thumbnails.constEnd() && held->second == realEdge;
}

bool FolderModel::couldNotBeRead(int row) const
{
    return row >= 0 && row < m_entries.size() && m_couldNotBeRead.contains(theFileAsItIs(m_entries.at(row)));
}

void FolderModel::forgetTheThumbnailsOutside(int first, int last)
{
    for (auto one = m_thumbnails.begin(); one != m_thumbnails.end();) {
        if (one.key() < first || one.key() > last)
            one = m_thumbnails.erase(one);
        else
            ++one;
    }
}

void FolderModel::forgetEveryThumbnail()
{
    m_thumbnails.clear();
    m_couldNotBeRead.clear();
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, NameColumn), index(int(m_entries.size()) - 1, NameColumn),
                         {ThumbnailRole, CouldNotBeReadRole});
}

void FolderModel::takeTheSizes(const QHash<QString, QSize> &sizes, bool stillReading)
{
    m_sizes = sizes;
    m_stillReadingTheSizes = stillReading;
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, DimensionsColumn), index(int(m_entries.size()) - 1, DimensionsColumn),
                         {Qt::DisplayRole});
}

void FolderModel::sayItAllAgain()
{
    emit headerDataChanged(Qt::Horizontal, 0, ColumnCount - 1);
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, 0), index(int(m_entries.size()) - 1, ColumnCount - 1), {Qt::DisplayRole});
}

int FolderModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

int FolderModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant FolderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const FolderEntry &entry = m_entries.at(index.row());

    if (role == ThumbnailRole)
        return m_thumbnails.value(index.row()).first;
    if (role == CouldNotBeReadRole)
        return m_couldNotBeRead.contains(theFileAsItIs(entry));

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == SizeColumn || index.column() == DimensionsColumn)
            return QVariant::fromValue(Qt::AlignRight | Qt::AlignVCenter);
        return QVariant::fromValue(Qt::AlignLeft | Qt::AlignVCenter);
    }

    if (role != Qt::DisplayRole && role != Qt::ToolTipRole)
        return {};

    switch (index.column()) {
    case NameColumn:
        // A name is somebody else's writing, so it is shown as plain text
        // and cleaned of what would play tricks on the screen (14.10).
        return textForDisplay(entry.name);
    case DateModifiedColumn:
        return entry.changed.isValid() ? QLocale().toString(entry.changed.toLocalTime(), QLocale::ShortFormat)
                                       : QString();
    case TypeColumn:
        return textForDisplay(entry.ending.toUpper());
    case SizeColumn:
        // As the status bar writes it (6.3.3), so the two never disagree.
        return sizeInWords(entry.size);
    case DimensionsColumn: {
        const auto known = m_sizes.constFind(entry.path);
        if (known == m_sizes.constEnd())
            return m_stillReadingTheSizes ? QStringLiteral("…") : QString();
        if (known->isEmpty())
            return QString(); // its size could not be read (9.0.4.2)
        return tr("%1 × %2").arg(known->width()).arg(known->height());
    }
    default:
        break;
    }
    return {};
}

QVariant FolderModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QAbstractTableModel::headerData(section, orientation, role);

    switch (section) {
    case NameColumn:
        return tr("Name");
    case DateModifiedColumn:
        return tr("Date modified");
    case TypeColumn:
        return tr("Type");
    case SizeColumn:
        return tr("Size");
    case DimensionsColumn:
        return tr("Dimensions");
    default:
        break;
    }
    return {};
}
