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

#include "single_instance.h"

#include <QCryptographicHash>
#include <QDataStream>
#include <QDir>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QStandardPaths>
#include <QThread>

// --- Version ------------------------------------------------------------
// single_instance.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// One path and one number is all that is ever handed over, so anything
// larger than this is not this program talking: nothing can make it hold a
// block of memory by talking to it.
constexpr qint64 kMostWeRead = 64 * 1024;

constexpr int kConnectMilliseconds = 500;
constexpr int kWriteMilliseconds = 1000;

// The shape of what is handed over. A machine reads it, so it is not
// translatable and it is not to drift: both ends say the same version.
constexpr QDataStream::Version kStreamVersion = QDataStream::Qt_6_0;

// The program that has just won the lock takes a moment to begin listening.
// A start that arrives in that moment looks again rather than giving up.
constexpr int kAttempts = 4;
constexpr unsigned long kBetweenAttemptsMilliseconds = 50;

// The folder this person alone can reach, which on Linux is the one the
// system makes for them and nobody else. Where a machine has no such folder
// — Windows is one — the temporary folder is already that person's own.
QString folderForThisPerson()
{
    const QString ours = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    return ours.isEmpty() ? QDir::tempPath() : ours;
}

} // namespace

QString SingleInstance::lockPathFor(const QString &name)
{
    return folderForThisPerson() + QLatin1Char('/') + name + QLatin1String(".lock");
}

QString SingleInstance::connectionFor(const QString &name)
{
#ifdef Q_OS_WIN
    // On Windows a local connection is a named pipe, which has a name and
    // not a place in a folder. It belongs to the person who made it there,
    // so the name stands as it is.
    return name;
#else
    // Everywhere else the connection is a file, and it is made in the
    // folder this person alone can write in, so that nothing of it is
    // visible to anybody else and nobody else can take the name first
    // (5.6.1).
    const QString ours = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (ours.isEmpty())
        return name;
    return ours + QLatin1Char('/') + name + QLatin1String(".connection");
#endif
}

const char *SingleInstance::connectionNameVariable()
{
    return "CHRONO_VIEWER_CONNECTION_NAME";
}

QString SingleInstance::nameForThisPerson()
{
    const QString fromEnvironment = qEnvironmentVariable(connectionNameVariable());
    if (!fromEnvironment.isEmpty())
        return fromEnvironment;

    // The name must differ between people on one machine and must say
    // nothing about any of them, so it is a digest and not a name.
    QByteArray who;
    who += qgetenv("USER");
    who += '\n';
    who += qgetenv("USERNAME");
    who += '\n';
    who += QDir::homePath().toUtf8();

    const QByteArray digest =
        QCryptographicHash::hash(who, QCryptographicHash::Sha256).toHex().left(16);
    return QStringLiteral("chrono-viewer-") + QString::fromLatin1(digest);
}

SingleInstance::SingleInstance(QString name, QObject *parent)
    : QObject(parent)
    , m_server(new QLocalServer(this))
    , m_name(std::move(name))
    , m_connection(connectionFor(m_name))
{
    // Nobody else on this machine may reach it (5.6.1).
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, &SingleInstance::onNewConnection);
}

SingleInstance::~SingleInstance()
{
    if (m_server->isListening())
        m_server->close();
    // The lock is given up here, so that the next start finds it free.
    m_lock.reset();
}

QString SingleInstance::name() const
{
    return m_name;
}

bool SingleInstance::tryToHandOver(const StartRequest &request)
{
    QLocalSocket socket;
    socket.connectToServer(m_connection);
    if (!socket.waitForConnected(kConnectMilliseconds))
        return false;

    QByteArray block;
    {
        QDataStream out(&block, QIODevice::WriteOnly);
        out.setVersion(kStreamVersion);
        out << request.path << qint32(request.othersLeft);
    }
    if (block.size() > kMostWeRead)
        return false;

    socket.write(block);
    if (!socket.waitForBytesWritten(kWriteMilliseconds))
        return false;

    socket.disconnectFromServer();
    if (socket.state() != QLocalSocket::UnconnectedState)
        socket.waitForDisconnected(kWriteMilliseconds);
    return true;
}

SingleInstance::Outcome SingleInstance::acquire(
    const StartRequest &request, const std::function<void()> &beforeFirstAttempt)
{
    if (beforeFirstAttempt)
        beforeFirstAttempt();

    m_lock = std::make_unique<QLockFile>(lockPathFor(m_name));
    // A lock is never old enough to be thrown away for its age alone; what
    // makes it worth nothing is the program that held it being gone, which
    // Qt sees for itself. That is a copy that cannot be reached, and it is
    // not a copy (5.6.2).
    m_lock->setStaleLockTime(0);

    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        if (m_lock->tryLock(0)) {
            // This start is the running program. Whatever a program that
            // died left behind is cleared away before listening.
            QLocalServer::removeServer(m_connection);
            if (m_server->listen(m_connection))
                return Outcome::BecameTheRunningProgram;

            // It holds the lock but cannot be reached by anybody. Rather
            // than refuse to start, it carries on alone (5.6.2).
            return Outcome::Alone;
        }

        // Somebody else holds it. Either they are already listening, or
        // they won the lock an instant ago and are about to (5.6.2.3).
        if (tryToHandOver(request))
            return Outcome::HandedOver;

        if (attempt + 1 < kAttempts)
            QThread::msleep(kBetweenAttemptsMilliseconds);
    }

    // Neither the one nor the other, which must not stop the program from
    // starting (5.6.2).
    m_lock.reset();
    return Outcome::Alone;
}

void SingleInstance::onNewConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QLocalSocket::deleteLater);
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
            if (socket->bytesAvailable() > kMostWeRead) {
                socket->abort();
                socket->deleteLater();
                return;
            }

            QDataStream in(socket);
            in.setVersion(kStreamVersion);
            in.startTransaction();

            StartRequest request;
            qint32 othersLeft = 0;
            in >> request.path >> othersLeft;
            if (!in.commitTransaction())
                return; // not all of it has come in yet
            request.othersLeft = othersLeft > 0 ? othersLeft : 0;

            socket->disconnectFromServer();
            emit handedOver(request);
        });
    }
}
