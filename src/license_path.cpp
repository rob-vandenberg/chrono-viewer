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
#include <QFileInfo>

// --- Version ------------------------------------------------------------
// license_path.cpp 2.0.81

// --- Version history ----------------------------------------------------
// v2.0.81: Initial release: where the file LICENSE of the installation package is

namespace chrono_viewer {

namespace {

const QString kLicense = QStringLiteral("LICENSE");
// Where the Linux packages put it (packaging/nfpm.yaml).
const QString kInTheLinuxPackage = QStringLiteral("/usr/share/doc/chrono-viewer/LICENSE");

bool isAFile(const QString &path)
{
    return QFileInfo(path).isFile();
}

} // namespace

QString licenseFilePath(const QString &programFolder)
{
    // Beside the program: where the Windows setup installs it.
    const QDir here(programFolder);
    if (isAFile(here.filePath(kLicense)))
        return here.absoluteFilePath(kLicense);

    // A build folder inside the project: the project folder is the one above it with this program's own
    // icon and CMakeLists.txt beside its LICENSE.
    QDir up(programFolder);
    while (up.cdUp()) {
        if (isAFile(up.filePath(kLicense)) && isAFile(up.filePath(QStringLiteral("CMakeLists.txt")))
            && isAFile(up.filePath(QStringLiteral("art/chrono-viewer.svg"))))
            return up.absoluteFilePath(kLicense);
    }

    // Installed from a Linux package.
    if (isAFile(kInTheLinuxPackage))
        return kInTheLinuxPackage;
    return {};
}

} // namespace chrono_viewer
