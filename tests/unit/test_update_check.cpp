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
#include "update_check.h"
#include "updater.h"

#include <QCoreApplication>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimeZone>

// --- Version ------------------------------------------------------------
// test_update_check.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: Quarterly, -x64-setup.exe, a cancelled install, texts without the program's name
// v1.2.68: The update of Chrono IP Scanner: the releases read, the package of this install, the skipped version,
//          the check that is due, and a changed file that is never installed
// v1.0.1: A redirection is judged before it is followed
// v1.0.0: Initial release

namespace {

const QString kSomeFingerprint = QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");

QByteArray asset(const QString &name, const QString &digest = QStringLiteral("sha256:") + kSomeFingerprint)
{
    return QStringLiteral("{\"name\":\"%1\",\"browser_download_url\":\"https://github.com/x/%1\",\"digest\":\"%2\","
                          "\"size\":1000}")
        .arg(name, digest)
        .toUtf8();
}

QByteArray release(const QString &tag, const QList<QByteArray> &assets)
{
    QByteArray files;
    for (const QByteArray &one : assets)
        files += (files.isEmpty() ? "" : ",") + one;
    return QStringLiteral("{\"tag_name\":\"%1\",\"html_url\":"
                          "\"https://github.com/rob-vandenberg/chrono-viewer/releases/tag/%1\",\"assets\":[")
               .arg(tag)
               .toUtf8()
           + files + "]}";
}

// GitHub's list with one release above every version this program will have
// for a long time, carrying both Linux packages.
QByteArray aNewerRelease(const QString &page = QStringLiteral(
                             "https://github.com/rob-vandenberg/chrono-viewer/releases/tag/99.0.0"))
{
    return "[" + QStringLiteral("{\"tag_name\":\"99.0.0\",\"html_url\":\"%1\",\"assets\":[").arg(page).toUtf8()
           + asset(QStringLiteral("chrono-viewer-99.0.0-amd64.deb")) + ","
           + asset(QStringLiteral("chrono-viewer-99.0.0-x86_64.rpm")) + "]}]";
}

} // namespace

class TestUpdateCheck : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void how_often_is_written_and_read_back();
    void versions_are_three_numbers_compared_number_by_number();
    void the_newest_release_with_this_installs_package_is_offered();
    void the_windows_setup_is_found_and_other_names_are_not();
    void a_file_without_a_proper_fingerprint_is_left_out();
    void a_file_whose_name_is_a_path_is_left_out();
    void an_automatic_check_is_due_as_the_setting_says();
    void a_skipped_version_is_offered_only_to_a_check_by_hand();
    void a_release_page_outside_our_own_releases_is_never_offered();
    void a_copy_not_installed_by_an_installer_says_so_and_asks_nothing();
    void the_install_is_known_from_the_package_folder_only();
    void a_changed_file_is_never_installed();
    void a_refused_install_keeps_the_file_and_restart_closes_the_program();
    void a_cancelled_install_offers_the_install_again_without_a_problem();
    void no_text_names_the_program();

private:
    QTemporaryDir m_folder;
};

void TestUpdateCheck::initTestCase()
{
    // The version the program has, as `main` sets it from the one place it
    // is written (L-1).
    QCoreApplication::setApplicationVersion(QStringLiteral(CHRONO_VIEWER_VERSION));
}

void TestUpdateCheck::init()
{
    // A settings file of its own, never the person's (13.2.1, OR-11).
    QVERIFY(m_folder.isValid());
    qputenv(Settings::settingsFileVariable(), m_folder.filePath(QStringLiteral("settings.ini")).toUtf8());
}

void TestUpdateCheck::cleanup()
{
    qunsetenv(Settings::settingsFileVariable());
    QFile::remove(m_folder.filePath(QStringLiteral("settings.ini")));
}

void TestUpdateCheck::how_often_is_written_and_read_back()
{
    for (const HowOftenToCheck how : {HowOftenToCheck::Daily, HowOftenToCheck::Weekly, HowOftenToCheck::Monthly,
                                      HowOftenToCheck::Quarterly, HowOftenToCheck::Never}) {
        QCOMPARE(howOftenFromName(nameOfHowOften(how)), how);
    }
    // Anything else falls back to what the caller says (13.8).
    QCOMPARE(howOftenFromName(QStringLiteral("when it rains")), HowOftenToCheck::Daily);
    QCOMPARE(howOftenFromName(QString(), HowOftenToCheck::Never), HowOftenToCheck::Never);
}

void TestUpdateCheck::versions_are_three_numbers_compared_number_by_number()
{
    QCOMPARE(parseVersion(QStringLiteral("v0.0.10")), Version({0, 0, 10}));
    QVERIFY(*parseVersion(QStringLiteral("1.10.0")) > *parseVersion(QStringLiteral("1.9.0")));
    QVERIFY(!parseVersion(QStringLiteral("1.0")));
    QVERIFY(!parseVersion(QStringLiteral("1.0.x")));
    QVERIFY(!parseVersion(QStringLiteral("1.2.3.4")));
    QVERIFY(!parseVersion(QStringLiteral("1.2.-3")));
    QVERIFY(!parseVersion(QStringLiteral("1.2.3 ; rm -rf")));
    QCOMPARE(versionText({0, 1, 2}), QStringLiteral("0.1.2"));
}

void TestUpdateCheck::the_newest_release_with_this_installs_package_is_offered()
{
    const QByteArray json = "[" + release(QStringLiteral("1.2.71"), {asset(QStringLiteral("chrono-viewer-1.2.71-x86_64.rpm"))})
                            + "," + release(QStringLiteral("1.2.70"), {asset(QStringLiteral("chrono-viewer-1.2.70-amd64.deb")),
                                                                       asset(QStringLiteral("chrono-viewer-1.2.70-x86_64.rpm"))})
                            + "," + release(QStringLiteral("1.2.68"), {asset(QStringLiteral("chrono-viewer-1.2.68-amd64.deb"))})
                            + "]";
    const QList<Release> releases = parseReleases(json);
    QCOMPARE(releases.size(), 3);
    const Version running{1, 2, 69};
    const auto deb = newestUpdate(releases, InstallKind::Deb, running, {});
    QVERIFY(deb);
    QCOMPARE(deb->release.version, Version({1, 2, 70}));
    QCOMPARE(deb->file.name, QStringLiteral("chrono-viewer-1.2.70-amd64.deb"));
    QCOMPARE(deb->file.sha256, kSomeFingerprint);
    const auto rpm = newestUpdate(releases, InstallKind::Rpm, running, {});
    QVERIFY(rpm);
    QCOMPARE(rpm->release.version, Version({1, 2, 71}));
    // A skipped version is passed over; nothing newer, nothing offered; a
    // copy not from a package, never.
    QVERIFY(!newestUpdate(releases, InstallKind::Deb, running, {1, 2, 70}));
    // Skipping 1.2.71 never brings back the older 1.2.70.
    QVERIFY(!newestUpdate(releases, InstallKind::Deb, running, {1, 2, 71}));
    QVERIFY(!newestUpdate(releases, InstallKind::Rpm, {1, 2, 71}, {}));
    QVERIFY(!newestUpdate(releases, InstallKind::None, running, {}));
}

void TestUpdateCheck::the_windows_setup_is_found_and_other_names_are_not()
{
    const QByteArray json = "[" + release(QStringLiteral("1.2.72"), {asset(QStringLiteral("chrono-viewer_1.2.72_amd64.deb")),
                                                                     asset(QStringLiteral("chrono-viewer-1.2.72-x86_64.deb")),
                                                                     asset(QStringLiteral("chrono-viewer_1.2.72_x86_64.rpm")),
                                                                     asset(QStringLiteral("chrono-viewer_1.2.72_setup.exe"))})
                            + "," + release(QStringLiteral("1.2.71"), {asset(QStringLiteral("chrono-viewer-1.2.71-amd64.deb")),
                                                                       asset(QStringLiteral("chrono-viewer-1.2.71-x86_64.rpm")),
                                                                       asset(QStringLiteral("chrono-viewer-1.2.71-x64-setup.exe"))})
                            + "]";
    const QList<Release> releases = parseReleases(json);
    const Version running{1, 2, 68};
    // 1.2.72 carries only names that are not the packages' own: none of them
    // is taken, so 1.2.71 is offered (16.8.4.1).
    const auto setup = newestUpdate(releases, InstallKind::Setup, running, {});
    QVERIFY(setup);
    QCOMPARE(setup->file.name, QStringLiteral("chrono-viewer-1.2.71-x64-setup.exe"));
    QCOMPARE(newestUpdate(releases, InstallKind::Deb, running, {})->file.name,
             QStringLiteral("chrono-viewer-1.2.71-amd64.deb"));
    QCOMPARE(newestUpdate(releases, InstallKind::Rpm, running, {})->file.name,
             QStringLiteral("chrono-viewer-1.2.71-x86_64.rpm"));
}

void TestUpdateCheck::a_file_without_a_proper_fingerprint_is_left_out()
{
    // The answer is a stranger's writing (14.10, 16.8.4.3).
    const QByteArray json = "[" + release(QStringLiteral("1.2.70"),
                                          {asset(QStringLiteral("chrono-viewer-1.2.70-amd64.deb"), QString()),
                                           asset(QStringLiteral("chrono-viewer-1.2.70-x86_64.rpm"),
                                                 QStringLiteral("sha256:XYZ"))})
                            + "]";
    const QList<Release> releases = parseReleases(json);
    QCOMPARE(releases.size(), 1);
    QVERIFY(releases.first().files.isEmpty());
    QVERIFY(parseReleases("not json").isEmpty());
    QVERIFY(parseReleases(R"({"tag_name":"99.0.0"})").isEmpty());
    QVERIFY(parseReleases(R"([{"tag_name":"latest"},{"tag_name":"99.0.0","draft":true}])").isEmpty());
}

void TestUpdateCheck::a_file_whose_name_is_a_path_is_left_out()
{
    // The name becomes a file in Downloads, so it is never a path (14.10).
    const QByteArray json = "[" + release(QStringLiteral("1.2.70"),
                                          {asset(QStringLiteral("../chrono-viewer-1.2.70-amd64.deb")),
                                           asset(QStringLiteral("sub/chrono-viewer-1.2.70-amd64.deb")),
                                           asset(QStringLiteral("sub\\\\chrono-viewer-1.2.70-amd64.deb")),
                                           asset(QStringLiteral(".chrono-viewer-1.2.70-amd64.deb")),
                                           asset(QStringLiteral("chrono-viewer-1.2.70-x86_64.rpm"))})
                            + "]";
    const QList<Release> releases = parseReleases(json);
    QCOMPARE(releases.size(), 1);
    QCOMPARE(releases.first().files.size(), 1);
    QCOMPARE(releases.first().files.first().name, QStringLiteral("chrono-viewer-1.2.70-x86_64.rpm"));
}

void TestUpdateCheck::an_automatic_check_is_due_as_the_setting_says()
{
    const QDateTime now(QDate(2026, 11, 30), QTime(12, 0), QTimeZone::UTC);
    QVERIFY(isCheckDue(HowOftenToCheck::Daily, QDateTime(), now));
    QVERIFY(!isCheckDue(HowOftenToCheck::Never, QDateTime(), now));
    QVERIFY(!isCheckDue(HowOftenToCheck::Never, now.addDays(-1000), now));
    QVERIFY(!isCheckDue(HowOftenToCheck::Daily, now.addSecs(-3600), now));
    QVERIFY(isCheckDue(HowOftenToCheck::Daily, now.addDays(-1), now));
    QVERIFY(!isCheckDue(HowOftenToCheck::Weekly, now.addDays(-6), now));
    QVERIFY(isCheckDue(HowOftenToCheck::Weekly, now.addDays(-7), now));
    QVERIFY(!isCheckDue(HowOftenToCheck::Monthly, now.addDays(-20), now));
    QVERIFY(isCheckDue(HowOftenToCheck::Monthly, now.addMonths(-1), now));
    // Quarterly: three calendar months (application-requirements.md 11.1).
    QVERIFY(!isCheckDue(HowOftenToCheck::Quarterly, now.addMonths(-2), now));
    QVERIFY(isCheckDue(HowOftenToCheck::Quarterly, now.addMonths(-3), now));
    // Answered "in the future": the clock was turned back, so it checks.
    QVERIFY(isCheckDue(HowOftenToCheck::Monthly, now.addDays(5), now));
}

void TestUpdateCheck::a_skipped_version_is_offered_only_to_a_check_by_hand()
{
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Deb);
    QSignalSpy offered(&updater, &Updater::offered);

    updater.answerForTests(aNewerRelease(), false);
    QCOMPARE(updater.state(), Updater::State::Available);
    QCOMPARE(updater.newVersion(), QStringLiteral("99.0.0"));
    QVERIFY(updater.message().contains(QStringLiteral("99.0.0")));
    QVERIFY(updater.message().contains(QStringLiteral(CHRONO_VIEWER_VERSION)));
    QCOMPARE(offered.count(), 1);
    QCOMPARE(offered.first().first().toBool(), false);
    // An answered check is remembered, so the next one is counted from it.
    QVERIFY(settings.whenTheLastCheckWasAnswered().isValid());

    // Skip this update: kept in the settings, and the automatic check never
    // offers it again (16.8.5.1)...
    updater.skipThisVersion();
    QCOMPARE(settings.theSkippedVersion(), QStringLiteral("99.0.0"));
    QCOMPARE(updater.state(), Updater::State::Idle);
    updater.answerForTests(aNewerRelease(), false);
    QCOMPARE(updater.state(), Updater::State::Idle);
    QCOMPARE(offered.count(), 1);

    // ...while a check by hand does.
    updater.answerForTests(aNewerRelease(), true);
    QCOMPARE(updater.state(), Updater::State::Available);
    QCOMPARE(offered.count(), 2);
    QCOMPARE(offered.last().first().toBool(), true);

    // Cancel puts it aside until the next check.
    updater.putAside();
    QCOMPARE(updater.state(), Updater::State::Idle);
    QVERIFY(updater.newVersion().isEmpty());

    // Nothing newer, asked by hand: it says so.
    updater.answerForTests("[]", true);
    QCOMPARE(updater.state(), Updater::State::Current);
    QVERIFY(updater.message().contains(QStringLiteral(CHRONO_VIEWER_VERSION)));
}

void TestUpdateCheck::a_release_page_outside_our_own_releases_is_never_offered()
{
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Rpm);
    updater.answerForTests(aNewerRelease(), true);
    QCOMPARE(updater.releasePage(), QStringLiteral("https://github.com/rob-vandenberg/chrono-viewer/releases/tag/99.0.0"));

    updater.putAside();
    updater.answerForTests(aNewerRelease(QStringLiteral("https://example.invalid/releases/tag/99.0.0")), true);
    QCOMPARE(updater.state(), Updater::State::Available);
    QVERIFY(updater.releasePage().isEmpty());
}

void TestUpdateCheck::a_copy_not_installed_by_an_installer_says_so_and_asks_nothing()
{
    // A copy run from a build folder is never updated this way, and says so
    // when asked (16.8.4.2). It asks GitHub nothing at all: the state goes
    // straight to its answer, with no check in between.
    Settings settings;
    settings.setHowOftenToCheck(HowOftenToCheck::Daily);
    Updater updater(settings);
    QSignalSpy changed(&updater, &Updater::stateChanged);
    updater.checkNow();
    QCOMPARE(updater.state(), Updater::State::NotInstalled);
    QCOMPARE(changed.count(), 1);
    QVERIFY(updater.message().contains(QStringLiteral("not installed from a package")));
    QVERIFY(!settings.whenTheLastCheckWasAnswered().isValid());
}

void TestUpdateCheck::the_install_is_known_from_the_package_folder_only()
{
    const QString packaged = QStringLiteral("/opt/chrono-viewer");
    QCOMPARE(Updater::installKindFrom(packaged, true, false), InstallKind::Deb);
    QCOMPARE(Updater::installKindFrom(packaged, false, true), InstallKind::Rpm);
    QCOMPARE(Updater::installKindFrom(packaged, false, false), InstallKind::None);
    QCOMPARE(Updater::installKindFrom(QStringLiteral("/home/someone/build"), true, false), InstallKind::None);
    QCOMPARE(packageEnding(InstallKind::Deb), QStringLiteral("-amd64.deb"));
    QCOMPARE(packageEnding(InstallKind::Rpm), QStringLiteral("-x86_64.rpm"));
    QCOMPARE(packageEnding(InstallKind::Setup), QStringLiteral("-x64-setup.exe"));
    QVERIFY(packageEnding(InstallKind::None).isEmpty());
}

void TestUpdateCheck::a_changed_file_is_never_installed()
{
    // A file that is no longer the one checked is never installed (16.8.6.1).
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Deb);
    updater.answerForTests(aNewerRelease(), true);
    const QString path = m_folder.filePath(QStringLiteral("chrono-viewer-99.0.0-amd64.deb"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("other");
    file.close();
    QVERIFY(Updater::fingerprintOf(path) != kSomeFingerprint);
    updater.downloadedForTests(path);
    updater.install();
    QTRY_COMPARE(updater.state(), Updater::State::Available);
    QVERIFY(updater.problem().contains(QStringLiteral("not installed")));
    QVERIFY(QFile::remove(path));
}

void TestUpdateCheck::a_refused_install_keeps_the_file_and_restart_closes_the_program()
{
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Rpm);
    updater.answerForTests(aNewerRelease(), true);

    // A refused password is a normal event: the checked file stays, and
    // Install can be tried again.
    updater.installAnsweredForTests(false, QStringLiteral("Not authorized"));
    QCOMPARE(updater.state(), Updater::State::Downloaded);
    QVERIFY(updater.problem().contains(QStringLiteral("Not authorized")));

    // Installed: nothing closes until Restart (16.8.7.1, 16.8.7.2).
    QSignalSpy restart(&updater, &Updater::restartRequested);
    updater.installAnsweredForTests(true, QString());
    QCOMPARE(updater.state(), Updater::State::Installed);
    QCOMPARE(updater.message(), QStringLiteral("Version 99.0.0 has been installed.\nRestart to use the new version."));
    QCOMPARE(restart.count(), 0);
    updater.putAside(); // Close: the update stays installed
    QCOMPARE(updater.state(), Updater::State::Installed);

    // A check by hand brings the window back with Restart.
    QSignalSpy offered(&updater, &Updater::offered);
    updater.checkNow();
    QCOMPARE(offered.count(), 1);

    // Restart goes through the one restart (application-requirements.md 11.5).
    updater.restart();
    QCOMPARE(restart.count(), 1);
}

void TestUpdateCheck::a_cancelled_install_offers_the_install_again_without_a_problem()
{
    // Cancel while it installs: its own box says so, so the update box has
    // nothing more to say (application-requirements.md 11.4 step 3).
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Deb);
    updater.answerForTests(aNewerRelease(), true);
    updater.installCancelledForTests();
    QCOMPARE(updater.state(), Updater::State::Downloaded);
    QCOMPARE(updater.message(), QStringLiteral("Version 99.0.0 was downloaded and verified."));
    QVERIFY(updater.problem().isEmpty());
}

void TestUpdateCheck::no_text_names_the_program()
{
    // The texts of 11.7 never name the program.
    Settings settings;
    Updater updater(settings);
    updater.setInstallKindForTests(InstallKind::Deb);
    updater.answerForTests(aNewerRelease(), true);
    QCOMPARE(updater.message(), QStringLiteral("Version 99.0.0 is available. You have version %1.")
                                    .arg(QStringLiteral(CHRONO_VIEWER_VERSION)));
    QVERIFY(!Updater::notInstalledText().contains(QStringLiteral("Chrono")));
    updater.installAnsweredForTests(false, QString());
    QCOMPARE(updater.problem(), QStringLiteral("The update was not installed. Choose Install to try again."));
}

QTEST_MAIN(TestUpdateCheck)

#include "test_update_check.moc"
