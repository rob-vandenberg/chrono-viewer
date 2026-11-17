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

#include "start_request.h"

#include <QObject>
#include <QString>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// single_instance.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class QLocalServer;
class QLockFile;

// One running program, one window (5.6). A second start looks for a copy of
// itself already running for this person, hands over whatever it was asked
// to open, and ends itself. It is done with Qt's own means and no other
// library (5.6.1): nothing goes over a network.
//
// Which start wins is decided by a lock file and not by the connection,
// because on Linux a second program listening on a name simply takes that
// name over instead of being refused, so two starts at the same instant
// would both think they were the running program (5.6.2.3).
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    enum class Outcome
    {
        BecameTheRunningProgram, // this start is the one that stays
        HandedOver,              // another copy took it; this start ends itself
        Alone                    // nothing could be taken or reached: carry on alone
    };

    // The name of the environment variable that gives a connection name of
    // its own, so that two tests never find each other and no test can be
    // disturbed by the program the owner happens to have open (5.6.2.4).
    static const char *connectionNameVariable();

    // The connection for this person. Nothing of it is visible to any other
    // person on the machine (5.6.1), and it holds no name of theirs.
    static QString nameForThisPerson();

    // Where that name really lives: the connection itself, and the lock
    // that decides which start is the running program. Both stand in the
    // folder this person alone can reach, where the machine has one.
    static QString connectionFor(const QString &name);
    static QString lockPathFor(const QString &name);

    explicit SingleInstance(QString name, QObject *parent = nullptr);
    ~SingleInstance() override;

    // Becomes the running program, or hands what it was asked to open to
    // the one that already is: the first path and how many others were left
    // (5.3), which is the whole of what a start asks for. The paths that
    // were left are not sent, so a person choosing hundreds of files at
    // once still reaches the running window.
    //
    // `beforeFirstAttempt` exists for the test of two starts at the same
    // instant (18.12): it is called once, just before this start reaches
    // for the lock, which is where the other start wins it.
    Outcome acquire(const StartRequest &request,
                    const std::function<void()> &beforeFirstAttempt = {});

    QString name() const;

signals:
    // A second start handed this over (5.6.2.1). An empty path is somebody
    // starting the program again from its icon: bring the window forward
    // and change nothing (5.6.2.1.2).
    void handedOver(const StartRequest &request);

private:
    bool tryToHandOver(const StartRequest &request);
    void onNewConnection();

    QLocalServer *m_server = nullptr;
    std::unique_ptr<QLockFile> m_lock;
    QString m_name;
    QString m_connection;
};
