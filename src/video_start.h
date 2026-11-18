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

#include "player_line.h"

#include <QObject>
#include <QString>
#include <QThread>

#include <atomic>
#include <memory>

// --- Version ------------------------------------------------------------
// video_start.h 1.0.8

// --- Version history ----------------------------------------------------
// v1.0.8: Backslashes for the player on Windows, network paths opened, three seconds to find it
// v1.0.7: A video not where the sheet says is looked for beside the sheet
// v1.0.6: The desktop's own Open with dialog, and no closing of the videos already playing
// v1.0.5: Renamed from the film start
// v1.0.4: The second runs while the looking runs, and not a moment longer
// v1.0.3: The second of the looking belongs to one request and no other
// v1.0.2: The second of the looking begins when the looking does
// v1.0.1: The player is whatever the settings name, with the line of words the person wrote
// v1.0.0: Initial release

/**
 * Why a video was not started, so that the window can say the right thing (12.8).
 * `Started` is the only answer that means a player is running.
 */
enum class VideoStartResult
{
    Started,
    // The path is not one we will use (12.10.1, 12.10.5), or the video is not there, is not a plain file, or
    // the looking was given up on. All of those are said with the one message of 12.8.1, so they are one
    // answer here; which of them it was is a question for `thePathIsOneWeWillUse` and its tests.
    NotOnThisMachine,

    // The player the settings name is not there any more (12.8.2).
    NoPlayer,

    // The associated player is chosen and this machine says nothing at all about that kind of video
    // (12.8.2), and the desktop's own Open with dialog could not be opened either.
    NoAssociatedPlayer,

    // This machine says nothing about that kind of video, so **the desktop's own Open with dialog was
    // opened** and the person chooses a program there (12.8.2). The desktop opens the video itself this
    // once, from its beginning; from then on the kind is associated and every later video goes through us,
    // at the moment asked for.
    TheDesktopWasAskedToChoose,

    // The associated player is chosen and this machine names a program this one will not run: a shell, or
    // a command that needs settings put around it (12.7.2.3, 12.8.2). **Nothing is started and the video is
    // never handed to the system.**
    TheMachinesPlayerCannotBeUsed,

    WouldNotStart, // it is there and it refused to run (12.8.3)

    // The line of words cannot be used, and nothing is started (12.7.3.4.6, 12.8.6).
    TheQuoteInTheLineIsNotClosed,
    TheLineIsTooLong
};

/**
 * **Ask the desktop for its own Open with dialog** for this video (12.8.2.1): Explorer's dialog on Windows, the
 * desktop's own chooser on Linux. It says whether the asking was taken, never what the person then chose — the
 * choosing happens in the desktop's window, long after this returns. A video that cannot even be opened for
 * reading is answered `false` and nothing is asked of anybody.
 */
bool askTheDesktopToChoose(const QString &video);

/**
 * Whether the path that came out of a block is one this program will hand to a player. The path is a
 * stranger's writing (12.10), so these are made by our own code before the carried-over player is asked
 * anything at all (12.10.1.1, 12.10.5).
 *
 * It is judged on the path exactly as the sheet wrote it, before anything tidies it up: it must name a video
 * by the endings this program knows (12.10.1); a network path is opened like any other, but a web address is
 * refused (12.10.5.1); one beginning with a dash is refused, because a player would read it as an
 * instruction to itself (12.10.5.2); and one holding a character that does not belong in a path is refused —
 * above all a zero byte, which would have us check one file and start another (12.10.5.3).
 *
 * It touches no disk, so the window may ask it (OR-5).
 */
bool thePathIsOneWeWillUse(const QString &video);

/**
 * **Where the video is looked for when it is not where the sheet says** (12.8.1): a file of the same name in the
 * folder of the sheet itself, by the owner's word of 18 November 2026. The name is taken from the path the sheet
 * wrote, whether it was written the Windows way or the Linux way, and a path that is refused by
 * `thePathIsOneWeWillUse` — a web address — is no exception: the folder looked in is the
 * sheet's own, which the person opened, and nothing is reached out to. The name itself must still name a video
 * and hold nothing that does not belong in a path. Nothing where it does not.
 *
 * It touches no disk, so the window may ask it (OR-5).
 */
QString theVideoBesideTheSheet(const QString &video, const QString &sheet);

/**
 * **The path in the form the player takes it**: on Windows with backslashes, `O:\films\a.mpg`, because a player
 * such as VLC does not open `O:/films/a.mpg`; elsewhere as it is. It touches no disk.
 */
QString inTheFormThePlayerTakes(const QString &path, bool onWindows);

/**
 * Looks for the video and starts it, away from the thread that draws the window (OR-5, 15.6).
 *
 * **The player is whatever Settings > Videos names** (12.7.1), and this program starts it itself: the video is
 * never handed to the system to open. Which players this machine has, and which program it opens a kind of
 * video with, is the carried-over player's work; the line of words that player is given is the person's
 * (12.7.3).
 *
 * **The looking is given three seconds** (12.10.2). The time is counted here, not on the worker, because a
 * path on a machine that is not answering can hold the worker itself for a long time: when it runs out the
 * answer is "the video is not on this machine" (12.8.1) and the worker is told that nobody wants its answer
 * any more, so a look that comes good a minute later starts no video. The thread is kept for this alone and
 * does one look at a time, so a thread lost to a dead drive is never a thread the pictures needed; while it
 * is still held by such a look, a new double-click is answered the same way at once.
 */
class VideoStart : public QObject
{
    Q_OBJECT

public:
    explicit VideoStart(QObject *parent = nullptr);
    ~VideoStart() override;

    /**
     * Start this video at this moment. The answer comes back in `done` with the request it belongs to, so
     * that an answer the person has moved past can be thrown away (12.3.1.2).
     *
     * `wanted` is which player the settings name and the line of words it is given (13.5).
     */
    void start(const QString &video,
               const QString &besideTheSheet,
               double seconds,
               quint64 request,
               const PlayerWanted &wanted);

    /** How long the looking is given, in milliseconds (12.10.2). */
    static int howLongTheLookingIsGiven();

    /**
     * Which request the three seconds are counting for, or nought where no looking has begun. The looking of a
     * video waiting its turn has not begun, so no second of its own is running (12.10.2).
     */
    quint64 whichRequestTheSecondIsFor() const;

    /**
     * Nobody wants the video that was asked for any more: the person has moved to another picture, or into
     * or out of full screen, while it was being looked for (12.3.1.2). No video starts and nothing is said.
     */
    void nobodyWantsItAnyMore();

signals:
    // `reason` is the system's own words for why the player would not start, or nothing where it does not
    // say. It is said after the program's own sentence (12.8.3, 14.4).
    void done(quint64 request, int result, const QString &video, const QString &reason);

    /** The looking for this video has begun, and its three seconds with it (12.10.2). */
    void theLookingHasBegunFor(quint64 request);

    void askTheWorker(const QString &video,
                      const QString &besideTheSheet,
                      double seconds,
                      quint64 request,
                      const PlayerWanted &wanted);

private:
    void answer(quint64 request, VideoStartResult result, const QString &video);
    void onTheLookingBegan(quint64 request);
    void onTheLookingEnded(quint64 request);
    void onWorkerDone(quint64 request, int result, const QString &video, const QString &reason);

    // **The thread is held by a pointer and not as a member**, because a worker stuck in a call about a
    // file on a drive that is not answering cannot be interrupted: waiting for it at closing time would
    // mean a program that never closes. Such a thread is let go instead (see the destructor).
    QThread *m_thread = nullptr;
    class VideoStartWorker *m_worker = nullptr;

    // **The request the worker may still act on, and the one thing the two threads share.** Nought means
    // nobody wants anything. The worker claims it with one atomic step before it starts a player, and the
    // three seconds claims it the same way before it says the video was not found: whichever claims it decides,
    // so exactly one of the two ever happens and a video can never start after the person was told it was
    // not there.
    //
    // It is held where **both** can own it, because a worker stuck on a drive that is not answering outlives
    // this object (see the destructor) and would otherwise read memory that is gone.
    std::shared_ptr<std::atomic<quint64>> m_wanted = std::make_shared<std::atomic<quint64>>(0);

    // The request whose second has not run out yet, so that an answer and a give-up cannot both be said,
    // and the video it is looking for, so that a give-up can name the path the sheet gave (12.8.1).
    quint64 m_waitingFor = 0;
    QString m_lookingFor;

    // **Which request the three seconds are counting for**, which is the request whose looking has really
    // begun. A video still waiting its turn behind another has no second running, and a second left over
    // from the video before it is never read as being about this one (12.10.2).
    // **Which request the three seconds are counting for**: the request the worker is **looking** for at this
    // moment, and nothing else (12.10.2). It is set when the worker says the looking has begun and cleared
    // the moment the looking is over — the video found, or an answer given — so that:
    //
    // 1. a video waiting its turn behind another has no second running, and is never given up on before
    //    anybody has looked for it;
    // 2. a video that has been found and is on its way to a player has none either, however long the player
    //    takes to start;
    // 3. a look that never comes back keeps its second running, which is the one thing that discovers a
    //    drive that has stopped answering — and whoever is waiting then is told.
    quint64 m_theSecondIsFor = 0;

    // **Whether the one thread is suspect**, which only a give-up makes it: a look given up on is a drive
    // that is not answering, and that thread may never come back at all. While it is, the next double-click
    // is answered "not on this machine" at once rather than queued behind a thread that is gone.
    //
    // A look the person simply moved away from does **not** make it suspect: the worker is coming back in
    // its own time, and the next double-click waits its turn behind it as any other work would.
    bool m_theThreadIsSuspect = false;

    class QTimer *m_givingUp = nullptr;
};

/**
 * Does the looking and the starting, on the one thread kept for it (OR-5).
 */
class VideoStartWorker : public QObject
{
    Q_OBJECT

public:
    explicit VideoStartWorker(std::shared_ptr<std::atomic<quint64>> wanted);

public slots:
    // `video` is the path the sheet gave, or nothing where it is refused;
    // `besideTheSheet` is where it is looked for when it is not there.
    void start(const QString &video,
               const QString &besideTheSheet,
               double seconds,
               quint64 request,
               const PlayerWanted &wanted);

signals:
    void done(quint64 request, int result, const QString &video, const QString &reason);

    /**
     * The request is in the worker's hands and the looking has begun, which is when the three seconds of
     * 12.10.2 begins. Until then it was waiting its turn behind another video, and a second that had been
     * running meanwhile would have told the person their video was not found before anybody looked.
     */
    void theLookingHasBegun(quint64 request);

    /**
     * **The looking is over**: the video was found, and what follows is not looking — working out which
     * program this machine opens it with, starting the program. None of
     * that is given up on (12.10.2), and the three seconds must not be running during it, or a second
     * double-click made meanwhile would be told its video was not found while this one was on its way.
     */
    void theLookingIsOver(quint64 request);

private:
    std::shared_ptr<std::atomic<quint64>> m_wanted;
};
