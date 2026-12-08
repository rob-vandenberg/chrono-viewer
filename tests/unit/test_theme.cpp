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

#include "theme.h"
#include "scaled_style.h"
#include "program_scale.h"

#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QImage>
#include <QStyle>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

// --- Version ------------------------------------------------------------
// test_theme.cpp 1.2.73

// --- Version history ----------------------------------------------------
// v1.2.73: The icon set follows the theme
// v1.0.1: The stored words are pinned, and Follow the system is our palette too
// v1.0.0: Initial release

namespace {

// **Made-up icon sets in a folder of their own**, so what is tested never
// depends on the icons a machine happens to have. Each holds one icon,
// "test-mark", a square of one colour: dark in a light set, light in a dark
// one, as the desktops draw theirs. **Every test has sets of names of its
// own**, so none starts from what the one before it put in use.
class IconSets
{
public:
    explicit IconSets(const QStringList &names)
        : m_searchedBefore(QIcon::themeSearchPaths())
        , m_setBefore(QIcon::themeName())
    {
        for (const QString &name : names) {
            const QString place = m_folder.path() + QLatin1Char('/') + name;
            QDir().mkpath(place + QLatin1String("/16"));
            QFile index(place + QLatin1String("/index.theme"));
            if (!index.open(QIODevice::WriteOnly))
                continue;
            index.write("[Icon Theme]\nName=" + name.toUtf8()
                        + "\nDirectories=16\n\n[16]\nSize=16\nType=Fixed\n");
            QImage mark(16, 16, QImage::Format_ARGB32);
            mark.fill(colourOf(name));
            mark.save(place + QLatin1String("/16/test-mark.png"));
        }
        QIcon::setThemeSearchPaths({m_folder.path()});
    }

    ~IconSets()
    {
        QIcon::setThemeSearchPaths(m_searchedBefore);
        QIcon::setThemeName(m_setBefore);
    }

    static QColor colourOf(const QString &name)
    {
        return name.endsWith(QLatin1String("-dark"), Qt::CaseInsensitive) ? QColor(0xfc, 0xfc, 0xfc) : QColor(0x23, 0x26, 0x29);
    }

private:
    QTemporaryDir m_folder;
    QStringList m_searchedBefore;
    QString m_setBefore;
};

QColor middleOf(const QIcon &icon)
{
    return icon.pixmap(16, 16).toImage().pixelColor(8, 8);
}

} // namespace

// The two looks the person chooses between, and the style underneath them
// (6.7).
class TestTheme : public QObject
{
    Q_OBJECT

private slots:
    void every_name_is_written_and_read_back();
    void a_name_nobody_wrote_on_purpose_falls_back();
    void light_is_light_and_dark_is_dark_whatever_the_machine_says();
    void following_the_system_asks_the_machine();
    void the_two_palettes_differ_in_every_place_a_person_reads_words();
    void what_is_switched_off_is_visibly_switched_off();
    void putting_a_theme_in_use_colours_the_program_and_sets_the_style();
    void following_the_system_is_a_palette_of_ours_either_way();
    void a_theme_asked_of_nothing_does_nothing();
    void putting_a_theme_in_use_twice_keeps_the_one_style_object();
    void the_sizes_of_the_style_scale_with_the_program();
    void a_dark_desktops_icons_are_the_light_ones_in_the_light_theme();
    void a_light_desktops_icons_are_the_dark_ones_in_the_dark_theme();
    void an_icon_set_without_another_version_stays_as_it_is();
    void an_icon_already_shown_changes_with_the_theme();
};

void TestTheme::every_name_is_written_and_read_back()
{
    for (const Theme theme : {Theme::Light, Theme::Dark, Theme::FollowTheSystem})
        QCOMPARE(themeFromName(nameOfTheme(theme)), theme);

    // **The words themselves**, because they are written into the person's
    // settings file. Renaming one of them everywhere at once would read back
    // perfectly and lose the choice of everybody who has ever run the
    // program, so they are pinned here.
    QCOMPARE(nameOfTheme(Theme::Light), QStringLiteral("light"));
    QCOMPARE(nameOfTheme(Theme::Dark), QStringLiteral("dark"));
    QCOMPARE(nameOfTheme(Theme::FollowTheSystem), QStringLiteral("follow_the_system"));
}

void TestTheme::a_name_nobody_wrote_on_purpose_falls_back()
{
    QCOMPARE(themeFromName(QStringLiteral("purple")), Theme::FollowTheSystem);
    QCOMPARE(themeFromName(QString()), Theme::FollowTheSystem);
    QCOMPARE(themeFromName(QStringLiteral("Light")), Theme::FollowTheSystem);
    QCOMPARE(themeFromName(QStringLiteral("nonsense"), Theme::Dark), Theme::Dark);
}

void TestTheme::light_is_light_and_dark_is_dark_whatever_the_machine_says()
{
    // The person's choice is never second-guessed (6.7.1, 6.7.2).
    QStyleHints *hints = QGuiApplication::styleHints();
    QVERIFY(hints);
    const Qt::ColorScheme was = hints->colorScheme();

    hints->setColorScheme(Qt::ColorScheme::Dark);
    QVERIFY(!theLookIsDark(Theme::Light));
    QVERIFY(theLookIsDark(Theme::Dark));

    hints->setColorScheme(Qt::ColorScheme::Light);
    QVERIFY(!theLookIsDark(Theme::Light));
    QVERIFY(theLookIsDark(Theme::Dark));

    hints->setColorScheme(was);
}

void TestTheme::following_the_system_asks_the_machine()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    QVERIFY(hints);
    const Qt::ColorScheme was = hints->colorScheme();

    // Asking Qt to be dark may do nothing to how it draws — that was
    // measured, and it is why the colours are ours (19.9.0) — but what it
    // says it is set to is the one question Follow the system asks (6.7.3).
    hints->setColorScheme(Qt::ColorScheme::Dark);
    if (hints->colorScheme() != Qt::ColorScheme::Dark) {
        // Said out loud rather than quietly passed: on a platform that will
        // not report dark at all, an answer of "it is light" would agree
        // with a program that never looked.
        hints->setColorScheme(was);
        QSKIP("this platform does not report a dark colour scheme, so the "
              "dark half of Follow the system cannot be checked here");
    }
    QVERIFY(theLookIsDark(Theme::FollowTheSystem));

    hints->setColorScheme(Qt::ColorScheme::Light);
    QVERIFY(!theLookIsDark(Theme::FollowTheSystem));

    // A machine that does not say which it is set to means light, and that
    // is not a fault (6.7.3). Asking Qt for Unknown gives the platform's own
    // answer back on some platforms, so this is checked only where the
    // machine really does say nothing.
    hints->setColorScheme(Qt::ColorScheme::Unknown);
    if (hints->colorScheme() == Qt::ColorScheme::Unknown)
        QVERIFY(!theLookIsDark(Theme::FollowTheSystem));

    hints->setColorScheme(was);
}

void TestTheme::the_two_palettes_differ_in_every_place_a_person_reads_words()
{
    const QPalette light = theLightPalette();
    const QPalette dark = theDarkPalette();

    for (const QPalette::ColorRole role : {QPalette::Window,
                                           QPalette::WindowText,
                                           QPalette::Base,
                                           QPalette::Text,
                                           QPalette::Button,
                                           QPalette::ButtonText,
                                           QPalette::ToolTipBase,
                                           QPalette::ToolTipText}) {
        QVERIFY2(light.color(role) != dark.color(role), "a role is the same in both looks");
    }

    // Words can be read against what they stand on, in both looks. The
    // lightness of a colour is what the eye goes by.
    for (const QPalette &palette : {light, dark}) {
        QVERIFY(qAbs(palette.color(QPalette::Window).lightness()
                     - palette.color(QPalette::WindowText).lightness())
                > 100);
        QVERIFY(qAbs(palette.color(QPalette::Base).lightness()
                     - palette.color(QPalette::Text).lightness())
                > 100);
        QVERIFY(qAbs(palette.color(QPalette::Highlight).lightness()
                     - palette.color(QPalette::HighlightedText).lightness())
                > 60);
    }

    // The light look is light and the dark look is dark, which is the whole
    // point of their names.
    QVERIFY(light.color(QPalette::Window).lightness() > 200);
    QVERIFY(dark.color(QPalette::Window).lightness() < 80);
}

void TestTheme::what_is_switched_off_is_visibly_switched_off()
{
    // Nothing is greyed without a person being able to see that it is
    // (6.5.8).
    for (const QPalette &palette : {theLightPalette(), theDarkPalette()}) {
        for (const QPalette::ColorRole role :
             {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
            QVERIFY(palette.color(QPalette::Disabled, role)
                    != palette.color(QPalette::Active, role));
        }
    }
}

void TestTheme::putting_a_theme_in_use_colours_the_program_and_sets_the_style()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);

    putTheThemeInUse(application, Theme::Dark);
    QVERIFY(application->style());
    // Fusion, under the layer that scales its sizes with the program (6.9.2).
    auto *scaled = qobject_cast<ScaledStyle *>(application->style());
    QVERIFY(scaled != nullptr);
    QCOMPARE(scaled->baseStyle()->name(), QStringLiteral("fusion"));

    QCOMPARE(application->palette().color(QPalette::Window),
             theDarkPalette().color(QPalette::Window));

    // Every window of the program changes when the setting does (6.7.5): a
    // widget that was built under one look takes the other.
    //
    // Qt hands the changed palette to the windows through the event loop and
    // not inside the call, which was measured on 15 November 2026, so the
    // loop is let turn here rather than the colour read straight away.
    QWidget widget;
    widget.show();
    putTheThemeInUse(application, Theme::Light);
    QTRY_COMPARE(widget.palette().color(QPalette::Window),
                 theLightPalette().color(QPalette::Window));
}

void TestTheme::following_the_system_is_a_palette_of_ours_either_way()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);

    // Follow the system still means **our** two palettes, not whatever the
    // machine's own style would paint: 6.7.7, and the measurement of 19.9.0.
    putTheThemeInUse(application, Theme::FollowTheSystem);
    const QPalette ours = theLookIsDark(Theme::FollowTheSystem) ? theDarkPalette()
                                                                : theLightPalette();
    QCOMPARE(application->palette().color(QPalette::Window),
             ours.color(QPalette::Window));
    QCOMPARE(application->palette().color(QPalette::Text), ours.color(QPalette::Text));
}

void TestTheme::a_theme_asked_of_nothing_does_nothing()
{
    // Reading never raises and never crashes; neither does this (4.1 of
    // AGENTS.md). A null program is nobody's palette.
    putTheThemeInUse(nullptr, Theme::Dark);
    QVERIFY(true); // it got here
}

void TestTheme::putting_a_theme_in_use_twice_keeps_the_one_style_object()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);

    putTheThemeInUse(application, Theme::Light);
    const QStyle *first = application->style();
    putTheThemeInUse(application, Theme::Dark);

    // Setting the style again would throw away every widget's own state for
    // nothing, so it is set once.
    QCOMPARE(application->style(), first);
}

void TestTheme::the_sizes_of_the_style_scale_with_the_program()
{
    // **UI scaling scales everything, not only the words** (6.9.2): the
    // circle of a radio button, the room between controls and the margins
    // are half as large at 50% as at 100%.
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);
    putTheThemeInUse(application, Theme::Dark);
    putTheProgramScaleInUse(application, 100);
    QStyle *style = application->style();

    const int circle = style->pixelMetric(QStyle::PM_ExclusiveIndicatorWidth);
    const int margin = style->pixelMetric(QStyle::PM_LayoutLeftMargin);
    QVERIFY(circle > 1);
    QVERIFY(margin > 1);

    putTheProgramScaleInUse(application, 50);
    QCOMPARE(style->pixelMetric(QStyle::PM_ExclusiveIndicatorWidth), (circle * 50 + 50) / 100);
    QCOMPARE(style->pixelMetric(QStyle::PM_LayoutLeftMargin), (margin * 50 + 50) / 100);

    putTheProgramScaleInUse(application, 200);
    QCOMPARE(style->pixelMetric(QStyle::PM_ExclusiveIndicatorWidth), circle * 2);

    putTheProgramScaleInUse(application, 100);
    QCOMPARE(style->pixelMetric(QStyle::PM_ExclusiveIndicatorWidth), circle);
}

void TestTheme::a_dark_desktops_icons_are_the_light_ones_in_the_light_theme()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);
    const IconSets sets({QStringLiteral("mark"), QStringLiteral("mark-dark")});
    QIcon::setThemeName(QStringLiteral("mark-dark"));

    putTheThemeInUse(application, Theme::Light);
    QCOMPARE(QIcon::themeName(), QStringLiteral("mark"));
    putTheThemeInUse(application, Theme::Dark);
    QCOMPARE(QIcon::themeName(), QStringLiteral("mark-dark"));
    putTheThemeInUse(application, Theme::Light);
    QCOMPARE(QIcon::themeName(), QStringLiteral("mark"));
}

void TestTheme::a_light_desktops_icons_are_the_dark_ones_in_the_dark_theme()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);
    const IconSets sets({QStringLiteral("second"), QStringLiteral("second-Dark")});
    QIcon::setThemeName(QStringLiteral("second"));

    putTheThemeInUse(application, Theme::Dark);
    QCOMPARE(QIcon::themeName(), QStringLiteral("second-Dark"));
    putTheThemeInUse(application, Theme::Light);
    QCOMPARE(QIcon::themeName(), QStringLiteral("second"));
}


void TestTheme::an_icon_set_without_another_version_stays_as_it_is()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);
    const IconSets sets({QStringLiteral("lonely")});
    QIcon::setThemeName(QStringLiteral("lonely"));

    putTheThemeInUse(application, Theme::Dark);
    QCOMPARE(QIcon::themeName(), QStringLiteral("lonely"));
    putTheThemeInUse(application, Theme::Light);
    QCOMPARE(QIcon::themeName(), QStringLiteral("lonely"));
}

void TestTheme::an_icon_already_shown_changes_with_the_theme()
{
    // The theme changes at once in every window on the screen (6.7.5): the
    // OK of the settings window, made before the change, is drawn with the
    // icon of the new look after it.
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application);
    const IconSets sets({QStringLiteral("fourth"), QStringLiteral("fourth-dark")});
    QIcon::setThemeName(QStringLiteral("fourth-dark"));

    putTheThemeInUse(application, Theme::Dark);
    const QIcon shown = QIcon::fromTheme(QStringLiteral("test-mark"));
    QCOMPARE(middleOf(shown), IconSets::colourOf(QStringLiteral("fourth-dark")));

    putTheThemeInUse(application, Theme::Light);
    QCOMPARE(middleOf(shown), IconSets::colourOf(QStringLiteral("fourth")));
}

QTEST_MAIN(TestTheme)

#include "test_theme.moc"
