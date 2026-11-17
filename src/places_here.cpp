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


#include "places_here.h"

#include <QDir>
#include <QFileDialog>
#include <QLayout>
#include <QListView>
#include <QScrollBar>
#include <QSplitter>
#include <QStyle>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>
#include <QXmlStreamReader>

// --- Version ------------------------------------------------------------
// places_here.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The list of places opens as wide as its widest entry
// v1.0.1: This PC and the drives on Windows, and / on Linux, at the top of the list
// v1.0.0: Initial release

namespace {

// **A list of places is small.** A file larger than this is damaged, or is
// not a list of places at all, and it is not read: the numbers in a file
// from outside decide how much room a reader takes, and a reader that
// trusts them is the fault this program never makes (14.3.1, OR-4).
constexpr qint64 kAsLargeAsSuchAFileEverIs = 1024 * 1024;

// **And a sidebar is a sidebar.** Past this many places nobody could find
// anything in it, so the rest is left where it is.
constexpr int kAsManyPlacesAsASidebarHolds = 60;

// The usual folders, each as the system itself names it for this person.
void addTheUsualOnes(QList<QUrl> &places)
{
    const QStandardPaths::StandardLocation usual[] = {
        QStandardPaths::HomeLocation,
        QStandardPaths::DesktopLocation,
        QStandardPaths::DocumentsLocation,
        QStandardPaths::DownloadLocation,
        QStandardPaths::MusicLocation,
        QStandardPaths::PicturesLocation,
        QStandardPaths::MoviesLocation,
    };
    for (const QStandardPaths::StandardLocation which : usual) {
        const QString folder = QStandardPaths::writableLocation(which);
        if (!folder.isEmpty())
            places << QUrl::fromLocalFile(folder);
    }
}

// The same place written two ways is one place, and a sidebar that shows it
// twice looks broken.
QList<QUrl> withoutTheRepeats(const QList<QUrl> &places)
{
    QList<QUrl> once;
    QSet<QString> seen;
    for (const QUrl &place : places) {
        const QString path = place.toLocalFile();
        if (path.isEmpty())
            continue;
        const QString itself = path.size() > 1 && path.endsWith(QLatin1Char('/'))
                                   ? path.left(path.size() - 1)
                                   : path;
        if (seen.contains(itself))
            continue;
        seen.insert(itself);
        once << QUrl::fromLocalFile(itself);
        if (once.size() >= kAsManyPlacesAsASidebarHolds)
            break;
    }
    return once;
}

} // namespace

namespace PlacesHere {

QString whereTheDesktopKeepsItsPlaces()
{
#ifdef Q_OS_WIN
    // Windows keeps no such list for anybody to read: its own picker builds
    // its side bar itself, and ours shows the usual folders.
    return QString();
#else
    // The desktops of this system keep one list between them, in the place
    // the standard names for a program's own data. Every file manager of
    // that standard reads and writes this one file, so what stands in it is
    // what the person sees beside their folders all day.
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (data.isEmpty())
        return QString();
    return data + QStringLiteral("/user-places.xbel");
#endif
}

QList<QUrl> thePlacesInThisFile(const QString &file)
{
    QList<QUrl> places;
    if (file.isEmpty())
        return places;

    // The size is asked of the name the caller gave, and the file is opened
    // by that same name: this is the person's own small file in their own
    // settings folder, as the settings file is (13.2).
    QFile itself(file);
    if (!itself.exists() || itself.size() > kAsLargeAsSuchAFileEverIs)
        return places;
    if (!itself.open(QIODevice::ReadOnly | QIODevice::Text))
        return places;

    QXmlStreamReader reading(&itself);
    while (!reading.atEnd()) {
        if (reading.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (reading.name() != QLatin1String("bookmark"))
            continue;

        // **A place is where it points and whether the person hid it.** The
        // desktop writes what it hid in among the rest of its own notes
        // about that place, so the whole of the bookmark is read before it
        // is kept or passed over.
        const QString where = reading.attributes().value(QLatin1String("href")).toString();
        bool theyHidIt = false;
        int deep = 1;
        while (deep > 0 && !reading.atEnd()) {
            switch (reading.readNext()) {
            case QXmlStreamReader::StartElement:
                ++deep;
                if (reading.name() == QLatin1String("IsHidden")
                    && reading.readElementText().compare(QLatin1String("true"), Qt::CaseInsensitive) == 0) {
                    theyHidIt = true;
                    --deep; // readElementText has read this element's own end
                }
                break;
            case QXmlStreamReader::EndElement:
                --deep;
                break;
            default:
                break;
            }
        }

        if (theyHidIt)
            continue;

        // **Only a folder on this machine**, which is what a window asking
        // for a folder can hand back. A place the desktop names by a
        // protocol of its own — the trash, the recently used, a share
        // reached over the network — is not one, however much it looks like
        // a folder in the desktop's own window. A folder mounted here from
        // somewhere else *is* one, cloud drives among them, because to this
        // machine it is an ordinary path.
        const QUrl place(where);
        if (!place.isLocalFile())
            continue;
        places << place;
        if (places.size() >= kAsManyPlacesAsASidebarHolds)
            break;
    }

    return withoutTheRepeats(places);
}

QList<QUrl> theUsualPlaces()
{
    QList<QUrl> places;
    addTheUsualOnes(places);
    return withoutTheRepeats(places);
}

QUrl theWholeComputer()
{
    // A place with no path at all is what Qt's picker takes for the whole
    // machine.
    return QUrl(QStringLiteral("file:"));
}

QList<QUrl> theDrives()
{
    QList<QUrl> drives;
    for (const QFileInfo &drive : QDir::drives())
        drives << QUrl::fromLocalFile(drive.absoluteFilePath());
    return drives;
}

QList<QUrl> everyPlaceAPickerShows()
{
#ifdef Q_OS_WIN
    // **This PC first, the person's own folders, then every drive** (by the
    // owner's word of 17 November 2026): without them a picker had no way
    // to a drive at all but typing it. Windows keeps no list of places for
    // anybody to read, so the usual folders are the person's own.
    QList<QUrl> places{theWholeComputer()};
    places += theUsualPlaces();
    places += theDrives();
    return places;
#else
    // **The top of the disk first** (by the owner's word of 17 November
    // 2026), then the desktop's own list, so that the pickers of this
    // program show the person what their file manager shows them, the places
    // they added themselves included. A machine that keeps no such list, or
    // one whose list holds no folder at all, has the folders every system
    // has for this person instead.
    QList<QUrl> places{QUrl::fromLocalFile(QStringLiteral("/"))};
    const QList<QUrl> theirs = thePlacesInThisFile(whereTheDesktopKeepsItsPlaces());
    places += theirs.isEmpty() ? theUsualPlaces() : theirs;
    return withoutTheRepeats(places);
#endif
}

void showEveryPlaceWhole(QFileDialog &picker)
{
    // Qt's own picker keeps its places and its folder side by side in one
    // divider; nothing of ours sets that divider, so it stood at Qt's narrow
    // first width and cut the names off.
    auto *places = picker.findChild<QListView *>(QStringLiteral("sidebar"));
    auto *divider = picker.findChild<QSplitter *>(QStringLiteral("splitter"));
    if (places == nullptr || divider == nullptr || divider->count() < 2)
        return;

    // The picker is laid out first, so that the divider knows how wide it
    // is: before it is shown, nothing has measured it yet.
    if (QLayout *whole = picker.layout())
        whole->activate();

    const int room = divider->width();
    const int widest = places->sizeHintForColumn(0) + 2 * places->frameWidth()
                       + places->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, places);
    const int wanted = qMin(widest, room / 3);
    if (room <= 0 || wanted <= 0)
        return;
    divider->setSizes({wanted, room - wanted});
}

} // namespace PlacesHere
