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

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QUrl>

#include <optional>

// --- Version ------------------------------------------------------------
// update_check.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Quarterly
// v1.2.68: The update check of the owner's Chrono IP Scanner: every release read, the newest above this version that
//          carries this install's package, with its SHA-256 fingerprint; when an automatic check is due
// v1.0.1: A check says it is over even when its answer is thrown away, and a redirection is verified before it is followed
// v1.0.0: Initial release

// **What the update check decides** (16.8), with no network of its own:
// GitHub's list of releases is read, and the newest release above this
// version that carries this install's package is found. The network, the
// download and the install are the `Updater`'s.

// The program's page on GitHub (16.5, 16.8.4.1).
inline const QUrl kTheRepositoryPage(QStringLiteral("https://github.com/rob-vandenberg/chrono-viewer"));
// Where GitHub lists the releases.
inline const QUrl kTheReleasesQuestion(
    QStringLiteral("https://api.github.com/repos/rob-vandenberg/chrono-viewer/releases?per_page=30"));
// Where the release pages start; a page anywhere else is never offered as the
// release notes (16.8.4.3).
inline const QString kTheReleasePagesStart(QStringLiteral("https://github.com/rob-vandenberg/chrono-viewer/releases/"));

// How often the program asks by itself (16.8.2). The person's choice, on
// the General page.
enum class HowOftenToCheck
{
    Daily,
    Weekly,
    Monthly,
    Quarterly,
    Never
};

// The words these are kept under in the settings. A machine reads them, so
// they are deliberately not translatable (16.7.4).
QString nameOfHowOften(HowOftenToCheck how);
HowOftenToCheck howOftenFromName(const QString &name, HowOftenToCheck fallback = HowOftenToCheck::Daily);

// **Whether an automatic check is due** (16.8.2.1): never with Never, and
// always when no check was ever answered, or when the last one is "in the
// future" because the clock was turned back.
bool isCheckDue(HowOftenToCheck how, const QDateTime &lastAnswered, const QDateTime &now);

using Version = QList<int>;

// "1.2.3", a leading "v" allowed; nothing when it is not three numbers.
std::optional<Version> parseVersion(const QString &text);
QString versionText(const Version &version);

// How this copy was installed; it is updated by that package only (16.8.4).
enum class InstallKind
{
    None,
    Deb,
    Rpm,
    Setup
};

// The ending of this install's package file in a release (16.8.4.1).
QString packageEnding(InstallKind kind);

struct ReleaseFile
{
    QString name;
    QString address; // where it is downloaded from
    QString sha256;  // GitHub's fingerprint, 64 lower-case hexadecimal characters
    qint64 size = 0;
};

struct Release
{
    Version version;
    QString page; // the release's page on GitHub
    QList<ReleaseFile> files;
};

// The largest package that is ever downloaded.
inline constexpr qint64 kLargestPackageBytes = 1024LL * 1024 * 1024;

// GitHub's list of releases, a stranger's writing (14.10, 16.8.4.3).
// Anything of the wrong shape is left out, never guessed at; a file without
// a SHA-256 fingerprint is left out too.
QList<Release> parseReleases(const QByteArray &json);

struct Offer
{
    Release release;
    ReleaseFile file;
};

// The newest release above the running version and above the skipped
// version that carries this install's package.
std::optional<Offer> newestUpdate(const QList<Release> &releases, InstallKind kind, const Version &running,
                                  const Version &skipped);
