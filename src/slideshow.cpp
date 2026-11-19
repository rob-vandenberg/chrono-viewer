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

#include "slideshow.h"

#include <QCoreApplication>
#include <QPointer>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#endif

// --- Version ------------------------------------------------------------
// slideshow.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// How often the countdown looks at the clock. It says a new number only when
// the whole seconds change.
constexpr int kTick = 100;

bool g_neverTellTheSystem = false;

} // namespace

// --- Slideshow ---------------------------------------------------------------

Slideshow::Slideshow(QObject *parent)
    : QObject(parent)
{
    m_slide = new QTimer(this);
    m_slide->setSingleShot(true);
    m_slide->setTimerType(Qt::PreciseTimer);
    connect(m_slide, &QTimer::timeout, this, &Slideshow::theTimeIsUpNow);
    m_ticks = new QTimer(this);
    m_ticks->setInterval(kTick);
    connect(m_ticks, &QTimer::timeout, this, &Slideshow::tick);
}

Slideshow::State Slideshow::state() const
{
    return m_state;
}

bool Slideshow::isOn() const
{
    return m_state != State::Off;
}

void Slideshow::start(int millisecondsPerSlide)
{
    m_millisecondsPerSlide = qMax(1, millisecondsPerSlide);
    m_state = State::Running;
    startTheTimeAgain();
}

void Slideshow::pause()
{
    if (m_state != State::Running)
        return;
    m_state = State::Paused;
    m_leftWhenPaused = m_waiting ? m_millisecondsPerSlide : qMax<qint64>(0, m_deadline.remainingTime());
    m_slide->stop();
    m_ticks->stop();
}

void Slideshow::resume()
{
    if (m_state != State::Paused)
        return;
    m_state = State::Running;
    if (m_waiting)
        return;
    m_deadline.setRemainingTime(m_leftWhenPaused, Qt::PreciseTimer);
    m_slide->start(int(qMax<qint64>(0, m_leftWhenPaused)));
    m_ticks->start();
    tick();
}

void Slideshow::stop()
{
    m_state = State::Off;
    m_waiting = false;
    m_slide->stop();
    m_ticks->stop();
    m_lastSaid = -2;
}

void Slideshow::startTheTimeAgain()
{
    if (m_state == State::Off)
        return;
    m_waiting = false;
    if (m_state == State::Paused) {
        m_leftWhenPaused = m_millisecondsPerSlide;
        tick();
        return;
    }
    m_deadline.setRemainingTime(m_millisecondsPerSlide, Qt::PreciseTimer);
    m_slide->start(m_millisecondsPerSlide);
    m_ticks->start();
    tick();
}

void Slideshow::waitForThePicture()
{
    if (m_state == State::Off)
        return;
    m_waiting = true;
    m_slide->stop();
    m_ticks->stop();
    tick();
}

bool Slideshow::isWaitingForThePicture() const
{
    return m_waiting;
}

void Slideshow::setMillisecondsPerSlide(int milliseconds)
{
    m_millisecondsPerSlide = qMax(1, milliseconds);
}

int Slideshow::secondsLeft() const
{
    if (m_state == State::Off || m_waiting)
        return -1;
    const qint64 left = m_state == State::Paused ? m_leftWhenPaused : qMax<qint64>(0, m_deadline.remainingTime());
    return int((left + 999) / 1000);
}

void Slideshow::theTimeIsUpNow()
{
    if (m_state != State::Running)
        return;
    m_slide->stop();
    m_ticks->stop();
    emit timeIsUp();
}

void Slideshow::tick()
{
    const int now = secondsLeft();
    if (now == m_lastSaid)
        return;
    m_lastSaid = now;
    emit secondsLeftChanged(now);
}

// --- KeepAwake ---------------------------------------------------------------

KeepAwake::KeepAwake(QObject *parent)
    : QObject(parent)
{
}

KeepAwake::~KeepAwake()
{
    letGo();
}

void KeepAwake::neverTellTheSystem(bool never)
{
    g_neverTellTheSystem = never;
}

void KeepAwake::hold()
{
    if (m_held)
        return;
    m_held = true;
    ++m_asked;
    tellTheSystem(true);
}

void KeepAwake::letGo()
{
    if (!m_held)
        return;
    m_held = false;
    ++m_asked;
    tellTheSystem(false);
}

bool KeepAwake::isHeld() const
{
    return m_held;
}

void KeepAwake::tellTheSystem(bool holding)
{
    if (g_neverTellTheSystem)
        return;

#ifdef Q_OS_WIN
    // **The display and the machine stay on while this thread says so**,
    // and go back to what Windows decides the moment it stops saying it.
    SetThreadExecutionState(holding ? (ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED) : ES_CONTINUOUS);
#else
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;

    if (!holding) {
        if (!m_haveACookie)
            return; // the answer is still on its way, and lets go when it comes
        QDBusMessage letGo = m_cookieIsGnomes
                                 ? QDBusMessage::createMethodCall(QStringLiteral("org.gnome.SessionManager"),
                                                                  QStringLiteral("/org/gnome/SessionManager"),
                                                                  QStringLiteral("org.gnome.SessionManager"),
                                                                  QStringLiteral("Uninhibit"))
                                 : QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.ScreenSaver"),
                                                                  QStringLiteral("/org/freedesktop/ScreenSaver"),
                                                                  QStringLiteral("org.freedesktop.ScreenSaver"),
                                                                  QStringLiteral("UnInhibit"));
        letGo << m_cookie;
        bus.asyncCall(letGo);
        m_haveACookie = false;
        return;
    }

    // **Asked without waiting for the answer** (4.2): the desktop answers
    // when it answers, and if the slideshow stopped in the meantime the
    // hold is let go the moment it arrives.
    const QString reason = QCoreApplication::translate("Slideshow", "A slideshow is running");
    QDBusMessage ask = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.ScreenSaver"),
                                                      QStringLiteral("/org/freedesktop/ScreenSaver"),
                                                      QStringLiteral("org.freedesktop.ScreenSaver"),
                                                      QStringLiteral("Inhibit"));
    ask << QStringLiteral("Chrono Viewer") << reason;
    const quint64 asked = m_asked;
    QPointer<KeepAwake> self(this);
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(ask), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [self, asked, reason, bus](QDBusPendingCallWatcher *done) mutable {
        done->deleteLater();
        if (!self)
            return;
        const QDBusPendingReply<quint32> reply = *done;
        if (!reply.isError()) {
            self->m_cookie = reply.value();
            self->m_haveACookie = true;
            self->m_cookieIsGnomes = false;
            // Stopped, or stopped and started again, while it was asked:
            // exactly this hold is let go.
            if (!self->m_held || self->m_asked != asked)
                self->tellTheSystem(false);
            return;
        }

        // **A GNOME desktop answers on a name of its own.**
        QDBusMessage gnome = QDBusMessage::createMethodCall(QStringLiteral("org.gnome.SessionManager"),
                                                            QStringLiteral("/org/gnome/SessionManager"),
                                                            QStringLiteral("org.gnome.SessionManager"),
                                                            QStringLiteral("Inhibit"));
        gnome << QStringLiteral("Chrono Viewer") << quint32(0) << reason << quint32(8); // 8: idle
        auto *second = new QDBusPendingCallWatcher(bus.asyncCall(gnome), self);
        QObject::connect(second, &QDBusPendingCallWatcher::finished, self, [self, asked](QDBusPendingCallWatcher *answered) {
            answered->deleteLater();
            if (!self)
                return;
            const QDBusPendingReply<quint32> theirs = *answered;
            if (theirs.isError())
                return;
            self->m_cookie = theirs.value();
            self->m_haveACookie = true;
            self->m_cookieIsGnomes = true;
            if (!self->m_held || self->m_asked != asked)
                self->tellTheSystem(false);
        });
    });
#endif
}
