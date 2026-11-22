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


#include "program_scale.h"

#include <QApplication>
#include <QEvent>
#include <QFont>
#include <QWidget>

// --- Version ------------------------------------------------------------
// program_scale.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Every window and control is told the style's sizes changed
// v1.0.1: A scale is always a step of 5%
// v1.0.0: Initial release

namespace {

// **The desktop's own size, remembered once.** Everything is worked out
// from this and never from the font that is in use, so that putting a scale
// in use twice does not scale what was already scaled.
QFont &theDesktopsOwnFont()
{
    static QFont font;
    return font;
}

bool &theDesktopsOwnFontIsKnown()
{
    static bool known = false;
    return known;
}

int &theScaleInUse()
{
    static int percent = kProgramScaleToBeginWith;
    return percent;
}

} // namespace

int programScaleHeldToItsLimits(int percent)
{
    if (percent < kSmallestProgramScale)
        return kSmallestProgramScale;
    if (percent > kLargestProgramScale)
        return kLargestProgramScale;
    return (percent + kProgramScaleStep / 2) / kProgramScaleStep * kProgramScaleStep;
}

void putTheProgramScaleInUse(QApplication *application, int percent)
{
    if (application == nullptr)
        return;

    const int held = programScaleHeldToItsLimits(percent);

    if (!theDesktopsOwnFontIsKnown()) {
        theDesktopsOwnFont() = application->font();
        theDesktopsOwnFontIsKnown() = true;
    }

    const QFont &desktops = theDesktopsOwnFont();
    QFont ours = desktops;

    // A font says its size either in points or in pixels, and which of the
    // two it is kept in is the desktop's business. Both are scaled the same
    // way, and a size that is no size at all is left alone rather than
    // guessed at.
    if (desktops.pointSizeF() > 0.0) {
        ours.setPointSizeF(desktops.pointSizeF() * held / 100.0);
    } else if (desktops.pixelSize() > 0) {
        // At least one pixel: a font of no height at all would leave the
        // program with nothing on the screen to read.
        const int pixels = qMax(1, int(desktops.pixelSize() * held / 100.0 + 0.5));
        ours.setPixelSize(pixels);
    }

    theScaleInUse() = held;

    if (ours == application->font())
        return; // nothing to tell the windows, and no relayout for nothing

    application->setFont(ours);

    // **The style's own sizes have changed with the scale** (6.9.2): the
    // circles, the padding, the spacing. Every window and control is told
    // so, as it is when the style itself changes, and measures itself
    // again. A new font alone did not do that everywhere: a dropdown kept
    // the least size it had worked out at the old scale, and stood as tall
    // at 50% as at 100%. **The word goes behind the new font in the queue**,
    // which Qt delivers to each control a moment later: told at once, a
    // dropdown measured itself with the new sizes and the old font, and kept
    // that.
    const QWidgetList everyOne = QApplication::allWidgets();
    for (QWidget *widget : everyOne)
        QCoreApplication::postEvent(widget, new QEvent(QEvent::StyleChange));
}

int theProgramScaleInUse()
{
    return theScaleInUse();
}
