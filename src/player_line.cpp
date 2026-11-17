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


#include "player_line.h"

#include <QChar>

// --- Version ------------------------------------------------------------
// player_line.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: The line names the video, not the film
// v1.0.0: Initial release

namespace {

// The variables of 12.7.3.1, written once.
constexpr auto kVideo = "video";
constexpr auto kSeconds = "seconds";
constexpr auto kMilliseconds = "milliseconds";
constexpr auto kClock = "clock";

// The name of the variable beginning at `at`, and where it ends, or nothing
// where there is no closing `%`. A `%%` is not a variable at all and is
// dealt with before this is asked.
bool aVariableAt(const QString &word, int at, QString *name, int *after)
{
    if (at >= word.size() || word.at(at) != QLatin1Char('%'))
        return false;

    const int closing = word.indexOf(QLatin1Char('%'), at + 1);
    if (closing < 0)
        return false;

    *name = word.mid(at + 1, closing - at - 1);
    *after = closing + 1;
    return true;
}

} // namespace

QString theLineWeKnowFor(const VideoPlayer &player)
{
    // A player we have never heard of is one the carried-over player knows
    // no moment for: it has no line, and the field is empty (12.7.3.7).
    if (player.moment.isEmpty())
        return QString();

    // The moment, with the variable of 12.7.3.1 standing where the player
    // itself wants the figure. The shape the player wants decides which
    // variable it is, so the table of 12.7.3 is the table the carried-over
    // player already holds and is not written down a second time.
    QString moment = player.moment;
    switch (player.shape) {
    case VideoPlayer::Milliseconds:
        moment.replace(QStringLiteral("%1"), QLatin1String("%") + QLatin1String(kMilliseconds) + QLatin1String("%"));
        break;
    case VideoPlayer::Clock:
        moment.replace(QStringLiteral("%1"), QLatin1String("%") + QLatin1String(kClock) + QLatin1String("%"));
        break;
    case VideoPlayer::Seconds:
    default:
        moment.replace(QStringLiteral("%1"), QLatin1String("%") + QLatin1String(kSeconds) + QLatin1String("%"));
        break;
    }

    const QString video = QLatin1String("%") + QLatin1String(kVideo) + QLatin1String("%");

    // **Where `%video%` stands is where the video goes** (12.7.3.2), and a
    // player that reads the video before its own words says so (PotPlayer).
    if (player.momentAfterVideo)
        return video + QLatin1Char(' ') + moment;
    return moment + QLatin1Char(' ') + video;
}

bool theLineNamesTheVideo(const QString &line)
{
    // Asked the same way the words are made: a `%%` is a `%` of its own and
    // never the beginning of a variable.
    for (int at = 0; at < line.size(); ++at) {
        if (line.at(at) != QLatin1Char('%'))
            continue;
        if (at + 1 < line.size() && line.at(at + 1) == QLatin1Char('%')) {
            ++at;
            continue;
        }
        QString name;
        int after = 0;
        if (aVariableAt(line, at, &name, &after) && name == QLatin1String(kVideo))
            return true;
    }
    return false;
}

TheWordsOfTheLine theWordsOfTheLine(const QString &line, const QString &video, double seconds)
{
    TheWordsOfTheLine made;

    // A line longer than anybody writes cannot be used (12.7.3.4.6).
    if (line.size() > kLongestLine) {
        made.why = WhyTheLineCannotBeUsed::ItIsTooLong;
        return made;
    }

    // **The splitting first, and the variables after it** (12.7.3.4.2):
    // words are separated by spaces, and double quotes hold a word
    // together (12.7.3.4.1). A quote that is never closed cannot be used
    // (12.7.3.4.6).
    QStringList words;
    QString word;
    bool inAWord = false;
    bool inQuotes = false;
    for (const QChar letter : line) {
        if (inQuotes) {
            if (letter == QLatin1Char('"'))
                inQuotes = false;
            else
                word.append(letter);
            continue;
        }
        if (letter == QLatin1Char('"')) {
            inQuotes = true;
            inAWord = true; // "" is a word of its own, and an empty one
            continue;
        }
        if (letter.isSpace()) {
            if (inAWord)
                words.append(word);
            word.clear();
            inAWord = false;
            continue;
        }
        word.append(letter);
        inAWord = true;
    }

    if (inQuotes) {
        made.why = WhyTheLineCannotBeUsed::AQuoteIsNotClosed;
        return made;
    }
    if (inAWord)
        words.append(word);

    // The three shapes the moment is written in (12.7.3.1), each made by
    // the carried-over player so that a moment is written one way only.
    const QString inSeconds = VideoPlayers::momentInShape(seconds, VideoPlayer::Seconds);
    const QString inMilliseconds = VideoPlayers::momentInShape(seconds, VideoPlayer::Milliseconds);
    const QString onTheClock = VideoPlayers::momentInShape(seconds, VideoPlayer::Clock);

    // **The variables are put in now, in one pass over each word, and what
    // is put in is never looked at again** (12.7.3.4.2). A video whose own
    // name holds `%seconds%` is therefore just a name. `%%` is a single
    // `%`, and is dealt with here rather than at the splitting, so that
    // `%%seconds%%` stays the words a person wrote and does not quietly
    // become a moment.
    bool theVideoWentIn = false;
    QStringList given;
    given.reserve(words.size() + 1);
    for (const QString &one : words) {
        QString out;
        out.reserve(one.size());
        int at = 0;
        while (at < one.size()) {
            if (one.at(at) != QLatin1Char('%')) {
                out.append(one.at(at));
                ++at;
                continue;
            }
            if (at + 1 < one.size() && one.at(at + 1) == QLatin1Char('%')) {
                out.append(QLatin1Char('%'));
                at += 2;
                continue;
            }
            QString name;
            int after = 0;
            if (!aVariableAt(one, at, &name, &after)) {
                out.append(one.at(at)); // a lone %, which is not a variable
                ++at;
                continue;
            }
            if (name == QLatin1String(kVideo)) {
                out.append(video);
                theVideoWentIn = true;
            } else if (name == QLatin1String(kSeconds)) {
                out.append(inSeconds);
            } else if (name == QLatin1String(kMilliseconds)) {
                out.append(inMilliseconds);
            } else if (name == QLatin1String(kClock)) {
                out.append(onTheClock);
            } else {
                // A `%name%` we do not know is left exactly as it stands,
                // since it may be something the player wants (12.7.3.4.4).
                out.append(one.mid(at, after - at));
            }
            at = after;
        }
        given.append(out);
    }

    // A line with no `%video%` in it still gets the video, added at the end
    // (12.7.3.3), so an empty field never starts a player with nothing to
    // play.
    if (!theVideoWentIn)
        given.append(video);

    made.words = given;
    return made;
}
