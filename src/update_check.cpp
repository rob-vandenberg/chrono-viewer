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

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <QTimer>
#include <QUrl>

// --- Version ------------------------------------------------------------
// update_check.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: A check says it is over, a redirection is judged first, and a reply let go says nothing
// v1.0.0: Initial release

namespace {

// **The repository, one line in the program** (16.8.4.6): the owner's own
// account on GitHub and this project's name, and nothing else is ever asked
// for. The repository does not exist on the day this is written, so until it
// does every check simply fails, which is 16.8.6 and is not a fault.
constexpr auto kTheAccount = "RobVandenberg64";
constexpr auto kTheProject = "chrono-viewer";

// What a version may hold at most (16.8.4.1).
constexpr int kAtMostParts = 4;
constexpr int kAtMostDigits = 6;

// A version with its single leading `v` or `V` dropped (16.8.4.1).
QString withoutTheV(const QString &written)
{
    if (!written.isEmpty() && (written.at(0) == QLatin1Char('v') || written.at(0) == QLatin1Char('V')))
        return written.mid(1);
    return written;
}

// The parts of a version as numbers, missing parts counting as nothing.
QList<int> thePartsOf(const QString &version)
{
    QList<int> parts;
    const QStringList written = withoutTheV(version.trimmed()).split(QLatin1Char('.'));
    for (const QString &one : written) {
        bool ok = false;
        const int number = one.toInt(&ok);
        parts.append(ok ? number : 0);
    }
    return parts;
}

} // namespace

bool aRedirectionMayBeFollowed(const QUrl &where, const QString &theHostWeAsked, int howManySoFar)
{
    if (howManySoFar > kAtMostRedirections)
        return false;
    if (theHostWeAsked.isEmpty() || where.host() != theHostWeAsked)
        return false;
    return where.scheme() == QLatin1String("https");
}

QString nameOfHowOften(HowOftenToCheck how)
{
    switch (how) {
    case HowOftenToCheck::Weekly:
        return QStringLiteral("weekly");
    case HowOftenToCheck::Monthly:
        return QStringLiteral("monthly");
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
    if (written == QLatin1String("never"))
        return HowOftenToCheck::Never;
    return fallback;
}

bool theTimeHasComeToCheck(HowOftenToCheck how, const QDateTime &lastAnswered, const QDateTime &now)
{
    if (how == HowOftenToCheck::Never)
        return false;

    int days = 1;
    switch (how) {
    case HowOftenToCheck::Weekly:
        days = 7;
        break;
    case HowOftenToCheck::Monthly:
        days = 30;
        break;
    case HowOftenToCheck::Daily:
    default:
        days = 1;
        break;
    }

    // A time that is missing, unreadable, or in the future counts as never
    // having checked (16.8.2.4), and then the time has come.
    if (!lastAnswered.isValid() || lastAnswered > now)
        return true;

    return lastAnswered.secsTo(now) >= qint64(days) * 24 * 60 * 60;
}

bool itIsAVersion(const QString &written)
{
    const QString bare = withoutTheV(written.trimmed());
    if (bare.isEmpty())
        return false;

    const QStringList parts = bare.split(QLatin1Char('.'));
    if (parts.size() > kAtMostParts)
        return false;

    for (const QString &one : parts) {
        if (one.isEmpty() || one.size() > kAtMostDigits)
            return false;
        for (const QChar letter : one) {
            // Digits and dots and nothing else: a digit of another script
            // is not one of ours either, because the number it stands for
            // would be read by us and written by nobody.
            if (letter < QLatin1Char('0') || letter > QLatin1Char('9'))
                return false;
        }
    }
    return true;
}

QString theVersionInTheAnswer(const QByteArray &answer)
{
    // The answer is a stranger's writing, read as data and nothing else
    // (14.10). **One thing is taken from it**: the tag the newest release
    // carries (16.8.4).
    QJsonParseError trouble;
    const QJsonDocument said = QJsonDocument::fromJson(answer, &trouble);
    if (trouble.error != QJsonParseError::NoError || !said.isObject())
        return QString();

    const QJsonValue tag = said.object().value(QStringLiteral("tag_name"));
    if (!tag.isString())
        return QString();

    const QString written = tag.toString().trimmed();
    if (!itIsAVersion(written))
        return QString(); // anything that is not a version means there was no answer (16.8.4.1)

    return written;
}

int compareVersions(const QString &left, const QString &right)
{
    const QList<int> ours = thePartsOf(left);
    const QList<int> theirs = thePartsOf(right);
    const int parts = qMax(ours.size(), theirs.size());
    for (int which = 0; which < parts; ++which) {
        const int one = which < ours.size() ? ours.at(which) : 0;
        const int other = which < theirs.size() ? theirs.at(which) : 0;
        if (one != other)
            return one < other ? -1 : 1;
    }
    return 0;
}

bool itIsNewerThanOurs(const QString &theirs, const QString &ours)
{
    if (!itIsAVersion(theirs))
        return false;
    return compareVersions(theirs, ours) > 0;
}

QString theRepositoryAsked()
{
    return QLatin1String(kTheAccount) + QLatin1Char('/') + QLatin1String(kTheProject);
}

QString theReleasePageFor(const QString &version)
{
    // Built by us from the fixed repository address and the tag that came
    // back, which has already been checked to be a version and nothing else
    // (16.8.4.5). It goes in whether it was written `1.2.3` or `v1.2.3`.
    if (!itIsAVersion(version))
        return QString();

    return QStringLiteral("https://github.com/%1/releases/tag/%2")
        .arg(theRepositoryAsked(), version.trimmed());
}

UpdateCheck::UpdateCheck(QObject *parent)
    : QObject(parent)
    , m_asking(new QNetworkAccessManager(this))
    , m_givingUp(new QTimer(this))
{
    // Nothing of a check is ever written to disk (16.8.3.2): no cache of
    // ours is given to it, and the system's own proxy settings are used,
    // which is what Qt does by itself.
    m_asking->setCache(nullptr);

    // **A redirection is looked at before it is followed**, and only then
    // (16.8.3.1): Qt is asked to stop at each one and wait for us, so
    // nothing of this program ever reaches another host. Each one is held
    // to the same host and the same kind of connection, and there are at
    // most two of them.
    m_asking->setRedirectPolicy(QNetworkRequest::UserVerifiedRedirectPolicy);

    m_givingUp->setObjectName(QStringLiteral("the_check_gives_up"));
    m_givingUp->setSingleShot(true);
    m_givingUp->setInterval(kTheCheckIsGivenMilliseconds);
    connect(m_givingUp, &QTimer::timeout, this, &UpdateCheck::giveUp);
}

UpdateCheck::~UpdateCheck()
{
    if (m_reply == nullptr)
        return;

    // **A check let go on the way out says nothing at all.** Aborting a
    // reply can bring its `finished` in the same call, and that would run
    // our own answering while this object — and the window that asked — are
    // already being taken apart. So the reply is cut loose from us first,
    // and then let go.
    m_reply->disconnect();
    m_reply->abort();
    m_reply->deleteLater();
    m_reply = nullptr;
}

bool UpdateCheck::oneIsInFlight() const
{
    return m_reply != nullptr;
}

void UpdateCheck::nobodyWantsTheAnswer()
{
    m_wanted = false;
}

bool UpdateCheck::askNow()
{
    if (oneIsInFlight())
        return false; // while one is in flight nothing else starts one (16.8.7)

    m_wanted = true;
    m_answer.clear();

    const QUrl where(QStringLiteral("https://api.github.com/repos/%1/releases/latest")
                         .arg(theRepositoryAsked()));

    // Only over a secure connection, with the machine's own trusted
    // certificates (16.8.3.1). A certificate that does not check out is a
    // failure and never a question put to the person, which is what Qt does
    // when nobody answers `sslErrors`.
    if (where.scheme() != QLatin1String("https"))
        return false;

    m_host = where.host();

    QNetworkRequest asking(where);

    // **The program's own name and version, and nothing else** (16.8.3.2).
    // That is what this service asks of anything that talks to it, and it
    // is the very thing being compared.
    asking.setHeader(QNetworkRequest::UserAgentHeader,
                     QStringLiteral("Chrono Viewer/%1").arg(QCoreApplication::applicationVersion()));
    asking.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    asking.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
    asking.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    asking.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    asking.setAttribute(QNetworkRequest::AuthenticationReuseAttribute, QNetworkRequest::Manual);
    asking.setMaximumRedirectsAllowed(kAtMostRedirections);
    asking.setTransferTimeout(kTheCheckIsGivenMilliseconds);

    m_reply = m_asking->get(asking);
    if (m_reply == nullptr)
        return false;

    // A proxy that wants a name and a password is a failure, and the person
    // is never asked for one (16.8.3.1): the question is simply not
    // answered, and the connection fails.
    connect(m_reply, &QNetworkReply::readyRead, this, &UpdateCheck::readWhatCameBack);

    // Each redirection is ours to allow, and nothing is followed that we
    // have not allowed (16.8.3.1). One that is not allowed is simply never
    // followed, and the connection fails with nothing having been sent
    // anywhere else.
    connect(m_reply, &QNetworkReply::redirected, this, &UpdateCheck::aRedirectionWasOffered);
    connect(m_reply, &QNetworkReply::finished, this, [this] {
        if (m_reply == nullptr)
            return;

        const bool wrong = m_reply->error() != QNetworkReply::NoError;

        // Nothing but our own host can have answered, since every
        // redirection was held to it before it was followed — and this says
        // so for itself, in case a later Qt follows one on its own
        // (16.8.3.1).
        const QUrl came = m_reply->url();
        const bool somewhereElse = came.host() != m_host || came.scheme() != QLatin1String("https");

        if (wrong || somewhereElse) {
            finish(false, QString());
            return;
        }

        readWhatCameBack();
        const QString newest = theVersionInTheAnswer(m_answer);

        // Anything that is not a version means there was no answer
        // (16.8.4.1, 16.8.6).
        finish(!newest.isEmpty(), newest);
    });

    m_givingUp->start();
    return true;
}

void UpdateCheck::aRedirectionWasOffered(const QUrl &where)
{
    if (m_reply == nullptr)
        return;

    // **Only to the same host, only over the same kind of connection, and
    // at most twice** (16.8.3.1). Anything else is a failure, and the
    // person is never asked about it.
    ++m_redirections;
    if (!aRedirectionMayBeFollowed(where, m_host, m_redirections)) {
        m_reply->abort();
        return;
    }

    emit m_reply->redirectAllowed();
}

void UpdateCheck::readWhatCameBack()
{
    if (m_reply == nullptr)
        return;

    // **At most 64 kB of the answer is read** (16.8.3.4). What is beyond it
    // is not read at all, and the connection is let go: an answer that goes
    // on for ever is not going to become a version.
    const qint64 room = kAtMostOfTheAnswer - m_answer.size();
    if (room <= 0) {
        m_reply->abort();
        return;
    }
    m_answer.append(m_reply->read(room));
}

void UpdateCheck::giveUp()
{
    if (m_reply == nullptr)
        return;

    // The connection gives up after ten seconds in all (16.8.3.4). Aborting
    // it brings `finished` with an error, which says it could not be done.
    m_reply->abort();
}

void UpdateCheck::finish(bool couldBeReached, const QString &theNewest)
{
    m_givingUp->stop();

    if (m_reply != nullptr) {
        m_reply->deleteLater();
        m_reply = nullptr;
    }

    const bool wanted = m_wanted;
    m_wanted = true;
    m_answer.clear();
    m_redirections = 0;

    // **Said whatever happens**: nothing is in flight any more, which is
    // what the About box's button waits to hear (16.8.7).
    emit itIsOver();

    // An answer that arrives after the setting was put to Never is thrown
    // away without being shown (16.8.7).
    if (!wanted)
        return;

    emit answered(couldBeReached, theNewest);
}
