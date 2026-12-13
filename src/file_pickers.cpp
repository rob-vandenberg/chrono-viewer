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


#include "file_pickers.h"

#include "places_here.h"
#include "program_scale.h"
#include "remembered_window.h"
#include "settings.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHeaderView>
#include <QLayout>
#include <QRect>
#include <QScreen>
#include <QSplitter>
#include <QStandardPaths>
#include <QTreeView>
#include <QWindow>
#include <QWidget>

// --- Version ------------------------------------------------------------
// file_pickers.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Scaled through the shared program_scale
// v1.0.6: Never the program's own folder: Pictures on Windows, home elsewhere, when no folder is known
// v1.0.5: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
// v1.0.4: The words of the pickers are marked so they are gathered for translation
// v1.0.3: Open picture and Open folder: 880 by 640, their own list width and columns, each remembered on its own
// v1.0.2: The list of places opens as wide as its widest entry
// v1.0.1: The places down the left side are the ones the person's own file windows show
// v1.0.0: Initial release

namespace {

// The words these windows show. They are this program's own, not Qt's, so
// they are looked up under this program's own name (16.7).
QString saying(const char *words)
{
    return QCoreApplication::translate("FilePickers", words);
}

// Every picker is built the same way, in the one place that says how: Qt's
// own window, never the desktop's, and put back where it was left.
void thisIsOurOwnWindow(QFileDialog &picker, const Settings &settings, const QString &name)
{
    picker.setOption(QFileDialog::DontUseNativeDialog, true);

    // **The places down the left side are the person's own** (6.5.1.1).
    // Qt puts two there of its own accord — the machine and the home folder
    // — where the desktop's file manager shows a dozen, the ones they added
    // themselves among them. So the desktop's own list is read and these
    // windows show what that window shows. It is read each time a picker
    // opens, because the person may have added a place since the program
    // started; it is one small file of their own and nothing asks a disk
    // whether any of those folders is still there (OR-5).
    picker.setSidebarUrls(PlacesHere::everyPlaceAPickerShows());

    RememberedWindow::putItBack(&picker, settings, name);

    // **And the places are shown whole**, at the size the picker opens at.
    PlacesHere::showEveryPlaceWhole(picker);
}

void andRememberIt(const QFileDialog &picker, Settings &settings, const QString &name)
{
    RememberedWindow::rememberIt(&picker, settings, name);
}

// **Open picture and Open folder first open at 880 by 640** — the whole
// window, title bar and border included, at a scale of 100% — by the
// owner's word of 17 November 2026 (6.5.1.1). A first size, never a fixed
// one: it grows with the program's own size, and a size the person left
// the picker at wins.
constexpr int kTheFirstWidth = 880;
constexpr int kTheFirstHeight = 640;

// **And the list of places down the left first stands this wide**, at
// 100%, by the same word: the names on each system are of a different
// length.
#ifdef Q_OS_WIN
constexpr int kThePlacesFirstWidth = 200;
#else
constexpr int kThePlacesFirstWidth = 160;
#endif

// Qt's picker shows Name, Size, Type and Date Modified, in that order.
constexpr int kTheSizeColumn = 1;

// The title bar and border the desktop draws round a window, taken from the
// window the picker is opened from: the picker itself is not on screen yet,
// and the desktop draws the same around both.
QSize theFrameAround(const QWidget *parent)
{
    const QWidget *window = parent != nullptr ? parent->window() : nullptr;
    const QWindow *native = window != nullptr ? window->windowHandle() : nullptr;
    const QMargins around = native != nullptr ? native->frameMargins() : QMargins();
    return QSize(around.left() + around.right(), around.top() + around.bottom());
}

// A place put back is never larger than the monitor it lands on, nor
// anywhere it cannot be reached. **The place is the window inside its
// frame**, so the room it is held to leaves the title bar and border their
// own room too: a picker left as tall as the monitor would otherwise come
// back with its title bar above the top of the screen, where nobody can
// take hold of it.
QRect heldToTheMonitor(QRect place, const QFileDialog &picker)
{
    const QScreen *screen = QGuiApplication::screenAt(place.center());
    if (screen == nullptr)
        screen = picker.screen();
    if (screen == nullptr)
        return place;
    const QWidget *opener = picker.parentWidget() != nullptr ? picker.parentWidget()->window() : nullptr;
    const QWindow *native = opener != nullptr ? opener->windowHandle() : nullptr;
    const QMargins frame = native != nullptr ? native->frameMargins() : QMargins();
    const QRect room = screen->availableGeometry().marginsRemoved(frame);
    place.setWidth(qMin(place.width(), room.width()));
    place.setHeight(qMin(place.height(), room.height()));
    if (place.right() > room.right())
        place.moveRight(room.right());
    if (place.bottom() > room.bottom())
        place.moveBottom(room.bottom());
    if (place.left() < room.left())
        place.moveLeft(room.left());
    if (place.top() < room.top())
        place.moveTop(room.top());
    return place;
}

// **Open picture and Open folder, each with a record of its own** (6.5.1.1):
// where it was left and how large, how wide its list of places was, each
// column's width and which columns showed. **The place is the window inside
// its frame**, put back exactly: Qt's own saved bytes put a picker back
// before the desktop has said how tall its title bar is, and on this
// desktop that set it one title bar lower every time it opened.
void aPickerOfItsOwn(QFileDialog &picker, const Settings &settings, const QString &name,
                     bool itShowsSizes)
{
    picker.setOption(QFileDialog::DontUseNativeDialog, true);

    // **Details to begin with, and after that the view last used**
    // (6.5.1.1.1): the record holds which of the two the person left it in.
    // Qt keeps a view of its own, shared by every picker of every program
    // built with it, so a picker with no record of ours yet is told.
    const QByteArray record = settings.theRecordOfThePicker(name);
    if (!record.isEmpty())
        picker.restoreState(record);
    else
        picker.setViewMode(QFileDialog::Detail);

    // The places are this program's own, after the record: Qt keeps a list
    // of them in it, and a place added to the person's desktop since then
    // must be there too (6.5.1.1).
    picker.setSidebarUrls(PlacesHere::everyPlaceAPickerShows());

    const int percent = chrono_viewer::programScale();
    const QRect place = settings.thePlaceOfThePicker(name);
    if (place.isValid()) {
        picker.setGeometry(heldToTheMonitor(place, picker));
    } else {
        // Grown with the program's size, and never larger than the monitor
        // it opens on: at a large size on a small screen it would otherwise
        // open with its buttons below the bottom of the screen.
        const QSize theFirstSize(kTheFirstWidth * percent / 100, kTheFirstHeight * percent / 100);
        const QRect theFirstPlace = heldToTheMonitor(
            QRect(QPoint(0, 0), theFirstSize - theFrameAround(picker.parentWidget())), picker);
        picker.resize(theFirstPlace.size());
    }

    // **The list of places first stands at its own width**; after that, at
    // whatever width the person left it, which the record holds.
    if (record.isEmpty()) {
        if (QLayout *whole = picker.layout())
            whole->activate();
        if (auto *divider = picker.findChild<QSplitter *>(QStringLiteral("splitter"));
            divider != nullptr && divider->count() >= 2 && divider->width() > 0) {
            const int places = qMin(kThePlacesFirstWidth * percent / 100, divider->width() / 2);
            divider->setSizes({places, divider->width() - places});
        }
    }

    // **A folder has no size to show**, so Open folder never shows that
    // column; Open picture shows it unless the person hid it. **Qt keeps a
    // record of the columns of its own**, shared by every picker of every
    // program built with it, so a picker that has no record of ours yet
    // starts with every column showing rather than with what another
    // picker last left there.
    if (auto *details = picker.findChild<QTreeView *>(QStringLiteral("treeView"))) {
        QHeaderView *columns = details->header();
        if (record.isEmpty()) {
            for (int column = 0; column < columns->count(); ++column)
                columns->showSection(column);
        }
        if (!itShowsSizes)
            columns->hideSection(kTheSizeColumn);
    }
}

void andKeepItsRecord(const QFileDialog &picker, Settings &settings, const QString &name)
{
    settings.setThePlaceOfThePicker(name, picker.geometry());
    settings.setTheRecordOfThePicker(name, picker.saveState());
}

// Where a picker opens: the folder it was given, and the last folder the
// person picked when it was given none. A folder that is no longer there
// is no use to anybody, so it is passed over.
QString whereItOpens(const QString &asked, const Settings &settings)
{
    if (!asked.isEmpty() && QDir(asked).exists())
        return asked;

    const QString last = settings.theLastFolderPicked();
    if (!last.isEmpty() && QDir(last).exists())
        return last;

    // **Never the program's own folder** (6.5.1.1, the owner's words of 19
    // November 2026): with no folder known, a picker opens where pictures
    // are — on Windows the person's own Pictures folder, as Windows names
    // it; elsewhere the home folder (13.9). It is always named here, never
    // left to Qt, which would take the folder the program was started in.
#ifdef Q_OS_WIN
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (!pictures.isEmpty() && QDir(pictures).exists())
        return pictures;
#endif
    return QDir::homePath();
}

} // namespace

namespace FilePickers {

QString whereTheProgramsAre()
{
#ifdef Q_OS_WIN
    // Windows says where it keeps them; the usual place is the answer when
    // it says nothing.
    const QString said = qEnvironmentVariable("ProgramFiles");
    if (!said.isEmpty() && QDir(said).exists())
        return said;
    return QStringLiteral("C:/Program Files");
#else
    // Nearly every program on a Linux machine has its program file here.
    // Where a machine is laid out differently, the picker simply opens
    // where it last was.
    const QString usual = QStringLiteral("/usr/bin");
    if (QDir(usual).exists())
        return usual;
    return QString();
#endif
}

FolderChosen askForAFolder(QWidget *parent, Settings &settings, const QString &startIn)
{
    FolderChosen chosen;

    QFileDialog picker(parent, saying(QT_TRANSLATE_NOOP("FilePickers", "Open folder")));
    picker.setFileMode(QFileDialog::Directory);
    picker.setOption(QFileDialog::ShowDirsOnly, true);
    aPickerOfItsOwn(picker, settings, QLatin1String(RememberedWindow::kTheFolderPicker), false);

    const QString where = whereItOpens(startIn, settings);
    if (!where.isEmpty())
        picker.setDirectory(where);

    // **The tick box of its own**, which the desktop's picker could never
    // have held. It comes up as the person last left it.
    auto *alsoBelow = new QCheckBox(saying(QT_TRANSLATE_NOOP("FilePickers", "Include sub-folders")), &picker);
    alsoBelow->setObjectName(QStringLiteral("include_sub_folders"));
    alsoBelow->setChecked(settings.includeSubFolders());

    // Qt's own picker lays itself out in a grid, and a row under everything
    // is where a window of this kind puts a choice of its own. Where it is
    // laid out some other way — a Qt we have not met — the box is added to
    // whatever layout there is, so it is never lost.
    if (auto *grid = qobject_cast<QGridLayout *>(picker.layout()))
        grid->addWidget(alsoBelow, grid->rowCount(), 0, 1, grid->columnCount());
    else if (QLayout *any = picker.layout())
        any->addWidget(alsoBelow);

    const int said = picker.exec();
    andKeepItsRecord(picker, settings, QLatin1String(RememberedWindow::kTheFolderPicker));

    // The tick box is remembered whatever they pressed: it is how they want
    // to open folders, not part of this one answer.
    settings.setIncludeSubFolders(alsoBelow->isChecked());
    chosen.includingSubFolders = alsoBelow->isChecked();

    if (said != QDialog::Accepted)
        return chosen;

    const QStringList picked = picker.selectedFiles();
    if (picked.isEmpty())
        return chosen;

    chosen.folder = picked.first();
    if (!chosen.folder.isEmpty())
        settings.setTheLastFolderPicked(chosen.folder);
    return chosen;
}

QString askForAPicture(QWidget *parent, Settings &settings, const QString &startIn)
{
    QFileDialog picker(parent, saying(QT_TRANSLATE_NOOP("FilePickers", "Open picture")));
    picker.setFileMode(QFileDialog::ExistingFile);
    aPickerOfItsOwn(picker, settings, QLatin1String(RememberedWindow::kThePicturePicker), true);

    const QString where = whereItOpens(startIn, settings);
    if (!where.isEmpty())
        picker.setDirectory(where);

    const int said = picker.exec();
    andKeepItsRecord(picker, settings, QLatin1String(RememberedWindow::kThePicturePicker));

    if (said != QDialog::Accepted)
        return QString();

    const QStringList picked = picker.selectedFiles();
    if (picked.isEmpty())
        return QString();

    // The folder it came from is the one the next picker opens at, so
    // picking a picture and then a folder stays in the same place.
    const QString chosen = picked.first();
    const QString itsFolder = QFileInfo(chosen).absolutePath();
    if (!itsFolder.isEmpty())
        settings.setTheLastFolderPicked(itsFolder);
    return chosen;
}

QString askForAProgram(QWidget *parent, Settings &settings)
{
    QFileDialog picker(parent, saying(QT_TRANSLATE_NOOP("FilePickers", "Choose a player")));
    picker.setFileMode(QFileDialog::ExistingFile);
    thisIsOurOwnWindow(picker, settings, QLatin1String(RememberedWindow::kThePlayerPicker));

    // **Where this person keeps their players**: the folder they last took
    // one from, and the machine's own place for programs until they have
    // taken one. A remembered folder that is no longer there is passed
    // over, so the picker never opens at nothing.
    //
    // The folder is remembered of itself, and not read off the window's
    // size: a picker that had merely been opened and cancelled once had a
    // size written down, and opening it on that would have sent it to
    // wherever the program happened to be started from.
    QString where = settings.theLastProgramFolder();
    if (where.isEmpty() || !QDir(where).exists())
        where = whereTheProgramsAre();
    if (!where.isEmpty())
        picker.setDirectory(where);

    const int said = picker.exec();
    andRememberIt(picker, settings, QLatin1String(RememberedWindow::kThePlayerPicker));

    if (said != QDialog::Accepted)
        return QString();

    const QStringList picked = picker.selectedFiles();
    if (picked.isEmpty())
        return QString();

    const QString chosen = picked.first();
    const QString itsFolder = QFileInfo(chosen).absolutePath();
    if (!itsFolder.isEmpty())
        settings.setTheLastProgramFolder(itsFolder);
    return chosen;
}

} // namespace FilePickers
