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

#include "settings_page.h"

#include "language_switch.h"
#include "program_scale.h"
#include "scaled_sizes.h"
#include "theme.h"

#include <QCoreApplication>
#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// settings_page.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Initial release: the groups of a page, copied from Chrono IP Scanner 1.5.152's settings_section

using namespace chrono_viewer;
using namespace settings_spacing;

namespace {

constexpr int kFrameRounding = 4;

// The frame of a group: a 1 pixel outline in the palette's frame colour with rounded corners, the window's own
// background inside (application-requirements.md, section 4 item 2).
class GroupFrame : public QFrame
{
public:
    GroupFrame()
    {
        auto *inside = new QVBoxLayout(this);
        setScaledMargins(inside, QMargins(kInsideFrame, kInsideFrame, kInsideFrame, kInsideFrame));
        setScaledSpacing(inside, kBetweenControls);
    }

protected:
    void paintEvent(QPaintEvent * /*event*/) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(themeColour(ThemeColour::Frame), 1));
        painter.setBrush(Qt::NoBrush);
        // A 1 pixel line through the middle of whole pixels, at every scale (section 10.8, trap 14).
        const qreal rounding = scaledSize(kFrameRounding);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), rounding, rounding);
    }
};

} // namespace

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    // No margin of its own on any side: the window keeps the room around it (section 2.6).
    outer->setContentsMargins(0, 0, 0, 0);
    m_page = new QVBoxLayout;
    m_page->setSpacing(0);
    m_rows = m_page;
    outer->addLayout(m_page);
    // The groups keep their own height; the room left over stays empty below the last one (section 4 item 6).
    outer->addStretch(1);
}

QLabel *SettingsPage::addHeading(const char *words)
{
    if (m_groups > 0)
        addScaledSpacing(m_page, kBetweenGroups);
    ++m_groups;
    auto *heading = new QLabel;
    heading->setTextFormat(Qt::PlainText);
    showTranslated(heading, [heading, words] {
        heading->setText(QCoreApplication::translate("SettingsWindow", words));
    });
    m_page->addWidget(heading);
    addScaledSpacing(m_page, kHeadingToFrame);
    auto *frame = new GroupFrame;
    m_page->addWidget(frame);
    m_rows = static_cast<QVBoxLayout *>(frame->layout());
    return heading;
}
