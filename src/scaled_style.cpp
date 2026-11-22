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


#include "scaled_style.h"

#include "program_scale.h"

// --- Version ------------------------------------------------------------
// scaled_style.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// True while the room a style puts around a control's contents is measured
// at 100%, to be scaled once as a whole afterwards.
thread_local bool measuringAtAHundred = false;

} // namespace

int scaledByTheProgram(int size)
{
    const int percent = measuringAtAHundred ? 100 : theProgramScaleInUse();
    if (size <= 0 || percent == 100)
        return size;
    return qMax(1, (size * percent + 50) / 100);
}

ScaledStyle::ScaledStyle(QStyle *underneath)
    : QProxyStyle(underneath)
{
}

int ScaledStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    // Every metric of a style is a size in pixels, and every one of them is
    // drawn larger or smaller with the program (6.9.2).
    return scaledByTheProgram(QProxyStyle::pixelMetric(metric, option, widget));
}

int ScaledStyle::layoutSpacing(QSizePolicy::ControlType first, QSizePolicy::ControlType second,
                               Qt::Orientation orientation, const QStyleOption *option,
                               const QWidget *widget) const
{
    return scaledByTheProgram(QProxyStyle::layoutSpacing(first, second, orientation, option, widget));
}

QSize ScaledStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &contents,
                                    const QWidget *widget) const
{
    // **The room around the contents scales too**: a dropdown, a number
    // box, a button or a check box is its words — already as large as the
    // program draws them — plus the room the style puts around them, part of
    // it fixed in the style itself. That room is measured at 100% and scaled
    // as a whole, so every part of it is scaled exactly once.
    if (theProgramScaleInUse() == 100 || measuringAtAHundred)
        return QProxyStyle::sizeFromContents(type, option, contents, widget);

    measuringAtAHundred = true;
    const QSize atAHundred = QProxyStyle::sizeFromContents(type, option, contents, widget);
    measuringAtAHundred = false;
    if (!atAHundred.isValid())
        return atAHundred;

    // A side the style makes smaller than its contents is the style's own
    // business and is left as it says.
    const QSize around = atAHundred - contents;
    return QSize(around.width() > 0 ? contents.width() + scaledByTheProgram(around.width()) : atAHundred.width(),
                 around.height() > 0 ? contents.height() + scaledByTheProgram(around.height()) : atAHundred.height());
}
