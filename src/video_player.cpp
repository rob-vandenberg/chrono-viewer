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

#include "video_player.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStringList>
#include <QMimeDatabase>
#include <QSettings>
#include <QStandardPaths>

#include <cmath>

// --- Version ------------------------------------------------------------
// video_player.cpp 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: A comment that named a paragraph which no longer exists
// v1.0.3: Renamed from the film player
// v1.0.2: It also says whether the machine named a program at all, which 12.8.2 must tell apart
// v1.0.1: Whether a program is a shell is asked here, where the list of them lives
// v1.0.0: Carried over from the owner's own code (12.5), renamed and relicensed

namespace
{

/**
 * The players we know how to tell a moment, best first. Every one of them is looked for on this machine;
 * what is not there is not offered. %1 stands for the moment in seconds.
 */
struct Known {
    const char *program;
    const char *name;
    const char *moment;
    VideoPlayer::Shape shape; // the shape that player wants the moment in
    bool momentAfterVideo; // whether it reads the video before its own words
    const char *where; // where it usually stands when it is not on the PATH (Windows)
};

using Shape = VideoPlayer::Shape;

const Known kKnown[] = {
#ifdef Q_OS_WIN
    {"vlc.exe", "VLC media player", "--start-time=%1", Shape::Seconds, false, "VideoLAN\\VLC\\vlc.exe"},
    {"mpv.exe", "mpv", "--start=%1", Shape::Seconds, false, "mpv\\mpv.exe"},
    // Media Player Classic has two switches: /startpos wants a clock, /start whole milliseconds. The
    // milliseconds leave nothing to read wrongly, so that is the one we use.
    {"mpc-hc64.exe", "Media Player Classic", "/start %1", Shape::Milliseconds, false, "MPC-HC\\mpc-hc64.exe"},
    {"mpc-be64.exe", "Media Player Classic Black Edition", "/start %1", Shape::Milliseconds, false,
     "MPC-BE x64\\mpc-be64.exe"},
    {"mpc-be64.exe", "Media Player Classic Black Edition", "/start %1", Shape::Milliseconds, false,
     "MPC-BE\\mpc-be64.exe"},
    // PotPlayer reads the video first and its own words after it, and it stands in either of two places
    {"PotPlayerMini64.exe", "PotPlayer", "/seek=%1", Shape::Clock, true, "PotPlayer\\PotPlayerMini64.exe"},
    {"PotPlayerMini64.exe", "PotPlayer", "/seek=%1", Shape::Clock, true, "DAUM\\PotPlayer\\PotPlayerMini64.exe"},
    {"PotPlayerMini.exe", "PotPlayer", "/seek=%1", Shape::Clock, true, "PotPlayer\\PotPlayerMini.exe"},
    {"PotPlayerMini.exe", "PotPlayer", "/seek=%1", Shape::Clock, true, "DAUM\\PotPlayer\\PotPlayerMini.exe"},
#else
    {"vlc", "VLC media player", "--start-time=%1", Shape::Seconds, false, nullptr},
    {"mpv", "mpv", "--start=%1", Shape::Seconds, false, nullptr},
    {"celluloid", "Celluloid", "--mpv-start=%1", Shape::Seconds, false, nullptr},
    {"smplayer", "SMPlayer", "-start %1", Shape::Seconds, false, nullptr},
    {"mplayer", "MPlayer", "-ss %1", Shape::Seconds, false, nullptr},
    {"totem", "Videos", "--seek %1", Shape::Seconds, false, nullptr},
#endif
};

/** Where a player stands when it is not on the PATH, which on Windows is where they usually stand. */
QString wholePathOf(const Known &known)
{
    const QString onPath = QStandardPaths::findExecutable(QString::fromLatin1(known.program));
    if (!onPath.isEmpty())
        return onPath;

#ifdef Q_OS_WIN
    if (known.where != nullptr) {
        const QStringList folders = {qEnvironmentVariable("ProgramFiles"), qEnvironmentVariable("ProgramW6432"),
                                     qEnvironmentVariable("ProgramFiles(x86)")};
        for (const QString &folder : folders) {
            if (folder.isEmpty())
                continue;
            const QString whole = folder + QLatin1Char('\\') + QString::fromLatin1(known.where);
            if (QFileInfo::exists(whole))
                return QDir::toNativeSeparators(whole);
        }
    }
#endif

    return QString();
}

/**
 * What an Exec line of a desktop entry, or an open command of the registry, really runs: every word of it,
 * without the quotes around a word, without the %-words the desktop standard adds for the file and the
 * icon, and without the NAME=value words and the wrappers a machine may put in front of the program.
 */
QStringList wordsOfExec(const QString &exec)
{
    QStringList words;
    QString word;
    QChar quote;
    for (const QChar letter : exec) {
        if (!quote.isNull()) {
            if (letter == quote)
                quote = QChar();
            else
                word.append(letter);
        } else if (letter == QLatin1Char('"') || letter == QLatin1Char('\'')) {
            quote = letter;
        } else if (letter.isSpace()) {
            if (!word.isEmpty())
                words.append(word);
            word.clear();
        } else {
            word.append(letter);
        }
    }
    if (!word.isEmpty())
        words.append(word);

    // NAME=value and a wrapper like env stand in front of the program, whatever their value looks like
    static const QRegularExpression kSetting(QStringLiteral("^[A-Za-z_][A-Za-z0-9_]*="));
    while (!words.isEmpty()) {
        const QString first = words.first();
        if (kSetting.match(first).hasMatch() || first == QLatin1String("env") || first == QLatin1String("nohup")) {
            words.removeFirst();
            continue;
        }
        break;
    }

    // the %-words say where the file and the icon go; we put the video at the end ourselves
    QStringList out;
    for (const QString &one : words) {
        // A field of the desktop standard is a % and one letter, and a word of its own; it says where the
        // video goes, and we put the video there ourselves. "%ProgramFiles%\\..." is a path, not a field, and
        // a field inside a larger word (sh -c "vlc %U") stays where it is so the video can be put into it.
        if (one.size() == 2 && one.startsWith(QLatin1Char('%')))
            continue;
        if (one == QLatin1String("@@") || one == QLatin1String("@@u"))
            continue;
        out.append(one);
    }

    return out;
}

/** The Exec line of the first group of a desktop entry. */
QString execOfDesktopFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();

    bool inEntry = false;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inEntry = (line == QLatin1String("[Desktop Entry]"));
            continue;
        }
        if (inEntry && line.startsWith(QLatin1String("Exec=")))
            return line.mid(5);
    }

    return QString();
}

/** The moment written the way that player wants it, already split into its own words. */
QStringList momentWords(const VideoPlayer &player, double seconds)
{
    const QString moment = VideoPlayers::momentInShape(seconds, player.shape);
    QStringList words;
    const QStringList parts = player.moment.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString &part : parts)
        words << QString(part).replace(QStringLiteral("%1"), moment);
    return words;
}

} // namespace

/**
 * The kinds of file this is allowed to open. A sheet is untrusted: the path in it is whatever its maker
 * wrote, so a sheet from elsewhere could name a program, a script or a shortcut and have us run it (OR-4).
 */
bool isVideo(const QString &video)
{
    static const QStringList kVideos = {
        QStringLiteral("mp4"),  QStringLiteral("m4v"),  QStringLiteral("mkv"), QStringLiteral("avi"),
        QStringLiteral("mov"),  QStringLiteral("wmv"),  QStringLiteral("flv"), QStringLiteral("webm"),
        QStringLiteral("mpg"),  QStringLiteral("mpeg"), QStringLiteral("m2v"), QStringLiteral("m2ts"),
        QStringLiteral("mts"),  QStringLiteral("ts"),   QStringLiteral("vob"), QStringLiteral("ogv"),
        QStringLiteral("3gp"),  QStringLiteral("3g2"),  QStringLiteral("rm"),  QStringLiteral("rmvb"),
        QStringLiteral("asf"),  QStringLiteral("divx"), QStringLiteral("f4v"), QStringLiteral("mxf"),
        QStringLiteral("dv"),   QStringLiteral("gxf"),  QStringLiteral("mpv"), QStringLiteral("nsv"),
        QStringLiteral("m2t"),  QStringLiteral("mod"),  QStringLiteral("tod"), QStringLiteral("ogm"),
        QStringLiteral("qt"),   QStringLiteral("mpe"),  QStringLiteral("wm"),  QStringLiteral("wtv"),
        QStringLiteral("vro"),  QStringLiteral("h264"), QStringLiteral("hevc")};

    return kVideos.contains(QFileInfo(video).suffix().toLower());
}


QVector<VideoPlayer> VideoPlayers::onThisMachine()
{
    QVector<VideoPlayer> found;

    for (const Known &known : kKnown) {
        const QString whole = wholePathOf(known);
        if (whole.isEmpty())
            continue;
        bool already = false;
        for (const VideoPlayer &one : found)
            already = already || one.program == whole;
        if (already)
            continue; // the same player standing in two of the places it may stand is still one player

        VideoPlayer player;
        player.name = QString::fromLatin1(known.name);
        player.program = whole;
        player.moment = QString::fromLatin1(known.moment);
        player.shape = known.shape;
        player.momentAfterVideo = known.momentAfterVideo;
        found.append(player);
    }

    return found;
}

VideoPlayer VideoPlayers::byProgram(const QString &program)
{
    VideoPlayer player;
    if (program.isEmpty())
        return player;

    if (!QFileInfo::exists(program))
        return player; // it was chosen once and has been removed since

    const QString name = QFileInfo(program).fileName();
    for (const Known &known : kKnown) {
        if (name.compare(QString::fromLatin1(known.program), Qt::CaseInsensitive) != 0)
            continue;
        player.name = QString::fromLatin1(known.name);
        player.program = program;
        player.moment = QString::fromLatin1(known.moment);
        player.shape = known.shape;
        player.momentAfterVideo = known.momentAfterVideo;
        return player;
    }

    // a player we do not know how to tell a moment: it is still started, at its own beginning
    player.name = name;
    player.program = program;
    return player;
}


QString VideoPlayers::momentInShape(double seconds, VideoPlayer::Shape shape)
{
    // A moment out of a sheet may be no number at all, or a number no video ever reaches. Nothing before
    // the start of a video exists, and a hundred hours is longer than any video: beyond that the figures
    // would overflow and the player would be told another moment than the one meant (OR-4).
    constexpr double kLongestVideo = 100.0 * 60.0 * 60.0;
    double moment = (!std::isfinite(seconds) || seconds <= 0.0) ? 0.0 : seconds;
    if (moment > kLongestVideo)
        moment = kLongestVideo;

    switch (shape) {
    case VideoPlayer::Milliseconds:
        return QString::number(static_cast<qint64>(moment * 1000.0 + 0.5));
    case VideoPlayer::Clock: {
        const qint64 thousandths = static_cast<qint64>(moment * 1000.0 + 0.5);
        const qint64 hours = thousandths / 3600000;
        const qint64 minutes = (thousandths / 60000) % 60;
        const qint64 secondsOfMinute = (thousandths / 1000) % 60;
        return QStringLiteral("%1:%2:%3")
            .arg(hours, 2, 10, QLatin1Char('0'))
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(secondsOfMinute, 2, 10, QLatin1Char('0'));
    }
    case VideoPlayer::Seconds:
    default:
        return QString::number(moment, 'f', 3);
    }
}

QStringList VideoPlayers::wordsOfCommand(const QString &command)
{
    return wordsOfExec(command);
}

QStringList VideoPlayers::wordsForVideo(const VideoPlayer &player, const QString &video, double seconds)
{
    QStringList words = player.before;

    // a player that reads the video first is given the video first, and its own words behind it
    if (player.momentAfterVideo) {
        words.append(video);
        if (!player.moment.isEmpty())
            words.append(momentWords(player, seconds));
        return words;
    }

    // a -- says that everything after it is a file name, so the moment goes in front of it
    if (!player.moment.isEmpty()) {
        const int end = words.indexOf(QStringLiteral("--"));
        const QStringList moment = momentWords(player, seconds);
        if (end < 0)
            words.append(moment);
        else
            for (int i = 0; i < moment.size(); ++i)
                words.insert(end + i, moment.at(i));
    }

    // The video is always a word of its own, never pasted into another word. A sheet is untrusted and the
    // path in it is whatever its maker wrote, so a path that is put inside a line of shell would be read
    // as shell and not as a name (OR-4).
    words.append(video);

    return words;
}

bool VideoPlayers::itIsAShell(const QString &program)
{
    // The one list of them, asked by the command this machine gives us and by the player a person browses
    // to alike (12.7.2.3, 13.5.1.3.1).
    static const QStringList kShells = {QStringLiteral("sh"),   QStringLiteral("bash"), QStringLiteral("dash"),
                                        QStringLiteral("zsh"),  QStringLiteral("ksh"),  QStringLiteral("fish"),
                                        QStringLiteral("cmd"),  QStringLiteral("cmd.exe"),
                                        QStringLiteral("powershell"), QStringLiteral("powershell.exe"),
                                        QStringLiteral("pwsh"), QStringLiteral("pwsh.exe")};
    return kShells.contains(QFileInfo(program).fileName(), Qt::CaseInsensitive);
}

bool VideoPlayers::isThePlayerItself(const VideoPlayer &player)
{
    // one we know how to drive is a video player; anything else may be a browser, an editor or a wrapper
    // that this machine happens to open videos with. Nothing in the program acts on this today — the
    // closing of other players went with the setting that asked for it (12.9) — and this is the one place
    // that knows how to tell the two apart
    return !player.moment.isEmpty();
}

VideoPlayer VideoPlayers::playerOfCommand(const QString &command)
{
    QStringList words = wordsOfExec(command);
    if (words.isEmpty())
        return VideoPlayer();

    QString program = words.takeFirst();

    // A command that runs a shell hides the real player behind a line of shell, into which the video's path
    // would have to be written. A sheet is untrusted, so we write nothing into a line of shell: such a video
    // goes to the system to open, as it did before (OR-4).
    if (VideoPlayers::itIsAShell(program))
        return VideoPlayer();

    // a command that puts settings around its program needs those settings to work, and we cannot carry
    // them over, so that one is left to the system as well
    static const QRegularExpression kSetting(QStringLiteral("(^|\\s)[A-Za-z_][A-Za-z0-9_]*="));
    if (kSetting.match(command).hasMatch())
        return VideoPlayer();

    // a name without a path, as a desktop entry may hold, is looked for the way a shell looks for it
    if (!QFileInfo(program).isAbsolute()) {
        const QString whole = QStandardPaths::findExecutable(program);
        if (whole.isEmpty())
            return VideoPlayer();
        program = whole;
    } else if (!QFileInfo::exists(program)) {
        return VideoPlayer(); // the machine names a program that is not there
    }

    VideoPlayer player = byProgram(program);
    if (player.isEmpty()) {
        // we do not know this one, so it is started as the machine starts it, and told no moment
        player.name = QFileInfo(program).fileName();
        player.program = program;
    }

    // Whatever the machine puts between the program and the video is kept exactly: a player's own options,
    // or the words a wrapper such as flatpak needs to reach the player behind it. A player we know keeps
    // its moment either way; one we do not know is started with the video alone.
    player.before = words;

    return player;
}

VideoPlayer VideoPlayers::ownOfThisMachine(const QString &video)
{
    return ownOfThisMachine(video, nullptr);
}

VideoPlayer VideoPlayers::ownOfThisMachine(const QString &video, bool *theMachineNamedOne)
{
    QString command;

#ifdef Q_OS_WIN
    // what this kind of video is opened with here
    const QString suffix = QFileInfo(video).suffix().toLower();
    if (!suffix.isEmpty()) {
        // what this person chose comes first; what the machine was installed with comes after it
        const QSettings chose(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion")
                                  + QStringLiteral("\\Explorer\\FileExts\\.") + suffix + QStringLiteral("\\UserChoice"),
                              QSettings::NativeFormat);
        QString kind = chose.value(QStringLiteral("ProgId")).toString();
        if (kind.isEmpty()) {
            const QSettings kinds(QStringLiteral("HKEY_CLASSES_ROOT\\.") + suffix, QSettings::NativeFormat);
            kind = kinds.value(QStringLiteral("Default")).toString();
        }
        if (!kind.isEmpty()) {
            const QSettings opens(QStringLiteral("HKEY_CLASSES_ROOT\\") + kind + QStringLiteral("\\shell\\open\\command"),
                                  QSettings::NativeFormat);
            command = opens.value(QStringLiteral("Default")).toString();
        }
    }
#else
    // The desktop's own answer for this kind of video, read the way the desktop reads it. The kind is taken
    // from the video's name alone: reading the video itself to be sure of its kind would mean waiting on a
    // machine that may not answer.
    const QString kind = QMimeDatabase().mimeTypeForFile(video, QMimeDatabase::MatchExtension).name();
    if (!kind.isEmpty()) {
        QProcess asking;
        asking.start(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), kind});
        if (asking.waitForFinished(1000) && asking.exitCode() == 0) {
            const QString entry = QString::fromUtf8(asking.readAllStandardOutput()).trimmed();
            if (!entry.isEmpty()) {
                QString path = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, entry);
                if (path.isEmpty() && entry.contains(QLatin1Char('-'))) {
                    // a name with a dash may stand for a folder, as the desktop standard allows
                    QString folders = entry;
                    while (path.isEmpty() && folders.contains(QLatin1Char('-'))) {
                        const int dash = folders.indexOf(QLatin1Char('-'));
                        folders.replace(dash, 1, QLatin1Char('/'));
                        path = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, folders);
                    }
                }
                if (!path.isEmpty())
                    command = execOfDesktopFile(path);
            }
        } else {
            asking.kill();
            asking.waitForFinished(200);
        }
    }
#endif

    // Whether this machine said anything at all about that kind of video. A
    // command it named that we will not run is a different thing to tell a
    // person from no command at all (12.8.2).
    if (theMachineNamedOne != nullptr)
        *theMachineNamedOne = !command.trimmed().isEmpty();

    return playerOfCommand(command);
}
