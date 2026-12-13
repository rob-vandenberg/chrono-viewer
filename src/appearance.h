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


#pragma once

#include "theme.h"

#include <QObject>

#include <optional>

// --- Version ------------------------------------------------------------
// appearance.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Copied whole from Chrono IP Scanner 1.5.152 (application-requirements.md 9.3, 10.3)
// v1.5.131: defaultLanguage: the computer's language at the first start (changelist CO)
// v1.3.111: The language too is shown at once, and kept only when it is saved
// v1.2.87: A theme asked for on the command line wins over the stored one, without being stored
// v0.0.3: Initial release, adapted from Chrono Rename

class Settings;

namespace chrono_viewer {

// The theme, the scale and the language the program is shown in. What is
// chosen is shown at once, and kept only when it is saved.
class Appearance : public QObject
{
    Q_OBJECT

public:
    // Puts what the settings say in use, and follows the system's theme while that is chosen. A theme asked for
    // (--dark, --light) is shown instead of the stored one; it is stored only when the settings are saved.
    explicit Appearance(Settings& settings, std::optional<Theme> asked = std::nullopt, QObject* parent = nullptr);

    ~Appearance() override;
    // The one the program shows itself in; none in a test that made none.
    static Appearance* inUse();

    Theme theme() const { return m_theme; }
    void setTheme(Theme theme);
    int scale() const;
    void setScale(int percent);
    // "en_US"; shown at once in every window (Part A section 5.1)
    QString language() const { return m_language; }
    void setLanguage(const QString& language);

    void save();

    struct Language
    {
        QString code{};
        QString name{}; // in the language itself
    };
    static QList<Language> languages();
    // The language these settings choose, without putting anything in use.
    // The language of a first start: the computer's (a QLocale name such as nl_NL) when the program has it.
    static QString defaultLanguage(const QString& computer);
    // The language itself when the program has it, else US English.
    static QString knownLanguage(const QString& code);

signals:
    // The colors or the theme changed; what keeps colors of its own makes them again.
    void themeChanged();
    void scaleChanged();

private:
    void showTheme();

    Settings& m_settings;
    Theme m_theme = Theme::System;
    QString m_language;
};

} // namespace chrono_viewer
