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

#include "appearance.h"
#include "language_switch.h"

#include <QApplication>
#include <QLabel>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_languages.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The language switch of application-requirements.md 8: showLanguage, showTranslated, :/i18n
// v1.0.0: Initial release

using namespace chrono_viewer;

class TestLanguages : public QObject
{
    Q_OBJECT

private slots:
    void every_language_is_named_in_its_own_words();
    void the_computers_language_is_the_first_when_the_program_has_it();
    void a_language_this_copy_has_not_got_shows_us_english();
    void a_text_shown_translated_follows_the_language_at_once();
    void cleanup();
};

void TestLanguages::cleanup()
{
    showLanguage(QStringLiteral("en_US"));
}

void TestLanguages::every_language_is_named_in_its_own_words()
{
    // application-requirements.md 8.1 item 2.
    QStringList names;
    for (const Appearance::Language &language : Appearance::languages())
        names << language.name;
    QCOMPARE(names, QStringList({QStringLiteral("English (United Kingdom)"),
                                 QStringLiteral("English (United States)"), QStringLiteral("Nederlands")}));
}

void TestLanguages::the_computers_language_is_the_first_when_the_program_has_it()
{
    // 8.1 item 8.
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("nl_NL")), QStringLiteral("nl"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("nl_BE")), QStringLiteral("nl"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("en_GB")), QStringLiteral("en_GB"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("en_AU")), QStringLiteral("en_US"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("fr_FR")), QStringLiteral("en_US"));
}

void TestLanguages::a_language_this_copy_has_not_got_shows_us_english()
{
    QCOMPARE(Appearance::knownLanguage(QStringLiteral("fr")), QStringLiteral("en_US"));
    QCOMPARE(Appearance::knownLanguage(QStringLiteral("nl")), QStringLiteral("nl"));
}

void TestLanguages::a_text_shown_translated_follows_the_language_at_once()
{
    // Every text says itself again the moment another language is shown
    // (8.1 item 5), from the translations inside the program (:/i18n).
    QLabel label;
    showTranslated(&label, [&label] { label.setText(QCoreApplication::translate("SettingsWindow", "General")); });
    QCOMPARE(label.text(), QStringLiteral("General"));
    showLanguage(QStringLiteral("nl"));
    QCoreApplication::processEvents();
    QCOMPARE(label.text(), QCoreApplication::translate("SettingsWindow", "General"));
    QVERIFY2(label.text() != QStringLiteral("General"), "the Dutch translation was not shown");
    showLanguage(QStringLiteral("en_US"));
    QCoreApplication::processEvents();
    QCOMPARE(label.text(), QStringLiteral("General"));
}

QTEST_MAIN(TestLanguages)

#include "test_languages.moc"
