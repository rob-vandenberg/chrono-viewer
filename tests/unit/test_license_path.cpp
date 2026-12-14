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

#include "license_path.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_license_path.cpp 2.0.81

// --- Version history ----------------------------------------------------
// v2.0.81: Initial release

using namespace chrono_viewer;

class TestLicensePath : public QObject
{
    Q_OBJECT

private slots:
    void beside_the_program_wins();
    void a_build_folder_inside_the_project_finds_the_projects_own();
    void a_folder_without_one_finds_none_or_the_linux_packages();
};

namespace {

bool write(const QString &path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write("text") == 4;
}

} // namespace

void TestLicensePath::beside_the_program_wins()
{
    // The Windows installation: LICENSE beside the program.
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QVERIFY(write(folder.filePath(QStringLiteral("LICENSE"))));
    QCOMPARE(licenseFilePath(folder.path()), QDir(folder.path()).absoluteFilePath(QStringLiteral("LICENSE")));
}

void TestLicensePath::a_build_folder_inside_the_project_finds_the_projects_own()
{
    // Run from its source: the project's own LICENSE, found above the build folder beside the project's
    // CMakeLists.txt and its icon.
    QTemporaryDir project;
    QVERIFY(project.isValid());
    const QDir root(project.path());
    QVERIFY(write(root.filePath(QStringLiteral("LICENSE"))));
    QVERIFY(write(root.filePath(QStringLiteral("CMakeLists.txt"))));
    QVERIFY(write(root.filePath(QStringLiteral("art/chrono-viewer.svg"))));
    QVERIFY(root.mkpath(QStringLiteral("build/tests/unit")));
    QCOMPARE(licenseFilePath(root.filePath(QStringLiteral("build/tests/unit"))), root.absoluteFilePath(QStringLiteral("LICENSE")));
}

void TestLicensePath::a_folder_without_one_finds_none_or_the_linux_packages()
{
    // Nothing beside the program and no project above it: the Linux package's copy when it is installed on this
    // machine, else nothing.
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString package = QStringLiteral("/usr/share/doc/chrono-viewer/LICENSE");
    QCOMPARE(licenseFilePath(folder.path()), QFileInfo(package).isFile() ? package : QString());
}

QTEST_MAIN(TestLicensePath)

#include "test_license_path.moc"
