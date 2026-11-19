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

#include <QDeadlineTimer>
#include <QObject>

// --- Version ------------------------------------------------------------
// slideshow.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class QTimer;

// **The clock of the slideshow** (10.7): running, paused or off, and how long
// the picture on the screen has left. It knows nothing of pictures: the
// window tells it when one is on the screen, and it says when the time is
// up.
class Slideshow : public QObject
{
    Q_OBJECT

public:
    enum class State
    {
        Off,
        Running,
        Paused
    };

    explicit Slideshow(QObject *parent = nullptr);

    State state() const;
    bool isOn() const; // running or paused

    // Starts it, with the picture on the screen given this long.
    void start(int millisecondsPerSlide);
    void pause();
    void resume();
    void stop();

    // **A picture is on the screen**: its time starts now (10.7.4). Paused,
    // it starts whole and stands still until the slideshow resumes.
    void startTheTimeAgain();

    // **The next picture has been asked for and is not on the screen yet**:
    // no time passes until it is (10.7.4), and there is no countdown.
    void waitForThePicture();
    bool isWaitingForThePicture() const;

    void setMillisecondsPerSlide(int milliseconds);

    // The whole seconds left on this picture, as the countdown shows them
    // (10.7.8.1), or -1 while the next picture is awaited or it is off.
    int secondsLeft() const;

public slots:
    // What the clock does when the time is up, here so that a test can make
    // the time be up without waiting for it (OR-11).
    void theTimeIsUpNow();

signals:
    void timeIsUp();
    void secondsLeftChanged(int seconds);

private:
    void tick();

    State m_state = State::Off;
    bool m_waiting = false;
    int m_millisecondsPerSlide = 5000;
    QDeadlineTimer m_deadline;
    qint64 m_leftWhenPaused = 0;
    int m_lastSaid = -2;
    QTimer *m_slide = nullptr;
    QTimer *m_ticks = nullptr;
};

// **The screen kept awake while a slideshow runs** (10.7.6), and let go the
// moment it stops (10.6). On Linux it asks the desktop over D-Bus, on Windows
// it tells Windows itself; neither needs a library of its own.
class KeepAwake : public QObject
{
    Q_OBJECT

public:
    explicit KeepAwake(QObject *parent = nullptr);
    ~KeepAwake() override;

    void hold();
    void letGo();
    bool isHeld() const;

    // **A test never touches the machine it runs on** (OR-11): with this
    // set, holding and letting go are only written down.
    static void neverTellTheSystem(bool never);

private:
    void tellTheSystem(bool holding);

    bool m_held = false;
    quint64 m_asked = 0;

    // What the desktop answered on Linux, which it needs back to let go.
    quint32 m_cookie = 0;
    bool m_haveACookie = false;
    bool m_cookieIsGnomes = false;
};
