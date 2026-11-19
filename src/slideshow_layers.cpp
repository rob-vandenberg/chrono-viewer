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

#include "slideshow_layers.h"

#include <QApplication>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QRegion>
#include <QTimer>
#include <QtMath>

#include <cmath>
#include <functional>

// --- Version ------------------------------------------------------------
// slideshow_layers.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.1: Paused, a pause mark stands over the picture, and no words are said
// v1.0.0: Initial release

namespace {

// About sixty frames a second, which is what a screen shows anyway.
constexpr int kFrame = 16;

// The size of a square of Dissolve, the number of slats of Blinds, and how
// far the texts stand from the edge of the screen, in pixels.
constexpr int kDissolveSquare = 16;
constexpr int kSlats = 10;
constexpr int kMargin = 16;

// Movement starts and ends gently, which is what a person expects of a
// picture that moves.
qreal gently(qreal along)
{
    return along * along * (3.0 - 2.0 * along);
}

// The same number for the same square of the same change: whether a square
// of Dissolve has turned yet is never decided twice.
qreal theMomentOfASquare(quint32 seed, int across, int down)
{
    quint32 mixed = seed ^ (quint32(across) * 0x9E3779B1u) ^ (quint32(down) * 0x85EBCA77u);
    mixed ^= mixed >> 16;
    mixed *= 0x7FEB352Du;
    mixed ^= mixed >> 15;
    mixed *= 0x846CA68Bu;
    mixed ^= mixed >> 16;
    return qreal(mixed % 10000) / 10000.0;
}

void drawWhole(QPainter &painter, const QRect &room, const QPixmap &picture)
{
    painter.drawPixmap(room, picture);
}

// A picture drawn at a scale about the middle of the room.
void drawScaled(QPainter &painter, const QRect &room, const QPixmap &picture, qreal scale)
{
    const QSizeF size(room.width() * scale, room.height() * scale);
    const QRectF target(room.center().x() + 0.5 - size.width() / 2.0, room.center().y() + 0.5 - size.height() / 2.0,
                        size.width(), size.height());
    painter.drawPixmap(target, picture, QRectF(picture.rect()));
}

} // namespace

void drawTheTransition(QPainter &painter,
                       const QRect &room,
                       const QPixmap &from,
                       const QPixmap &to,
                       Transition kind,
                       qreal along,
                       quint32 seed)
{
    along = qBound<qreal>(0.0, along, 1.0);
    const qreal moved = gently(along);
    const int width = room.width();
    const int height = room.height();

    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    switch (kind) {
    case Transition::None:
    case Transition::Random:
        drawWhole(painter, room, along < 1.0 ? from : to);
        break;
    case Transition::Fade:
        drawWhole(painter, room, from);
        painter.setOpacity(along);
        drawWhole(painter, room, to);
        break;
    case Transition::FadeThroughBlack:
        painter.fillRect(room, Qt::black);
        if (along < 0.5) {
            painter.setOpacity(1.0 - 2.0 * along);
            drawWhole(painter, room, from);
        } else {
            painter.setOpacity(2.0 * along - 1.0);
            drawWhole(painter, room, to);
        }
        break;
    case Transition::Push: {
        const int by = qRound(width * moved);
        drawWhole(painter, room.translated(-by, 0), from);
        drawWhole(painter, room.translated(width - by, 0), to);
        break;
    }
    case Transition::SlideOver:
        drawWhole(painter, room, from);
        drawWhole(painter, room.translated(qRound(width * (1.0 - moved)), 0), to);
        break;
    case Transition::Wipe:
        drawWhole(painter, room, from);
        painter.setClipRect(QRect(room.left(), room.top(), qRound(width * moved), height));
        drawWhole(painter, room, to);
        break;
    case Transition::ZoomIn:
        drawWhole(painter, room, from);
        painter.setOpacity(qMin<qreal>(1.0, 2.0 * along));
        drawScaled(painter, room, to, moved);
        break;
    case Transition::ZoomOut:
        drawWhole(painter, room, to);
        painter.setOpacity(qMin<qreal>(1.0, 2.0 * (1.0 - along)));
        drawScaled(painter, room, from, 1.0 - moved);
        break;
    case Transition::Dissolve: {
        drawWhole(painter, room, from);
        QList<QRect> turned;
        for (int down = 0; down * kDissolveSquare < height; ++down) {
            for (int across = 0; across * kDissolveSquare < width; ++across) {
                if (theMomentOfASquare(seed, across, down) < along)
                    turned.append(QRect(room.left() + across * kDissolveSquare, room.top() + down * kDissolveSquare,
                                        kDissolveSquare, kDissolveSquare));
            }
        }
        if (along >= 1.0) {
            drawWhole(painter, room, to);
        } else if (!turned.isEmpty()) {
            QRegion region;
            region.setRects(turned.constData(), int(turned.size()));
            painter.setClipRegion(region);
            drawWhole(painter, room, to);
        }
        break;
    }
    case Transition::Circle: {
        drawWhole(painter, room, from);
        const qreal radius = moved * std::hypot(qreal(width), qreal(height)) / 2.0;
        QPainterPath circle;
        circle.addEllipse(QPointF(room.center()) + QPointF(0.5, 0.5), radius, radius);
        painter.setClipPath(circle);
        drawWhole(painter, room, to);
        break;
    }
    case Transition::Blinds: {
        drawWhole(painter, room, from);
        QRegion region;
        const qreal slat = qreal(height) / kSlats;
        for (int one = 0; one < kSlats; ++one) {
            const int top = room.top() + qRound(one * slat);
            const int next = room.top() + qRound((one + 1) * slat);
            region += QRect(room.left(), top, width, qRound((next - top) * moved));
        }
        painter.setClipRegion(region);
        drawWhole(painter, room, to);
        break;
    }
    }
    painter.restore();
}

// --- TransitionLayer ---------------------------------------------------------

TransitionLayer::TransitionLayer(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("the_transition"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    m_frames = new QTimer(this);
    m_frames->setInterval(kFrame);
    connect(m_frames, &QTimer::timeout, this, &TransitionLayer::step);
    hide();
}

void TransitionLayer::run(const QPixmap &from, const QPixmap &to, Transition kind, int milliseconds)
{
    if (kind == Transition::None || kind == Transition::Random || milliseconds <= 0 || from.isNull() || to.isNull()) {
        stop();
        return;
    }
    m_from = from;
    m_to = to;
    m_kind = kind;
    m_milliseconds = milliseconds;
    m_seed = QRandomGenerator::global()->generate();
    m_began.start();
    show();
    raise();
    m_frames->start();
    update();
}

void TransitionLayer::stop()
{
    m_frames->stop();
    m_from = QPixmap();
    m_to = QPixmap();
    m_kind = Transition::None;
    hide();
}

bool TransitionLayer::isRunning() const
{
    return m_frames->isActive();
}

Transition TransitionLayer::kindRunning() const
{
    return m_kind;
}

void TransitionLayer::step()
{
    // **Measured by the clock** (as the fade of 7.11.4.2 is): it takes the
    // same time on a fast machine and a slow one.
    if (m_began.elapsed() >= m_milliseconds) {
        stop();
        return;
    }
    update();
}

void TransitionLayer::paintEvent(QPaintEvent *)
{
    if (!isRunning())
        return;
    QPainter painter(this);
    const qreal along = m_milliseconds > 0 ? qreal(m_began.elapsed()) / m_milliseconds : 1.0;
    drawTheTransition(painter, rect(), m_from, m_to, m_kind, along, m_seed);
}

// --- SlideshowTexts ----------------------------------------------------------

SlideshowTexts::SlideshowTexts(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("the_slideshow_texts"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
}

void SlideshowTexts::setTheLooks(const SlideshowSettings &settings)
{
    m_settings = settings;
    update();
}

void SlideshowTexts::setTheWords(Which which, const QString &words)
{
    QString &kept = which == Which::FileName ? m_fileName : which == Which::Details ? m_details : m_countdown;
    if (kept == words)
        return;
    kept = words;
    update();
}

QString SlideshowTexts::theWords(Which which) const
{
    return which == Which::FileName ? m_fileName : which == Which::Details ? m_details : m_countdown;
}

void SlideshowTexts::setRoomTakenAtTheBottom(int pixels)
{
    m_roomTakenAtTheBottom = qMax(0, pixels);
    update();
}

const TextLook &SlideshowTexts::lookOf(Which which) const
{
    return which == Which::FileName ? m_settings.fileName
           : which == Which::Details ? m_settings.details
                                     : m_settings.countdown;
}

QList<SlideshowTexts::Placed> SlideshowTexts::placeThem() const
{
    QList<Placed> placed;
    const QRect room = rect().adjusted(kMargin, kMargin, -kMargin, -kMargin - m_roomTakenAtTheBottom);
    if (room.width() <= 0 || room.height() <= 0)
        return placed;

    // **Texts that share a place stand one under the other** (10.7.8.4): the
    // file name above the details, and the countdown below them both.
    static const Which order[] = {Which::FileName, Which::Details, Which::Countdown};
    static const Corner corners[] = {Corner::TopLeft,    Corner::TopCenter,    Corner::TopRight,
                                     Corner::BottomLeft, Corner::BottomCenter, Corner::BottomRight};
    for (const Corner corner : corners) {
        QList<Placed> here;
        int tall = 0;
        for (const Which which : order) {
            const TextLook &look = lookOf(which);
            const QString words = theWords(which);
            if (!look.shown || look.corner != corner || words.isEmpty())
                continue;
            QFont font = look.typeface.isEmpty() ? QApplication::font() : QFont(look.typeface);
            font.setPointSize(look.pointSize);
            font.setWeight(QFont::Weight(look.weight));
            const QFontMetrics metrics(font);
            const QString fits = metrics.elidedText(words, Qt::ElideRight, room.width());
            const int width = qMin(room.width(), metrics.horizontalAdvance(fits) + 2);
            here.append({which, QRect(0, 0, width, metrics.height()), fits, font, &look});
            tall += metrics.height();
        }
        if (here.isEmpty())
            continue;

        const bool atTheTop = corner == Corner::TopLeft || corner == Corner::TopCenter || corner == Corner::TopRight;
        int y = atTheTop ? room.top() : room.bottom() + 1 - tall;
        for (Placed &one : here) {
            int x = room.left();
            if (corner == Corner::TopCenter || corner == Corner::BottomCenter)
                x = room.left() + (room.width() - one.where.width()) / 2;
            else if (corner == Corner::TopRight || corner == Corner::BottomRight)
                x = room.right() + 1 - one.where.width();
            one.where.moveTo(x, y);
            y += one.where.height();
            placed.append(one);
        }
    }
    return placed;
}

QRect SlideshowTexts::whereItStands(Which which) const
{
    for (const Placed &one : placeThem()) {
        if (one.which == which)
            return one.where;
    }
    return QRect();
}

void SlideshowTexts::setPaused(bool paused)
{
    if (m_paused == paused)
        return;
    m_paused = paused;
    update();
}

bool SlideshowTexts::thePauseMarkIsShown() const
{
    return m_paused;
}

QRect SlideshowTexts::whereThePauseMarkStands() const
{
    if (!m_paused)
        return QRect();
    QRect circle(0, 0, kPauseMarkAcross, kPauseMarkAcross);
    circle.moveCenter(QPoint(width() / 2, height() * 2 / 3));
    return circle;
}

void SlideshowTexts::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // **An opacity covers the whole of what it is for** (10.7.2, 10.7.8):
    // the thing is drawn whole on a layer of its own and the layer is laid
    // on at that opacity, so that a fainter text does not show its own
    // shadow through its letters, nor the pause mark its circle through its
    // bars.
    const qreal ratio = devicePixelRatioF();
    const auto drawn = [&](const QRectF &area, int percent, qreal reach,
                           const std::function<void(QPainter &)> &draw) {
        const qreal opacity = qBound(0, percent, 100) / 100.0;
        if (opacity <= 0.0)
            return;
        if (opacity >= 1.0) {
            draw(painter);
            return;
        }
        // The layer reaches as far past the thing as its shadow and outline
        // do, so that a fainter text keeps the shape it has at 100%.
        const int past = qCeil(reach) + 2;
        const QRect box = area.toAlignedRect().adjusted(-past, -past, past, past).intersected(rect());
        if (box.isEmpty())
            return;
        QImage layer(box.size() * ratio, QImage::Format_ARGB32_Premultiplied);
        layer.setDevicePixelRatio(ratio);
        layer.fill(Qt::transparent);
        QPainter onTheLayer(&layer);
        onTheLayer.setRenderHint(QPainter::Antialiasing);
        onTheLayer.translate(-box.topLeft());
        draw(onTheLayer);
        onTheLayer.end();
        painter.setOpacity(opacity);
        painter.drawImage(box.topLeft(), layer);
        painter.setOpacity(1.0);
    };

    // **The pause mark** (10.7.2): see-through white, so the picture still
    // shows through it, and two black bars that do not.
    if (m_paused) {
        const QRectF circle = whereThePauseMarkStands();
        drawn(circle, m_settings.pauseMarkOpacity, 0.0, [&](QPainter &on) {
            on.setPen(Qt::NoPen);
            on.setBrush(QColor(255, 255, 255, 178));
            on.drawEllipse(circle);
            const qreal barWide = circle.width() * 0.12;
            const qreal barHigh = circle.height() * 0.42;
            const qreal between = circle.width() * 0.10;
            const qreal top = circle.center().y() - barHigh / 2.0;
            on.setBrush(Qt::black);
            on.drawRect(QRectF(circle.center().x() - between / 2.0 - barWide, top, barWide, barHigh));
            on.drawRect(QRectF(circle.center().x() + between / 2.0, top, barWide, barHigh));
        });
    }
    for (const Placed &one : placeThem()) {
        const QFontMetrics metrics(one.font);
        QPainterPath path;
        path.addText(QPointF(one.where.left() + 1, one.where.top() + metrics.ascent()), one.font, one.words);
        const qreal size = one.font.pixelSize() > 0 ? one.font.pixelSize() : metrics.height() * 0.8;
        const qreal shadowBy = qMax<qreal>(1.0, size / 14.0);
        const qreal outlineWide = qMax<qreal>(1.5, size / 8.0);
        drawn(QRectF(one.where), one.look->opacity, shadowBy + outlineWide, [&](QPainter &on) {
            // **The shadow and the outline are black** (10.7.8), so that
            // white letters can be read on a white sky and on snow.
            if (one.look->shadow) {
                on.fillPath(path.translated(shadowBy, shadowBy), QColor(0, 0, 0, 170));
            }
            if (one.look->outline) {
                QPen pen(Qt::black, outlineWide);
                pen.setJoinStyle(Qt::RoundJoin);
                on.strokePath(path, pen);
            }
            on.fillPath(path, one.look->colour);
        });
    }
}
