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

#include <QKeySequence>
#include <QLatin1String>
#include <QList>
#include <QString>
#include <QVector>

// --- Version ------------------------------------------------------------
// shortcuts.h 1.0.8

// --- Version history ----------------------------------------------------
// v1.0.8: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.7: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.6: The thumbnail strip, on T
// v1.0.5: The folder view, on Shift+T
// v1.0.4: Save the rotation
// v1.0.3: Play video, on both Enter keys
// v1.0.2: F1 opens About, and Keyboard shortcuts answers to no key
// v1.0.1: The two rules about one physical key live here, where both sides ask them
// v1.0.0: Initial release

// **Every key in the table of chapter 11 can be changed by the person**
// (11.1), on the Keyboard shortcuts page of the settings window (13.5.5).
// This is the one place that says which actions there are, in which order,
// and what each of them answers to when nobody has changed anything.
//
// The **words** each action is known by are not here: they are the words of
// its menu entry, taken from the action itself, so that the two can never
// drift apart (13.5.5). The three that have no menu entry — zooming in and
// out, and the key that leaves full screen or quits — are named by the
// window, in the same place as before (D-007).
//
// The names are read by a machine, so they are deliberately not
// translatable (16.7.4), and they are the names the keys are kept under in
// the settings (13.9).

// The name each action is kept under. Written once, here, and used by the
// window, by the settings and by the shortcuts page alike.
constexpr auto kActionOpenPicture = QLatin1String("open_picture");
constexpr auto kActionOpenFolder = QLatin1String("open_folder");
constexpr auto kActionResetTheView = QLatin1String("reset_the_view");
constexpr auto kActionActualSize = QLatin1String("actual_size");
constexpr auto kActionFitToWindow = QLatin1String("fit_to_window");
constexpr auto kActionZoomIn = QLatin1String("zoom_in");
constexpr auto kActionZoomOut = QLatin1String("zoom_out");
constexpr auto kActionTurnRight = QLatin1String("turn_right");
constexpr auto kActionTurnLeft = QLatin1String("turn_left");
constexpr auto kActionPanLeft = QLatin1String("pan_left");
constexpr auto kActionPanRight = QLatin1String("pan_right");
constexpr auto kActionPanUp = QLatin1String("pan_up");
constexpr auto kActionPanDown = QLatin1String("pan_down");
constexpr auto kActionNextPicture = QLatin1String("next_picture");
constexpr auto kActionPreviousPicture = QLatin1String("previous_picture");
constexpr auto kActionFirstPicture = QLatin1String("first_picture");
constexpr auto kActionLastPicture = QLatin1String("last_picture");
constexpr auto kActionTenPicturesOn = QLatin1String("ten_pictures_on");
constexpr auto kActionTenPicturesBack = QLatin1String("ten_pictures_back");
constexpr auto kActionGoTo = QLatin1String("go_to");
constexpr auto kActionStatusBar = QLatin1String("status_bar");
constexpr auto kActionPlayVideo = QLatin1String("play_video");
constexpr auto kActionFullScreen = QLatin1String("full_screen");
constexpr auto kActionShowInFileManager = QLatin1String("show_in_file_manager");
constexpr auto kActionCopyPicture = QLatin1String("copy_picture");
constexpr auto kActionCopyPath = QLatin1String("copy_path");
constexpr auto kActionSettings = QLatin1String("settings");
constexpr auto kActionAbout = QLatin1String("about");
constexpr auto kActionKeyboardShortcuts = QLatin1String("keyboard_shortcuts");
constexpr auto kActionQuit = QLatin1String("quit");
constexpr auto kActionSaveTheRotation = QLatin1String("save_the_rotation");
constexpr auto kActionFolderView = QLatin1String("folder_view");
constexpr auto kActionThumbnailStrip = QLatin1String("thumbnail_strip");
constexpr auto kActionSlideshow = QLatin1String("slideshow");
constexpr auto kActionSlideshowStop = QLatin1String("slideshow_stop");

// **The same physical key, on this keyboard** (7.3.1). The key that gives a
// plus with Shift is the Equal key, and the one that gives a minus with
// Shift is the Underscore key: a person who set Plus means both, and nobody
// would thank us for telling them apart.
Qt::Key theSamePhysicalKey(int which);

// **A key that Shift is needed to type at all.** The character the machine
// reports already says that Shift was down, so the Shift is no part of
// which key it is: a plus is a plus whichever keyboard typed it.
bool shiftIsHowItIsTyped(int which);

// **The key the person just pressed, as the table of chapter 11 holds it.**
// Both of the rules above are applied, so that a key pressed on one
// keyboard is the same key as the one chapter 11 names — otherwise a clash
// with it would go unseen (11.1.2).
QKeySequence theKeyAsTheTableHoldsIt(Qt::KeyboardModifiers held, int key);

// One action and the keys it answers to.
struct KeysOfAnAction
{
    QString action;
    QList<QKeySequence> keys;
};

// **The table of chapter 11**, in the order a person reads it there: what
// every action answers to when nobody has changed anything. It is what
// Restore defaults on that page puts back (11.1.5, 13.5.5.3).
const QVector<KeysOfAnAction> &theKeysChapterElevenLists();

// What that table gives this one action, or nothing where the name is not
// one of ours.
QList<QKeySequence> theDefaultKeysFor(const QString &action);

// Whether this is one of the actions of the table at all.
bool thereIsSuchAnAction(const QString &action);

// The keys of an action, written for the settings and read back from them.
// **Written the portable way and not the way this machine draws them**, so
// that a settings file carried from one machine to another still says the
// same keys (13.2).
QString keysWritten(const QList<QKeySequence> &keys);
QList<QKeySequence> keysFromWritten(const QString &written);

// Every action's keys, as they stand now. The one shape the window, the
// settings and the page all speak in: an action that is not in it answers
// to what chapter 11 lists, and an action in it with no keys at all answers
// to nothing, which is allowed and is how a person switches a key off
// (11.1.3).
using TheKeysNow = QVector<KeysOfAnAction>;

// The keys of one action out of such a table, or the default where it does
// not stand in it.
QList<QKeySequence> theKeysFor(const TheKeysNow &all, const QString &action);

// **Which action already answers this key** (11.1.2), or nothing. A key
// belongs to one action and one only, so this is what the page asks before
// it hands a key over. `exceptThisOne` is the action being given the key,
// which cannot clash with itself.
QString theActionThatAnswers(const TheKeysNow &all,
                             const QKeySequence &key,
                             const QString &exceptThisOne = QString());

// The whole table with the keys of chapter 11 in it, which is where the
// page starts from and what Restore defaults puts back.
TheKeysNow theDefaultsOfChapterEleven();

// The table with what the person has set laid over the defaults: every
// action of chapter 11 stands in it, each with the keys it answers to now.
TheKeysNow theDefaultsWith(const TheKeysNow &theyHaveSet);
