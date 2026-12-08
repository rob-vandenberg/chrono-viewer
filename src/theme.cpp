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

#include <QApplication>
#include <QColor>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QStyle>
#include <QStyleFactory>

#include "scaled_style.h"
#include <QStyleHints>

#include <algorithm>

// --- Version ------------------------------------------------------------
// theme.cpp 1.2.73

// --- Version history ----------------------------------------------------
// v1.2.73: The icon set follows the program's theme, so icons on buttons are seen in both
// v1.0.2: The style stands under a layer that scales its sizes with the program
// v1.0.1: The style is recognised whatever letters Qt gives its name in
// v1.0.0: Initial release

namespace {

// Qt's own style, the one that can be coloured on both systems (6.7.7).
const QLatin1String kTheStyleWeColour("Fusion");

// How the dark version of an icon set is named beside its light one, as the
// desktops' own sets do it ("breeze" and "breeze-dark").
const QLatin1String kTheDarkEnding("-dark");

// The icon set the program itself last put in use, and the one the desktop
// gave before that. A set Qt reports that is not ours is the desktop's: the
// desktop may change its own while the program runs.
QString s_theSetWePut;
QString s_theDesktopsSet;

bool anIconSetIsInstalled(const QString &name)
{
    if (name.isEmpty())
        return false;
    const QStringList places = QIcon::themeSearchPaths();
    return std::any_of(places.cbegin(), places.cend(), [&name](const QString &place) {
        return QFileInfo::exists(place + QLatin1Char('/') + name + QLatin1String("/index.theme"));
    });
}

// **The icons follow the program's look, not the desktop's** (6.7.8): a dark
// desktop's icons are drawn near white, and on the program's light buttons
// they are all but invisible. The version of the desktop's set that matches
// the look is used when it is installed; a set without one is left as it is.
void putTheMatchingIconSetInUse(bool dark)
{
    const QString now = QIcon::themeName();
    if (now != s_theSetWePut)
        s_theDesktopsSet = now;
    if (s_theDesktopsSet.isEmpty())
        return;

    // Sets write the ending in either case ("breeze-dark", "Papirus-Dark").
    QString lightOne = s_theDesktopsSet;
    if (lightOne.endsWith(kTheDarkEnding, Qt::CaseInsensitive))
        lightOne.chop(kTheDarkEnding.size());
    QString chosen = s_theDesktopsSet;
    if (!dark) {
        if (anIconSetIsInstalled(lightOne))
            chosen = lightOne;
    } else if (!s_theDesktopsSet.endsWith(kTheDarkEnding, Qt::CaseInsensitive)) {
        for (const QString &ending : {QString(kTheDarkEnding), QStringLiteral("-Dark")}) {
            if (anIconSetIsInstalled(lightOne + ending)) {
                chosen = lightOne + ending;
                break;
            }
        }
    }

    s_theSetWePut = chosen;
    if (chosen != now)
        QIcon::setThemeName(chosen);
}

// Every colour of the two looks, in one place. They are built from Qt's own
// so that nothing is garish and nothing disagrees with itself; the picture
// area and the line of text over the picture take theirs from the same place
// (6.7.7).
struct Look
{
    QColor window;
    QColor windowText;
    QColor base;          // where a list or a field stands
    QColor alternateBase;
    QColor text;
    QColor placeholder;
    QColor button;
    QColor buttonText;
    QColor brightText;
    QColor highlight;
    QColor highlightedText;
    QColor link;
    QColor linkVisited;
    QColor tooltipBase;
    QColor tooltipText;
    QColor light;
    QColor midlight;
    QColor mid;
    QColor dark;
    QColor shadow;
    QColor disabledText;
};

const Look &theLight()
{
    static const Look look{
        QColor(0xef, 0xef, 0xef), // window
        QColor(0x1c, 0x1c, 0x1c), // windowText
        QColor(0xff, 0xff, 0xff), // base
        QColor(0xf6, 0xf6, 0xf6), // alternateBase
        QColor(0x1c, 0x1c, 0x1c), // text
        QColor(0x7a, 0x7a, 0x7a), // placeholder
        QColor(0xe4, 0xe4, 0xe4), // button
        QColor(0x1c, 0x1c, 0x1c), // buttonText
        QColor(0xff, 0xff, 0xff), // brightText
        QColor(0x2d, 0x6f, 0xb8), // highlight
        QColor(0xff, 0xff, 0xff), // highlightedText
        QColor(0x1d, 0x5c, 0xa8), // link
        QColor(0x6b, 0x3f, 0xa0), // linkVisited
        QColor(0xfd, 0xfd, 0xe0), // tooltipBase
        QColor(0x1c, 0x1c, 0x1c), // tooltipText
        QColor(0xff, 0xff, 0xff), // light
        QColor(0xf4, 0xf4, 0xf4), // midlight
        QColor(0xb8, 0xb8, 0xb8), // mid
        QColor(0x92, 0x92, 0x92), // dark
        QColor(0x6e, 0x6e, 0x6e), // shadow
        QColor(0x9e, 0x9e, 0x9e), // disabledText
    };
    return look;
}

const Look &theDark()
{
    static const Look look{
        QColor(0x2b, 0x2d, 0x30), // window
        QColor(0xe8, 0xe8, 0xe8), // windowText
        QColor(0x1f, 0x21, 0x24), // base
        QColor(0x26, 0x28, 0x2b), // alternateBase
        QColor(0xe8, 0xe8, 0xe8), // text
        QColor(0x8c, 0x8c, 0x8c), // placeholder
        QColor(0x35, 0x38, 0x3b), // button
        QColor(0xe8, 0xe8, 0xe8), // buttonText
        QColor(0xff, 0xff, 0xff), // brightText
        QColor(0x3d, 0x81, 0xc9), // highlight
        QColor(0xff, 0xff, 0xff), // highlightedText
        QColor(0x6f, 0xb0, 0xf0), // link
        QColor(0xb0, 0x90, 0xe0), // linkVisited
        QColor(0x3a, 0x3d, 0x41), // tooltipBase
        QColor(0xe8, 0xe8, 0xe8), // tooltipText
        QColor(0x44, 0x47, 0x4b), // light
        QColor(0x37, 0x3a, 0x3e), // midlight
        QColor(0x22, 0x24, 0x27), // mid
        QColor(0x1a, 0x1c, 0x1e), // dark
        QColor(0x14, 0x15, 0x17), // shadow
        QColor(0x76, 0x76, 0x76), // disabledText
    };
    return look;
}

QPalette paletteOf(const Look &look)
{
    QPalette palette;
    palette.setColor(QPalette::Window, look.window);
    palette.setColor(QPalette::WindowText, look.windowText);
    palette.setColor(QPalette::Base, look.base);
    palette.setColor(QPalette::AlternateBase, look.alternateBase);
    palette.setColor(QPalette::Text, look.text);
    palette.setColor(QPalette::PlaceholderText, look.placeholder);
    palette.setColor(QPalette::Button, look.button);
    palette.setColor(QPalette::ButtonText, look.buttonText);
    palette.setColor(QPalette::BrightText, look.brightText);
    palette.setColor(QPalette::Highlight, look.highlight);
    palette.setColor(QPalette::HighlightedText, look.highlightedText);
    palette.setColor(QPalette::Accent, look.highlight);
    palette.setColor(QPalette::Link, look.link);
    palette.setColor(QPalette::LinkVisited, look.linkVisited);
    palette.setColor(QPalette::ToolTipBase, look.tooltipBase);
    palette.setColor(QPalette::ToolTipText, look.tooltipText);
    palette.setColor(QPalette::Light, look.light);
    palette.setColor(QPalette::Midlight, look.midlight);
    palette.setColor(QPalette::Mid, look.mid);
    palette.setColor(QPalette::Dark, look.dark);
    palette.setColor(QPalette::Shadow, look.shadow);

    // What is switched off is visibly switched off, in every one of the
    // places a person reads words (6.5.8).
    for (const QPalette::ColorRole role :
         {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, look.disabledText);
    }
    return palette;
}

} // namespace

QString nameOfTheme(Theme theme)
{
    switch (theme) {
    case Theme::Light:
        return QStringLiteral("light");
    case Theme::Dark:
        return QStringLiteral("dark");
    case Theme::FollowTheSystem:
        break;
    }
    return QStringLiteral("follow_the_system");
}

Theme themeFromName(const QString &name, Theme fallback)
{
    if (name == QLatin1String("light"))
        return Theme::Light;
    if (name == QLatin1String("dark"))
        return Theme::Dark;
    if (name == QLatin1String("follow_the_system"))
        return Theme::FollowTheSystem;
    return fallback;
}

bool theLookIsDark(Theme chosen)
{
    switch (chosen) {
    case Theme::Light:
        return false;
    case Theme::Dark:
        return true;
    case Theme::FollowTheSystem:
        break;
    }

    // What the machine says it is set to. A machine that does not say means
    // light, and that is not a fault (6.7.3).
    if (const QStyleHints *hints = QGuiApplication::styleHints())
        return hints->colorScheme() == Qt::ColorScheme::Dark;
    return false;
}

QPalette theLightPalette()
{
    return paletteOf(theLight());
}

QPalette theDarkPalette()
{
    return paletteOf(theDark());
}

void putTheThemeInUse(QApplication *application, Theme chosen)
{
    if (!application)
        return;

    // Qt's own style, which takes the colours it is given on both systems.
    // Set once: setting it again would throw away every widget's own state
    // for nothing.
    //
    // Qt gives a style's name in small letters, whatever letters it was
    // asked for by, so the two are compared without regard to case: asking
    // "is it Fusion?" of the answer "fusion" was answering no, and the style
    // was being thrown away and built again on every call.
    //
    // **It stands under a layer of our own that scales its sizes with the
    // program** (6.9.2), so the program is known by that layer.
    if (qobject_cast<ScaledStyle *>(application->style()) == nullptr) {
        if (QStyle *ours = QStyleFactory::create(kTheStyleWeColour))
            application->setStyle(new ScaledStyle(ours));
    }

    const bool dark = theLookIsDark(chosen);
    // The icons first: the change of palette that follows redraws every
    // window, and they are drawn then with the icons of the new look.
    putTheMatchingIconSetInUse(dark);
    application->setPalette(dark ? theDarkPalette() : theLightPalette());
}
