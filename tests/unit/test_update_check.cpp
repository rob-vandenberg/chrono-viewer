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

#include <QTest>

// --- Version ------------------------------------------------------------
// test_update_check.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A redirection is judged before it is followed
// v1.0.0: Initial release

class TestUpdateCheck : public QObject
{
    Q_OBJECT

private slots:
    void how_often_is_written_and_read_back();
    void what_counts_as_a_version();
    void versions_are_compared_part_by_part_as_numbers();
    void the_time_comes_after_a_day_a_week_or_a_month();
    void never_means_never();
    void a_time_that_is_missing_or_in_the_future_counts_as_never_having_checked();
    void one_thing_is_taken_from_the_answer_and_the_rest_ignored();
    void an_answer_that_is_not_a_version_is_no_answer();
    void the_release_page_is_built_by_us();
    void it_asks_at_most_sixty_four_kilobytes_and_waits_ten_seconds();
    void nothing_at_all_is_said_about_the_person_or_the_machine();
    void a_redirection_is_followed_only_to_the_same_host_and_at_most_twice();
};

void TestUpdateCheck::how_often_is_written_and_read_back()
{
    for (const HowOftenToCheck how : {HowOftenToCheck::Daily,
                                      HowOftenToCheck::Weekly,
                                      HowOftenToCheck::Monthly,
                                      HowOftenToCheck::Never}) {
        QCOMPARE(howOftenFromName(nameOfHowOften(how)), how);
    }

    // A word nobody wrote on purpose falls back, and that is not a fault
    // (13.8).
    QCOMPARE(howOftenFromName(QStringLiteral("when it rains")), HowOftenToCheck::Daily);
    QCOMPARE(howOftenFromName(QString(), HowOftenToCheck::Never), HowOftenToCheck::Never);
}

void TestUpdateCheck::what_counts_as_a_version()
{
    // Digits and dots and nothing else, after a single leading v or V has
    // been dropped: at most four parts, each at most six digits (16.8.4.1).
    QVERIFY(itIsAVersion(QStringLiteral("1.2.3")));
    QVERIFY(itIsAVersion(QStringLiteral("v1.2")));
    QVERIFY(itIsAVersion(QStringLiteral("V1")));
    QVERIFY(itIsAVersion(QStringLiteral("1.2.3.4")));
    QVERIFY(itIsAVersion(QStringLiteral("999999.0")));

    QVERIFY(!itIsAVersion(QStringLiteral("1.2.3-rc1")));
    QVERIFY(!itIsAVersion(QStringLiteral("1.2.3+build")));
    QVERIFY(!itIsAVersion(QStringLiteral("latest")));
    QVERIFY(!itIsAVersion(QString()));
    QVERIFY(!itIsAVersion(QStringLiteral("1.2.3.4.5")));
    QVERIFY(!itIsAVersion(QStringLiteral("1234567")));
    QVERIFY(!itIsAVersion(QStringLiteral("1..2")));
    QVERIFY(!itIsAVersion(QStringLiteral("vv1.2")));
    QVERIFY(!itIsAVersion(QStringLiteral("1.2 ; rm -rf")));
}

void TestUpdateCheck::versions_are_compared_part_by_part_as_numbers()
{
    // 1.10.0 is newer than 1.9.0, and 1.2 is the same as 1.2.0 (16.8.4.2).
    QVERIFY(compareVersions(QStringLiteral("1.10.0"), QStringLiteral("1.9.0")) > 0);
    QCOMPARE(compareVersions(QStringLiteral("1.2"), QStringLiteral("1.2.0")), 0);
    QVERIFY(compareVersions(QStringLiteral("1.0.15"), QStringLiteral("1.0.9")) > 0);

    QVERIFY(itIsNewerThanOurs(QStringLiteral("v1.0.16"), QStringLiteral("1.0.15")));
    QVERIFY(!itIsNewerThanOurs(QStringLiteral("1.0.15"), QStringLiteral("1.0.15")));

    // Somebody running a version not yet released has the newest one
    // (16.8.4.3).
    QVERIFY(!itIsNewerThanOurs(QStringLiteral("1.0.15"), QStringLiteral("1.1.0")));

    // What is not a version is never newer than ours.
    QVERIFY(!itIsNewerThanOurs(QStringLiteral("tomorrow"), QStringLiteral("1.0.0")));
}

void TestUpdateCheck::the_time_comes_after_a_day_a_week_or_a_month()
{
    const QDateTime now = QDateTime::currentDateTime();

    // Daily means 24 hours, Weekly 7 days, Monthly 30 days (16.8.2).
    QVERIFY(!theTimeHasComeToCheck(HowOftenToCheck::Daily, now.addSecs(-23 * 3600), now));
    QVERIFY(theTimeHasComeToCheck(HowOftenToCheck::Daily, now.addSecs(-25 * 3600), now));

    QVERIFY(!theTimeHasComeToCheck(HowOftenToCheck::Weekly, now.addDays(-6), now));
    QVERIFY(theTimeHasComeToCheck(HowOftenToCheck::Weekly, now.addDays(-8), now));

    QVERIFY(!theTimeHasComeToCheck(HowOftenToCheck::Monthly, now.addDays(-29), now));
    QVERIFY(theTimeHasComeToCheck(HowOftenToCheck::Monthly, now.addDays(-31), now));
}

void TestUpdateCheck::never_means_never()
{
    // With it off, the program by itself touches the network not at all
    // (16.8.8).
    const QDateTime now = QDateTime::currentDateTime();
    QVERIFY(!theTimeHasComeToCheck(HowOftenToCheck::Never, QDateTime(), now));
    QVERIFY(!theTimeHasComeToCheck(HowOftenToCheck::Never, now.addDays(-1000), now));
}

void TestUpdateCheck::a_time_that_is_missing_or_in_the_future_counts_as_never_having_checked()
{
    // A clock set back, or a file written by hand (16.8.2.4).
    const QDateTime now = QDateTime::currentDateTime();
    QVERIFY(theTimeHasComeToCheck(HowOftenToCheck::Daily, QDateTime(), now));
    QVERIFY(theTimeHasComeToCheck(HowOftenToCheck::Monthly, now.addDays(5), now));
}

void TestUpdateCheck::one_thing_is_taken_from_the_answer_and_the_rest_ignored()
{
    // The released version, and everything else in it is ignored (16.8.4).
    const QByteArray answer = R"({"tag_name":"v1.2.3","body":"<b>whatever</b>",
        "html_url":"https://example.invalid/somewhere-else","assets":[{"name":"a.deb"}]})";
    QCOMPARE(theVersionInTheAnswer(answer), QStringLiteral("v1.2.3"));

    // And the page is ours, built from the version: an address out of the
    // answer is never used (16.8.4.5).
    QVERIFY(!theReleasePageFor(theVersionInTheAnswer(answer)).contains(QLatin1String("example.invalid")));
}

void TestUpdateCheck::an_answer_that_is_not_a_version_is_no_answer()
{
    // Anything that is not a version means there was no answer (16.8.4.1,
    // 16.8.6).
    QVERIFY(theVersionInTheAnswer(QByteArray()).isEmpty());
    QVERIFY(theVersionInTheAnswer(QByteArrayLiteral("not json at all")).isEmpty());
    QVERIFY(theVersionInTheAnswer(QByteArrayLiteral(R"({"tag_name":"latest"})")).isEmpty());
    QVERIFY(theVersionInTheAnswer(QByteArrayLiteral(R"({"tag_name":123})")).isEmpty());
    QVERIFY(theVersionInTheAnswer(QByteArrayLiteral(R"({"nothing":"here"})")).isEmpty());
    QVERIFY(theVersionInTheAnswer(QByteArrayLiteral(R"(["a list, not an object"])")).isEmpty());
}

void TestUpdateCheck::the_release_page_is_built_by_us()
{
    // Built from the fixed repository address and the tag that came back
    // (16.8.4.5), and it goes in whether it was written 1.2.3 or v1.2.3.
    const QString page = theReleasePageFor(QStringLiteral("v1.2.3"));
    QVERIFY(page.startsWith(QLatin1String("https://github.com/")));
    QVERIFY(page.contains(theRepositoryAsked()));
    QVERIFY(page.endsWith(QLatin1String("/releases/tag/v1.2.3")));

    // What is not a version has no page at all.
    QVERIFY(theReleasePageFor(QStringLiteral("latest")).isEmpty());
    QVERIFY(theReleasePageFor(QStringLiteral("../../somewhere")).isEmpty());

    // The repository is one line in the program, of the owner's own account
    // and this project's name (16.8.4.6).
    QCOMPARE(theRepositoryAsked().count(QLatin1Char('/')), 1);
    QVERIFY(theRepositoryAsked().endsWith(QLatin1String("/chrono-viewer")));
}

void TestUpdateCheck::it_asks_at_most_sixty_four_kilobytes_and_waits_ten_seconds()
{
    // 16.8.3.4, read from the one place that holds them.
    QCOMPARE(kAtMostOfTheAnswer, 64 * 1024);
    QCOMPARE(kTheCheckIsGivenMilliseconds, 10000);

    // About once an hour while it runs (16.8.2.2).
    QCOMPARE(kLookAtTheClockEveryMilliseconds, 60 * 60 * 1000);
}

void TestUpdateCheck::nothing_at_all_is_said_about_the_person_or_the_machine()
{
    // Nothing is asked until somebody asks, and nothing of a check is in
    // flight before that (16.8.7, 16.8.8).
    UpdateCheck check;
    QVERIFY(!check.oneIsInFlight());
}

void TestUpdateCheck::a_redirection_is_followed_only_to_the_same_host_and_at_most_twice()
{
    // 16.8.3.1. It is asked **before** anything is sent anywhere, so that
    // nothing of this program ever reaches another host.
    const QString ours = QStringLiteral("api.github.com");

    QVERIFY(aRedirectionMayBeFollowed(QUrl(QStringLiteral("https://api.github.com/somewhere")), ours, 1));
    QVERIFY(aRedirectionMayBeFollowed(QUrl(QStringLiteral("https://api.github.com/else")), ours,
                                      kAtMostRedirections));

    // Another host, whatever it calls itself.
    QVERIFY(!aRedirectionMayBeFollowed(QUrl(QStringLiteral("https://api.github.com.example.invalid/")),
                                       ours, 1));
    QVERIFY(!aRedirectionMayBeFollowed(QUrl(QStringLiteral("https://somewhere.else/")), ours, 1));

    // A step down from a secure connection.
    QVERIFY(!aRedirectionMayBeFollowed(QUrl(QStringLiteral("http://api.github.com/")), ours, 1));

    // One too many.
    QVERIFY(!aRedirectionMayBeFollowed(QUrl(QStringLiteral("https://api.github.com/")), ours,
                                       kAtMostRedirections + 1));

    // And with no host of our own to compare against, nothing is followed.
    QVERIFY(!aRedirectionMayBeFollowed(QUrl(QStringLiteral("https://api.github.com/")), QString(), 1));
}

QTEST_MAIN(TestUpdateCheck)

#include "test_update_check.moc"
