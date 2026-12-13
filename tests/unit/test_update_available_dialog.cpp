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

#include "settings.h"
#include "update_available_dialog.h"
#include "updater.h"

#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_update_available_dialog.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: The texts and buttons of application-requirements.md 11
// v1.2.68: Initial release: the update's box of Chrono IP Scanner, step by step

namespace {

const QString kSomeFingerprint = QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");

// GitHub's list with one release above every version this program will have
// for a long time, carrying both Linux packages.
QByteArray aNewerRelease()
{
    const QString file = QStringLiteral("{\"name\":\"chrono-viewer-99.0.0-%1\",\"browser_download_url\":"
                                        "\"https://github.com/x/chrono-viewer-99.0.0-%1\",\"digest\":\"sha256:%2\","
                                        "\"size\":5}");
    return QStringLiteral("[{\"tag_name\":\"99.0.0\",\"html_url\":"
                          "\"https://github.com/rob-vandenberg/chrono-viewer/releases/tag/99.0.0\",\"assets\":[%1,%2]}]")
        .arg(file.arg(QStringLiteral("amd64.deb"), kSomeFingerprint),
             file.arg(QStringLiteral("x86_64.rpm"), kSomeFingerprint))
        .toUtf8();
}

QString everyWordOf(const QWidget &box)
{
    QStringList texts;
    for (const QLabel *label : box.findChildren<QLabel *>()) {
        if (label->isVisible())
            texts.append(label->text());
    }
    return texts.join(QLatin1Char(' '));
}

} // namespace

class TestUpdateAvailableDialog : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void a_newer_release_is_offered_with_download_skip_and_cancel();
    void skip_keeps_it_from_the_automatic_check_and_cancel_puts_it_aside();
    void a_refused_install_says_why_and_install_can_be_tried_again();
    void after_the_install_close_closes_the_box_and_restart_the_program();
    void nothing_to_offer_means_no_box();

private:
    QTemporaryDir m_folder;
};

void TestUpdateAvailableDialog::initTestCase()
{
    QCoreApplication::setApplicationVersion(QStringLiteral(CHRONO_VIEWER_VERSION));
}

void TestUpdateAvailableDialog::init()
{
    // A settings file of its own, never the person's (13.2.1, OR-11).
    QVERIFY(m_folder.isValid());
    qputenv(Settings::settingsFileVariable(), m_folder.filePath(QStringLiteral("settings.ini")).toUtf8());
}

void TestUpdateAvailableDialog::cleanup()
{
    qunsetenv(Settings::settingsFileVariable());
    QFile::remove(m_folder.filePath(QStringLiteral("settings.ini")));
}

void TestUpdateAvailableDialog::a_newer_release_is_offered_with_download_skip_and_cancel()
{
    // **Update available** says which version is available and which one the
    // person has, with a link to the release notes, and Update (the
    // default), Skip This Update and Close (application-requirements.md 11.4).
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Deb);
    UpdateAvailableDialog box(updater);
    updater.answerForTests(aNewerRelease(), true);
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));

    QCOMPARE(box.windowTitle(), QStringLiteral("Update available"));
    const QString words = everyWordOf(box);
    QVERIFY(words.contains(QStringLiteral("Version 99.0.0 is available. You have version %1.")
                               .arg(QStringLiteral(CHRONO_VIEWER_VERSION))));
    QVERIFY(words.contains(QStringLiteral("What is new in version 99.0.0 (on GitHub)")));
    QVERIFY(words.contains(QStringLiteral("https://github.com/rob-vandenberg/chrono-viewer/releases/tag/99.0.0")));

    QVERIFY(box.downloadButton()->isVisible());
    QVERIFY(box.downloadButton()->isDefault());
    QCOMPARE(box.downloadButton()->text(), QStringLiteral("Update"));
    QVERIFY(box.skipButton()->isVisible());
    QCOMPARE(box.skipButton()->text(), QStringLiteral("Skip This Update"));
    // Alone at the left (11.8 mistake 9).
    QVERIFY(box.skipButton()->geometry().right() < box.downloadButton()->mapTo(&box, QPoint(0, 0)).x());
    QVERIFY(box.closeButton()->isVisible());
    QCOMPARE(box.closeButton()->text(), QStringLiteral("Close"));
    QVERIFY(!box.installButton()->isVisible());
    QVERIFY(!box.restartButton()->isVisible());
    QVERIFY(!box.stopButton()->isVisible());
    QVERIFY(!box.problemLabel()->isVisible());
    QVERIFY(!box.findChild<QProgressBar *>()->isVisible());

    box.reject();
}

void TestUpdateAvailableDialog::skip_keeps_it_from_the_automatic_check_and_cancel_puts_it_aside()
{
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Rpm);
    UpdateAvailableDialog box(updater);
    updater.answerForTests(aNewerRelease(), false);
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));

    // Skip this update: the box goes, and the automatic check never offers
    // that version again (16.8.5.1).
    box.skipButton()->click();
    QVERIFY(!box.isVisible());
    QCOMPARE(settings.theSkippedVersion(), QStringLiteral("99.0.0"));
    updater.answerForTests(aNewerRelease(), false);
    QCOMPARE(updater.state(), Updater::State::Idle);

    // A check by hand does, and Cancel puts it aside until the next check.
    updater.answerForTests(aNewerRelease(), true);
    QCOMPARE(updater.state(), Updater::State::Available);
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));
    box.closeButton()->click();
    QCOMPARE(updater.state(), Updater::State::Idle);
    QVERIFY(!box.isVisible());
}

void TestUpdateAvailableDialog::a_refused_install_says_why_and_install_can_be_tried_again()
{
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Deb);
    UpdateAvailableDialog box(updater);
    updater.answerForTests(aNewerRelease(), true);
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));

    updater.installAnsweredForTests(false, QStringLiteral("Not authorized"));
    QCOMPARE(updater.state(), Updater::State::Downloaded);
    QCOMPARE(box.windowTitle(), QStringLiteral("Update downloaded"));
    QVERIFY(box.problemLabel()->isVisible());
    QVERIFY(box.problemLabel()->text().contains(QStringLiteral("Not authorized")));
    QVERIFY(box.installButton()->isVisible());
    QVERIFY(box.installButton()->isEnabled());
    QVERIFY(box.installButton()->isDefault());
    QVERIFY(!box.downloadButton()->isVisible());
    QCOMPARE(box.closeButton()->text(), QStringLiteral("Close"));

    box.reject();
    QVERIFY(!box.isVisible());
}

void TestUpdateAvailableDialog::after_the_install_close_closes_the_box_and_restart_the_program()
{
    // **Close closes only the box; Restart closes the program and starts the
    // new version** (16.8.7.1, 16.8.7.2).
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Rpm);
    updater.answerForTests(aNewerRelease(), true);
    UpdateAvailableDialog box(updater);
    updater.installAnsweredForTests(true, QString());
    QCOMPARE(updater.state(), Updater::State::Installed);
    QCOMPARE(box.windowTitle(), QStringLiteral("Update complete"));
    QCOMPARE(box.closeButton()->text(), QStringLiteral("Later"));
    QVERIFY(!box.restartButton()->isHidden());
    QSignalSpy restart(&updater, &Updater::restartRequested);
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));

    // Later closes only the box (11.4 step 4 item 4).
    box.closeButton()->click();
    QVERIFY(!box.isVisible());
    QCOMPARE(restart.count(), 0);
    QCOMPARE(updater.state(), Updater::State::Installed);

    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));
    box.restartButton()->click();
    QCOMPARE(restart.count(), 1);
    box.hide();
}

void TestUpdateAvailableDialog::nothing_to_offer_means_no_box()
{
    // The box closes by itself when there is nothing left to offer.
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Deb);
    UpdateAvailableDialog box(updater);
    updater.answerForTests(aNewerRelease(), true);
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));
    updater.answerForTests("[]", true);
    QCOMPARE(updater.state(), Updater::State::Current);
    QVERIFY(!box.isVisible());
}

QTEST_MAIN(TestUpdateAvailableDialog)

#include "test_update_available_dialog.moc"
