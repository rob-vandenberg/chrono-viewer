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

#include <QElapsedTimer>
#include <QPixmap>
#include <QWidget>

// --- Version ------------------------------------------------------------
// slideshow_layers.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: Paused, a pause mark stands over the picture, and no words are said
// v1.0.0: Initial release

class QPainter;
class QTimer;

// **One moment of a transition** (10.7.7): the picture that was on the screen
// going over into the one that is there now, `along` of the way, from 0 at
// the start to 1 at the end. It blends two pictures already on hand and
// reads nothing (4.2). `seed` makes Dissolve the same at every moment of
// one change, and different from one change to the next.
void drawTheTransition(QPainter &painter,
                       const QRect &room,
                       const QPixmap &from,
                       const QPixmap &to,
                       Transition kind,
                       qreal along,
                       quint32 seed);

// **The transition, lying over the picture while it runs.** It takes no
// click: the picture under it answers every one, as ever.
class TransitionLayer : public QWidget
{
    Q_OBJECT

public:
    explicit TransitionLayer(QWidget *parent = nullptr);

    // From the one picture to the other, in this long. Random has already
    // been settled into one of the others by the time it gets here.
    void run(const QPixmap &from, const QPixmap &to, Transition kind, int milliseconds);
    void stop();
    bool isRunning() const;
    Transition kindRunning() const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void step();

    QPixmap m_from;
    QPixmap m_to;
    Transition m_kind = Transition::None;
    int m_milliseconds = 0;
    quint32 m_seed = 0;
    QElapsedTimer m_began;
    QTimer *m_frames = nullptr;
};

// **The three texts over the picture** (10.7.8): the countdown, the file
// name and the picture details, each where and how the Slideshow page says.
// They take no click.
class SlideshowTexts : public QWidget
{
    Q_OBJECT

public:
    enum class Which
    {
        FileName,
        Details,
        Countdown
    };

    explicit SlideshowTexts(QWidget *parent = nullptr);

    void setTheLooks(const SlideshowSettings &settings);
    void setTheWords(Which which, const QString &words);
    QString theWords(Which which) const;

    // What lies over the bottom of the picture in full screen: the strip
    // (9.10.2.2). The texts stand above it.
    void setRoomTakenAtTheBottom(int pixels);

    // Where each text stands now, nothing where it is not shown: for the
    // tests, and the same arithmetic the drawing uses.
    QRect whereItStands(Which which) const;

    // **The pause mark** (10.7.2): a white circle of 150 points with two
    // black bars, centred across the picture at two thirds of its height,
    // while the slideshow is paused. Points grow with the desktop's scale.
    static constexpr int kPauseMarkAcross = 150;
    void setPaused(bool paused);
    bool thePauseMarkIsShown() const;
    QRect whereThePauseMarkStands() const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct Placed
    {
        Which which;
        QRect where;
        QString words;
        QFont font;
        const TextLook *look;
    };
    QList<Placed> placeThem() const;
    const TextLook &lookOf(Which which) const;

    SlideshowSettings m_settings;
    QString m_fileName;
    QString m_details;
    QString m_countdown;
    int m_roomTakenAtTheBottom = 0;
    bool m_paused = false;
};
