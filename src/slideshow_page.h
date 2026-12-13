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

#include "slideshow_settings.h"

#include "settings_page.h"

#include <QGroupBox>
#include <QWidget>

// --- Version ------------------------------------------------------------
// slideshow_page.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: A SettingsPage; TextLookBox a tick box and its colours; changed()
// v1.0.2: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.1: The slideshow's background color and its four fit modes
// v1.0.0: Initial release

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QPushButton;
class QSpinBox;

// **How one text over the picture looks** (10.7.8): shown or not — the box's
// own tick — and where, in what typeface, colour, size and weight, with or
// without a shadow and an outline.
class TextLookBox : public QWidget
{
    Q_OBJECT

public:
    TextLookBox(const char *title, const QString &name, QWidget *parent = nullptr);

    // Whether the text is shown at all: its own tick, first in its group.
    bool isChecked() const;
    void setChecked(bool shown);

    void showTheLook(const TextLook &look);
    TextLook theLookNow() const;

    // The colour chosen, as the picker would give it: a test sets it here
    // without opening the picker.
    void setTheColour(const QColor &colour);

private:
    void pickAColour();
    void showTheColour();

    QComboBox *m_corner = nullptr;
    QComboBox *m_typeface = nullptr; // the first line: the program's own
    QPushButton *m_colour = nullptr;
    QSpinBox *m_size = nullptr;
    QComboBox *m_weight = nullptr;
    QCheckBox *m_shadow = nullptr;
    QCheckBox *m_outline = nullptr;
    QSpinBox *m_opacity = nullptr;
    QColor m_colourChosen = Qt::white;
    QCheckBox *m_shown = nullptr;

signals:
    void colourChosen();
};

// **The Slideshow page of the settings** (13.4.1).
class SlideshowPage : public SettingsPage
{
    Q_OBJECT

public:
    explicit SlideshowPage(QWidget *parent = nullptr);

    void showTheSettings(const SlideshowSettings &settings);
    SlideshowSettings theSettingsNow() const;

    // What 13.4.1 says each one starts as.
    void putEverythingBack();

    // The background color chosen, as the picker would give it: a test sets
    // it here without opening the picker.
    void setTheBackground(const QColor &colour);

signals:
    // A colour was chosen; every other field says so itself.
    void changed();

private:
    void pickTheBackground();
    void showTheBackground();
    void greyWhatIntelligentAloneUses();

    QSpinBox *m_seconds = nullptr;
    QCheckBox *m_loop = nullptr;
    QComboBox *m_transition = nullptr;
    QDoubleSpinBox *m_transitionTime = nullptr;
    QCheckBox *m_fullScreen = nullptr;
    QCheckBox *m_keepAwake = nullptr;
    QPushButton *m_background = nullptr;
    QColor m_backgroundChosen = Qt::black;
    QComboBox *m_fitMode = nullptr;
    QSpinBox *m_maxZoom = nullptr;
    QSpinBox *m_maxStretch = nullptr;
    QSpinBox *m_maxGap = nullptr;
    QSpinBox *m_anchor = nullptr;
    QSpinBox *m_pauseMarkOpacity = nullptr;
    TextLookBox *m_countdown = nullptr;
    TextLookBox *m_fileName = nullptr;
    TextLookBox *m_details = nullptr;
};
