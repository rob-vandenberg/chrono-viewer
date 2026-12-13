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



#include "about_box_parts.h"

#include "program_scale.h"
#include "theme.h"
#include "scaled_style.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionSlider>
#include <QTextEdit>

#include <algorithm>

// --- Version ------------------------------------------------------------
// about_box_parts.cpp 2.0.80

// --- Version history ----------------------------------------------------
// v2.0.80: The scroll bar without a border, its handle 2 pixels from its sides and none from its ends
// v2.0.74: The colours of the theme's named table, the scroll bar's groove its own colour
// v1.2.70: Initial release: the colours, buttons, scroll bar and licence field of the About box

namespace {

// Rounded corners of a button and of the scroll bar's handle, at 100%.
constexpr int kButtonCorner = 3;
constexpr int kHandleCorner = 2;

// The handle stands this far inside the scroll bar's sides, at 100%.
constexpr int kHandleInset = 2;

} // namespace

namespace {

// **The colours of the program's own table** (application-requirements.md
// 9.2), the same in every Chrono program; the About box keeps none of its own.
AboutColours fromTheTable(bool dark)
{
    using chrono_viewer::ThemeColour;
    const auto colour = [dark](ThemeColour name) { return chrono_viewer::themeColour(name, dark); };
    return {colour(ThemeColour::Window),          colour(ThemeColour::WindowText),
            colour(ThemeColour::Base),            colour(ThemeColour::FieldBorder),
            colour(ThemeColour::ScrollbarHandle), colour(ThemeColour::ButtonTop),
            colour(ThemeColour::ButtonBottom),    colour(ThemeColour::Link),
            colour(ThemeColour::ButtonText),      colour(ThemeColour::ButtonBorder),
            colour(ThemeColour::Highlight),       colour(ThemeColour::HighlightedText),
            colour(ThemeColour::ScrollbarGroove)};
}

} // namespace

AboutColours AboutColours::dark()
{
    return fromTheTable(true);
}

AboutColours AboutColours::light()
{
    return fromTheTable(false);
}

AboutColours AboutColours::ofTheThemeInUse()
{
    return chrono_viewer::usesDarkColours() ? dark() : light();
}

void AboutButton::setColours(const AboutColours &colours)
{
    m_colours = colours;
    update();
}

void AboutButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF outline = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal corner = chrono_viewer::scaledSize(kButtonCorner);

    // Pressed, the gradient turns round, so the button looks pushed in.
    QLinearGradient gradient(outline.topLeft(), outline.bottomLeft());
    gradient.setColorAt(0.0, isDown() ? m_colours.buttonBottom : m_colours.buttonTop);
    gradient.setColorAt(1.0, isDown() ? m_colours.buttonTop : m_colours.buttonBottom);
    painter.setBrush(gradient);
    // The keyboard's place is shown by the outline in the colour of selected text.
    painter.setPen(QPen(hasFocus() ? m_colours.selectedBackground : m_colours.buttonOutline, 1.0));
    painter.drawRoundedRect(outline, corner, corner);

    QColor words = m_colours.buttonText;
    if (!isEnabled())
        words.setAlphaF(0.5);
    painter.setPen(words);
    painter.setFont(font());
    painter.drawText(rect(), Qt::AlignCenter | Qt::TextShowMnemonic, text());
}

AboutScrollBar::AboutScrollBar(QWidget *parent)
    : QScrollBar(Qt::Vertical, parent)
{
}

void AboutScrollBar::setColours(const AboutColours &colours)
{
    m_colours = colours;
    update();
}

void AboutScrollBar::paintEvent(QPaintEvent *)
{
    QStyleOptionSlider option;
    initStyleOption(&option);
    const QRect lineUp = style()->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSubLine, this);
    const QRect lineDown = style()->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarAddLine, this);
    const QRect handle = style()->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSlider, this);

    QPainter painter(this);
    // No border: scroll bars have none (application-requirements.md 2.6).
    painter.fillRect(rect(), m_colours.groove);

    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_colours.handle);
    // An arrow at both ends, pointing the way it scrolls.
    const auto arrow = [&painter](const QRect &place, bool up) {
        const QPointF middle = QRectF(place).center();
        const qreal half = std::max<qreal>(2.0, place.width() * 0.2);
        QPainterPath path;
        if (up) {
            path.moveTo(middle.x() - half, middle.y() + half / 2);
            path.lineTo(middle.x() + half, middle.y() + half / 2);
            path.lineTo(middle.x(), middle.y() - half / 2);
        } else {
            path.moveTo(middle.x() - half, middle.y() - half / 2);
            path.lineTo(middle.x() + half, middle.y() - half / 2);
            path.lineTo(middle.x(), middle.y() + half / 2);
        }
        path.closeSubpath();
        painter.drawPath(path);
    };
    arrow(lineUp, true);
    arrow(lineDown, false);

    // The handle, only when there is something to scroll.
    if (maximum() > minimum() && handle.isValid()) {
        const int inset = chrono_viewer::scaledSize(kHandleInset);
        // 2 pixels of margin on the sides, none at the ends (2.6).
        const QRectF shown = QRectF(handle).adjusted(inset, 0, -inset, 0);
        const qreal corner = chrono_viewer::scaledSize(kHandleCorner);
        painter.drawRoundedRect(shown, corner, corner);
    }
}

// The text box itself: its background, its border, and the text inside.
class LicenceField::Box : public QWidget
{
public:
    explicit Box(QWidget *parent)
        : QWidget(parent)
    {
    }

    AboutColours colours = AboutColours::light();

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), colours.fieldBackground);
        painter.setPen(colours.border);
        painter.drawRect(rect().adjusted(0, 0, -1, -1));
    }
};

LicenceField::LicenceField(QWidget *parent)
    : QWidget(parent)
    , m_box(new Box(this))
    , m_text(new QTextEdit(m_box))
    , m_bar(new AboutScrollBar(this))
{
    m_text->setFrameShape(QFrame::NoFrame);
    m_text->document()->setDocumentMargin(0);
    // The field's own scroll bars are never shown: the one beside it is.
    m_text->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_text->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_text->installEventFilter(this);

    auto *inside = new QHBoxLayout(m_box);
    inside->addWidget(m_text);

    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(m_box, 1);
    row->addWidget(m_bar);

    // **The two always move together**: the text moves the bar, the bar the text.
    QScrollBar *own = m_text->verticalScrollBar();
    const auto followTheText = [this, own] {
        const int line = m_text->fontMetrics().lineSpacing();
        own->setSingleStep(line);
        m_bar->setRange(own->minimum(), own->maximum());
        m_bar->setPageStep(own->pageStep());
        m_bar->setSingleStep(line);
        m_bar->setValue(own->value());
    };
    connect(own, &QScrollBar::rangeChanged, this, followTheText);
    connect(own, &QScrollBar::valueChanged, m_bar, &QScrollBar::setValue);
    connect(m_bar, &QScrollBar::valueChanged, own, &QScrollBar::setValue);
    followTheText();
}

QWidget *LicenceField::box() const
{
    return m_box;
}

void LicenceField::setSizes(QSize box, int inside, int gap, int barWidth)
{
    m_box->setMinimumSize(box);
    // The border is one pixel; the text stands the given room inside it.
    m_box->layout()->setContentsMargins(1 + inside, 1 + inside, 1 + inside, 1 + inside);
    layout()->setSpacing(gap);
    m_bar->setFixedWidth(barWidth);
    m_bar->setMinimumHeight(box.height());
}

void LicenceField::setColours(const AboutColours &colours)
{
    m_box->colours = colours;
    m_box->update();
    m_bar->setColours(colours);
    QPalette palette = m_text->palette();
    for (const auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        palette.setColor(group, QPalette::Base, colours.fieldBackground);
        palette.setColor(group, QPalette::Window, colours.fieldBackground);
        palette.setColor(group, QPalette::Text, colours.text);
        palette.setColor(group, QPalette::Highlight, colours.selectedBackground);
        palette.setColor(group, QPalette::HighlightedText, colours.selectedText);
    }
    m_text->setPalette(palette);
}

bool LicenceField::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_text && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        const Qt::KeyboardModifiers modifiers = key->modifiers() & ~Qt::KeypadModifier;
        QScrollBar *own = m_text->verticalScrollBar();
        if (modifiers == Qt::NoModifier) {
            switch (key->key()) {
            case Qt::Key_Up:
                own->triggerAction(QAbstractSlider::SliderSingleStepSub);
                return true;
            case Qt::Key_Down:
                own->triggerAction(QAbstractSlider::SliderSingleStepAdd);
                return true;
            case Qt::Key_PageUp:
                own->triggerAction(QAbstractSlider::SliderPageStepSub);
                return true;
            case Qt::Key_PageDown:
                own->triggerAction(QAbstractSlider::SliderPageStepAdd);
                return true;
            case Qt::Key_Home:
                own->triggerAction(QAbstractSlider::SliderToMinimum);
                return true;
            case Qt::Key_End:
                own->triggerAction(QAbstractSlider::SliderToMaximum);
                return true;
            default:
                break;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}
