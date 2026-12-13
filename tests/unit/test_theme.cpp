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
#include "scaled_style.h"
#include "settings.h"
#include "theme.h"

#include <QApplication>
#include <QComboBox>
#include <QMenu>
#include <QStyle>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_theme.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The theme copied from Chrono IP Scanner: the 51 colours, light, dark and system, --dark and --light
// v1.0.0: Initial release

using namespace chrono_viewer;

class TestTheme : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void every_name_is_written_and_read_back();
    void a_name_nobody_wrote_on_purpose_follows_the_system();
    void the_table_has_its_fifty_one_colours_in_both_themes();
    void the_dark_theme_colours_every_window_and_every_menu();
    void a_theme_asked_for_at_the_start_wins_over_the_kept_one();
    void the_buttons_carry_icons_on_linux_alone();

private:
    QTemporaryDir m_folder;
};

void TestTheme::initTestCase()
{
    QVERIFY(m_folder.isValid());
    // Never the person's own settings file.
    qputenv(Settings::settingsFileVariable(), m_folder.filePath(QStringLiteral("settings.ini")).toUtf8());
}

void TestTheme::every_name_is_written_and_read_back()
{
    // The values of application-requirements.md 13.2: light, dark, system.
    QCOMPARE(themeName(Theme::Light), QStringLiteral("light"));
    QCOMPARE(themeName(Theme::Dark), QStringLiteral("dark"));
    QCOMPARE(themeName(Theme::System), QStringLiteral("system"));
    for (const Theme theme : {Theme::Light, Theme::Dark, Theme::System})
        QCOMPARE(themeFromName(themeName(theme)), theme);
}

void TestTheme::a_name_nobody_wrote_on_purpose_follows_the_system()
{
    QCOMPARE(themeFromName(QStringLiteral("purple")), Theme::System);
    QCOMPARE(themeFromName(QString()), Theme::System);
}

void TestTheme::the_table_has_its_fifty_one_colours_in_both_themes()
{
    // application-requirements.md 9.2: 51 colours, each in both themes.
    QCOMPARE(int(ThemeColour::Danger) + 1, 51);
    for (int name = 0; name <= int(ThemeColour::Danger); ++name) {
        QVERIFY(themeColour(ThemeColour(name), false).isValid());
        QVERIFY(themeColour(ThemeColour(name), true).isValid());
    }
    QVERIFY(themeColour(ThemeColour::Window, true) != themeColour(ThemeColour::Window, false));
}

void TestTheme::the_dark_theme_colours_every_window_and_every_menu()
{
    Settings settings;
    Appearance appearance(settings, Theme::Dark);
    QVERIFY(qobject_cast<ScaledStyle *>(QApplication::style()) != nullptr);
    QCOMPARE(QApplication::palette().color(QPalette::Window), themeColour(ThemeColour::Window, true));
    // Every menu and every dropdown list has menu_base (9.3.6).
    QMenu menu;
    QCOMPARE(QApplication::palette(&menu).color(QPalette::Window), themeColour(ThemeColour::MenuBase, true));
    appearance.setTheme(Theme::Light);
    QCOMPARE(QApplication::palette().color(QPalette::Window), themeColour(ThemeColour::Window, false));
    QVERIFY(!usesDarkColours());
}

void TestTheme::a_theme_asked_for_at_the_start_wins_over_the_kept_one()
{
    // --dark and --light show that theme for the run; the kept one stays
    // until the settings are saved (9.2).
    Settings settings;
    settings.setTheme(Theme::Light);
    {
        Appearance appearance(settings, Theme::Dark);
        QCOMPARE(appearance.theme(), Theme::Dark);
        QVERIFY(usesDarkColours());
    }
    QCOMPARE(settings.theme(), Theme::Light);
}

void TestTheme::the_buttons_carry_icons_on_linux_alone()
{
    // application-requirements.md 5.1 item 3.
    const int hasIcons = QApplication::style()->styleHint(QStyle::SH_DialogButtonBox_ButtonsHaveIcons);
#ifdef Q_OS_WIN
    QCOMPARE(hasIcons, 0);
#else
    QCOMPARE(hasIcons, 1);
#endif
}

QTEST_MAIN(TestTheme)

#include "test_theme.moc"
