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
// test_languages.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: Dutch is inside the program, and speaks with Qt's own words too
// v1.0.0: Initial release

class TestLanguages : public QObject
{
    Q_OBJECT

private slots:
    void english_is_always_there_and_first()
    {
        QTemporaryDir empty;
        QVERIFY(empty.isValid());
        QCOMPARE(languagesFoundIn(empty.path()), QStringList({QStringLiteral("en")}));
        QCOMPARE(languagesFoundIn(empty.filePath(QStringLiteral("not-there"))), QStringList({QStringLiteral("en")}));
    }

    void every_translation_file_beside_the_program_is_a_language()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        for (const char *name : {"chrono-viewer_nl.qm", "chrono-viewer_de.qm", "something-else_fr.qm", "chrono-viewer_es.ts"}) {
            QFile file(folder.filePath(QString::fromLatin1(name)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QCOMPARE(languagesFoundIn(folder.path()),
                 QStringList({QStringLiteral("en"), QStringLiteral("de"), QStringLiteral("nl")}));
    }

    void a_person_starts_in_the_system_language_only_when_it_ships()
    {
        const QStringList shipped{QStringLiteral("en"), QStringLiteral("nl"), QStringLiteral("pt_BR")};
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("nl_BE"))), QStringLiteral("nl"));
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("pt_BR"))), QStringLiteral("pt_BR"));
        QCOMPARE(theLanguageToBeginWith(shipped, QLocale(QStringLiteral("fr_FR"))), QStringLiteral("en"));
        QCOMPARE(theLanguageToBeginWith({QStringLiteral("en")}, QLocale(QStringLiteral("nl_NL"))), QStringLiteral("en"));
    }

    // **Dutch is inside the program** (2.12): nothing beside it is needed.
    void dutch_is_inside_the_program()
    {
        QCOMPARE(whereTheTranslationsAre(), QStringLiteral(":/translations"));
        QCOMPARE(languagesFoundIn(whereTheTranslationsAre()), QStringList({QStringLiteral("en"), QStringLiteral("nl")}));
    }

    // **With Dutch chosen, the program and Qt's own windows both speak it**:
    // our words, and the words of Qt's file picker.
    void dutch_in_use_speaks_for_the_program_and_for_qt()
    {
        QTranslator ours;
        QTranslator qts;
        QVERIFY(putTheLanguageInUse(QStringLiteral("nl"), ours, qts));
        QCOMPARE(QCoreApplication::translate("FilePickers", "Open folder"), QStringLiteral("Map openen"));
        QCOMPARE(QCoreApplication::translate("MainWindow", "&File"), QStringLiteral("&Bestand"));
        QCOMPARE(QCoreApplication::translate("QFileDialog", "Look in:"), QStringLiteral("Zoeken in:"));
        QCoreApplication::removeTranslator(&qts);
        QCoreApplication::removeTranslator(&ours);
    }

    // English is the program's own: nothing is looked for or put in use, and
    // a language that is not inside the program is not either.
    void english_and_a_missing_language_put_nothing_in_use()
    {
        QTranslator ours;
        QTranslator qts;
        QVERIFY(!putTheLanguageInUse(QStringLiteral("en"), ours, qts));
        QVERIFY(!putTheLanguageInUse(QStringLiteral("fr"), ours, qts));
        QVERIFY(ours.isEmpty());
        QVERIFY(qts.isEmpty());
        QCOMPARE(QCoreApplication::translate("FilePickers", "Open folder"), QStringLiteral("Open folder"));
    }

    void each_language_is_named_in_itself()
    {
        QCOMPARE(theNameOfTheLanguage(QStringLiteral("en")), QStringLiteral("English"));
        QCOMPARE(theNameOfTheLanguage(QStringLiteral("nl")), QStringLiteral("Nederlands"));
        QCOMPARE(theNameOfTheLanguage(QStringLiteral("de")), QStringLiteral("Deutsch"));
    }
};

QTEST_MAIN(TestLanguages)
#include "test_languages.moc"
