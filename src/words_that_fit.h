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

#include <QFontMetrics>
#include <QLabel>
#include <QPainter>
#include <QString>

// --- Version ------------------------------------------------------------
// words_that_fit.h 1.2.68

// --- Version history ----------------------------------------------------
// v1.2.68: Nothing in the status bar is clicked any more: the newer version has a box of its own (16.8.5)
// v1.0.0: Taken out of the window, so that the window can name its type

// **A label that draws what fits.** The status bar holds things that can be
// longer than the room there is — a whole path, a message naming a file
// somebody else wrote (14.10) — and a label that simply grew would push
// everything else out of the bar. This cuts what it **draws** with an
// ellipsis and keeps what it was **given**, so nothing in the program is
// ever asked to shorten a path before handing it over.
//
// The path is cut in the middle, because the end of a path is the name of
// the picture and that is the part a person is looking for; a message is
// cut at its end, where sentences are least missed.
class WordsThatFit : public QLabel
{
public:
    WordsThatFit(Qt::TextElideMode how, QWidget *parent)
        : QLabel(parent)
        , m_how(how)
    {
        setAttribute(Qt::WA_Hover, false);
        setTextFormat(Qt::PlainText);
        setTextInteractionFlags(Qt::NoTextInteraction);

        // What it holds never decides how wide it is: the bar's own three
        // places do that (6.3).
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        setMinimumWidth(1);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setPen(palette().color(foregroundRole()));
        painter.setFont(font());
        const QString fits = QFontMetrics(font()).elidedText(text(), m_how, width());
        painter.drawText(rect(), int(alignment()), fits);
    }

private:
    Qt::TextElideMode m_how;
};
