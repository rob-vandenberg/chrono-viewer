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


#include "update_check.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// update_check.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Quarterly; the setup named -x64-setup.exe
// v1.2.68: The update check of the owner's Chrono IP Scanner: every release read, the newest above this version that
//          carries this install's package, with its SHA-256 fingerprint; when an automatic check is due; a file
//          whose name is a path is left out
// v1.0.1: A check says it is over, a redirection is judged first, and a reply let go says nothing
// v1.0.0: Initial release

namespace {

constexpr int kVersionParts = 3;
constexpr qsizetype kLongestNumber = 9;
constexpr qsizetype kFingerprintLength = 64;
const QString kFingerprintStart = QStringLiteral("sha256:");

bool isLowerHex(const QString &text)
{
    return std::all_of(text.cbegin(), text.cend(), [](QChar character) {
        return (character >= QLatin1Char('0') && character <= QLatin1Char('9'))
               || (character >= QLatin1Char('a') && character <= QLatin1Char('f'));
    });
}

std::optional<ReleaseFile> readFile(const QJsonValue &value)
{
    if (!value.isObject())
        return std::nullopt;
    const QJsonObject object = value.toObject();
    ReleaseFile file;
    file.name = object.value(QStringLiteral("name")).toString();
    file.address = object.value(QStringLiteral("browser_download_url")).toString();
    const QString digest = object.value(QStringLiteral("digest")).toString();
    const double size = object.value(QStringLiteral("size")).toDouble(-1);
    // The name becomes a file in Downloads: a bare file name, never a path
    // that could reach outside that folder (14.10).
    if (file.name.isEmpty() || file.name.contains(u'/') || file.name.contains(u'\\')
        || file.name.startsWith(u'.') || !file.address.startsWith(QLatin1String("https://"))
        || !digest.startsWith(kFingerprintStart) || size <= 0 || size > double(kLargestPackageBytes)) {
        return std::nullopt;
    }
    file.sha256 = digest.mid(kFingerprintStart.size());
    if (file.sha256.size() != kFingerprintLength || !isLowerHex(file.sha256))
        return std::nullopt;
    file.size = qint64(size);
    return file;
}

} // namespace

QString nameOfHowOften(HowOftenToCheck how)
{
    switch (how) {
    case HowOftenToCheck::Weekly:
        return QStringLiteral("weekly");
    case HowOftenToCheck::Monthly:
        return QStringLiteral("monthly");
    case HowOftenToCheck::Quarterly:
        return QStringLiteral("quarterly");
    case HowOftenToCheck::Never:
        return QStringLiteral("never");
    case HowOftenToCheck::Daily:
    default:
        return QStringLiteral("daily");
    }
}

HowOftenToCheck howOftenFromName(const QString &name, HowOftenToCheck fallback)
{
    const QString written = name.trimmed().toLower();
    if (written == QLatin1String("daily"))
        return HowOftenToCheck::Daily;
    if (written == QLatin1String("weekly"))
        return HowOftenToCheck::Weekly;
    if (written == QLatin1String("monthly"))
        return HowOftenToCheck::Monthly;
    if (written == QLatin1String("quarterly"))
        return HowOftenToCheck::Quarterly;
    if (written == QLatin1String("never"))
        return HowOftenToCheck::Never;
    return fallback;
}

bool isCheckDue(HowOftenToCheck how, const QDateTime &lastAnswered, const QDateTime &now)
{
    if (how == HowOftenToCheck::Never)
        return false;
    // Never answered, or answered "in the future" (the clock was turned back): check.
    if (!lastAnswered.isValid() || lastAnswered > now)
        return true;
    switch (how) {
    case HowOftenToCheck::Daily:
        return lastAnswered.addDays(1) <= now;
    case HowOftenToCheck::Weekly:
        return lastAnswered.addDays(7) <= now;
    case HowOftenToCheck::Monthly:
        return lastAnswered.addMonths(1) <= now;
    case HowOftenToCheck::Quarterly:
        return lastAnswered.addMonths(3) <= now; // three calendar months (application-requirements.md 11.1)
    case HowOftenToCheck::Never:
        break;
    }
    return false;
}

std::optional<Version> parseVersion(const QString &text)
{
    QString clean = text.trimmed();
    if (clean.startsWith(QLatin1Char('v')))
        clean.remove(0, 1);
    const QStringList parts = clean.split(QLatin1Char('.'));
    if (parts.size() != kVersionParts)
        return std::nullopt;
    Version version;
    for (const QString &part : parts) {
        bool ok = false;
        const int number = part.toInt(&ok);
        if (!ok || number < 0 || part.isEmpty() || part.size() > kLongestNumber)
            return std::nullopt;
        version.append(number);
    }
    return version;
}

QString versionText(const Version &version)
{
    QStringList parts;
    for (const int number : version)
        parts << QString::number(number);
    return parts.join(QLatin1Char('.'));
}

QString packageEnding(InstallKind kind)
{
    switch (kind) {
    case InstallKind::Deb:
        return QStringLiteral("-amd64.deb");
    case InstallKind::Rpm:
        return QStringLiteral("-x86_64.rpm");
    case InstallKind::Setup:
        return QStringLiteral("-x64-setup.exe");
    case InstallKind::None:
        break;
    }
    return QString();
}

QList<Release> parseReleases(const QByteArray &json)
{
    QList<Release> releases;
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isArray())
        return releases;
    for (const QJsonValue &value : document.array()) {
        if (!value.isObject())
            continue;
        const QJsonObject object = value.toObject();
        if (object.value(QStringLiteral("draft")).toBool() || object.value(QStringLiteral("prerelease")).toBool())
            continue;
        const auto version = parseVersion(object.value(QStringLiteral("tag_name")).toString());
        if (!version)
            continue;
        Release release;
        release.version = *version;
        release.page = object.value(QStringLiteral("html_url")).toString();
        for (const QJsonValue &asset : object.value(QStringLiteral("assets")).toArray()) {
            if (const auto file = readFile(asset))
                release.files.append(*file);
        }
        releases.append(release);
    }
    return releases;
}

std::optional<Offer> newestUpdate(const QList<Release> &releases, InstallKind kind, const Version &running,
                                  const Version &skipped)
{
    const QString ending = packageEnding(kind);
    if (ending.isEmpty())
        return std::nullopt;
    std::optional<Offer> best;
    for (const Release &release : releases) {
        // A skipped version, and every version below it, is passed over.
        if (release.version <= running || release.version <= skipped)
            continue;
        for (const ReleaseFile &file : release.files) {
            if (file.name.endsWith(ending)) {
                if (!best || release.version > best->release.version)
                    best = Offer{release, file};
                break;
            }
        }
    }
    return best;
}
