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

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// test_languages.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: US English primary, UK English a translation, sorted by name, switched at once
// v1.0.1: Dutch is inside the program, and speaks with Qt's own words too
// v1.0.0: Initial release

class TestLanguages : public QObject
{
    Q_OBJECT

private slots:
    void us_english_is_always_there()
    {
        QTemporaryDir empty;
        QVERIFY(empty.isValid());
        QCOMPARE(languagesFoundIn(empty.path()), QStringList({QStringLiteral("en_US")}));
        QCOMPARE(languagesFoundIn(empty.filePath(QStringLiteral("not-there"))), QStringList({QStringLiteral("en_US")}));
    }

    // **In the alphabetical order of their names** (13.3).
    void every_translation_file_in_the_folder_is_a_language_sorted_by_name()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        for (const char *name : {"chrono-viewer_nl.qm", "chrono-viewer_de.qm", "something-else_fr.qm", "chrono-viewer_es.ts"}) {
            QFile file(folder.filePath(QString::fromLatin1(name)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QCOMPARE(languagesFoundIn(folder.path()),
                 QStringList({QStringLiteral("de"), QStringLiteral("en_US"), QStringLiteral("nl")}));
    }

    void a_person_starts_in_the_system_language_only_when_it_ships()
    {
        const QStringList shipped{QStringLiteral("en_GB"), QStringLiteral("en_US"), QStringLiteral("nl"),
                                  QStringLiteral("pt_BR")};
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("nl_BE"))), QStringLiteral("nl"));
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("pt_BR"))), QStringLiteral("pt_BR"));
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("fr_FR"))), QStringLiteral("en_US"));
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("en_GB"))), QStringLiteral("en_GB"));
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("en_US"))), QStringLiteral("en_US"));
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("en_AU"))), QStringLiteral("en_US"));
        QCOMPARE(theLanguageToBeginWith({QStringLiteral("en_US")}, QLocale(QStringLiteral("nl_NL"))), QStringLiteral("en_US"));
    }

    // **Inside the program** (2.12): the two Englishes and Dutch, by name.
    void the_languages_are_inside_the_program()
    {
        QCOMPARE(whereTheTranslationsAre(), QStringLiteral(":/translations"));
        QCOMPARE(languagesFoundIn(whereTheTranslationsAre()),
                 QStringList({QStringLiteral("en_GB"), QStringLiteral("en_US"), QStringLiteral("nl")}));
    }

    // **A language switches at once** (13.3), Qt's own words with it, and US
    // English puts the program back in its own words.
    void a_language_switches_at_once_and_back()
    {
        QVERIFY(switchToTheLanguage(QStringLiteral("nl")));
        QCOMPARE(theLanguageInUse(), QStringLiteral("nl"));
        QCOMPARE(QCoreApplication::translate("FilePickers", "Open folder"), QStringLiteral("Map openen"));
        QCOMPARE(QCoreApplication::translate("MainWindow", "&File"), QStringLiteral("&Bestand"));
        QCOMPARE(QCoreApplication::translate("QFileDialog", "Look in:"), QStringLiteral("Zoeken in:"));

        QVERIFY(switchToTheLanguage(QStringLiteral("en_GB")));
        QCOMPARE(theLanguageInUse(), QStringLiteral("en_GB"));
        QCOMPARE(QCoreApplication::translate("FilePickers", "Open folder"), QStringLiteral("Open folder"));
        QCOMPARE(QCoreApplication::translate("QFileDialog", "Look in:"), QStringLiteral("Look in:"));

        QVERIFY(switchToTheLanguage(QStringLiteral("en_US")));
        QCOMPARE(theLanguageInUse(), QStringLiteral("en_US"));
        QCOMPARE(QCoreApplication::translate("MainWindow", "&File"), QStringLiteral("&File"));
    }

    // A language that is not inside the program leaves the one in use.
    void a_missing_language_leaves_the_one_in_use()
    {
        QVERIFY(switchToTheLanguage(QStringLiteral("nl")));
        QVERIFY(!switchToTheLanguage(QStringLiteral("fr")));
        QCOMPARE(theLanguageInUse(), QStringLiteral("nl"));
        QCOMPARE(QCoreApplication::translate("FilePickers", "Open folder"), QStringLiteral("Map openen"));
        QVERIFY(switchToTheLanguage(QStringLiteral("en_US")));
    }

    void each_language_is_named_in_itself()
    {
        QCOMPARE(theNameOfTheLanguage(QStringLiteral("en_US")), QStringLiteral("English (United States)"));
        QCOMPARE(theNameOfTheLanguage(QStringLiteral("en_GB")), QStringLiteral("English (United Kingdom)"));
        QCOMPARE(theNameOfTheLanguage(QStringLiteral("nl")), QStringLiteral("Nederlands"));
        QCOMPARE(theNameOfTheLanguage(QStringLiteral("de")), QStringLiteral("Deutsch"));
    }
};

QTEST_MAIN(TestLanguages)
#include "test_languages.moc"
