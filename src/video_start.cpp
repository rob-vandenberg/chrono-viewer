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

#include "video_start.h"

#include "video_player.h"
#include "player_line.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStringList>
#include <QThread>
#include <QTimer>

#ifdef Q_OS_WIN
#include <QDir>
#else
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusUnixFileDescriptor>
#include <QFile>
#include <QVariantMap>
#endif

// --- Version ------------------------------------------------------------
// video_start.cpp 1.0.11

// --- Version history ----------------------------------------------------
// v1.0.11: Backslashes for the player on Windows, network paths opened, three seconds to find it
// v1.0.10: A video not where the sheet says is looked for beside the sheet, network paths included
// v1.0.9: The associated player is given its own button's line
// v1.0.8: The associated player is given the person's own line where they wrote one
// v1.0.7: The desktop's own Open with dialog, and no closing of the videos already playing
// v1.0.6: Renamed from the film start
// v1.0.5: The thread is suspect only where the looking really did not come back
// v1.0.4: The second runs while the looking runs, and not a moment longer
// v1.0.3: The second of the looking belongs to one request and no other
// v1.0.2: Only a video player is ever closed, and the second begins when the looking does
// v1.0.1: The player is whatever the settings name, with the line of words the person wrote
// v1.0.0: Initial release

namespace {

// A video is given at most this long to come good before the looking is
// given up on (12.10.2).
constexpr int kTheLookingIsGivenMilliseconds = 3000;

// The desktop is given this long to take the asking for its Open with
// dialog. It answers as soon as it has the question — the person's own
// choosing happens afterwards, in its window — so this is never a wait on
// anybody (12.8.2).
constexpr int kTheDesktopIsGivenMilliseconds = 5000;

// How long the one thread is given to stop when the program closes. A
// thread stuck on a drive that is not answering is let go instead of the
// program being held open.
constexpr int kTheThreadIsGivenMillisecondsToStop = 500;

} // namespace

// **The desktop's own Open with dialog**, for a kind of video this machine
// says nothing about (12.8.2). The person chooses a program there and has
// that kind associated from then on, and the desktop opens this one video
// itself — so this one starts at its beginning, and every later one comes
// back to us and starts at the moment that was asked for.
//
// Nothing goes through a shell either way: the video is one whole word
// given to the program itself on Windows, and a file this program already
// holds open on Linux (3.5.1.1).
bool askTheDesktopToChoose(const QString &video)
{
#ifdef Q_OS_WIN
    // Explorer's own dialog, which is what a person on Windows knows.
    return QProcess::startDetached(QStringLiteral("rundll32"),
                                   {QStringLiteral("shell32.dll,OpenAs_RunDLL"),
                                    QDir::toNativeSeparators(video)});
#else
    // The desktop's own chooser, asked for through the portal every modern
    // Linux desktop answers; on KDE it is the chooser the file manager
    // shows. `OpenFile` is what the portal asks for a file of this machine,
    // and `ask` is what makes it the chooser rather than simply opening the
    // video.
    QFile holding(video);
    if (!holding.open(QIODevice::ReadOnly))
        return false;

    QDBusMessage asking =
        QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.portal.Desktop"),
                                       QStringLiteral("/org/freedesktop/portal/desktop"),
                                       QStringLiteral("org.freedesktop.portal.OpenURI"),
                                       QStringLiteral("OpenFile"));
    asking << QString() // no window of ours is named as the parent
           << QVariant::fromValue(QDBusUnixFileDescriptor(holding.handle()))
           << QVariantMap{{QStringLiteral("ask"), true}};

    const QDBusMessage answer =
        QDBusConnection::sessionBus().call(asking, QDBus::Block, kTheDesktopIsGivenMilliseconds);

    // A desktop without the portal, or one that refuses, is no fault of the
    // person's: the caller then says what it used to say (12.8.2).
    return answer.type() != QDBusMessage::ErrorMessage;
#endif
}

bool thePathIsOneWeWillUse(const QString &video)
{
    if (video.isEmpty())
        return false;

    // A character that does not belong in a path at all, and above all a
    // zero byte: the checks would be made on the whole path and the player
    // given only the part before it, so a different video would start than
    // the one we looked at (12.10.5.3).
    for (const QChar &ch : video) {
        if (ch.unicode() < u' ')
            return false;
    }

    // **A network path is opened like any other** (12.10.5.1, the owner's
    // word of 18 November 2026): a sheet of videos on the person's own
    // server names them by that server, and the sheet itself came from
    // there. **A web address is refused**: a sheet never makes a player
    // stream something from the internet.
    if (video.contains(QLatin1String("://")))
        return false;

    // A player reads a word beginning with a dash as an instruction to
    // itself, and no sheet is going to instruct a player on this machine
    // (12.10.5.2).
    if (video.startsWith(u'-'))
        return false;

    // A plain path: a slash on Linux, a drive letter or a network path on
    // Windows. Both
    // shapes are accepted whichever machine we are on, because a sheet
    // carries the path of the machine that made it — and then the looking
    // of 12.10.2 is what finds out that the video is not here (12.10.5.1.1).
    const bool fromASlash = video.startsWith(u'/') || video.startsWith(u'\\');
    const bool fromADriveLetter = video.size() >= 3 && video.at(0).isLetter() && video.at(1) == u':'
                                  && (video.at(2) == u'\\' || video.at(2) == u'/');
    if (!fromASlash && !fromADriveLetter)
        return false;

    // And it must name a video, by the list of endings that came across with
    // the player (12.10.1). A sheet cannot make this program open a
    // document, a script or a program.
    return isVideo(video);
}

QString inTheFormThePlayerTakes(const QString &path, bool onWindows)
{
    if (!onWindows)
        return path;
    QString windows = path;
    windows.replace(u'/', u'\\');
    return windows;
}

QString theVideoBesideTheSheet(const QString &video, const QString &sheet)
{
    if (sheet.isEmpty())
        return QString();

    // The name after the last separator of either kind: a sheet made on
    // Windows names its video with backslashes, one made here with slashes.
    const qsizetype lastSeparator = qMax(video.lastIndexOf(u'/'), video.lastIndexOf(u'\\'));
    const QString name = video.mid(lastSeparator + 1);
    if (name.isEmpty() || name.startsWith(u'-') || !isVideo(name))
        return QString();
    for (const QChar &ch : name) {
        if (ch.unicode() < u' ')
            return QString();
    }
    return QDir(QFileInfo(sheet).absolutePath()).filePath(name);
}

// --- The worker ---------------------------------------------------------

VideoStartWorker::VideoStartWorker(std::shared_ptr<std::atomic<quint64>> wanted)
    : m_wanted(std::move(wanted))
{
}

void VideoStartWorker::start(const QString &asTheSheetSaysIt,
                            const QString &besideTheSheet,
                            double seconds,
                            quint64 request,
                            const PlayerWanted &wanted)
{
    // **The looking begins now**, which is when its three seconds begin
    // (12.10.2): until this moment the request was waiting its turn behind
    // another video, and no clock of its own was running.
    emit theLookingHasBegun(request);

    // The order is: the checks on the path, then the video is looked for, and
    // only then anything about a player (12.10.1.1).
    //
    // **Where the sheet says first, and then beside the sheet** (12.8.1): a
    // video whose path is wrong — written on another machine, or over a
    // network path that reads differently here — is most likely right next
    // to its sheet. Only when it is in neither place is it not found, and
    // the person is told the path the sheet gave.
    const auto isThere = [](const QString &path) {
        if (path.isEmpty())
            return false;
        const QFileInfo about(path);
        return about.exists() && about.isFile();
    };
    QString video;
    if (isThere(asTheSheetSaysIt))
        video = asTheSheetSaysIt;
    else if (isThere(besideTheSheet))
        video = besideTheSheet;
    else {
        emit done(request, int(VideoStartResult::NotOnThisMachine), asTheSheetSaysIt, QString());
        return;
    }

    // **In the form the player takes it** (12.8.1): on Windows a player
    // such as VLC opens `O:\films\a.mpg` and not `O:/films/a.mpg`, which
    // is how a path put together here comes out.
#ifdef Q_OS_WIN
    video = inTheFormThePlayerTakes(video, true);
#else
    video = inTheFormThePlayerTakes(video, false);
#endif

    // **The video is there, so the looking is over** and the second it was
    // given is over with it (12.10.2). What follows — working out which VLC
    // is on this machine and starting it — is not looking and is not given
    // up on.
    //
    // **This is the one step where it is settled** whether a video starts or
    // the person is told it was not found, and it is one atomic step so
    // that it can never be both: the second claims the same request the
    // same way. Whichever of the two claims it decides, and the loser does
    // nothing. The answer is still sent either way, so that the one thread
    // is known to be free again.
    quint64 claiming = request;
    if (!m_wanted->compare_exchange_strong(claiming, 0)) {
        emit done(request, int(VideoStartResult::NotOnThisMachine), video, QString());
        return;
    }

    // **And the looking is over, so its three seconds stop here.** What
    // follows may take seconds of its own — asking the desktop which program
    // opens this kind of video, asking it for its own Open with dialog,
    // starting the program — and none of it is looking (12.10.2). A second
    // still running through it would tell a person who double-clicked again
    // meanwhile that their video was not found, while this one was already
    // on its way.
    emit theLookingIsOver(request);

    // **The player is whatever the settings name** (12.7.1). The associated
    // one is worked out here, on this thread, because it asks the desktop
    // and that may wait (OR-5).
    VideoPlayer player;
    QString line;
    if (wanted.theAssociatedOne) {
        bool theMachineNamedOne = false;
        player = VideoPlayers::ownOfThisMachine(video, &theMachineNamedOne);
        if (player.isEmpty()) {
            // **This machine says nothing at all about that kind of video**,
            // so the desktop is asked for its own Open with dialog (12.8.2):
            // the person chooses a program there and has the kind associated
            // from then on, instead of being told no and left to find the
            // settings themselves.
            if (!theMachineNamedOne && askTheDesktopToChoose(video)) {
                emit done(request,
                          int(VideoStartResult::TheDesktopWasAskedToChoose),
                          video,
                          QString());
                return;
            }

            // **The two are different things to tell a person** (12.8.2): a
            // machine that says nothing at all about that kind of video and
            // no desktop dialog to be had either, and one that names a
            // program this one will not run — a shell, or a command that
            // needs settings put around it (12.7.2.3). Either way **nothing
            // is started and the video is never handed to the system.**
            emit done(request,
                      int(theMachineNamedOne ? VideoStartResult::TheMachinesPlayerCannotBeUsed
                                             : VideoStartResult::NoAssociatedPlayer),
                      video,
                      QString());
            return;
        }

        // **The associated player's own line** (12.7.3.6): every radio
        // button has one, this one included. Where the person wrote none,
        // the program this machine came to is given the line we know for it
        // (12.7.3.3), and a line they emptied on purpose is kept empty,
        // which starts the player with the video alone (13.5.3.4).
        line = wanted.itHasALineOfItsOwn ? wanted.line : theLineWeKnowFor(player);
    } else {
        player = VideoPlayers::byProgram(wanted.program);
        if (player.isEmpty()) {
            // The player the settings name is not there any more (12.8.2).
            emit done(request, int(VideoStartResult::NoPlayer), video, QString());
            return;
        }

        // What the person wrote for this player, and where they never wrote
        // anything, the line we know for it. **A line they emptied on
        // purpose is kept empty**, which starts the player with the video
        // alone (12.7.3.3, 13.5.3.4).
        line = wanted.itHasALineOfItsOwn ? wanted.line : theLineWeKnowFor(player);
    }

    // **We split the line into words ourselves, never a shell** (12.7.3.4),
    // and a line that cannot be used starts nothing at all (12.8.6).
    const TheWordsOfTheLine made = theWordsOfTheLine(line, video, seconds);
    if (!made.canBeUsed()) {
        emit done(request,
                  int(made.why == WhyTheLineCannotBeUsed::AQuoteIsNotClosed
                          ? VideoStartResult::TheQuoteInTheLineIsNotClosed
                          : VideoStartResult::TheLineIsTooLong),
                  video,
                  QString());
        return;
    }

    // The video is a word of its own, given to the program itself and never
    // written into a line that something else takes apart (12.10.3,
    // 3.5.1.1). The words the machine itself puts between the program and
    // the video are kept, before the line's own words (12.7.3.6).
    QStringList words = player.before;
    words.append(made.words);

    // The player is started and this program does not wait for it: a video
    // runs for an hour and the viewer goes on being a viewer. It is asked
    // through an object of its own so that the system's own words are there
    // to say when it refuses (12.8.3).
    QProcess runner;
    runner.setProgram(player.program);
    runner.setArguments(words);
    const bool started = runner.startDetached(nullptr);

    emit done(request,
              int(started ? VideoStartResult::Started : VideoStartResult::WouldNotStart),
              video,
              started ? QString() : runner.errorString());
}

// --- The one the window talks to ----------------------------------------

int VideoStart::howLongTheLookingIsGiven()
{
    return kTheLookingIsGivenMilliseconds;
}

quint64 VideoStart::whichRequestTheSecondIsFor() const
{
    return m_theSecondIsFor;
}

VideoStart::VideoStart(QObject *parent)
    : QObject(parent)
{
    m_thread = new QThread;
    m_worker = new VideoStartWorker(m_wanted);
    m_worker->moveToThread(m_thread);

    connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &VideoStart::askTheWorker, m_worker, &VideoStartWorker::start);
    connect(m_worker, &VideoStartWorker::done, this, &VideoStart::onWorkerDone);
    connect(m_worker, &VideoStartWorker::theLookingHasBegun, this, &VideoStart::onTheLookingBegan);
    connect(m_worker, &VideoStartWorker::theLookingIsOver, this, &VideoStart::onTheLookingEnded);

    m_givingUp = new QTimer(this);
    m_givingUp->setObjectName(QStringLiteral("givingUpOnTheVideo"));
    m_givingUp->setSingleShot(true);
    m_givingUp->setInterval(kTheLookingIsGivenMilliseconds);
    connect(m_givingUp, &QTimer::timeout, this, [this] {
        // The second has run out. The video is not on this machine as far as
        // this program is concerned, and the worker is told that nobody
        // wants its answer any more (12.10.2).
        //
        // **This clock belongs to the look that is out there**, and it has
        // not come back within its second. So the thread is suspect: the
        // drive is not answering, and it may never answer.
        //
        // **Whoever is waiting now is the one who is told.** That is the
        // video the person is standing in front of — the one they
        // double-clicked, or a later one queued behind a look that is
        // stuck — and telling them is the whole of 12.10.2. A look that
        // came back and was simply overtaken took its clock with it, so
        // nothing here ever goes off against a video that is being looked
        // for properly.
        if (m_theSecondIsFor == 0)
            return;
        m_theSecondIsFor = 0;

        const quint64 given = m_waitingFor;
        if (given == 0) {
            // Nobody is waiting, so there is nobody to tell — but this look
            // has not come back within its second, and the thread is
            // suspect from here: the drive may never answer, and the next
            // double-click is answered at once rather than queued behind a
            // thread that is gone (12.10.2).
            m_theThreadIsSuspect = true;
            return;
        }

        // **The same one atomic step the worker makes.** If the worker has
        // already claimed this request, the video is on its way and this
        // second has lost: it says nothing at all, because the person is
        // about to see their video.
        //
        // **And the thread is not suspect then**, which is why the flag is
        // set after this step and not before it: the look did come back
        // within its second, and what the worker is doing now — starting a
        // player — is not looking. Marked suspect here, the next
        // double-click would be told its video was not on this machine while
        // the one before it was starting.
        quint64 claiming = given;
        if (!m_wanted->compare_exchange_strong(claiming, 0))
            return;

        m_theThreadIsSuspect = true;
        m_waitingFor = 0;
        emit done(given, int(VideoStartResult::NotOnThisMachine), m_lookingFor, QString());
    });

    m_thread->start();
}

VideoStart::~VideoStart()
{
    *m_wanted = 0;
    m_thread->quit();

    // **A program must always close.** The worker may be inside a call
    // about a file on a drive that is not answering, and no flag of ours
    // can interrupt an operating system that is not coming back: waiting
    // for it would hold the window open for ever, with nothing on the
    // screen to explain why. So it is given a moment, and a thread that
    // does not come back in that moment is let go, worker and all. It
    // touches nothing of ours and the program is on its way out.
    if (!m_thread->wait(kTheThreadIsGivenMillisecondsToStop)) {
        m_thread->disconnect();
        m_worker->disconnect();
        m_thread = nullptr;
        m_worker = nullptr;
        return;
    }

    delete m_thread;
    m_thread = nullptr;
    m_worker = nullptr;
}

void VideoStart::nobodyWantsItAnyMore()
{
    // The worker reads this before it starts anything, so clearing it is
    // what stops a video starting under a picture the person has left
    // (12.3.1.2). Nothing is said: the double-click is simply over.
    *m_wanted = 0;
    m_waitingFor = 0;

    // **The second is not stopped here.** It belongs to the worker's look,
    // not to the person's wish: a look that never comes back is the one
    // thing that discovers a drive which has stopped answering, and
    // stopping the clock because the person moved on would leave the next
    // double-click queued behind a thread that is gone, with no answer at
    // all (12.10.2).
}

void VideoStart::start(const QString &video,
                      const QString &besideTheSheet,
                      double seconds,
                      quint64 request,
                      const PlayerWanted &wanted)
{
    // The checks on the path are made before anything else happens, and
    // they touch no disk (12.10.1.1). A path refused is never looked at; the
    // place beside the sheet still is (12.8.1).
    const QString asTheSheetSaysIt = thePathIsOneWeWillUse(video) ? video : QString();
    if (asTheSheetSaysIt.isEmpty() && besideTheSheet.isEmpty()) {
        answer(request, VideoStartResult::NotOnThisMachine, video);
        return;
    }

    // One look at a time. The only way the thread is still held is a look
    // that was given up on, which means a drive that is not answering, so
    // the answer is the same one and it is given at once rather than
    // queued behind a thread that may never come back (12.10.2).
    if (m_theThreadIsSuspect) {
        answer(request, VideoStartResult::NotOnThisMachine, video);
        return;
    }

    *m_wanted = request;
    m_waitingFor = request;
    m_lookingFor = video;

    // **A look that is still out there keeps its clock.** That clock is the
    // only thing that ever discovers a drive which has stopped answering:
    // when it runs out, the thread is suspect and whoever is waiting is
    // told the video was not found (12.10.2). Stopping it here would leave a
    // person who double-clicked twice on a dead drive with no answer at all
    // and nothing on the screen — the one thing 12.10.2 exists to prevent.
    //
    // It cannot go off against a video that is being looked for properly,
    // because a look that comes back takes its own clock with it.

    // **The second is the looking's, and the looking has not begun yet.**
    // The one thread does one video at a time, so a request asked while the
    // worker is still on the one before it waits its turn — and a clock
    // started here would run out while it waited and tell the person their
    // video was not found when nobody had looked for it yet (12.10.2). The
    // worker says when it has the request in its hands, and the second
    // starts then.
    emit askTheWorker(asTheSheetSaysIt, besideTheSheet, seconds, request, wanted);
}

void VideoStart::onTheLookingEnded(quint64 request)
{
    // **The looking is over, so its second is over.** Whatever the worker
    // does from here is not given up on, however long it takes (12.10.2).
    if (m_theSecondIsFor != request)
        return;
    m_theSecondIsFor = 0;
    m_givingUp->stop();
}

void VideoStart::onTheLookingBegan(quint64 request)
{
    // **The second belongs to the look, not to the person's wish.** Every
    // look the worker begins is counted, even one whose answer nobody wants
    // any more: it is on the same drive, and if that drive has stopped
    // answering, this clock is the only thing that will ever say so. A look
    // left uncounted would hold the thread with nothing watching it, and
    // the next double-click would be queued behind it and never answered —
    // the one thing 12.10.2 exists to prevent.
    m_theSecondIsFor = request;
    m_givingUp->start();
    emit theLookingHasBegunFor(request);
}

void VideoStart::onWorkerDone(quint64 request,
                             int result,
                             const QString &video,
                             const QString &reason)
{
    // The thread came back, so it is not suspect any more whatever it
    // answered.
    m_theThreadIsSuspect = false;

    // **A look that came back takes its clock with it**, even where its
    // answer belongs to nobody any more: the drive answered, so there is
    // nothing left to give up on, and the video the person is waiting for
    // now gets a clock of its own when its own looking begins.
    if (m_theSecondIsFor == request) {
        m_theSecondIsFor = 0;
        m_givingUp->stop();
    }

    // The second ran out before this arrived, or the person moved on, so
    // this answer belongs to nobody. **What is wanted is not cleared
    // here**: another double-click may be waiting its turn behind this one,
    // and clearing it would stop that video from ever starting.
    if (m_waitingFor != request)
        return;

    m_waitingFor = 0;
    m_theSecondIsFor = 0;
    *m_wanted = 0;
    m_givingUp->stop();
    emit done(request, result, video, reason);
}

void VideoStart::answer(quint64 request, VideoStartResult result, const QString &video)
{
    emit done(request, int(result), video, QString());
}
