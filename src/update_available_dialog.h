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

#include <QDialog>

// --- Version ------------------------------------------------------------
// update_available_dialog.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Stop and Cancel while it works; modal by hand, quiet on its own
// v1.2.68: Initial release: the update's box of the owner's Chrono IP Scanner

class QDialogButtonBox;
class QLabel;
class QProgressBar;
class QPushButton;
class Updater;

// **The update's box** (16.8.5 to 16.8.7). It follows the update step by
// step: "Update available" (Download, Skip this update, Cancel; the
// download's progress and Stop), "Update downloaded" (Install, Close) and,
// once installed, Restart or Close. It closes by itself when there is nothing
// left to offer. Its size is what it holds at the scale in use, and it
// stands in the middle of the main window.
class UpdateAvailableDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UpdateAvailableDialog(Updater &updater, QWidget *parent = nullptr);

    // Found by the automatic check: shown without taking the keyboard from
    // someone who is typing (16.8.5.2).
    void showQuietly();

    QPushButton *downloadButton() const { return m_download; }
    QPushButton *skipButton() const { return m_skip; }
    QPushButton *stopButton() const { return m_stop; }
    QPushButton *installButton() const { return m_install; }
    QPushButton *restartButton() const { return m_restart; }
    QPushButton *closeButton() const { return m_close; }
    QLabel *problemLabel() const { return m_problem; }

public slots:
    // Cancel, Close, Escape or the close button: a download under way
    // stops; after the install only the box closes, and Check for update in
    // the About box brings it back with Restart (16.8.7.2).
    void reject() override;
    // Stop, and Cancel while it installs, each followed by its confirmation.
    void stopTheDownload();
    void cancelTheInstall();
    QPushButton *cancelInstallButton() const { return m_cancelInstall; }

protected:
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void showState();
    void measureAgain();
    void refit();
    // The offer that came unasked is modal from its first click on.
    void becomeModal();
    void centreOnTheMainWindow();

    Updater &m_updater;
    QLabel *m_message;
    QLabel *m_notes;
    QLabel *m_folder;
    QProgressBar *m_progress;
    QLabel *m_problem;
    QDialogButtonBox *m_buttons;
    QPushButton *m_skip;
    QPushButton *m_download;
    QPushButton *m_stop;
    QPushButton *m_install;
    QPushButton *m_restart;
    QPushButton *m_cancelInstall;
    QPushButton *m_close;
};
