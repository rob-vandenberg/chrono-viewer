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

#include "languages.h"

#include <QCoreApplication>
#include <QDir>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// languages.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The languages are inside the program, with Qt's own words beside each
// v1.0.0: Initial release

namespace {

QStringList &theShipped()
{
    static QStringList shipped{QString::fromLatin1(kEnglish)};
    return shipped;
}

QString &theInUse()
{
    static QString inUse = QString::fromLatin1(kEnglish);
    return inUse;
}

} // namespace

QStringList languagesFoundIn(const QString &folder)
{
    QStringList codes{QString::fromLatin1(kEnglish)};
    const QStringList files = QDir(folder).entryList({QStringLiteral("chrono-viewer_*.qm")}, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        const QString code = file.mid(int(qstrlen("chrono-viewer_")), file.size() - int(qstrlen("chrono-viewer_")) - 3);
        if (!code.isEmpty() && !codes.contains(code))
            codes.append(code);
    }
    return codes;
}

QString whereTheTranslationsAre()
{
    return QStringLiteral(":/translations");
}

bool putTheLanguageInUse(const QString &code, QTranslator &ours, QTranslator &qts)
{
    if (code == QLatin1String(kEnglish))
        return false;
    if (!ours.load(QStringLiteral("chrono-viewer_") + code, whereTheTranslationsAre())
        || !QCoreApplication::installTranslator(&ours))
        return false;
    if (qts.load(QStringLiteral("qtbase_") + code, whereTheTranslationsAre()))
        QCoreApplication::installTranslator(&qts);
    return true;
}

void keepTheLanguagesThatShip(const QStringList &codes)
{
    theShipped() = codes.isEmpty() ? QStringList{QString::fromLatin1(kEnglish)} : codes;
}

QStringList theLanguagesThatShip()
{
    return theShipped();
}

QString theLanguageToBeginWith(const QStringList &shipped, const QLocale &system)
{
    // The whole name first ("pt_BR"), then the language alone ("pt").
    const QString whole = system.name();
    if (shipped.contains(whole))
        return whole;
    const QString alone = whole.section(QLatin1Char('_'), 0, 0);
    if (shipped.contains(alone))
        return alone;
    return QString::fromLatin1(kEnglish);
}

void keepTheLanguageInUse(const QString &code)
{
    theInUse() = code;
}

QString theLanguageInUse()
{
    return theInUse();
}

QString theNameOfTheLanguage(const QString &code)
{
    // Qt names the English of no country in particular after one country;
    // the program's own language is simply English.
    if (code == QLatin1String(kEnglish))
        return QStringLiteral("English");
    QString name = QLocale(code).nativeLanguageName();
    if (name.isEmpty())
        return code;
    name[0] = name[0].toUpper();
    return name;
}
