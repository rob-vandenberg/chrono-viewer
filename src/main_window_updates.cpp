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

#include "main_window.h"

#include "c_about_box.h"
#include "update_available_dialog.h"
#include "program_restart.h"
#include "updater.h"

#include <QApplication>
#include <QTimer>

// --- Version ------------------------------------------------------------
// main_window_updates.cpp 2.0.81

// --- Version history ----------------------------------------------------
// v2.0.81: The About window is the shared CAboutBox
// v2.0.74: Restart through the one restart; a by-hand offer opens the window modal
// v1.2.68: Initial release: the update of the owner's Chrono IP Scanner in the main window (16.8)

namespace {

// How often a found update looks again whether it can be shown.
constexpr int kLookAgainMilliseconds = 1000;

} // namespace

void MainWindow::makeUpdates()
{
    m_updater = new Updater(m_settings, this);
    connect(m_updater, &Updater::offered, this, &MainWindow::offerUpdate);

    // The Windows setup started: the program closes so the setup can
    // replace it (16.8.7.3). A close the person called off keeps it running.
    connect(m_updater, &Updater::quitRequested, this, [this] {
        if (close())
            QCoreApplication::quit();
    });

    // **Restart after the install goes through the one restart**
    // (application-requirements.md 11.5): the busy work stops, the event
    // loop ends without asking any window, and main() starts the new version
    // once this process is gone.
    connect(m_updater, &Updater::restartRequested, this, [this] {
        stopTheBusyWorkForARestart();
        chrono_viewer::requestRestart(false);
    });

    // **A check never delays the window coming up** (16.8.2.3): the first
    // one waits a few seconds after the start.
    m_updater->startAutomaticChecks();
}

void MainWindow::offerUpdate(bool byHand)
{
    if (m_updateDialog == nullptr)
        m_updateDialog = new UpdateAvailableDialog(*m_updater, this);
    if (byHand) {
        // Asked for in the About box: the About box closes and the update
        // comes forward (16.8.5.2).
        if (m_aboutBox != nullptr)
            m_aboutBox->close();
        m_updateWaiting = false;
        // Asked for by hand: in front, modal (2.5 rule 4).
        m_updateDialog->open();
        m_updateDialog->raise();
        m_updateDialog->activateWindow();
        return;
    }
    if (!m_updateDialog->isVisible()) {
        m_updateWaiting = true;
        offerWaitingUpdate();
    }
}

void MainWindow::offerWaitingUpdate()
{
    if (!m_updateWaiting || m_updater->state() != Updater::State::Available) {
        m_updateWaiting = false;
        return;
    }
    // Only while the main window is on the screen and no other box waits
    // for an answer, and never taking the keyboard from someone who is
    // typing (16.8.5.2).
    if (!isVisible() || isMinimized() || QApplication::activeModalWidget() != nullptr) {
        QTimer::singleShot(kLookAgainMilliseconds, this, &MainWindow::offerWaitingUpdate);
        return;
    }
    m_updateWaiting = false;
    m_updateDialog->showQuietly();
}
