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
#include <QList>
#include <QPointer>
#include <QTranslator>

#include <algorithm>

// --- Version ------------------------------------------------------------
// languages.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: US English is the program's own, UK English a translation; a language switches at once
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

// The translators of the language in use, owned by the application, so they
// go with it. Nothing while US English is in use.
QPointer<QTranslator> &ourWordsInUse()
{
    static QPointer<QTranslator> ours;
    return ours;
}

QPointer<QTranslator> &qtsWordsInUse()
{
    static QPointer<QTranslator> qts;
    return qts;
}

QList<QPointer<QTranslator>> &keptOnTop()
{
    static QList<QPointer<QTranslator>> onTop;
    return onTop;
}

void takeAway(QPointer<QTranslator> &translator)
{
    if (translator.isNull())
        return;
    QCoreApplication::removeTranslator(translator);
    translator->deleteLater();
    translator.clear();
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
    std::sort(codes.begin(), codes.end(), [](const QString &one, const QString &other) {
        return QString::localeAwareCompare(theNameOfTheLanguage(one), theNameOfTheLanguage(other)) < 0;
    });
    return codes;
}

QString whereTheTranslationsAre()
{
    return QStringLiteral(":/translations");
}

bool switchToTheLanguage(const QString &code)
{
    QCoreApplication *application = QCoreApplication::instance();
    if (application == nullptr)
        return false;

    // The new language is read before anything is taken away, so a language
    // that is not there leaves the one in use as it was.
    QPointer<QTranslator> ours;
    QPointer<QTranslator> qts;
    if (code != QLatin1String(kEnglish)) {
        ours = new QTranslator(application);
        if (!ours->load(QStringLiteral("chrono-viewer_") + code, whereTheTranslationsAre())) {
            delete ours;
            return false;
        }
        qts = new QTranslator(application);
        if (!qts->load(QStringLiteral("qtbase_") + code, whereTheTranslationsAre())) {
            delete qts;
            qts.clear();
        }
    }

    takeAway(qtsWordsInUse());
    takeAway(ourWordsInUse());

    // Qt asks the translator installed last first: Qt's own words, then
    // ours, then whatever must stay on top. A translation with no word that
    // differs yet — UK English, as it ships now — is put in use all the
    // same, and Qt merely says it holds nothing.
    if (!qts.isNull())
        QCoreApplication::installTranslator(qts);
    if (!ours.isNull())
        QCoreApplication::installTranslator(ours);
    qtsWordsInUse() = qts;
    ourWordsInUse() = ours;
    for (const QPointer<QTranslator> &one : keptOnTop()) {
        if (one.isNull())
            continue;
        QCoreApplication::removeTranslator(one);
        QCoreApplication::installTranslator(one);
    }

    keepTheLanguageInUse(code);
    return true;
}

void keepThisTranslatorOnTop(QTranslator *translator)
{
    if (translator == nullptr)
        return;
    keptOnTop().append(translator);
    QCoreApplication::installTranslator(translator);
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
    // **The two Englishes by their countries** (13.3), so that sorted by
    // name they stand side by side. Each language is named in itself, so
    // these are never translated.
    if (code == QLatin1String(kEnglish))
        return QStringLiteral("English (United States)");
    if (code == QLatin1String("en_GB"))
        return QStringLiteral("English (United Kingdom)");
    QString name = QLocale(code).nativeLanguageName();
    if (name.isEmpty())
        return code;
    name[0] = name[0].toUpper();
    return name;
}
