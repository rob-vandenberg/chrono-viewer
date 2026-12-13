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

#include "update_check.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFutureWatcher>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>

class QNetworkReply;
class Settings;

// --- Version ------------------------------------------------------------
// updater.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: restartRequested, cancelInstall
// v1.2.71: Whether this copy can update itself, and the words when it cannot, for the About box; the package
//          records' answer is told when it comes
// v1.2.68: Initial release: the update of the owner's Chrono IP Scanner

// **The update** (16.8): it knows how this copy was installed, looks on
// GitHub for a newer release carrying that package — by itself as the
// setting says, or when asked — downloads it into the Downloads folder,
// checks it against GitHub's SHA-256 fingerprint, installs it through the
// system's software installer, and starts the new version once this one has
// ended, when asked to. Everything it does is asynchronous: nothing of it
// waits on the thread that draws the window (16.8.2.3).
class Updater : public QObject
{
    Q_OBJECT

public:
    enum class State
    {
        Idle,
        Checking,
        Current,
        Unreachable,
        NotInstalled,
        Available,
        Downloading,
        Downloaded,
        Installing,
        Installed
    };
    Q_ENUM(State)

    explicit Updater(Settings &settings, QObject *parent = nullptr);
    ~Updater() override;

    State state() const { return m_state; }

    // What the state says to the person; empty for an automatic check that
    // found nothing. Both in the language in use when they are read, also
    // after a change of language.
    QString message() const { return m_message ? m_message() : QString(); }

    // What went wrong with the last download or install; empty otherwise.
    QString problem() const { return m_problem ? m_problem() : QString(); }

    QString newVersion() const;

    // The new version's release notes on GitHub; empty unless it is a page
    // of this program's own releases (16.8.4.3).
    QString releasePage() const;

    // 0 to 1 while downloading.
    double progress() const { return m_progress; }

    // The folder the update is saved in, as the system writes it.
    QString downloadFolder() const;

    // The automatic checks: one shortly after the start when one is due,
    // then a look every hour (16.8.2.1).
    void startAutomaticChecks();

    // Looks on GitHub now (the About box's Check for update), whatever the
    // setting (16.8.3).
    void checkNow();

    // The offered version is not offered again by the automatic check
    // (16.8.5.1).
    void skipThisVersion();

    // Cancel: the offer is put aside until the next check, a download under
    // way stops.
    void putAside();
    void download();
    void stopDownload();

    // Installs the downloaded update through the system's software
    // installer, which asks for the password (16.8.7).
    void install();
    // Cancel while the system installs: false when it has gone too far.
    bool cancelInstall();

    // After the install: the program closes, and the new version starts
    // once it has ended (16.8.7.1).
    void restart();
    // The close Restart asked for was called off (14.7): the program runs on, and a later quit starts nothing.

    // Whether this copy was installed from a package, and so can update
    // itself (16.8.4.2); and what is said when it was not.
    // While the system's package records have not answered yet, the copy
    // counts as installed: it is asked only where the package puts it.
    bool canUpdateItself() const { return !m_kindKnown || m_kind != InstallKind::None; }
    static QString notInstalledText();

    // How this copy was installed, from where the program runs and what the
    // system's package records say (16.8.4).
    static InstallKind installKindFrom(const QString &programFolder, bool debRecordExists, bool rpmRecordExists);

    // The SHA-256 fingerprint of a file, in lower-case hexadecimal; empty
    // when it cannot be read.
    static QString fingerprintOf(const QString &path);

    // Tests only: GitHub's answer instead of a request; how this copy counts
    // as installed; the offered update counts as downloaded to this file;
    // the system's installer answers an install that is running. **No test
    // ever reaches the network or installs anything** (OR-11).
    void answerForTests(const QByteArray &releasesJson, bool byHand);
    void setInstallKindForTests(InstallKind installKind)
    {
        m_kind = installKind;
        m_kindKnown = true;
        emit stateChanged();
    }
    void downloadedForTests(const QString &path);
    void installAnsweredForTests(bool succeeded, const QString &details);
    void installCancelledForTests();

signals:
    void stateChanged();
    void progressChanged();

    // A newer version was found: by an automatic check, or by hand (the
    // About box).
    void offered(bool byHand);

    // The update is installed and the person chose Restart, or the Windows
    // setup has started: the program should close.
    void quitRequested();

    // Restart was clicked after the install: the program starts again.
    void restartRequested();

private:
    // A text made again in the language in use each time it is read; empty
    // when there is none.
    using Text = std::function<QString()>;

    // A problem, when given, is what went wrong with a download or install.
    void setState(State state, const Text &message, const Text &problem = {});

    // "Chrono Viewer 1.2.69 is available. You have version 1.2.68."
    Text availableText() const;

    // The update was downloaded and checked.
    Text downloadedText() const;
    void check(bool byHand);
    void answered(const QByteArray &body, bool byHand);
    void finishDownload();
    // How this copy was installed (16.8.4); an `.rpm` is asked of the system
    // without waiting for its answer.
    void findTheInstallKind();
    // The downloaded file's fingerprint has been read: it is installed when
    // it is still the file that was checked.
    void installTheCheckedFile();
    void installed(bool succeeded, const QString &details);
#ifndef Q_OS_WIN
    void watchPackageKit(const QString &transactionPath);
#endif

private slots:
    void packageKitFinished(uint exit, uint runtime);
    void packageKitError(uint code, const QString &details);

private:
    Settings &m_settings;
    InstallKind m_kind = InstallKind::None;
    bool m_kindKnown = true;
    State m_state = State::Idle;
    Text m_message;
    Text m_problem;
    std::optional<Offer> m_offer;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QFile m_partFile;
    QCryptographicHash m_hasher{QCryptographicHash::Sha256};
    QString m_downloadedPath;
    QFutureWatcher<QString> m_fingerprinting;
    double m_progress = 0;
    QTimer m_hourly;
    QString m_packageKitDetails;
    QString m_transaction;           // the system installer's work under way
    bool m_installCancelled = false; // Cancel was clicked while it installed
    bool m_brokenOff = false;        // the download was broken off by the program, not by Stop
    bool m_checkByHand = false;      // the check under way was asked for, or joined, by hand
};
