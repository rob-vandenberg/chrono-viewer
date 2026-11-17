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


#include "players_here.h"

#include "video_player.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>

#ifdef Q_OS_WIN
#include <QSettings>
#endif

#include <algorithm>

// --- Version ------------------------------------------------------------
// players_here.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: Players found through .avi, .mp4, .mpg and .mkv, in every place Windows keeps them; never .ts
// v1.0.0: Initial release

namespace {

// How many players are ever offered, and how many entries are ever read to
// find them, so that a machine with a broken or enormous set of them cannot
// hold the looking up (14.2).
//
// **The two are counted apart.** A desktop machine easily holds more than a
// thousand programs, and they are read in the order their file names sort,
// so one number for both would stop the reading somewhere in the middle of
// the alphabet and lose every player whose name sorts after it — vlc,
// totem, smplayer among them.
constexpr int kAsManyPlayersAsWeOffer = 200;
constexpr int kAsManyEntriesAsWeRead = 5000;

// **A command that wraps the real program** — `env FOO=1 vlc`,
// `flatpak run org.x.Player`, `snap run something` — names the wrapper
// first, so taking its first word gives the wrapper and not the player. We
// cannot tell such a program a moment, and starting it with a video path in
// place of its own words would start nothing at all, so it is passed over.
bool itIsAWrapper(const QString &program)
{
    static const QStringList wrappers{QStringLiteral("env"),
                                      QStringLiteral("flatpak"),
                                      QStringLiteral("snap"),
                                      QStringLiteral("firejail"),
                                      QStringLiteral("xdg-open"),
                                      QStringLiteral("gio"),
                                      QStringLiteral("kioclient"),
                                      QStringLiteral("kioclient5")};
    const QString name = QFileInfo(program).fileName();
    for (const QString &one : wrappers) {
        if (name.compare(one, Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

// What a program has to be before it is offered: a real file, one this
// machine can run, and not a shell — a shell would take the line of words
// apart a second time, which 12.7.3.4 exists to prevent (13.5.1.3.1).
bool itCanBeOffered(const QString &program)
{
    if (program.isEmpty())
        return false;
    const QFileInfo about(program);
    if (!about.exists() || !about.isFile() || !about.isExecutable())
        return false;
    if (VideoPlayers::itIsAShell(program))
        return false;
    return !itIsAWrapper(program);
}

#ifndef Q_OS_WIN

// One desktop entry, read as the desktop standard writes them: plain lines
// of `key=value` under `[Desktop Entry]`. Only that first group is read,
// because the actions below it name the same program again.
struct DesktopEntry
{
    QString name;
    QString exec;
    QString mimeTypes;
    bool hidden = false;
    bool itIsAProgram = false;
};

DesktopEntry theEntryIn(const QString &path)
{
    DesktopEntry entry;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return entry;

    // A desktop entry is a small text file. One that is not — something
    // else with that ending, or a damaged one — simply gives nothing
    // (OR-4).
    QTextStream reading(&file);
    bool inTheFirstGroup = false;
    while (!reading.atEnd()) {
        const QString line = reading.readLine().trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            if (inTheFirstGroup)
                break; // past the first group: the rest says nothing new
            inTheFirstGroup = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        if (!inTheFirstGroup || line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;

        const int is = line.indexOf(QLatin1Char('='));
        if (is <= 0)
            continue;

        const QString key = line.left(is).trimmed();
        const QString value = line.mid(is + 1).trimmed();

        // **The plain key only, never a translated one.** `Name[nl]` is the
        // same name in another language, and this program ships in English
        // (16.7).
        if (key == QLatin1String("Name") && entry.name.isEmpty())
            entry.name = value;
        else if (key == QLatin1String("Exec") && entry.exec.isEmpty())
            entry.exec = value;
        else if (key == QLatin1String("MimeType"))
            entry.mimeTypes = value;
        else if (key == QLatin1String("Type"))
            entry.itIsAProgram = value == QLatin1String("Application");
        else if (key == QLatin1String("NoDisplay") || key == QLatin1String("Hidden"))
            entry.hidden = value.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
        else if (key == QLatin1String("Terminal")
                 && value.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0)
            entry.hidden = true; // a program that wants a terminal is no video player
    }
    return entry;
}

#endif // !Q_OS_WIN

} // namespace

QStringList theVideoEndingsWeLookFor()
{
    // **.avi, .mp4, .mpg and .mkv, and never .ts** (12.7.6): the most common
    // kinds of video, by the owner's word of 18 November 2026. `.ts` is also
    // the ending of TypeScript, and the editors that register for it were
    // offered as video players.
    return {QStringLiteral("avi"), QStringLiteral("mp4"), QStringLiteral("mpg"), QStringLiteral("mkv")};
}

QVector<APlayerHere> everyPlayerOnThisMachine()
{
    QVector<APlayerHere> found;
    QSet<QString> alreadyHave;

    const auto keepIt = [&found, &alreadyHave](const QString &name, const QString &program) {
        if (found.size() >= kAsManyPlayersAsWeOffer)
            return;
        if (!itCanBeOffered(program))
            return;

        // **Told apart by the path the entry names, not by what that path
        // leads to.** A machine may reach several different programs
        // through one file — the snap and flatpak programs are all links to
        // one runner, and some systems link several programs to one — and
        // telling them apart by where they end up would leave one of them
        // standing for all the rest.
        const QString whole = QFileInfo(program).absoluteFilePath();
        if (whole.isEmpty() || alreadyHave.contains(whole))
            return;
        alreadyHave.insert(whole);

        APlayerHere one;
        one.program = whole;
        one.name = name.isEmpty() ? QFileInfo(whole).fileName() : name;

        // **Whether we know its switch**, not whether it exists: the table
        // answers with a player for anything that is there, and it is the
        // moment that says we can drive it (12.7.3).
        one.asWeDriveIt = VideoPlayers::byProgram(whole);
        one.weCanTellItAMoment = !one.asWeDriveIt.moment.isEmpty();

        // The table knows these by the name of the program, so a player it
        // knows is shown by the name people know it by.
        if (one.weCanTellItAMoment && !one.asWeDriveIt.name.isEmpty())
            one.name = one.asWeDriveIt.name;

        found.append(one);
    };

#ifdef Q_OS_WIN
    // **Windows keeps them in the registry**, under the ending and the
    // names of the programs offered for it — the same list Explorer shows
    // under Open with. Qt reads the registry itself, so nothing is needed
    // beyond it.
    const QStringList endings = theVideoEndingsWeLookFor();
    for (const QString &ending : endings) {
        if (found.size() >= kAsManyPlayersAsWeOffer)
            break;

        // **Every place Windows keeps the programs for a kind of file**
        // (12.7.6): the program the ending itself names, the two lists under
        // the ending, the person's own lists Explorer keeps, and the programs
        // that say in `RegisteredApplications` which kinds they open. Each
        // place alone missed players a machine really has.
        QStringList names;
        const QString dotted = QLatin1Char('.') + ending;
        {
            QSettings theEnding(QStringLiteral("HKEY_CLASSES_ROOT\\") + dotted, QSettings::NativeFormat);
            names << theEnding.value(QStringLiteral("Default")).toString();
        }
        {
            QSettings underTheEnding(QStringLiteral("HKEY_CLASSES_ROOT\\%1\\OpenWithProgids").arg(dotted),
                                     QSettings::NativeFormat);
            names << underTheEnding.childKeys();
        }
        {
            QSettings byName(QStringLiteral("HKEY_CLASSES_ROOT\\%1\\OpenWithList").arg(dotted),
                             QSettings::NativeFormat);
            names << byName.childGroups();
        }
        const QString explorers = QStringLiteral(
            "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\FileExts\\") + dotted;
        {
            QSettings theirKinds(explorers + QStringLiteral("\\OpenWithProgids"), QSettings::NativeFormat);
            names << theirKinds.childKeys();
        }
        {
            // Letters naming program files, and the order they were used in.
            QSettings theirPrograms(explorers + QStringLiteral("\\OpenWithList"), QSettings::NativeFormat);
            for (const QString &letter : theirPrograms.childKeys()) {
                if (letter.compare(QLatin1String("MRUList"), Qt::CaseInsensitive) != 0)
                    names << theirPrograms.value(letter).toString();
            }
        }
        for (const QString &hive : {QStringLiteral("HKEY_LOCAL_MACHINE"), QStringLiteral("HKEY_CURRENT_USER")}) {
            QSettings registered(hive + QStringLiteral("\\SOFTWARE\\RegisteredApplications"),
                                 QSettings::NativeFormat);
            for (const QString &program : registered.childKeys()) {
                const QString capabilities = registered.value(program).toString();
                if (capabilities.isEmpty())
                    continue;
                QSettings itsKinds(hive + QLatin1Char('\\') + capabilities
                                       + QStringLiteral("\\FileAssociations"),
                                   QSettings::NativeFormat);
                names << itsKinds.value(dotted).toString();
            }
        }
        names.removeAll(QString());
        names.removeDuplicates();

        for (const QString &name : names) {
            if (name.isEmpty())
                continue;

            // **Windows keeps the two kinds of name in two places.** A
            // name under `OpenWithProgids` is a kind of file and stands at
            // the top; a name under `OpenWithList` is a program's own file
            // name, `vlc.exe`, and stands under `Applications`. Asking only
            // the first place found the one kind and lost the other, which
            // is most of what a person has.
            QString command;
            {
                QSettings what(QStringLiteral("HKEY_CLASSES_ROOT\\%1\\shell\\open\\command").arg(name),
                               QSettings::NativeFormat);
                command = what.value(QStringLiteral("Default")).toString();
            }
            if (command.isEmpty()) {
                QSettings what(QStringLiteral("HKEY_CLASSES_ROOT\\Applications\\%1\\shell\\open\\command")
                                   .arg(name),
                               QSettings::NativeFormat);
                command = what.value(QStringLiteral("Default")).toString();
            }
            if (command.isEmpty())
                continue;

            const QStringList words = VideoPlayers::wordsOfCommand(command);
            if (words.isEmpty())
                continue;
            keepIt(QFileInfo(words.first()).completeBaseName(), words.first());
        }
    }
#else
    // **The desktop entries**, which is what a file manager reads to build
    // its own Open with. Every place the desktop standard puts them is
    // looked in, nearest first.
    const QStringList places = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    int lookedAt = 0;
    for (const QString &place : places) {
        if (lookedAt >= kAsManyEntriesAsWeRead || found.size() >= kAsManyPlayersAsWeOffer)
            break;

        QDir folder(place);
        const QStringList entries = folder.entryList({QStringLiteral("*.desktop")}, QDir::Files);
        for (const QString &one : entries) {
            if (++lookedAt > kAsManyEntriesAsWeRead)
                break;

            const DesktopEntry entry = theEntryIn(folder.absoluteFilePath(one));
            if (!entry.itIsAProgram || entry.hidden)
                continue;
            if (!entry.mimeTypes.contains(QLatin1String("video/")))
                continue;

            const QStringList words = VideoPlayers::wordsOfCommand(entry.exec);
            if (words.isEmpty())
                continue;

            // The entry names the program by its own name where it is not a
            // whole path, so the machine is asked where that is.
            QString program = words.first();
            if (!program.contains(QLatin1Char('/')))
                program = QStandardPaths::findExecutable(program);

            keepIt(entry.name, program);
        }
    }
#endif

    // **The ones we can tell a moment to come first**, because they are the
    // ones that do what this program is for; after that, by name, so the
    // list reads the same way every time.
    std::sort(found.begin(), found.end(), [](const APlayerHere &a, const APlayerHere &b) {
        if (a.weCanTellItAMoment != b.weCanTellItAMoment)
            return a.weCanTellItAMoment;
        return a.name.localeAwareCompare(b.name) < 0;
    });
    return found;
}
