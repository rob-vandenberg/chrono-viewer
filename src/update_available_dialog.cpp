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

#include "update_available_dialog.h"

#include "c_message_box.h"
#include "language_switch.h"
#include "program_scale.h"
#include "scaled_style.h"
#include "updater.h"

#include <QCloseEvent>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QDialogButtonBox>
#include <QEvent>
#include <QGuiApplication>
#include <QLabel>
#include <QLayout>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// update_available_dialog.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The texts, titles and buttons of application-requirements.md 11; Stop and Cancel ask first
// v1.2.68: Initial release: the update's box of the owner's Chrono IP Scanner

namespace {

// The width of its text, in pixels at 100%, so the box keeps its width from
// step to step.
constexpr int kTextWidth = 420;
constexpr int kProgressSteps = 1000;

QString link(const QString &address, const QString &text)
{
    return QStringLiteral("<a href=\"%1\">%2</a>").arg(address.toHtmlEscaped(), text.toHtmlEscaped());
}

// A lasting text of this box, said again in whatever language is chosen
// next (13.3).
void said(QPushButton *button, const char *words)
{
    chrono_viewer::showTranslated(button, [button, words] {
        button->setText(QCoreApplication::translate("UpdateAvailableDialog", words));
    });
}

} // namespace

UpdateAvailableDialog::UpdateAvailableDialog(Updater &updater, QWidget *parent)
    : QDialog(parent)
    , m_updater(updater)
    , m_message(new QLabel)
    , m_notes(new QLabel)
    , m_folder(new QLabel)
    , m_progress(new QProgressBar)
    , m_problem(new QLabel)
    , m_buttons(new QDialogButtonBox)
    , m_skip(new QPushButton)
    , m_download(new QPushButton)
    , m_stop(new QPushButton)
    , m_install(new QPushButton)
    , m_restart(new QPushButton)
    , m_cancelInstall(new QPushButton)
    , m_close(nullptr)
{
    setObjectName(QStringLiteral("the_update_box"));
    setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    for (QLabel *label : {m_message, m_problem}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
    }
    // The address of the release notes is this program's own (16.8.4.3),
    // and the folder is the one the update was saved in.
    for (QLabel *label : {m_notes, m_folder}) {
        label->setTextFormat(Qt::RichText);
        label->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
        connect(label, &QLabel::linkActivated, this, [](const QString &address) {
            QDesktopServices::openUrl(address.startsWith(QLatin1String("https://")) ? QUrl(address)
                                                                                     : QUrl::fromLocalFile(address));
        });
    }
    m_message->setObjectName(QStringLiteral("the_update_message"));
    m_notes->setObjectName(QStringLiteral("the_release_notes"));
    m_folder->setObjectName(QStringLiteral("the_download_folder"));
    m_problem->setObjectName(QStringLiteral("the_update_problem"));
    m_progress->setRange(0, kProgressSteps);

    // **Skip This Update alone at the left**; the others at the right
    // (application-requirements.md 11.4, 11.8 mistake 9).
    m_buttons->addButton(m_download, QDialogButtonBox::AcceptRole);
    m_buttons->addButton(m_stop, QDialogButtonBox::ActionRole);
    m_buttons->addButton(m_install, QDialogButtonBox::AcceptRole);
    m_buttons->addButton(m_restart, QDialogButtonBox::AcceptRole);
    m_buttons->addButton(m_cancelInstall, QDialogButtonBox::RejectRole);
    m_close = m_buttons->addButton(QDialogButtonBox::Close);
    said(m_skip, QT_TR_NOOP("Skip This Update"));
    said(m_download, QT_TR_NOOP("Update"));
    said(m_stop, QT_TR_NOOP("Stop"));
    said(m_install, QT_TR_NOOP("Install"));
    said(m_restart, QT_TR_NOOP("Restart"));
    said(m_cancelInstall, QT_TR_NOOP("Cancel"));
    m_cancelInstall->setObjectName(QStringLiteral("cancel_the_install"));
    connect(m_skip, &QPushButton::clicked, this, [this] {
        m_updater.skipThisVersion();
        hide();
    });
    // **The next step is modal** (2.5 rule 4): an offer that came unasked
    // stops waiting quietly the moment one of its buttons is clicked.
    connect(m_download, &QPushButton::clicked, this, [this] {
        becomeModal();
        m_updater.download();
    });
    connect(m_stop, &QPushButton::clicked, this, &UpdateAvailableDialog::stopTheDownload);
    connect(m_install, &QPushButton::clicked, this, [this] {
        becomeModal();
        m_updater.install();
    });
    connect(m_cancelInstall, &QPushButton::clicked, this, &UpdateAvailableDialog::cancelTheInstall);
    connect(m_restart, &QPushButton::clicked, this, [this] { m_updater.restart(); });
    connect(m_close, &QPushButton::clicked, this, &UpdateAvailableDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_message);
    layout->addWidget(m_notes);
    layout->addWidget(m_folder);
    layout->addWidget(m_progress);
    layout->addWidget(m_problem);
    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(m_skip);
    buttonRow->addStretch(1);
    buttonRow->addWidget(m_buttons);
    layout->addLayout(buttonRow);

    connect(&m_updater, &Updater::stateChanged, this, &UpdateAvailableDialog::showState);
    connect(&m_updater, &Updater::progressChanged, this,
            [this] { m_progress->setValue(int(m_updater.progress() * kProgressSteps)); });
    measureAgain();
    showState();
}

void UpdateAvailableDialog::showQuietly()
{
    // **Unasked, it waits without blocking and without taking the keyboard**
    // (application-requirements.md 2.5 rule 4) until one of its buttons is
    // clicked.
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    show();
    setAttribute(Qt::WA_ShowWithoutActivating, false);
}

void UpdateAvailableDialog::showState()
{
    using State = Updater::State;
    const State state = m_updater.state();
    if (state != State::Available && state != State::Downloading && state != State::Downloaded
        && state != State::Installing && state != State::Installed) {
        hide();
        return;
    }
    const QString version = m_updater.newVersion();
    setWindowTitle(state == State::Installed    ? tr("Update complete")
                   : state == State::Installing ? tr("Installing update")
                   : state == State::Downloaded ? tr("Update downloaded")
                                                : tr("Update available"));
    m_message->setText(m_updater.message());
    const QString page = m_updater.releasePage();
    m_notes->setText(page.isEmpty() ? QString() : link(page, tr("What is new in version %1 (on GitHub)").arg(version)));
    m_notes->setVisible(!page.isEmpty() && state == State::Available);
    const QString folder = m_updater.downloadFolder();
    m_folder->setText(link(folder, tr("Saved in %1").arg(folder)));
    // Never while it installs (11.4 step 3 item 2).
    m_folder->setVisible(!folder.isEmpty() && state == State::Downloaded);
    m_progress->setVisible(state == State::Downloading);
    m_problem->setText(m_updater.problem());
    m_problem->setVisible(!m_updater.problem().isEmpty());

    m_skip->setVisible(state == State::Available);
    m_download->setVisible(state == State::Available);
    m_stop->setVisible(state == State::Downloading);
    m_install->setVisible(state == State::Downloaded);
    m_restart->setVisible(state == State::Installed);
    m_cancelInstall->setVisible(state == State::Installing);
    // **Only Stop while it downloads, only Cancel while it installs**; Close
    // on the offer and when downloaded, Later at the end (11.4).
    m_close->setVisible(state == State::Available || state == State::Downloaded || state == State::Installed);
    m_close->setText(state == State::Installed ? tr("Later") : tr("Close"));
    QPushButton *first = state == State::Available    ? m_download
                         : state == State::Downloaded ? m_install
                         : state == State::Installed  ? m_restart
                                                      : nullptr;
    for (QPushButton *button : {m_download, m_install, m_restart}) {
        button->setDefault(button == first);
        button->setAutoDefault(button == first);
    }
    if (first != nullptr && isActiveWindow())
        first->setFocus();
    refit();
}

void UpdateAvailableDialog::measureAgain()
{
    // The words keep their width from step to step, as large as the program
    // draws itself (6.9).
    for (QLabel *label : {m_message, m_problem})
        label->setFixedWidth(chrono_viewer::scaledSize(kTextWidth));
}

void UpdateAvailableDialog::refit()
{
    if (!isVisible())
        return; // it is fitted and placed as it shows
    layout()->activate();
    setFixedSize(sizeHint());
}

void UpdateAvailableDialog::centreOnTheMainWindow()
{
    const QWidget *main = parentWidget() != nullptr ? parentWidget()->window() : nullptr;
    QRect over;
    if (main != nullptr && main->isVisible() && !main->isMinimized()) {
        over = main->frameGeometry();
    } else if (const QScreen *screen = QGuiApplication::primaryScreen()) {
        over = screen->availableGeometry();
    }
    if (!over.isValid())
        return;
    const QSize outer = frameGeometry().size();
    move(over.center() - QPoint(outer.width() / 2, outer.height() / 2));
}

void UpdateAvailableDialog::showEvent(QShowEvent *event)
{
    layout()->activate();
    setFixedSize(sizeHint());
    centreOnTheMainWindow();
    QDialog::showEvent(event);

    // **Its outer size is known only once it is on the screen**, title bar
    // included, so it is put in the middle once more at that size.
    QTimer::singleShot(0, this, [this] {
        if (isVisible())
            centreOnTheMainWindow();
    });
}

void UpdateAvailableDialog::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);

    // **The program's own size has changed** (6.9.4): the box is as large
    // as what it holds at the new size, once every part of it has its new
    // font.
    if (event->type() == QEvent::FontChange) {
        measureAgain();
        QMetaObject::invokeMethod(this, &UpdateAvailableDialog::refit, Qt::QueuedConnection);
    }

    // **A language has been chosen** (13.3): every word is said again in it.
    if (event->type() == QEvent::LanguageChange) {
        showState();
    }
}

void UpdateAvailableDialog::becomeModal()
{
    if (isModal())
        return;
    hide();
    open();
    activateWindow();
}

void UpdateAvailableDialog::stopTheDownload()
{
    // **Stop removes the part and closes the box; a confirmation says so**
    // (11.4 step 2 item 3).
    m_updater.stopDownload();
    hide();
    CMessageBox said(CMessageBox::Information, tr("Download stopped"),
                     tr("The download has been stopped.\nThe partially downloaded file has been removed."),
                     CMessageBox::Close, parentWidget());
    said.setObjectName(QStringLiteral("the_download_stopped"));
    said.exec();
}

void UpdateAvailableDialog::cancelTheInstall()
{
    // **Gone too far to be cancelled: the click does nothing** (11.4 step 3
    // item 4).
    if (!m_updater.cancelInstall())
        return;
    hide();
    CMessageBox said(CMessageBox::Information, tr("Installation cancelled"),
                     tr("The installation has been cancelled.\nThe update has not been installed."),
                     CMessageBox::Close, parentWidget());
    said.setObjectName(QStringLiteral("the_install_cancelled"));
    said.exec();
}

void UpdateAvailableDialog::keyPressEvent(QKeyEvent *event)
{
    // **Esc does nothing while it downloads or installs** (11.4 steps 2 and
    // 3).
    const Updater::State state = m_updater.state();
    if (event->key() == Qt::Key_Escape
        && (state == Updater::State::Downloading || state == Updater::State::Installing)) {
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event);
}

void UpdateAvailableDialog::closeEvent(QCloseEvent *event)
{
    // **The close button does nothing while it downloads or installs**; at
    // the end it does what Later does (11.4).
    const Updater::State state = m_updater.state();
    if (state == Updater::State::Downloading || state == Updater::State::Installing) {
        event->ignore();
        return;
    }
    QDialog::closeEvent(event);
}

void UpdateAvailableDialog::reject()
{
    switch (m_updater.state()) {
    case Updater::State::Installing:
    case Updater::State::Downloading:
        return; // Stop or Cancel only (11.4)
    case Updater::State::Installed:
        break; // the new version runs after a restart; until then this one goes on
    default:
        m_updater.putAside();
        break;
    }
    QDialog::reject();
}
