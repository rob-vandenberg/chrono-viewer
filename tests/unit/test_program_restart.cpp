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

#include "program_restart.h"
#include "settings.h"
#include "thumbnail_cache.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

// --- Version ------------------------------------------------------------
// test_program_restart.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Initial release: the one restart, its helper and the factory reset

using namespace chrono_viewer;

class TestProgramRestart : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void a_restart_ends_the_event_loop_at_once();
    void the_helper_waits_for_this_process_and_starts_the_program();
    void the_factory_reset_deletes_the_settings_and_the_thumbnails();

private:
    QTemporaryDir m_folder;
};

void TestProgramRestart::initTestCase()
{
    QVERIFY(m_folder.isValid());
    // Never the person's own settings, and never their own thumbnails.
    qputenv(Settings::settingsFileVariable(), m_folder.filePath(QStringLiteral("settings.ini")).toUtf8());
    QStandardPaths::setTestModeEnabled(true);
}

void TestProgramRestart::a_restart_ends_the_event_loop_at_once()
{
    // **One restart for the update and the factory reset**
    // (application-requirements.md 11.5): the event loop ends without any
    // window being asked to close; main() then finishes it.
    QVERIFY(!restartRequested());
    QTimer::singleShot(0, [] { requestRestart(false); });
    QTimer::singleShot(10000, [] { QCoreApplication::exit(1); });
    QCOMPARE(QCoreApplication::exec(), 0);
    QVERIFY(restartRequested());
}

void TestProgramRestart::the_helper_waits_for_this_process_and_starts_the_program()
{
    // It waits at most 30 seconds for this process to be gone, then starts
    // the program file (11.5).
    const QStringList arguments = linuxHelperArguments(4242, QStringLiteral("/opt/chrono-viewer/chrono-viewer"));
    QCOMPARE(arguments.first(), QStringLiteral("-c"));
    QVERIFY(arguments.contains(QStringLiteral("4242")));
    QCOMPARE(arguments.last(), QStringLiteral("/opt/chrono-viewer/chrono-viewer"));

    const QString windows = windowsHelperCommand(4242, QStringLiteral("C:\\Program Files\\Chrono Viewer\\it's.exe"));
    QVERIFY(windows.contains(QStringLiteral("-Id 4242 -Timeout 30")));
    QVERIFY(windows.contains(QStringLiteral("'C:\\Program Files\\Chrono Viewer\\it''s.exe'")));
}

void TestProgramRestart::the_factory_reset_deletes_the_settings_and_the_thumbnails()
{
    // **As after the install** (12.2): the settings file and the thumbnails
    // the program made are gone.
    Settings settings;
    settings.setLoopImages(true);
    QVERIFY(settings.writeOutNow());
    QVERIFY(QFile::exists(m_folder.filePath(QStringLiteral("settings.ini"))));

    ThumbnailCache cache;
    QImage thumbnail(16, 16, QImage::Format_RGB32);
    thumbnail.fill(Qt::red);
    QVERIFY(cache.write(QStringLiteral("/a.jpg"), 1, QDateTime::currentDateTime(), 16, thumbnail));
    QVERIFY(cache.measure().entries > 0);

    deleteEverythingCreated(settings);
    QVERIFY(!QFile::exists(m_folder.filePath(QStringLiteral("settings.ini"))));
    QCOMPARE(ThumbnailCache().measure().entries, 0);
}

QTEST_MAIN(TestProgramRestart)

#include "test_program_restart.moc"
