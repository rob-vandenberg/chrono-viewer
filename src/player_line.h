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

#include "video_player.h"

#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// player_line.h 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: Every radio button has its own command line, Custom and the associated player included
// v1.0.2: Every line the person wrote travels with the player wanted
// v1.0.1: The line names the video, not the film
// v1.0.0: Initial release

// **The line of words a player is given**, which the person can see and
// change (12.7.3, 13.5.3). Nothing here touches a disk, so the window may
// ask it anything (OR-5).
//
// The line holds the variables of 12.7.3.1 — `%video%`, `%seconds%`,
// `%milliseconds%` and `%clock%` — and **we split it into words ourselves,
// never a shell** (12.7.3.4).

// The longest line anybody writes. Beyond it the line cannot be used
// (12.7.3.4.6).
constexpr int kLongestLine = 2000;

// **Which player the person chose, and the line it is given.** The one
// shape the settings, the settings window and the starting of a video all
// speak in (13.5, 12.7).
struct PlayerWanted
{
    // The associated player: the program this machine opens that kind of
    // video with, worked out by us and started by us (13.5.1.1). This is
    // what a machine that has never run this program starts with.
    bool theAssociatedOne = true;

    // The whole path of the player the person chose by name, or browsed to
    // with Custom (13.5.1.2, 13.5.1.3). It means nothing while the
    // associated one is chosen.
    QString program;

    // **Whether that program was reached by Custom** rather than by its own
    // radio button. The two look alike from the outside — both are a program
    // on this machine — and they are different buttons, so they have
    // different lines (12.7.3.5).
    bool itIsCustom = false;

    // The line of words that player is given. Empty means the player is
    // started with the video alone (12.7.3.3).
    QString line;

    // **Whether that line is the person's own.** An empty line they wrote
    // on purpose starts the player with the video alone (13.5.3.4), and an
    // empty line nobody ever wrote means the line we know for that player
    // is used instead (12.7.3.3). The two look alike and are not.
    bool itHasALineOfItsOwn = false;

};

// **Which button a line belongs to** (12.7.3.5). Every radio button of the
// Videos page has one line of its own: the associated player, each player
// found by name, and Custom. A player found by name *is* a program, so its
// own whole path names its line; the other two are buttons and not
// programs, so they are named here.
//
// These two cannot be mistaken for a program's path, because a path is
// absolute wherever this program holds one (D-009 1): it begins with a
// slash, or with a drive letter on Windows.
//
// They are read by a machine and are never translated (16.7.4).
constexpr auto kTheLineOfTheAssociatedPlayer = QLatin1String(":the-associated-player:");
constexpr auto kTheLineOfCustom = QLatin1String(":custom:");

// The one place that says which line belongs to a choice, so that what the
// settings write, what the window shows and what a video is started with
// can never come to differ.
inline QString whichLineBelongsTo(const PlayerWanted &wanted)
{
    if (wanted.theAssociatedOne)
        return kTheLineOfTheAssociatedPlayer;
    if (wanted.itIsCustom)
        return kTheLineOfCustom;
    return wanted.program;
}

// **The line we know for a player**, as the table of 12.7.3 has it: what
// the field is filled with when that player is chosen, and what "Reset to
// what we know" puts back. A player we have never heard of has no line, and
// the field is then empty (12.7.3.7).
//
// It is built from what the carried-over player knows about that program,
// so the table lives in one place and the two can never disagree.
QString theLineWeKnowFor(const VideoPlayer &player);

// Why a line cannot be used (12.7.3.4.6), which is what 12.8.6 says to the
// person.
enum class WhyTheLineCannotBeUsed
{
    ItCanBeUsed,
    AQuoteIsNotClosed,
    ItIsTooLong
};

// A line split into the words a player is given, or the reason it cannot be
// used. `words` is what goes after the program's own name, and nothing in
// it is ever looked at again (12.7.3.4.2).
struct TheWordsOfTheLine
{
    WhyTheLineCannotBeUsed why = WhyTheLineCannotBeUsed::ItCanBeUsed;
    QStringList words;

    bool canBeUsed() const
    {
        return why == WhyTheLineCannotBeUsed::ItCanBeUsed;
    }
};

// The line, split into words by us and with the variables put in (12.7.3.4).
//
// The video is always one word, whatever its path holds, and a line with no
// `%video%` in it still gets the video, added at the end, so that an empty
// field or a half-written one never starts a player with nothing to play
// (12.7.3.3).
TheWordsOfTheLine theWordsOfTheLine(const QString &line, const QString &video, double seconds);

// Whether this line mentions the video at all, which is the one thing a
// person writing a line may want to be told.
bool theLineNamesTheVideo(const QString &line);
