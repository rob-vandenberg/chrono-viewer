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
#include "remembered_window.h"
#include "settings.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QLayout>
#include <QWidget>

// --- Version ------------------------------------------------------------
// file_pickers.cpp 1.0.2

// --- Version history ----------------------------------------------------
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

    return QString();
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

    QFileDialog picker(parent, saying("Open folder"));
    picker.setFileMode(QFileDialog::Directory);
    picker.setOption(QFileDialog::ShowDirsOnly, true);
    thisIsOurOwnWindow(picker, settings, QLatin1String(RememberedWindow::kTheFolderPicker));

    const QString where = whereItOpens(startIn, settings);
    if (!where.isEmpty())
        picker.setDirectory(where);

    // **The tick box of its own**, which the desktop's picker could never
    // have held. It comes up as the person last left it.
    auto *alsoBelow = new QCheckBox(saying("Include sub-folders"), &picker);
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
    andRememberIt(picker, settings, QLatin1String(RememberedWindow::kTheFolderPicker));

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
    QFileDialog picker(parent, saying("Open picture"));
    picker.setFileMode(QFileDialog::ExistingFile);
    thisIsOurOwnWindow(picker, settings, QLatin1String(RememberedWindow::kThePicturePicker));

    const QString where = whereItOpens(startIn, settings);
    if (!where.isEmpty())
        picker.setDirectory(where);

    const int said = picker.exec();
    andRememberIt(picker, settings, QLatin1String(RememberedWindow::kThePicturePicker));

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
    QFileDialog picker(parent, saying("Choose a player"));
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
