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

#include "start_request.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QDataStream>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_single_instance.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// Each of these gives the program a connection name of its own, so no test
// ever meets another test or the owner's own running copy (5.6.2.4).

class TestSingleInstance : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void the_first_start_becomes_the_running_program();
    void a_second_start_hands_its_picture_over_and_ends();
    void a_second_start_with_nothing_only_brings_the_window_forward();
    void a_connection_left_behind_by_a_program_that_died_is_taken_over();
    void two_starts_at_the_same_instant_both_end_well();
    void a_selection_of_hundreds_of_files_still_reaches_the_running_window();
    void a_count_that_makes_no_sense_is_taken_as_none();
    void a_program_that_ends_gives_up_what_it_held();
    void the_connection_and_the_lock_stand_where_nobody_else_can_reach_them();
    void a_connection_name_of_its_own_comes_from_the_environment();

private:
    QString lockFile() const;

    QString m_name;
    int m_number = 0;
};

void TestSingleInstance::init()
{
    m_name = QStringLiteral("cv-t%1-%2")
                 .arg(QCoreApplication::applicationPid())
                 .arg(++m_number);
    QLocalServer::removeServer(SingleInstance::connectionFor(m_name));
    QFile::remove(lockFile());
}

void TestSingleInstance::cleanup()
{
    // A test leaves nothing behind (OR-11).
    QLocalServer::removeServer(SingleInstance::connectionFor(m_name));
    QFile::remove(lockFile());
}

QString TestSingleInstance::lockFile() const
{
    return SingleInstance::lockPathFor(m_name);
}

void TestSingleInstance::the_first_start_becomes_the_running_program()
{
    SingleInstance first(m_name);

    QCOMPARE(first.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
}

void TestSingleInstance::a_second_start_hands_its_picture_over_and_ends()
{
    SingleInstance running(m_name);
    QCOMPARE(running.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
    QSignalSpy handed(&running, &SingleInstance::handedOver);

    SingleInstance second(m_name);
    const StartRequest asked = requestFromPaths({QStringLiteral("/pictures/holiday.jpg"),
                                                 QStringLiteral("/pictures/other.jpg")});

    QCOMPARE(second.acquire(asked), SingleInstance::Outcome::HandedOver);

    QTRY_COMPARE(handed.count(), 1);
    const StartRequest arrived = handed.at(0).at(0).value<StartRequest>();
    QCOMPARE(arrived.path, asked.path);
    QCOMPARE(arrived.othersLeft, 1);
}

void TestSingleInstance::a_second_start_with_nothing_only_brings_the_window_forward()
{
    SingleInstance running(m_name);
    QCOMPARE(running.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
    QSignalSpy handed(&running, &SingleInstance::handedOver);

    SingleInstance second(m_name);

    QCOMPARE(second.acquire(StartRequest()), SingleInstance::Outcome::HandedOver);

    QTRY_COMPARE(handed.count(), 1);
    QVERIFY(handed.at(0).at(0).value<StartRequest>().path.isEmpty());
}

void TestSingleInstance::a_connection_left_behind_by_a_program_that_died_is_taken_over()
{
    // What a program that died leaves behind is a connection nobody
    // answers (5.6.2). Here it is made by hand: the name is taken, and
    // nothing is listening on it.
    QString leftBehind;
    {
        QLocalServer probe;
        QVERIFY(probe.listen(SingleInstance::connectionFor(m_name)));
        leftBehind = probe.fullServerName();
        probe.close();
    }
    QVERIFY(!leftBehind.isEmpty());

    QFile file(leftBehind);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("a program died here");
    file.close();
    QVERIFY(QFile::exists(leftBehind));

    // And the lock that program held, naming a number that is nobody now.
    QProcess ended;
#ifdef Q_OS_WIN
    ended.start(QStringLiteral("cmd"), {QStringLiteral("/c"), QStringLiteral("exit")});
#else
    ended.start(QStringLiteral("/bin/true"), {});
#endif
    QVERIFY(ended.waitForStarted(5000));
    const qint64 nobody = ended.processId();
    QVERIFY(ended.waitForFinished(5000));
    QVERIFY(nobody > 0);

    QFile lock(lockFile());
    QVERIFY(lock.open(QIODevice::WriteOnly));
    lock.write(QByteArray::number(nobody) + '\n'
               + QCoreApplication::applicationName().toUtf8() + '\n'
               + QSysInfo::machineHostName().toUtf8() + '\n');
    lock.close();

    SingleInstance starting(m_name);

    QCOMPARE(starting.acquire(requestFromPaths({QStringLiteral("/pictures/holiday.jpg")})),
             SingleInstance::Outcome::BecameTheRunningProgram);
}

void TestSingleInstance::two_starts_at_the_same_instant_both_end_well()
{
    // The other start wins in the very instant before this one reaches for
    // the lock (5.6.2.3). Neither may fail, and the person must not see an
    // error from it.
    SingleInstance mine(m_name);
    SingleInstance theOther(m_name);
    QSignalSpy handed(&theOther, &SingleInstance::handedOver);

    const StartRequest asked = requestFromPaths({QStringLiteral("/pictures/holiday.jpg")});
    const SingleInstance::Outcome outcome = mine.acquire(asked, [&theOther] {
        QCOMPARE(theOther.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
    });

    QCOMPARE(outcome, SingleInstance::Outcome::HandedOver);
    QTRY_COMPARE(handed.count(), 1);
    QCOMPARE(handed.at(0).at(0).value<StartRequest>().path, asked.path);
}

void TestSingleInstance::a_selection_of_hundreds_of_files_still_reaches_the_running_window()
{
    SingleInstance running(m_name);
    QCOMPARE(running.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
    QSignalSpy handed(&running, &SingleInstance::handedOver);

    // Somebody picking a thousand pictures in the file manager at once. Only
    // the first and the count are handed over, so the window is reached and
    // no second one appears (5.6, 5.3).
    QStringList many;
    many.reserve(1000);
    for (int i = 0; i < 1000; ++i) {
        many.append(QStringLiteral("/pictures/a-folder-with-a-fairly-long-name/holiday-%1.jpg")
                        .arg(i, 5, 10, QLatin1Char('0')));
    }

    SingleInstance second(m_name);
    QCOMPARE(second.acquire(requestFromPaths(many)), SingleInstance::Outcome::HandedOver);

    QTRY_COMPARE(handed.count(), 1);
    const StartRequest arrived = handed.at(0).at(0).value<StartRequest>();
    QCOMPARE(arrived.path, many.first());
    QCOMPARE(arrived.othersLeft, 999);
}

void TestSingleInstance::a_count_that_makes_no_sense_is_taken_as_none()
{
    SingleInstance running(m_name);
    QCOMPARE(running.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
    QSignalSpy handed(&running, &SingleInstance::handedOver);

    // Written by hand, with a count no start of ours would ever send.
    QLocalSocket socket;
    socket.connectToServer(SingleInstance::connectionFor(m_name));
    QVERIFY(socket.waitForConnected(2000));

    QByteArray block;
    {
        QDataStream out(&block, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_6_0);
        out << QStringLiteral("/pictures/holiday.jpg") << qint32(-5);
    }
    socket.write(block);
    QVERIFY(socket.waitForBytesWritten(2000));

    QTRY_COMPARE(handed.count(), 1);
    QCOMPARE(handed.at(0).at(0).value<StartRequest>().othersLeft, 0);
}

void TestSingleInstance::a_program_that_ends_gives_up_what_it_held()
{
    {
        SingleInstance running(m_name);
        QCOMPARE(running.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
    }

    // It has ended properly, so the next start is the running program and
    // does not have to take anything over.
    SingleInstance next(m_name);
    QCOMPARE(next.acquire(StartRequest()), SingleInstance::Outcome::BecameTheRunningProgram);
}

void TestSingleInstance::the_connection_and_the_lock_stand_where_nobody_else_can_reach_them()
{
    // Not in the folder everybody on the machine shares, where somebody
    // else could take the name first (5.6.1).
    const QString ours =
        QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (ours.isEmpty())
        QSKIP("This machine keeps no folder for one person alone");

    QVERIFY(SingleInstance::lockPathFor(m_name).startsWith(ours + QLatin1Char('/')));
#ifndef Q_OS_WIN
    QVERIFY(SingleInstance::connectionFor(m_name).startsWith(ours + QLatin1Char('/')));
#endif
}

void TestSingleInstance::a_connection_name_of_its_own_comes_from_the_environment()
{
    const QByteArray ours("cv-named-for-this-test");
    qputenv(SingleInstance::connectionNameVariable(), ours);
    QCOMPARE(SingleInstance::nameForThisPerson(), QString::fromLatin1(ours));

    qunsetenv(SingleInstance::connectionNameVariable());
    const QString forThisPerson = SingleInstance::nameForThisPerson();
    QVERIFY(forThisPerson.startsWith(QStringLiteral("chrono-viewer-")));
    // It says nothing about the person it belongs to.
    QVERIFY(!forThisPerson.contains(QString::fromLocal8Bit(qgetenv("USER")),
                                    Qt::CaseInsensitive)
            || qgetenv("USER").isEmpty());
}

QTEST_GUILESS_MAIN(TestSingleInstance)

#include "test_single_instance.moc"
