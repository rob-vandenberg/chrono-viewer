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

#include "settings.h"

#include "language_switch.h"
#include "program_scale.h"
#include "scaled_style.h"

#include <QApplication>
#include <QLocale>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>

#include <algorithm>

// --- Version ------------------------------------------------------------
// appearance.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Copied whole from Chrono IP Scanner 1.5.152; Chrono Viewer's settings and languages, and the one in use
// v1.5.131: The named colours of the theme file; menu_base in both themes; no desktop icon theme (changelist CO)
// v1.3.111: A language chosen is shown at once, as the theme and the scale are (changelist BW)
// v1.3.110: 13 languages, each named in its own language, never translated (changelist BV)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.87: A theme asked for on the command line wins over the stored one, without being stored
// v1.1.70: The icons follow the program's theme: Breeze in the light one, Breeze Dark in the dark one
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_viewer {

namespace {

Appearance* theOneInUse = nullptr;

} // namespace

Appearance* Appearance::inUse()
{
    return theOneInUse;
}

Appearance::~Appearance()
{
    if (theOneInUse == this) {
        theOneInUse = nullptr;
    }
}

Appearance::Appearance(Settings& settings, std::optional<Theme> asked, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_theme(asked.value_or(settings.theme()))
    , m_language(settings.language())
{
    theOneInUse = this;
    if (qobject_cast<ScaledStyle*>(QApplication::style()) == nullptr) {
        QApplication::setStyle(new ScaledStyle(QStyleFactory::create(QStringLiteral("Fusion"))));
    }
    // A value that is not a number gives the standard size, never the smallest (Settings::programScale).
    setProgramScale(settings.programScale());
    // The first start of each person chooses the language once (section 8.1 item 8): it is kept from then on.
    if (!settings.languageIsKept()) {
        settings.setLanguage(m_language);
    }
    showLanguage(m_language);
    showTheme();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_theme == Theme::System) {
            showTheme();
        }
    });
}

QList<Appearance::Language> Appearance::languages()
{
    // Each language named in its own language, never translated, so a person finds their own whatever the program
    // shows (as in Chrono Viewer); in the order of those names.
    return {
        {.code = QStringLiteral("en_GB"), .name = QStringLiteral("English (United Kingdom)")},
        {.code = QStringLiteral("en_US"), .name = QStringLiteral("English (United States)")},
        {.code = QStringLiteral("nl"), .name = QStringLiteral("Nederlands")},
    };
}

QString Appearance::defaultLanguage(const QString& computer)
{
    // The computer's language when the program has it, else US English (application-requirements.md, section 8.1
    // item 8): first the language with its country (en_GB, pt_PT), then the language alone (nl_BE gives nl).
    const QList<Language> known = languages();
    const auto has = [&known](const QString& code) {
        return std::any_of(known.cbegin(), known.cend(), [&code](const Language& language) { return language.code == code; });
    };
    if (has(computer)) {
        return computer;
    }
    const QString alone = computer.section(QLatin1Char('_'), 0, 0);
    // English and Portuguese are kept by their country: another English is US English, Brazilian is not pt_PT.
    if (alone != QLatin1String("en") && alone != QLatin1String("pt") && has(alone)) {
        return alone;
    }
    // Norwegian without its written form is Bokmål.
    if (alone == QLatin1String("no")) {
        return QStringLiteral("nb");
    }
    return QStringLiteral("en_US");
}

QString Appearance::knownLanguage(const QString& code)
{
    // A language this version does not have shows US English.
    const QList<Language> known = languages();
    const bool isKnown = std::any_of(known.cbegin(), known.cend(), [&code](const Language& language) {
        return language.code == code;
    });
    return isKnown ? code : QStringLiteral("en_US");
}

void Appearance::showTheme()
{
    const bool dark = isDark(m_theme);
    // The named colours answer from this theme from now on; the icons follow it (toolbarIcon).
    useDarkColours(dark);
    const QPalette palette = dark ? darkPalette() : lightPalette();
    QApplication::setPalette(palette);
    // Every menu and every dropdown list has menu_base, in both themes (application-requirements.md, section 9.3.6).
    QPalette menus = palette;
    for (const QPalette::ColorRole role : {QPalette::Window, QPalette::Base, QPalette::Button}) {
        menus.setColor(role, themeColour(ThemeColour::MenuBase));
    }
    for (const char* kind : {"QMenu", "QComboBoxPrivateContainer", "QComboBoxListView"}) {
        QApplication::setPalette(menus, kind);
    }
    emit themeChanged();
}

void Appearance::setTheme(Theme theme)
{
    if (theme != m_theme) {
        m_theme = theme;
        showTheme();
    }
}

int Appearance::scale() const
{
    return programScale();
}

void Appearance::setScale(int percent)
{
    if (validProgramScale(percent) != programScale()) {
        setProgramScale(percent);
        emit scaleChanged();
    }
}

void Appearance::setLanguage(const QString& language)
{
    m_language = language;
    showLanguage(language);
}

void Appearance::save()
{
    m_settings.setTheme(m_theme);
    m_settings.setProgramScale(scale());
    m_settings.setLanguage(m_language);
}

} // namespace chrono_viewer
