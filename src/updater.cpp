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

#include "updater.h"

#include "settings.h"

#include <QCoreApplication>
#include <QDateTime>
#ifndef Q_OS_WIN
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#endif
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

// --- Version ------------------------------------------------------------
// updater.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The texts of application-requirements.md 11.7, Cancel while installing, Restart through the one restart
// v1.2.71: Whether this copy can update itself, and the words when it cannot, for the About box; the package
//          records' answer is told when it comes
// v1.2.68: Initial release: the update of the owner's Chrono IP Scanner

namespace {

constexpr qint64 kLargestAnswerBytes = 4 * 1024 * 1024;
constexpr int kHourMilliseconds = 60 * 60 * 1000;
constexpr int kFirstCheckMilliseconds = 10 * 1000;
constexpr int kWaitMilliseconds = 30 * 1000;
constexpr uint kPackageKitSuccess = 1;

// Names a machine reads, so deliberately not translatable (16.7.4).
const QString kPackageKit = QStringLiteral("org.freedesktop.PackageKit");
const QString kProgramFolder = QStringLiteral("/opt/chrono-viewer");
const QString kProgramFile = kProgramFolder + QStringLiteral("/chrono-viewer");
const QString kDebRecord = QStringLiteral("/var/lib/dpkg/info/chrono-viewer.list");
const QString kPackageName = QStringLiteral("chrono-viewer");

QString theRunningVersion()
{
    return QCoreApplication::applicationVersion();
}

QNetworkRequest githubRequest(const QUrl &address)
{
    QNetworkRequest request(address);
    // Nothing about the person: the program's name and version only (16.8.8).
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Chrono-Viewer/%1").arg(theRunningVersion()));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(kWaitMilliseconds);
    return request;
}

} // namespace

Updater::Updater(Settings &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    findTheInstallKind();
    connect(&m_fingerprinting, &QFutureWatcher<QString>::finished, this, &Updater::installTheCheckedFile);
    m_hourly.setInterval(kHourMilliseconds);
    connect(&m_hourly, &QTimer::timeout, this, [this] { check(false); });
}

Updater::~Updater()
{
    m_fingerprinting.waitForFinished();
    // Quit while a check or a download runs: the reply is let go without its
    // answer being read, so nothing is written or said during the teardown,
    // and a half-saved package is not left in Downloads.
    if (m_reply) {
        disconnect(m_reply, nullptr, this, nullptr);
        m_reply->abort();
    }
    if (m_partFile.isOpen()) {
        m_partFile.close();
        m_partFile.remove();
    }
}

QString Updater::newVersion() const
{
    return m_offer ? versionText(m_offer->release.version) : QString();
}

QString Updater::releasePage() const
{
    const QString page = m_offer ? m_offer->release.page : QString();
    return page.startsWith(kTheReleasePagesStart) ? page : QString();
}

QString Updater::downloadFolder() const
{
    return m_downloadedPath.isEmpty() ? QString()
                                      : QDir::toNativeSeparators(QFileInfo(m_downloadedPath).absolutePath());
}

void Updater::startAutomaticChecks()
{
    QTimer::singleShot(kFirstCheckMilliseconds, this, [this] { check(false); });
    m_hourly.start();
}

void Updater::checkNow()
{
    check(true);
}

Updater::Text Updater::availableText() const
{
    return [this] { return tr("Version %1 is available. You have version %2.").arg(newVersion(), theRunningVersion()); };
}

Updater::Text Updater::downloadedText() const
{
    return [this] {
        return tr("Version %1 was downloaded and verified.")
            .arg(newVersion());
    };
}

void Updater::setState(State state, const Text &message, const Text &problem)
{
    m_state = state;
    m_message = message;
    m_problem = problem;
    emit stateChanged();
}

void Updater::check(bool byHand)
{
    if (m_state == State::Checking) {
        // An automatic check is under way: asked for by hand, its answer is
        // shown as a check by hand.
        if (byHand && !m_checkByHand) {
            m_checkByHand = true;
            setState(State::Checking, [] { return tr("Looking for a newer version…"); });
        }
        return;
    }
    if (m_state == State::Available || m_state == State::Downloading || m_state == State::Downloaded
        || m_state == State::Installing || m_state == State::Installed) {
        // An update found earlier waits: asked for by hand, it comes forward
        // again (16.8.7.2).
        if (byHand)
            emit offered(true);
        return;
    }
    if (m_kind == InstallKind::None) {
        // Never updated this way, and it says so when asked (16.8.4.2).
        if (byHand) {
            setState(State::NotInstalled, [] { return notInstalledText(); });
        }
        return;
    }
    if (!byHand
        && !isCheckDue(m_settings.howOftenToCheck(), m_settings.whenTheLastCheckWasAnswered(),
                       QDateTime::currentDateTime())) {
        return;
    }
    m_checkByHand = byHand;
    setState(State::Checking, byHand ? Text([] { return tr("Looking for a newer version…"); }) : Text());
    QNetworkReply *answer = m_network.get(githubRequest(kTheReleasesQuestion));
    m_reply = answer;
    connect(answer, &QNetworkReply::finished, this, [this, answer] {
        answer->deleteLater();
        const bool asked = m_checkByHand;
        const QByteArray body = answer->read(kLargestAnswerBytes + 1);
        const int status = answer->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        // Not GitHub's list of releases (a network's sign-in page, for one)
        // counts as not reached.
        const bool list = QJsonDocument::fromJson(body).isArray();
        if (answer->error() != QNetworkReply::NoError || body.size() > kLargestAnswerBytes || !list) {
            // An automatic check says nothing and is tried again later
            // (16.8.2.2).
            const Text why = [status] {
                return status >= 400 ? tr("GitHub did not answer the question (error %1). Try again later.").arg(status)
                       : status > 0  ? tr("GitHub could not be reached: the answer was not GitHub's. Try again later.")
                                     : tr("GitHub could not be reached. Is this computer connected to the internet?");
            };
            setState(asked ? State::Unreachable : State::Idle, asked ? why : Text());
            return;
        }
        answered(body, asked);
    });
}

void Updater::answered(const QByteArray &body, bool byHand)
{
    m_settings.setWhenTheLastCheckWasAnswered(QDateTime::currentDateTime());
    const Version running = parseVersion(theRunningVersion()).value_or(Version{0, 0, 0});
    const Version skipped = parseVersion(m_settings.theSkippedVersion()).value_or(Version{});
    // A skipped version is only kept from the automatic check (16.8.5.1).
    m_offer = newestUpdate(parseReleases(body), m_kind, running, byHand ? Version{} : skipped);
    if (m_offer) {
        setState(State::Available, availableText());
        emit offered(byHand);
    } else {
        setState(byHand ? State::Current : State::Idle,
                 byHand ? Text([] { return tr("You have the newest version, %1.").arg(theRunningVersion()); }) : Text());
    }
}

void Updater::answerForTests(const QByteArray &releasesJson, bool byHand)
{
    answered(releasesJson, byHand);
}

void Updater::skipThisVersion()
{
    if (m_offer)
        m_settings.setTheSkippedVersion(newVersion());
    putAside();
}

void Updater::putAside()
{
    if (m_state == State::Installing || m_state == State::Installed)
        return;
    stopDownload();
    m_offer.reset();
    setState(State::Idle, {});
}

void Updater::download()
{
    if (!m_offer || (m_state != State::Available && m_state != State::Downloaded))
        return;
    QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (folder.isEmpty())
        folder = QDir::homePath();
    QDir().mkpath(folder);
    m_downloadedPath = QDir(folder).filePath(m_offer->file.name);
    m_partFile.setFileName(m_downloadedPath + QStringLiteral(".part"));
    if (!m_partFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        const QString shown = QDir::toNativeSeparators(folder);
        setState(State::Available, m_message,
                 [shown] { return tr("The update could not be saved in %1. Choose Download to try again.").arg(shown); });
        return;
    }
    m_hasher.reset();
    m_brokenOff = false;
    m_progress = 0;
    emit progressChanged();
    setState(State::Downloading, [this] { return tr("Downloading version %1").arg(newVersion()); });

    QNetworkReply *file = m_network.get(githubRequest(QUrl(m_offer->file.address)));
    m_reply = file;
    connect(file, &QNetworkReply::readyRead, this, [this, file] {
        if (!m_offer)
            return; // put aside (Cancel) while the download ran
        const QByteArray chunk = file->readAll();
        if (m_partFile.pos() + chunk.size() > m_offer->file.size || m_partFile.write(chunk) != chunk.size()) {
            m_brokenOff = true; // larger than GitHub said, or the disk is full
            file->abort();
            return;
        }
        m_hasher.addData(chunk);
        m_progress = double(m_partFile.pos()) / double(m_offer->file.size);
        emit progressChanged();
    });
    connect(file, &QNetworkReply::finished, this, &Updater::finishDownload);
}

void Updater::stopDownload()
{
    if (m_reply && m_state == State::Downloading)
        m_reply->abort();
}

void Updater::finishDownload()
{
    auto *file = qobject_cast<QNetworkReply *>(sender());
    if (file == nullptr)
        return;
    file->deleteLater();
    if (!m_offer) {
        m_partFile.close();
        QFile::remove(m_partFile.fileName());
        return; // put aside (Cancel) while the download ran
    }
    const bool stopped = file->error() == QNetworkReply::OperationCanceledError && !m_brokenOff;
    const bool complete = file->error() == QNetworkReply::NoError && m_partFile.pos() == m_offer->file.size;
    m_partFile.close();
    const Text offered = availableText();
    if (!complete) {
        QFile::remove(m_partFile.fileName());
        // The offer stays: Download can be tried again.
        const Text problem = [stopped, brokenOff = m_brokenOff] {
            // A download stopped by the person is said in its own box (11.4 step 2).
            return stopped     ? QString()
                   : brokenOff ? tr("The download did not complete: the update could not be written, so check the free "
                                    "space in your Downloads folder. Nothing was installed. Choose Download to try again.")
                               : tr("The download did not complete. Nothing was installed. Choose Download to try again.");
        };
        setState(State::Available, offered, problem);
        return;
    }
    // A file that does not match is never kept or installed (16.8.6.1).
    if (QString::fromLatin1(m_hasher.result().toHex()) != m_offer->file.sha256) {
        QFile::remove(m_partFile.fileName());
        setState(State::Available, offered, [] {
            return tr("The downloaded file does not match GitHub's fingerprint, so it was not kept and nothing was "
                      "installed.");
        });
        return;
    }
    QFile::remove(m_downloadedPath);
    if (!QFile::rename(m_partFile.fileName(), m_downloadedPath)) {
        QFile::remove(m_partFile.fileName());
        setState(State::Available, offered,
                 [] { return tr("The update could not be saved. Nothing was installed. Choose Download to try again."); });
        return;
    }
    m_progress = 1;
    emit progressChanged();
    setState(State::Downloaded, downloadedText());
}

void Updater::downloadedForTests(const QString &path)
{
    m_downloadedPath = path;
    setState(State::Downloaded, {});
}

void Updater::install()
{
    if (m_state != State::Downloaded || !m_offer || m_fingerprinting.isRunning())
        return;
    // **Still exactly the file that was checked**, read away from the thread
    // that draws the window (OR-5): a package is tens of megabytes.
    m_fingerprinting.setFuture(QtConcurrent::run(&Updater::fingerprintOf, m_downloadedPath));
}

void Updater::installTheCheckedFile()
{
    if (m_state != State::Downloaded || !m_offer)
        return;
    if (m_fingerprinting.result() != m_offer->file.sha256) {
        setState(State::Available, availableText(), [] {
            return tr("The update has changed since it was checked, so it was not installed. Choose Download to "
                      "download it again.");
        });
        return;
    }
#ifdef Q_OS_WIN
    // Windows (16.8.7.3): the setup starts through Windows itself, which asks
    // for an administrator where needed; then the program closes, and the
    // setup starts the new version. A setup that does not start leaves the
    // program running, with the checked file kept.
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(m_downloadedPath))) {
        setState(State::Downloaded, m_message, [] {
            return tr("The setup could not be started. It is still in its folder; choose Install to try again.");
        });
        return;
    }
    setState(State::Installing,
             [this] { return tr("The program closes so that the setup of version %1 can install it…").arg(newVersion()); });
    emit quitRequested();
#else
    QDBusInterface service(kPackageKit, QStringLiteral("/org/freedesktop/PackageKit"), kPackageKit,
                           QDBusConnection::systemBus());
    const QDBusReply<QDBusObjectPath> transaction = service.call(QStringLiteral("CreateTransaction"));
    if (!transaction.isValid()) {
        // The checked file stays: Install can be tried again without a new
        // download.
        setState(State::Downloaded, m_message, [error = transaction.error().message()] {
            return tr("This system's software installer could not be reached: %1. Choose Install to try again.")
                .arg(error);
        });
        return;
    }
    const QString path = transaction.value().path();
    watchPackageKit(path);
    QDBusInterface work(kPackageKit, path, kPackageKit + QStringLiteral(".Transaction"), QDBusConnection::systemBus());
    work.call(QStringLiteral("SetHints"), QStringList{QStringLiteral("interactive=true")});
    m_packageKitDetails.clear();
    m_transaction = path;
    m_installCancelled = false;
    setState(State::Installing, [this] { return tr("Installing version %1.").arg(newVersion()); });
    // The installer reports the outcome with its Finished signal; a request
    // it refuses outright is answered with an error instead, which ends it
    // too.
    auto *call = new QDBusPendingCallWatcher(
        work.asyncCall(QStringLiteral("InstallFiles"), quint64(0), QStringList{m_downloadedPath}), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *answer) {
        answer->deleteLater();
        const QDBusPendingReply<> reply = *answer;
        if (reply.isError())
            installed(false, reply.error().message());
    });
#endif
}

#ifndef Q_OS_WIN
void Updater::watchPackageKit(const QString &transactionPath)
{
    const QString interface = kPackageKit + QStringLiteral(".Transaction");
    QDBusConnection::systemBus().connect(kPackageKit, transactionPath, interface, QStringLiteral("Finished"), this,
                                         SLOT(packageKitFinished(uint,uint)));
    QDBusConnection::systemBus().connect(kPackageKit, transactionPath, interface, QStringLiteral("ErrorCode"), this,
                                         SLOT(packageKitError(uint,QString)));
}
#endif

void Updater::packageKitError(uint code, const QString &details)
{
    Q_UNUSED(code);
    m_packageKitDetails = details;
}

void Updater::packageKitFinished(uint exit, uint runtime)
{
    Q_UNUSED(runtime);
    installed(exit == kPackageKitSuccess, m_packageKitDetails);
}

void Updater::installAnsweredForTests(bool succeeded, const QString &details)
{
    m_state = State::Installing;
    installed(succeeded, details);
}

void Updater::installed(bool succeeded, const QString &details)
{
    if (m_state != State::Installing)
        return;
    if (!succeeded) {
        // A cancelled password prompt is a normal event: the checked file
        // stays, and Install can be tried again.
        // Cancel was clicked: its own box says so (11.4 step 3).
        if (m_installCancelled) {
            m_installCancelled = false;
            setState(State::Downloaded, downloadedText());
            return;
        }
        setState(State::Downloaded, downloadedText(), [details] {
            return details.isEmpty() ? tr("The update was not installed. Choose Install to try again.")
                                     : tr("The update was not installed: %1. Choose Install to try again.").arg(details);
        });
        return;
    }
    setState(State::Installed,
             [this] { return tr("Version %1 has been installed.\nRestart to use the new version.").arg(newVersion()); });
}

bool Updater::cancelInstall()
{
#ifndef Q_OS_WIN
    if (m_state != State::Installing || m_transaction.isEmpty())
        return false;
    // **Gone too far to be cancelled**: the system's installer refuses, and
    // the click does nothing (11.4 step 3 item 4).
    QDBusInterface work(kPackageKit, m_transaction, kPackageKit + QStringLiteral(".Transaction"),
                        QDBusConnection::systemBus());
    const QDBusMessage answer = work.call(QStringLiteral("Cancel"));
    if (answer.type() == QDBusMessage::ErrorMessage)
        return false;
    m_installCancelled = true;
    return true;
#else
    return false;
#endif
}

void Updater::installCancelledForTests()
{
    m_state = State::Installing;
    m_installCancelled = true;
    installed(false, QString());
}

void Updater::restart()
{
    if (m_state != State::Installed)
        return;
    // **The one restart** (application-requirements.md 11.5): the main
    // window stops its busy work and ends the event loop; main() starts the
    // new version once this process is gone.
    emit restartRequested();
}

InstallKind Updater::installKindFrom(const QString &folder, bool debRecordExists, bool rpmRecordExists)
{
    // Only the packaged program, never a build in a project folder.
    if (QDir::cleanPath(folder) != kProgramFolder)
        return InstallKind::None;
    if (debRecordExists)
        return InstallKind::Deb;
    return rpmRecordExists ? InstallKind::Rpm : InstallKind::None;
}

QString Updater::notInstalledText()
{
    return tr("This copy was not installed from a package, so it cannot update itself. It is version %1.")
        .arg(theRunningVersion());
}

void Updater::findTheInstallKind()
{
    const QString folder = QCoreApplication::applicationDirPath();
#ifdef Q_OS_WIN
    // Installed by the setup when its uninstaller stands beside the program.
    m_kind = QFileInfo::exists(folder + QStringLiteral("/unins000.exe")) ? InstallKind::Setup : InstallKind::None;
#else
    m_kind = installKindFrom(folder, QFileInfo::exists(kDebRecord), false);
    if (m_kind != InstallKind::None || QDir::cleanPath(folder) != kProgramFolder)
        return;
    // **Asked of the system's package records without waiting for the
    // answer** (OR-5): the window comes up meanwhile, and the answer is
    // there long before the first check, ten seconds after the start.
    // The answer is told when it comes, so an About box already open shows
    // it (16.5.3).
    m_kindKnown = false;
    auto *query = new QProcess(this);
    connect(query, &QProcess::finished, this, [this, query, folder](int exitCode, QProcess::ExitStatus status) {
        query->deleteLater();
        if (m_kind == InstallKind::None)
            m_kind = installKindFrom(folder, false, status == QProcess::NormalExit && exitCode == 0);
        m_kindKnown = true;
        emit stateChanged();
    });
    connect(query, &QProcess::errorOccurred, this, [this, query](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        query->deleteLater();
        m_kindKnown = true;
        emit stateChanged();
    });
    query->start(QStringLiteral("rpm"), {QStringLiteral("-q"), QStringLiteral("--quiet"), kPackageName});
#endif
}

QString Updater::fingerprintOf(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file))
        return QString();
    return QString::fromLatin1(hash.result().toHex());
}
