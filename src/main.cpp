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

#include "languages.h"
#include "main_window.h"
#include "program_scale.h"
#include "settings.h"
#include "theme.h"
#include "this_pc.h"
#include "start_request.h"
#include "single_instance.h"
#include "which_can_be_read.h"

#include <QApplication>
#include <QSettings>
#include <QDir>
#include <QIcon>
#include <QImageReader>
#include <QStringList>
#include <QTextStream>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// main.cpp 1.0.10

// --- Version history ----------------------------------------------------
// v1.0.10: The language chosen is taken from inside the program, with Qt's own words in it
// v1.0.9: The whole machine is called This PC in the pickers on Windows
// v1.0.8: The language the person chose, put in use before any window
// v1.0.7: --which-can-be-read, for the checks of a release
// v1.0.6: The settings file is not read at all when the program is started with --reset
// v1.0.5: The settings are a file on both systems and never the registry
// v1.0.4: How large the program draws itself, in use before any window
// v1.0.3: The program's own icon, built in and set before any window
// v1.0.2: Every path is made whole and absolute at the door
// v1.0.1: The theme is put in use before any window exists
// v1.0.0: Initial release

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);

    // Where the settings are kept (13.2).
    QCoreApplication::setOrganizationName(QStringLiteral("Chrono"));
    QCoreApplication::setApplicationName(QStringLiteral("Chrono Viewer"));

    // **A file on both systems, and never the registry** (13.2), by the
    // owner's word of 17 November 2026. Left to itself, Qt keeps a
    // program's settings in the machine's own place, which on Windows is
    // the registry: settings nobody can see, copy, carry to the other
    // machine or delete without a registry tool. Said here, before
    // anything opens them, so that there is one answer and not two.
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QCoreApplication::setApplicationVersion(QStringLiteral(CHRONO_VIEWER_VERSION));

    // The program's own icon, built into it, so that it is there however the
    // program was started and whatever the machine has installed (17.0). Set
    // here, once, before any window exists: every window and every box the
    // program opens takes it from here, the About box included.
    //
    // It is an SVG, and Qt draws it with its **icon engine plugin**, which is
    // found at run time and is not linked against: measured on 16 November
    // 2026, the icon draws with nothing of Qt's Svg module linked in. A
    // release that ships Qt beside the program must therefore ship that
    // plugin, or the program will have no icon at all (17.1.1).
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/chrono-viewer.svg")));

    // This program works out for itself whether a picture may be made, from
    // the size the file declares, before anything is made for it (14.3.1);
    // Qt's own smaller limit would otherwise refuse pictures this program
    // has already judged to be safe.
    QImageReader::setAllocationLimit(0);

    // Every path is made whole and absolute at the door, and the program
    // never holds a relative one: `theWholePath` says why, and a start that
    // hands over is in one folder while the running program is in another,
    // so a half path would mean nothing by the time it arrived (5.6.2.1.1).
    QStringList paths;
    QStringList given = QCoreApplication::arguments().mid(1);

    // **The way in the release checks use** (17.1.3.3): say which of the
    // files given can be read, and stop. Nothing else of the program starts:
    // no settings, no window, no hand-over to a copy already running.
    if (!given.isEmpty() && given.first() == QLatin1String(kWhichCanBeRead)) {
        QTextStream out(stdout);
        for (const QString &line : whichCanBeRead(given.mid(1)))
            out << line << Qt::endl;
        return 0;
    }

    // **`--reset` starts this run on the defaults** (5.9). It is taken out
    // here, before anything else looks at what the program was given, so
    // that it is never mistaken for the path of a picture.
    const bool withoutTheSettingsFile = given.removeAll(QStringLiteral("--reset")) > 0;
    paths.reserve(given.size());
    for (const QString &path : given)
        paths.append(theWholePath(path));

    const StartRequest request = requestFromPaths(paths);

    SingleInstance instance(SingleInstance::nameForThisPerson());
    if (instance.acquire(request) == SingleInstance::Outcome::HandedOver)
        return 0; // a start that hands over makes no window at all (5.6.3)

    // A start that hands over to a copy already running never gets this far
    // (5.6.3), so `--reset` is what *this* program starts on and never
    // something done to the one already on the screen.
    // **The languages that ship** are the translations inside the program
    // (2.12), listed once here, before any window exists; the settings window
    // only ever asks what was found.
    keepTheLanguagesThatShip(languagesFoundIn(whereTheTranslationsAre()));

    Settings settings(withoutTheSettingsFile ? Settings::Reading::SkipTheFileAtStartup
                                             : Settings::Reading::TheFile);

    // **The language the person chose**, put in use before any window
    // exists, so that every word is in it from the first frame, Qt's own
    // words with it. English is the program's own and needs no file.
    QTranslator translation;
    QTranslator qtsOwnWords;
    const QString language = settings.language();
    if (putTheLanguageInUse(language, translation, qtsOwnWords))
        keepTheLanguageInUse(language);

#ifdef Q_OS_WIN
    // **"This PC"**, as Windows calls the whole machine, at the top of every
    // picker's list of places (6.5.1.1). Installed after the language, so it
    // is asked first and answers only its own one word.
    ThisPc thisPc;
    QCoreApplication::installTranslator(&thisPc);
#endif

    // The theme is put in use **before any window exists**, so that the
    // first window is drawn in the chosen theme from the start and nobody
    // ever sees the system's look flash past.
    //
    // Measured on 15 November 2026 with Qt 6.10.2: a window built before the
    // theme is set does take the new style and colours afterwards, so this
    // is about what the person sees at the first frame, not about anything
    // Qt cannot do later. Qt hands a changed application palette to the
    // windows **through the event loop**, not inside the call itself, which
    // is why a test must let the loop turn before reading a widget's
    // colours.
    putTheThemeInUse(&application, settings.theme());

    // **How large the program draws itself** (6.9), before any window
    // exists, for the same reason as the theme: the first window is drawn
    // at the person's own size and nobody sees it jump. 100% is the size
    // the desktop itself uses, so a machine already scaling everything is
    // followed and nothing is doubled (6.9.1).
    putTheProgramScaleInUse(&application, settings.programScale());

    MainWindow window(settings);
    QObject::connect(&instance,
                     &SingleInstance::handedOver,
                     &window,
                     [&window](const StartRequest &handed) { window.takeHandOver(handed); });

    window.show();
    window.openFromStart(request);

    return QApplication::exec();
}
