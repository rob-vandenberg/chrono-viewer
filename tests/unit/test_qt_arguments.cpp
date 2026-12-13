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

#include "qt_arguments.h"

#include <QApplication>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_qt_arguments.cpp 2.0.77

// --- Version history ----------------------------------------------------
// v2.0.77: Initial release: Qt gets -nograb, and a picture named at the start is still the program's own

class TestQtArguments : public QObject
{
    Q_OBJECT

private slots:
    void qt_is_given_nograb_right_after_the_programs_name()
    {
        // C++ rule L-9: no dropdown or menu ever takes the keyboard.
        QByteArray program("chrono-viewer");
        QByteArray picture("/home/someone/a picture.jpg");
        char *argv[] = {program.data(), picture.data(), nullptr};
        QtArguments forQt(2, argv);
#ifdef Q_OS_WIN
        QCOMPARE(forQt.count(), 2);
        QCOMPARE(QByteArray(forQt.values()[1]), picture);
#else
        QCOMPARE(forQt.count(), 3);
        QCOMPARE(QByteArray(forQt.values()[0]), program);
        QCOMPARE(QByteArray(forQt.values()[1]), QByteArray("-nograb"));
        QCOMPARE(QByteArray(forQt.values()[2]), picture);
#endif
        QVERIFY(forQt.values()[forQt.count()] == nullptr);
    }

    void the_nograb_qt_leaves_in_is_never_read_as_a_picture()
    {
        // On Wayland Qt does not know the switch and leaves it in.
        const QStringList fromQt = {QStringLiteral("chrono-viewer"), QStringLiteral("-nograb"),
                                    QStringLiteral("/home/someone/a picture.jpg")};
#ifdef Q_OS_WIN
        QCOMPARE(theProgramsOwnArguments(fromQt), fromQt.mid(1));
#else
        QCOMPARE(theProgramsOwnArguments(fromQt), QStringList{QStringLiteral("/home/someone/a picture.jpg")});
#endif
        // Where Qt took it out itself, the picture is all that is left.
        QCOMPARE(theProgramsOwnArguments({QStringLiteral("chrono-viewer"), QStringLiteral("/a.jpg")}),
                 QStringList{QStringLiteral("/a.jpg")});
        QVERIFY(theProgramsOwnArguments({QStringLiteral("chrono-viewer")}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestQtArguments)
#include "test_qt_arguments.moc"
