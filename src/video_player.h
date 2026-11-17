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

#include <QString>
#include <QStringList>
#include <QVector>

// --- Version ------------------------------------------------------------
// video_player.h 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: Nothing acts on whether a program is a video player itself any more
// v1.0.3: Renamed from the film player
// v1.0.2: It also says whether the machine named a program at all, which 12.8.2 must tell apart
// v1.0.1: Whether a program is a shell is asked here, where the list of them lives
// v1.0.0: Carried over from the owner's own code (12.5), renamed and relicensed

/** A video player this machine has, and how it is told at which moment to start. */
class VideoPlayer
{
public:
    QString name; // what the person sees, for example "VLC media player"
    QString program; // the whole path of the program on this machine
    QStringList before; // what the machine puts between the program and the video, as a wrapper does
    QString moment; // how the moment is given to it, with %1 standing for the moment itself

    /** The shape a player wants the moment in. */
    enum Shape {
        Seconds, // 62.250
        Milliseconds, // 62250
        Clock // 00:01:02, in whole seconds
    };

    Shape shape = Seconds;

    /** Some players read the video first and their own words after it; PotPlayer is one. */
    bool momentAfterVideo = false;

    bool isEmpty() const
    {
        return program.isEmpty();
    }
};

/**
 * Starts a video at a given moment, with the player the person chose.
 *
 * Nothing here ever asks a question the person has already answered in the settings (13.5).
 */
class VideoPlayers
{
public:
    /** Every player of the ones we know how to drive that is on this machine, in the order we prefer them. */
    static QVector<VideoPlayer> onThisMachine();

    /** The player of that whole path, with the way of telling it a moment, or an empty one. */
    static VideoPlayer byProgram(const QString &program);

    /**
     * The player this machine itself opens that video with, worked out by us and not handed to the system,
     * so we know which program it is and can tell it the moment it understands (12.7.2). An empty one when
     * the machine does not say which program it uses.
     */
    static VideoPlayer ownOfThisMachine(const QString &video);

    /**
     * The same, and it also says whether the machine **named** a program at all. The two cases are
     * different things to tell a person (12.8.2): a machine that says nothing about that kind of video, and
     * one that names something this program will not run — a shell, or a command that needs settings put
     * around it (12.7.2.3).
     */
    static VideoPlayer ownOfThisMachine(const QString &video, bool *theMachineNamedOne);

    /**
     * What a desktop entry's Exec line, or the registry's open command, really runs: the program and the
     * words the machine puts after it, without the quotes and without the %-words of the desktop standard.
     */
    static QStringList wordsOfCommand(const QString &command);

    /**
     * Everything that is given to the player after its own name: the words the machine puts there, the
     * moment where the player can still read it, and the video where the machine's own command wants it.
     */
    static QStringList wordsForVideo(const VideoPlayer &player, const QString &video, double seconds);

    /** The moment written the way that shape wants it. A moment that is no number is the start. */
    static QString momentInShape(double seconds, VideoPlayer::Shape shape);

    /**
     * The player a machine's own command stands for, or an empty one when that command is not ours to run:
     * one that runs a shell, or that needs settings put around it, is left to the system (OR-4).
     */
    static VideoPlayer playerOfCommand(const QString &command);

    /**
     * Whether this is the video player itself, and not a browser, an editor or a wrapper that this machine
     * happens to open videos with. Nothing in the program acts on the answer today — the closing of other
     * players went with the setting that asked for it (12.9) — and it is the one place that knows how to tell
     * the two apart.
     */
    static bool isThePlayerItself(const VideoPlayer &player);

    /**
     * Whether this program is a shell. A shell is refused wherever a player is chosen, because it would
     * take the line of words apart a second time, which 12.7.3.4 exists to prevent (13.5.1.3.1).
     */
    static bool itIsAShell(const QString &program);

};

/**
 * Whether this path names a video, by the list of video endings this program knows (12.10.1). It belongs to
 * the program and not to any player, so it is the same whichever player is chosen.
 */
bool isVideo(const QString &video);
