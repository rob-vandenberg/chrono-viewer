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


#include "file_pickers.h"
#include "remembered_window.h"
#include "settings.h"

#include <QDir>
#include <QFileInfo>
#include <QScreen>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

// --- Version ------------------------------------------------------------
// test_remembered_window.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: A window left maximized comes back maximized
// v1.0.0: Initial release

// **Every window of the program comes back where it was left**, and never
// comes back out of reach (6.6.1.1). The pickers themselves open a window
// and wait, so what is tested here is everything about them that does not.
class TestRememberedWindow : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_folder;
    int m_number = 0;

    QString settingsFile() const
    {
        return m_folder.filePath(QStringLiteral("settings-%1.ini").arg(m_number));
    }

private slots:
    void init()
    {
        QVERIFY(m_folder.isValid());
        ++m_number;
        qputenv(Settings::settingsFileVariable(), settingsFile().toUtf8());
    }

    void cleanup()
    {
        qunsetenv(Settings::settingsFileVariable());
        QFile::remove(settingsFile());
    }

    void a_window_that_was_never_moved_keeps_the_size_it_worked_out()
    {
        Settings settings;

        QWidget window;
        window.resize(300, 200);
        RememberedWindow::putItBack(&window, settings, QStringLiteral("never_moved"));

        // Nothing is remembered, so nothing is changed: the window keeps
        // whatever it decided for itself.
        QCOMPARE(window.size(), QSize(300, 200));
    }

    void a_window_comes_back_at_the_size_it_was_left()
    {
        Settings settings;

        QWidget first;
        first.resize(420, 260);
        first.show();
        QVERIFY(QTest::qWaitForWindowExposed(&first));
        RememberedWindow::rememberIt(&first, settings, QStringLiteral("a_window"));

        QWidget again;
        again.resize(100, 100);
        RememberedWindow::putItBack(&again, settings, QStringLiteral("a_window"));
        QCOMPARE(again.size(), QSize(420, 260));
    }

    void a_window_left_maximized_comes_back_maximized_over_its_normal_size()
    {
        // As the format before 2.0.74 did (application-requirements.md 2.3).
        Settings settings;

        QWidget first;
        first.resize(420, 260);
        first.show();
        QVERIFY(QTest::qWaitForWindowExposed(&first));
        first.showMaximized();
        QTRY_VERIFY(first.isMaximized());
        RememberedWindow::rememberIt(&first, settings, QStringLiteral("maximized"));

        QWidget again;
        again.resize(100, 100);
        RememberedWindow::putItBack(&again, settings, QStringLiteral("maximized"));
        QVERIFY(again.windowState() & Qt::WindowMaximized);
        QCOMPARE(again.normalGeometry().size().isEmpty() ? again.size() : again.normalGeometry().size(),
                 QSize(420, 260));
    }

    void one_window_never_reads_another_windows_place()
    {
        Settings settings;

        QWidget one;
        one.resize(500, 300);
        one.show();
        QVERIFY(QTest::qWaitForWindowExposed(&one));
        RememberedWindow::rememberIt(&one, settings, QStringLiteral("one"));

        QWidget another;
        another.resize(180, 140);
        RememberedWindow::putItBack(&another, settings, QStringLiteral("another"));
        QCOMPARE(another.size(), QSize(180, 140));
    }

    void a_remembered_size_larger_than_the_monitor_is_held_to_it()
    {
        // A smaller screen than last time, or the program drawn larger: a
        // window must never come back larger than the monitor in front of
        // the person now (6.6.1.1).
        Settings settings;

        QWidget huge;
        huge.resize(20000, 20000);
        huge.show();
        QVERIFY(QTest::qWaitForWindowExposed(&huge));
        RememberedWindow::rememberIt(&huge, settings, QStringLiteral("huge"));

        QWidget again;
        again.show();
        QVERIFY(QTest::qWaitForWindowExposed(&again));
        RememberedWindow::putItBack(&again, settings, QStringLiteral("huge"));

        const QScreen *screen = again.screen();
        QVERIFY(screen != nullptr);
        const QSize room = screen->availableGeometry().size();
        QVERIFY2(again.frameGeometry().width() <= room.width(),
                 "it came back wider than the monitor");
        QVERIFY2(again.frameGeometry().height() <= room.height(),
                 "it came back taller than the monitor");
    }

    void a_window_remembered_off_the_edge_is_pulled_back_inside()
    {
        Settings settings;

        QWidget away;
        away.resize(200, 150);
        away.show();
        QVERIFY(QTest::qWaitForWindowExposed(&away));
        away.move(30000, 30000);
        RememberedWindow::rememberIt(&away, settings, QStringLiteral("away"));

        QWidget again;
        again.show();
        QVERIFY(QTest::qWaitForWindowExposed(&again));
        RememberedWindow::putItBack(&again, settings, QStringLiteral("away"));

        const QScreen *screen = again.screen();
        QVERIFY(screen != nullptr);
        const QRect room = screen->availableGeometry();
        QVERIFY2(again.frameGeometry().left() <= room.right(),
                 "it came back out of reach to the right");
        QVERIFY2(again.frameGeometry().top() <= room.bottom(),
                 "it came back out of reach below");
    }

    void nothing_at_all_is_asked_of_a_window_that_is_not_there()
    {
        // Never crash on anything (OR-4): a window that is not there is
        // simply nothing to put back or remember.
        Settings settings;
        RememberedWindow::putItBack(nullptr, settings, QStringLiteral("nobody"));
        RememberedWindow::rememberIt(nullptr, settings, QStringLiteral("nobody"));
        QVERIFY(settings.theGeometryOf(QStringLiteral("nobody")).isEmpty());
    }

    void damaged_bytes_in_the_settings_file_leave_the_window_alone()
    {
        Settings settings;
        settings.setTheGeometryOf(QStringLiteral("damaged"), QByteArray("not a geometry at all"));

        QWidget window;
        window.resize(321, 234);
        RememberedWindow::putItBack(&window, settings, QStringLiteral("damaged"));
        QCOMPARE(window.size(), QSize(321, 234));
    }

    void the_player_picker_opens_where_this_machine_keeps_its_programs()
    {
        const QString programs = FilePickers::whereTheProgramsAre();

        // On a machine laid out differently it answers with nothing, and
        // the picker simply opens where it last was. What it must never do
        // is name a folder that is not there.
        if (programs.isEmpty())
            return;

        const QFileInfo about(programs);
        QVERIFY2(about.exists(), qPrintable(programs));
        QVERIFY2(about.isDir(), qPrintable(programs));
    }

    void every_window_of_the_program_has_a_name_of_its_own()
    {
        // Two windows sharing one name would read each other's place.
        const QStringList names{QLatin1String(RememberedWindow::kTheSettings),
                                QLatin1String(RememberedWindow::kTheAboutBox),
                                QLatin1String(RememberedWindow::kThePicturePicker),
                                QLatin1String(RememberedWindow::kTheFolderPicker),
                                QLatin1String(RememberedWindow::kThePlayerPicker)};
        QCOMPARE(QSet<QString>(names.begin(), names.end()).size(), names.size());
        for (const QString &one : names)
            QVERIFY(!one.isEmpty());
    }
};

QTEST_MAIN(TestRememberedWindow)
#include "test_remembered_window.moc"
