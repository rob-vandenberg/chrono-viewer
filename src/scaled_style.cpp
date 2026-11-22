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

#include <QWidget>

// --- Version ------------------------------------------------------------
// scaled_style.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A row of a list is not scaled twice; Qt's least line height scales; only heights of the room scale
// v1.0.0: Initial release

namespace {

// True while the room a style puts around a control's contents is measured
// at 100%, to be scaled once as a whole afterwards.
thread_local bool measuringAtAHundred = false;

// The least height Qt gives the line of words in a dropdown or a field.
constexpr int kQtsLeastLineHeight = 14;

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
    //
    // **A row of a list is the one exception**: Qt works out its whole size
    // itself, text included, from the words and the sizes of this style,
    // which are both already as large as the program draws them. Scaled
    // here once more, it came out half the height of its own words at 50%.
    if (theProgramScaleInUse() == 100 || measuringAtAHundred || type == CT_ItemViewItem)
        return QProxyStyle::sizeFromContents(type, option, contents, widget);

    // **Qt holds the line of words in a dropdown or a field at least 14
    // pixels high**, a height made for 100%. At 50% the words are half that,
    // so the least height is scaled with them; otherwise those controls stood
    // nearly as tall at 50% as at 100%. A number box is a field inside, and
    // its field has already been measured this way.
    QSize inside = contents;
    if (widget != nullptr && (type == CT_ComboBox || type == CT_LineEdit)) {
        const int words = widget->fontMetrics().height();
        if (words < kQtsLeastLineHeight)
            inside.rheight() -= kQtsLeastLineHeight - qMax(words, scaledByTheProgram(kQtsLeastLineHeight));
    }

    measuringAtAHundred = true;
    const QSize atAHundred = QProxyStyle::sizeFromContents(type, option, inside, widget);
    measuringAtAHundred = false;
    if (!atAHundred.isValid())
        return atAHundred;

    // **Only the height of that room is scaled.** Across, the style draws
    // parts of its own at a fixed width — the arrow of a dropdown, the
    // buttons of a number box — and room taken away there cut off the words
    // beside them. A side the style makes smaller than its contents is the
    // style's own business and is left as it says.
    const QSize around = atAHundred - inside;
    return QSize(atAHundred.width(),
                 around.height() > 0 ? inside.height() + scaledByTheProgram(around.height()) : atAHundred.height());
}
