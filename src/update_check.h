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

#include <QDateTime>
#include <QObject>
#include <QUrl>
#include <QString>

// --- Version ------------------------------------------------------------
// update_check.h 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A check says it is over even when its answer is thrown away, and a redirection is verified before it is followed
// v1.0.0: Initial release

class QNetworkAccessManager;
class QNetworkReply;

class QTimer;

// **Checking whether there is a newer version** (16.8). The program asks,
// compares, and tells the person: **it never downloads anything and never
// installs anything.**
//
// This is the one thing in the program that reaches the network, and the
// person can turn it off in one place (16.8.8).

// How often the program asks by itself (16.8.2). The person's choice, on
// the General page.
enum class HowOftenToCheck
{
    Daily,  // 24 hours
    Weekly, // 7 days
    Monthly, // 30 days
    Never
};

// The words these are kept under in the settings. A machine reads them, so
// they are deliberately not translatable (16.7.4).
QString nameOfHowOften(HowOftenToCheck how);
HowOftenToCheck howOftenFromName(const QString &name, HowOftenToCheck fallback = HowOftenToCheck::Daily);

// **Whether the time has come to ask** (16.8.2), counted from the moment of
// the last check that got an answer it could read. A time that is missing,
// unreadable, or **in the future** — a clock set back, a file written by
// hand — counts as never having checked (16.8.2.4). With Never, the time
// never comes.
bool theTimeHasComeToCheck(HowOftenToCheck how, const QDateTime &lastAnswered, const QDateTime &now);

// **A version is digits and dots and nothing else**, after a single leading
// `v` or `V` has been dropped: at most four parts, each at most six digits
// (16.8.4.1). Anything else is no version, and then there was no answer.
bool itIsAVersion(const QString &written);

// The version out of what the other end said, or nothing. **One thing is
// taken from the answer and everything else in it is ignored** (16.8.4):
// the released version, as the tag it was released under. The answer is a
// stranger's writing and is read as data and never as anything else
// (14.10).
QString theVersionInTheAnswer(const QByteArray &answer);

// Part by part as numbers, missing parts counting as nothing: 1.10.0 is
// newer than 1.9.0, and 1.2 is the same as 1.2.0 (16.8.4.2). Less than
// nought, nought, or more than nought, as such a thing is written
// everywhere.
int compareVersions(const QString &left, const QString &right);

// Whether theirs is newer than ours, which is the only question that is
// put (16.8.4.3).
bool itIsNewerThanOurs(const QString &theirs, const QString &ours);

// **The address of the release page, built by us** from the fixed
// repository address and a tag that has already been checked to be a
// version and nothing else (16.8.4.5). An address out of the answer is
// never used.
QString theReleasePageFor(const QString &version);

// The repository this program asks about, which is the owner's own on
// GitHub (16.8.4.6). It is one line in the program and nothing else is ever
// asked for.
QString theRepositoryAsked();

// **Whether a redirection may be followed at all** (16.8.3.1): only to the
// same host, only over a secure connection, and at most twice. It is asked
// before anything is sent anywhere, so that nothing of this program ever
// reaches another host.
bool aRedirectionMayBeFollowed(const QUrl &where, const QString &theHostWeAsked, int howManySoFar);

// At most this much of the answer is read, and the connection gives up
// after this long, in all (16.8.3.4).
constexpr qint64 kAtMostOfTheAnswer = 64 * 1024;
constexpr int kTheCheckIsGivenMilliseconds = 10000;

// How many redirections are followed at most (16.8.3.1).
constexpr int kAtMostRedirections = 2;

// How often the program looks at the clock while it runs, which is about
// once an hour (16.8.2.2).
constexpr int kLookAtTheClockEveryMilliseconds = 60 * 60 * 1000;

// Asks the one question, over a secure connection and nothing else, and
// says what came back.
//
// **What goes out is the request and the program's own name and version,
// and nothing else** (16.8.3.2): no name of the person, no name of the
// machine, no identifier of any kind, nothing kept from a previous check.
// Nothing is written to disk by the connection.
class UpdateCheck : public QObject
{
    Q_OBJECT

public:
    explicit UpdateCheck(QObject *parent = nullptr);
    ~UpdateCheck() override;

    // Asks now, whatever the setting says: the hourly look and the About
    // box's button both come here, and whether the time has come is the
    // caller's question (16.8.5.1).
    //
    // **While one check is in flight nothing else starts one** (16.8.7):
    // this does nothing at all and says so.
    bool askNow();

    bool oneIsInFlight() const;

    // Nobody wants the answer any more: the setting was put to Never while
    // a check was in flight, and an answer that arrives is thrown away
    // without being shown (16.8.7).
    void nobodyWantsTheAnswer();

signals:
    // **A check is always over once**, whether or not its answer is wanted:
    // the About box's button is dead while one is in flight (16.8.7), and a
    // check whose answer is thrown away must still give the button back.
    void itIsOver();

    // `theNewest` is empty where it could not be done — no network, the
    // other end not answering, or answering something that is not a
    // version (16.8.6). The caller decides what is said: a check the
    // program made itself says nothing at all, and the one the person
    // asked for says plainly that it could not be reached.
    void answered(bool couldBeReached, const QString &theNewest);

private:
    void aRedirectionWasOffered(const QUrl &where);
    void readWhatCameBack();
    void giveUp();
    void finish(bool couldBeReached, const QString &theNewest);

    QNetworkAccessManager *m_asking = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer *m_givingUp = nullptr;
    QByteArray m_answer;

    // How many times we have followed a redirection, which is at most twice
    // and only to the same host over the same kind of connection
    // (16.8.3.1).
    QString m_host;
    int m_redirections = 0;
    bool m_wanted = true;
};
