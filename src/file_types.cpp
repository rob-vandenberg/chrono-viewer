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


#include "file_types.h"

#include "folder_lister.h"

#include <QCoreApplication>

#ifdef Q_OS_WIN
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#endif

// --- Version ------------------------------------------------------------
// file_types.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Each kind of picture carries the program's own icon, so Open with shows it
// v1.0.1: The open command is built by hand, since `arg` fills in Windows' own place marker
// v1.0.0: Initial release

bool thereIsAFileTypesPage()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

QString theOpenCommandFor(const QString &program)
{
    // **Built by hand and not with `arg`**: `arg` has no escape for a `%`,
    // so a `%%1` in a pattern would be filled in with the program's own
    // path and Windows would hand the program its own name instead of the
    // picture. The `%1` here is Windows' own place marker for the file, and
    // nothing of ours ever fills it in.
    if (program.isEmpty())
        return QString();
    return QLatin1Char('"') + program + QLatin1String("\" \"%1\"");
}

QString theIconOfAKindFor(const QString &program)
{
    if (program.isEmpty())
        return QString();
    return QLatin1Char('"') + program + QLatin1String("\",0");
}

QStringList thePictureTypesOffered()
{
    QStringList endings = endingsWeCanOpen();
    endings.sort();
    return endings;
}

#ifdef Q_OS_WIN

namespace {

// Everything this program writes stands under the person's own part of the
// registry: nothing of the machine is touched, and nothing needs the rights
// of an administrator.
const QString &oursInTheRegistry()
{
    static const QString it = QStringLiteral("HKEY_CURRENT_USER\\Software\\Classes");
    return it;
}

// The name this program's own kind of file is kept under, one for each
// ending, as Windows asks: a program's name, a dot, and the ending.
QString ourKindFor(const QString &ending)
{
    return QStringLiteral("ChronoViewer.AssocFile.") + ending.toUpper();
}

} // namespace

bool registerTheseTypes(const QStringList &endings, QString *why)
{
    const QString program = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    if (program.isEmpty()) {
        if (why != nullptr)
            *why = QString();
        return false;
    }

    const QString opens = theOpenCommandFor(program);
    const QString itsName = QFileInfo(program).fileName();

    // The program itself, once: what it is called, what it opens a file
    // with, and which types it says it can open. This is what puts it in
    // Windows' own Open with list.
    QSettings ours(oursInTheRegistry() + QStringLiteral("\\Applications\\") + itsName,
                   QSettings::NativeFormat);
    ours.setValue(QStringLiteral("FriendlyAppName"), QStringLiteral("Chrono Viewer"));
    ours.setValue(QStringLiteral("shell/open/command/Default"), opens);

    QStringList supported;
    for (const QString &ending : endings)
        supported << QStringLiteral(".") + ending.toLower();
    QSettings types(oursInTheRegistry() + QStringLiteral("\\Applications\\") + itsName
                        + QStringLiteral("\\SupportedTypes"),
                    QSettings::NativeFormat);
    for (const QString &one : supported)
        types.setValue(one, QString());

    // And then each type: a kind of its own that says how this program
    // opens it, and the type pointed at that kind as **one of** the
    // programs that can open it. **The type's own default is never
    // written**: which program really opens a type is Windows' to guard,
    // and the page says so in one line (13.6, 17.2.2).
    for (const QString &ending : endings) {
        const QString kind = ourKindFor(ending);

        QSettings ourKind(oursInTheRegistry() + QStringLiteral("\\") + kind, QSettings::NativeFormat);
        ourKind.setValue(QStringLiteral("Default"), QStringLiteral("Chrono Viewer picture"));
        ourKind.setValue(QStringLiteral("shell/open/command/Default"), opens);
        ourKind.setValue(QStringLiteral("DefaultIcon/Default"), theIconOfAKindFor(program));
        ourKind.sync();
        if (ourKind.status() != QSettings::NoError) {
            if (why != nullptr)
                *why = QString();
            return false;
        }

        QSettings theType(oursInTheRegistry() + QStringLiteral("\\.") + ending.toLower()
                              + QStringLiteral("\\OpenWithProgids"),
                          QSettings::NativeFormat);
        theType.setValue(kind, QString());
        theType.sync();
        if (theType.status() != QSettings::NoError) {
            if (why != nullptr)
                *why = QString();
            return false;
        }
    }

    ours.sync();
    types.sync();
    const bool itWorked = ours.status() == QSettings::NoError && types.status() == QSettings::NoError;
    if (!itWorked && why != nullptr)
        *why = QString();
    return itWorked;
}

#else

bool registerTheseTypes(const QStringList &, QString *why)
{
    // There is no such page on this machine (13.6), so nothing ever asks.
    if (why != nullptr)
        *why = QString();
    return false;
}

#endif
