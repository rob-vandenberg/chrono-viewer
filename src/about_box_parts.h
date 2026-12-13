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

#include <QColor>
#include <QPushButton>
#include <QScrollBar>
#include <QWidget>

// --- Version ------------------------------------------------------------
// about_box_parts.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The scroll bar's groove colour
// v1.2.70: Initial release: the colours, buttons, scroll bar and licence field of the About box

class QTextEdit;

// **The colours of the About box, mandatory in both themes** (16.5, the
// application requirements 6.1).
struct AboutColours
{
    QColor window;
    QColor text;
    QColor fieldBackground;
    QColor border;
    QColor handle;
    QColor buttonTop;
    QColor buttonBottom;
    QColor link;
    QColor buttonText;
    QColor buttonOutline;
    QColor selectedBackground;
    QColor selectedText;
    QColor groove;

    // The colours of the theme in use: dark when the program's own window
    // colour is dark.
    static AboutColours ofTheThemeInUse();
    static AboutColours dark();
    static AboutColours light();
};

// A button of the About box, drawn in its own colours: a gradient from top
// to bottom, a one-pixel outline and the text in the middle.
class AboutButton : public QPushButton
{
    Q_OBJECT

public:
    using QPushButton::QPushButton;
    void setColours(const AboutColours &colours);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    AboutColours m_colours = AboutColours::light();
};

// The licence's scroll bar, drawn in its own colours, with an arrow at both
// ends. Where each part is drawn is where the style says it is, so a click
// lands on the part it shows.
class AboutScrollBar : public QScrollBar
{
    Q_OBJECT

public:
    explicit AboutScrollBar(QWidget *parent = nullptr);
    void setColours(const AboutColours &colours);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    AboutColours m_colours = AboutColours::light();
};

// **The licence field**: a text box with a one-pixel border and the text a
// fixed room inside it on all four sides, and beside it, outside the border,
// its own scroll bar, always shown. The two always move together. Up and
// Down scroll a line, Page Up and Page Down a page, Home and End go to the
// start and the end.
class LicenceField : public QWidget
{
    Q_OBJECT

public:
    explicit LicenceField(QWidget *parent = nullptr);

    QTextEdit *text() const { return m_text; }
    AboutScrollBar *scrollBar() const { return m_bar; }
    QWidget *box() const;

    // The sizes at the scale in use: the text box including its border, the
    // room between the border and the text, the gap before the scroll bar
    // and the scroll bar's width.
    void setSizes(QSize box, int inside, int gap, int barWidth);
    void setColours(const AboutColours &colours);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    class Box;
    Box *m_box;
    QTextEdit *m_text;
    AboutScrollBar *m_bar;
};
