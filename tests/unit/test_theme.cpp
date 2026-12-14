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
#include <QScrollBar>
#include <QStyleOptionSlider>
#include <QStyle>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_theme.cpp 2.0.81

// --- Version history ----------------------------------------------------
// v2.0.81: A scroll bar has no arrows, and its handle and pages share its whole length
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
    void a_scroll_bar_has_no_arrows_and_its_parts_share_its_length();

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

void TestTheme::a_scroll_bar_has_no_arrows_and_its_parts_share_its_length()
{
    // application-requirements.md 2.6: no arrows at the ends; the groove is the whole bar, and the handle with the
    // two pages fills it from end to end, so a click anywhere lands on a part that is drawn.
    Settings settings;
    Appearance appearance(settings, Theme::Dark);
    QScrollBar bar(Qt::Vertical);
    bar.resize(18, 300);
    bar.setRange(0, 900);
    bar.setPageStep(100);
    bar.setValue(450);
    QStyleOptionSlider option;
    option.initFrom(&bar);
    option.subControls = QStyle::SC_All;
    option.orientation = Qt::Vertical;
    option.minimum = bar.minimum();
    option.maximum = bar.maximum();
    option.sliderPosition = bar.value();
    option.sliderValue = bar.value();
    option.pageStep = bar.pageStep();
    option.singleStep = bar.singleStep();
    const QStyle *style = QApplication::style();
    const auto part = [&](QStyle::SubControl which) {
        return style->subControlRect(QStyle::CC_ScrollBar, &option, which, &bar);
    };
    QVERIFY(part(QStyle::SC_ScrollBarSubLine).isEmpty());
    QVERIFY(part(QStyle::SC_ScrollBarAddLine).isEmpty());
    QCOMPARE(part(QStyle::SC_ScrollBarGroove), bar.rect());
    const QRect handle = part(QStyle::SC_ScrollBarSlider);
    QCOMPARE(handle.height(), 30);  // a page of 100 in 1000 is a tenth of 300
    QCOMPARE(part(QStyle::SC_ScrollBarSubPage).top(), 0);
    QCOMPARE(part(QStyle::SC_ScrollBarSubPage).bottom() + 1, handle.top());
    QCOMPARE(part(QStyle::SC_ScrollBarAddPage).top(), handle.bottom() + 1);
    QCOMPARE(part(QStyle::SC_ScrollBarAddPage).bottom(), 299);
    QCOMPARE(style->hitTestComplexControl(QStyle::CC_ScrollBar, &option, QPoint(9, 1), &bar),
             QStyle::SC_ScrollBarSubPage);
    QCOMPARE(style->hitTestComplexControl(QStyle::CC_ScrollBar, &option, handle.center(), &bar),
             QStyle::SC_ScrollBarSlider);
    QCOMPARE(style->hitTestComplexControl(QStyle::CC_ScrollBar, &option, QPoint(9, 298), &bar),
             QStyle::SC_ScrollBarAddPage);
}

QTEST_MAIN(TestTheme)

#include "test_theme.moc"
