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

#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QPixmap>
#include <QSet>
#include <QSize>
#include <QString>

// --- Version ------------------------------------------------------------
// folder_model.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// **The pictures of the folder, as the folder view shows them** (9.2): one
// row to a picture, in the order the whole program uses (8.2), and the
// columns of Details (9.0.1.4). The three icon views show the first column
// alone; Details shows them all.
//
// It holds the thumbnails that have been made for the rows near what is on
// the screen, and nothing else: the rest are in the cache on disk (9.7).
class FolderModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        NameColumn,
        DateModifiedColumn,
        TypeColumn,
        SizeColumn,
        DimensionsColumn,
        ColumnCount
    };

    // What a delegate asks besides the words.
    enum Role
    {
        ThumbnailRole = Qt::UserRole + 1, // the thumbnail, or a null pixmap while there is none
        CouldNotBeReadRole                // true for a file no thumbnail could be made of (9.6)
    };

    explicit FolderModel(QObject *parent = nullptr);

    // A new listing, or the same one in another order.
    void takeTheEntries(const QList<FolderEntry> &entries);
    const QList<FolderEntry> &entries() const;
    int rowOf(const QString &path) const;
    QString pathAt(int row) const;

    // **The order each column stands for**, for a click on its heading
    // (9.0.2), and the column of an order.
    static FolderSort theOrderOf(int column);
    static int theColumnOf(FolderSort sort);

    // The thumbnails.
    // Each is kept with the size in real pixels it was made at, so that one
    // made at another size goes on being drawn until its replacement is
    // there, and is asked for again (9.7.1.1).
    void takeTheThumbnail(int row, const QPixmap &thumbnail, int realEdge);
    void noThumbnailCanBeMade(int row);
    bool holdsAThumbnail(int row, int realEdge) const;
    bool couldNotBeRead(int row) const;
    void forgetTheThumbnailsOutside(int first, int last);
    void forgetEveryThumbnail();

    // **The sizes in pixels**, by path, for the Dimensions column (9.0.4);
    // `stillReading` says whether the ones not in it are on their way, which
    // is shown, or are simply not asked for.
    void takeTheSizes(const QHash<QString, QSize> &sizes, bool stillReading);

    // Every word said again in the language just chosen (13.3).
    void sayItAllAgain();

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    QList<FolderEntry> m_entries;
    QHash<QString, int> m_rows;
    QHash<int, QPair<QPixmap, int>> m_thumbnails;
    QSet<QString> m_couldNotBeRead;
    QHash<QString, QSize> m_sizes;
    bool m_stillReadingTheSizes = false;
};
