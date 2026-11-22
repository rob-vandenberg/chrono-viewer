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

#include <QApplication>
#include <QPainter>
#include <QStyleOption>
#include <QTransform>
#include <QWidget>

// --- Version ------------------------------------------------------------
// scaled_style.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Like a copier: controls drawn at 100% into a scaled painter, their parts and room scaled both ways
// v1.0.1: A row of a list is not scaled twice; Qt's least line height scales; only heights of the room scale
// v1.0.0: Initial release

namespace {

// True while the style is asked at 100% — its sizes, where it puts the parts
// of a control, or how it draws one — to be scaled as a whole afterwards.
thread_local bool measuringAtAHundred = false;

// While a control is drawn like a copier: the scale of the painter, and the
// font the words are really drawn in, which the control measured itself with.
thread_local double copierFactor = 1.0;
thread_local QFont *copierWords = nullptr;
thread_local QTransform copierMapping;

// The least height Qt gives the line of words in a dropdown or a field.
constexpr int kQtsLeastLineHeight = 14;

double theFactor()
{
    return theProgramScaleInUse() / 100.0;
}

QRect scaledRect(const QRect &rect, double factor)
{
    return QRectF(rect.x() * factor, rect.y() * factor, rect.width() * factor, rect.height() * factor)
        .toAlignedRect();
}

QRect atAHundredRect(const QRect &rect, double factor)
{
    return QRectF(rect.x() / factor, rect.y() / factor, rect.width() / factor, rect.height() / factor)
        .toAlignedRect();
}

QFont atAHundredFont(QFont font, double factor)
{
    if (font.pointSizeF() > 0.0)
        font.setPointSizeF(font.pointSizeF() / factor);
    else if (font.pixelSize() > 0)
        font.setPixelSize(qMax(1, int(font.pixelSize() / factor + 0.5)));
    return font;
}

// **The style is asked as though the program stood at 100%**: the option it
// is given is made the size it would have at 100% — its rectangle, its
// words and its icons — and every size the style looks up is its own,
// unscaled. Everything is put back as it was when this ends. The option is
// the caller's own, made for this one call.
class AsAtAHundred
{
public:
    AsAtAHundred(const QStyleOption *option, double factor, const QWidget *widget)
        : m_option(const_cast<QStyleOption *>(option))
    {
        measuringAtAHundred = true;
        if (m_option == nullptr)
            return;
        m_rect = m_option->rect;
        m_metrics = m_option->fontMetrics;
        m_option->rect = atAHundredRect(m_rect, factor);
        m_option->fontMetrics = QFontMetrics(
            atAHundredFont(widget != nullptr ? widget->font() : QApplication::font(), factor));
        if (auto *button = qstyleoption_cast<QStyleOptionButton *>(m_option))
            m_icon = &button->iconSize;
        else if (auto *box = qstyleoption_cast<QStyleOptionComboBox *>(m_option))
            m_icon = &box->iconSize;
        else if (auto *tool = qstyleoption_cast<QStyleOptionToolButton *>(m_option))
            m_icon = &tool->iconSize;
        else if (auto *tab = qstyleoption_cast<QStyleOptionTab *>(m_option))
            m_icon = &tab->iconSize;
        if (m_icon != nullptr) {
            m_iconWas = *m_icon;
            *m_icon = (QSizeF(m_iconWas) / factor).toSize();
        }
    }

    ~AsAtAHundred()
    {
        measuringAtAHundred = false;
        if (m_option == nullptr)
            return;
        m_option->rect = m_rect;
        m_option->fontMetrics = m_metrics;
        if (m_icon != nullptr)
            *m_icon = m_iconWas;
    }

    AsAtAHundred(const AsAtAHundred &) = delete;
    AsAtAHundred &operator=(const AsAtAHundred &) = delete;

    // The rectangle as it really is, and as the style is told it is at 100%.
    QRect real() const { return m_rect; }
    QRect atAHundred() const { return m_option != nullptr ? m_option->rect : QRect(); }

private:
    QStyleOption *m_option;
    QRect m_rect;
    QFontMetrics m_metrics{QFont()};
    QSize *m_icon = nullptr;
    QSize m_iconWas;
};

// **And drawn like a copier**: the style draws the control at its 100% size
// into a painter enlarged or reduced by the scale, so every line, arrow,
// circle and gap of it is as large as the program draws itself, and keeps
// its shape. The words in it are drawn at their 100% size into that painter,
// so they come out at the size of the words around them.
class DrawnLikeACopier
{
public:
    DrawnLikeACopier(const QStyleOption *option, QPainter *painter, double factor, const QWidget *widget)
        : m_asAtAHundred(option, factor, widget)
        , m_painter(painter)
    {
        if (m_painter == nullptr)
            return;
        m_words = m_painter->font();
        m_wordsWere = copierWords;
        m_factorWas = copierFactor;
        m_mappingWas = copierMapping;

        // **The 100% rectangle is laid exactly onto the real one**, across
        // and down each by its own measure: by the bare percentage, the
        // rounding of the 100% rectangle drew a control a pixel or more
        // larger than its place, and its right and bottom edge were cut off.
        QTransform mapping = QTransform::fromScale(factor, factor);
        const QRect real = m_asAtAHundred.real();
        const QRect atAHundred = m_asAtAHundred.atAHundred();
        if (atAHundred.width() > 0 && atAHundred.height() > 0) {
            const double across = double(real.width()) / atAHundred.width();
            const double down = double(real.height()) / atAHundred.height();
            mapping = QTransform(across, 0, 0, down, real.x() - atAHundred.x() * across,
                                 real.y() - atAHundred.y() * down);
        }
        copierWords = &m_words;
        copierFactor = factor;
        copierMapping = mapping;
        m_painter->save();
        m_painter->setTransform(mapping, true);
        m_painter->setFont(atAHundredFont(m_words, factor));
    }

    ~DrawnLikeACopier()
    {
        if (m_painter == nullptr)
            return;
        m_painter->restore();
        copierWords = m_wordsWere;
        copierFactor = m_factorWas;
        copierMapping = m_mappingWas;
    }

    DrawnLikeACopier(const DrawnLikeACopier &) = delete;
    DrawnLikeACopier &operator=(const DrawnLikeACopier &) = delete;

private:
    AsAtAHundred m_asAtAHundred;
    QPainter *m_painter;
    QFont m_words;
    QFont *m_wordsWere = nullptr;
    double m_factorWas = 1.0;
    QTransform m_mappingWas;
};

// **Rows of lists and menus are the exception**: Qt works out and draws them
// from the words and the sizes of this style, which are already as large as
// the program draws them, and they carry a font of their own that a copier
// would reduce a second time.
bool drawnAsTheyAre(QStyle::PrimitiveElement element)
{
    switch (element) {
    // **Tick boxes and round buttons are drawn at their scaled size
    // directly**: drawn at 100% into a reduced painter their one-pixel
    // outlines became half a pixel and faded out.
    case QStyle::PE_IndicatorCheckBox:
    case QStyle::PE_IndicatorRadioButton:
    case QStyle::PE_IndicatorItemViewItemCheck:
    case QStyle::PE_FrameFocusRect:
    case QStyle::PE_PanelItemViewItem:
    case QStyle::PE_PanelItemViewRow:
    case QStyle::PE_PanelMenu:
    case QStyle::PE_FrameMenu:
    case QStyle::PE_PanelMenuBar:
        return true;
    default:
        return false;
    }
}

bool drawnAsTheyAre(QStyle::ControlElement element)
{
    switch (element) {
    case QStyle::CE_CheckBox:
    case QStyle::CE_CheckBoxLabel:
    case QStyle::CE_RadioButton:
    case QStyle::CE_RadioButtonLabel:
    case QStyle::CE_ItemViewItem:
    case QStyle::CE_MenuItem:
    case QStyle::CE_MenuBarItem:
    case QStyle::CE_MenuBarEmptyArea:
    case QStyle::CE_MenuEmptyArea:
    case QStyle::CE_MenuScroller:
    case QStyle::CE_MenuTearoff:
        return true;
    default:
        return false;
    }
}

bool measuredAsTheyAre(QStyle::ContentsType type)
{
    switch (type) {
    case QStyle::CT_ItemViewItem:
    case QStyle::CT_Menu:
    case QStyle::CT_MenuItem:
    case QStyle::CT_MenuBar:
    case QStyle::CT_MenuBarItem:
        return true;
    default:
        return false;
    }
}

bool placedAsTheyAre(QStyle::SubElement element)
{
    switch (element) {
    case QStyle::SE_ItemViewItemCheckIndicator:
    case QStyle::SE_ItemViewItemDecoration:
    case QStyle::SE_ItemViewItemText:
    case QStyle::SE_ItemViewItemFocusRect:
        return true;
    default:
        return false;
    }
}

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
    // **A control is its words — already as large as the program draws them
    // — plus the room the style puts around them**, part of it fixed in the
    // style itself. That room is measured at 100% and scaled as a whole, in
    // both directions, as a copier would (6.9.2).
    if (theProgramScaleInUse() == 100 || measuringAtAHundred || measuredAsTheyAre(type))
        return QProxyStyle::sizeFromContents(type, option, contents, widget);

    // **Qt holds the line of words in a dropdown or a field at least 14
    // pixels high**, a height made for 100%, so that least height is scaled
    // with the words. A number box is a field inside, and its field has
    // already been measured this way.
    QSize inside = contents;
    if (widget != nullptr && (type == CT_ComboBox || type == CT_LineEdit)) {
        const int words = widget->fontMetrics().height();
        if (words < kQtsLeastLineHeight)
            inside.rheight() -= kQtsLeastLineHeight - qMax(words, scaledByTheProgram(kQtsLeastLineHeight));
    }

    QSize atAHundred;
    {
        const AsAtAHundred asked(option, theFactor(), widget);
        atAHundred = QProxyStyle::sizeFromContents(type, option, inside, widget);
    }
    if (!atAHundred.isValid())
        return atAHundred;

    // A side the style makes smaller than its contents is the style's own
    // business and is left as it says.
    const QSize around = atAHundred - inside;
    return QSize(around.width() > 0 ? inside.width() + scaledByTheProgram(around.width()) : atAHundred.width(),
                 around.height() > 0 ? inside.height() + scaledByTheProgram(around.height()) : atAHundred.height());
}

QRect ScaledStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl part,
                                  const QWidget *widget) const
{
    // **Where the style puts the parts of a control** — the arrow of a
    // dropdown, the buttons of a number box, the handle of a slider — is
    // asked at 100% and scaled, so it matches what is drawn.
    const double factor = theFactor();
    if (factor == 1.0 || measuringAtAHundred)
        return QProxyStyle::subControlRect(control, option, part, widget);
    QRect atAHundred;
    {
        const AsAtAHundred asked(option, factor, widget);
        atAHundred = QProxyStyle::subControlRect(control, option, part, widget);
    }
    return scaledRect(atAHundred, factor);
}

QRect ScaledStyle::subElementRect(SubElement element, const QStyleOption *option, const QWidget *widget) const
{
    const double factor = theFactor();
    if (factor == 1.0 || measuringAtAHundred || placedAsTheyAre(element))
        return QProxyStyle::subElementRect(element, option, widget);
    QRect atAHundred;
    {
        const AsAtAHundred asked(option, factor, widget);
        atAHundred = QProxyStyle::subElementRect(element, option, widget);
    }
    return scaledRect(atAHundred, factor);
}

QStyle::SubControl ScaledStyle::hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *option,
                                                      const QPoint &position, const QWidget *widget) const
{
    const double factor = theFactor();
    if (factor == 1.0 || measuringAtAHundred)
        return QProxyStyle::hitTestComplexControl(control, option, position, widget);
    const AsAtAHundred asked(option, factor, widget);
    return QProxyStyle::hitTestComplexControl(control, option, (QPointF(position) / factor).toPoint(), widget);
}

void ScaledStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                                const QWidget *widget) const
{
    const double factor = theFactor();
    if (factor == 1.0 || measuringAtAHundred || drawnAsTheyAre(element)) {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }
    const DrawnLikeACopier copier(option, painter, factor, widget);
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void ScaledStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                              const QWidget *widget) const
{
    const double factor = theFactor();
    if (factor == 1.0 || measuringAtAHundred || drawnAsTheyAre(element)) {
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }
    const DrawnLikeACopier copier(option, painter, factor, widget);
    QProxyStyle::drawControl(element, option, painter, widget);
}

void ScaledStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                                     const QWidget *widget) const
{
    // **A group box is drawn at its scaled parts directly**: the tick box in
    // its title would otherwise fade out like any one-pixel outline in a
    // reduced painter. Its frame is a line, its title words, and both are
    // as large as the program draws them already.
    const double factor = theFactor();
    if (factor == 1.0 || measuringAtAHundred || control == CC_GroupBox) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }
    const DrawnLikeACopier copier(option, painter, factor, widget);
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

void ScaledStyle::drawItemText(QPainter *painter, const QRect &rect, int alignment, const QPalette &palette,
                               bool enabled, const QString &text, QPalette::ColorRole textRole) const
{
    // **The words in a control drawn like a copier are drawn in the font the
    // control measured itself with**, at their real size and not reduced:
    // words drawn at 100% and reduced came out a little wider than the same
    // words in the smaller font, and the end of them was cut off.
    if (copierWords == nullptr || painter == nullptr || copierFactor == 1.0) {
        QProxyStyle::drawItemText(painter, rect, alignment, palette, enabled, text, textRole);
        return;
    }
    QFont *words = copierWords;
    const QTransform mapping = copierMapping;
    copierWords = nullptr;
    // The copier laid the painter over the control on top of what it was;
    // that alone is taken off again, and the place of the words is laid
    // over the control instead.
    painter->save();
    painter->setTransform(mapping.inverted() * painter->transform());
    painter->setFont(*words);
    QProxyStyle::drawItemText(painter, mapping.mapRect(rect), alignment, palette, enabled, text, textRole);
    painter->restore();
    copierWords = words;
}
