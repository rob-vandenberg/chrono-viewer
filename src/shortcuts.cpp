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


#include "shortcuts.h"

#include <QHash>

// --- Version ------------------------------------------------------------
// shortcuts.cpp 1.0.11

// --- Version history ----------------------------------------------------
// v1.0.11: Full screen toggle, Thumbnails, Thumbnail strip, Slideshow start/pause, Slideshow stop, in that order
// v1.0.10: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.9: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.8: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.7: The thumbnail strip, on T
// v1.0.6: The folder view, on Shift+T (9.1)
// v1.0.5: Save the rotation, on Ctrl+S
// v1.0.4: Play video, on both Enter keys
// v1.0.3: F1 opens About, and Keyboard shortcuts answers to no key
// v1.0.2: The two rules about one physical key live here, where both sides ask them
// v1.0.1: One key never answers two actions, whatever a settings file says
// v1.0.0: Initial release

namespace {

// How several keys of one action are written as one piece of text for the
// settings. Qt's own two calls are used, so the writing and the reading can
// never disagree.
const QString &between()
{
    static const QString it = QStringLiteral("; ");
    return it;
}

} // namespace

Qt::Key theSamePhysicalKey(int which)
{
    switch (which) {
    case Qt::Key_Equal:
        return Qt::Key_Plus;
    case Qt::Key_Underscore:
        return Qt::Key_Minus;
    default:
        return Qt::Key(which);
    }
}

bool shiftIsHowItIsTyped(int which)
{
    switch (which) {
    case Qt::Key_Plus:
    case Qt::Key_Minus:
    case Qt::Key_Equal:
    case Qt::Key_Underscore:
        return true;
    default:
        return false;
    }
}

QKeySequence theKeyAsTheTableHoldsIt(Qt::KeyboardModifiers held, int key)
{
    Qt::KeyboardModifiers theOnesThatSay = held
                                           & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier
                                              | Qt::MetaModifier);
    if (shiftIsHowItIsTyped(key))
        theOnesThatSay &= ~Qt::ShiftModifier;
    return QKeySequence(QKeyCombination(theOnesThatSay, theSamePhysicalKey(key)));
}

const QVector<KeysOfAnAction> &theKeysChapterElevenLists()
{
    // **The table of chapter 11, in its own order.** The order is the one a
    // person reads there, and it is the order the Keyboard shortcuts page
    // shows (13.5.5).
    static const QVector<KeysOfAnAction> table = {
        // **Space is the slideshow's**, by the owner's word of 19 November
        // 2026 (10.7.1); Next picture keeps Right.
        {kActionNextPicture, {QKeySequence(Qt::Key_Right)}},
        {kActionPreviousPicture, {QKeySequence(Qt::Key_Left), QKeySequence(Qt::Key_Backspace)}},
        {kActionTenPicturesOn, {QKeySequence(Qt::Key_PageDown)}},
        {kActionTenPicturesBack, {QKeySequence(Qt::Key_PageUp)}},
        {kActionFirstPicture, {QKeySequence(Qt::Key_Home)}},
        {kActionLastPicture, {QKeySequence(Qt::Key_End)}},
        {kActionGoTo, {QKeySequence(Qt::CTRL | Qt::Key_G)}},
        {kActionZoomIn, {QKeySequence(Qt::Key_Plus), QKeySequence(Qt::Key_Up)}},
        {kActionZoomOut, {QKeySequence(Qt::Key_Minus), QKeySequence(Qt::Key_Down)}},
        {kActionResetTheView, {QKeySequence(Qt::CTRL | Qt::Key_0)}},
        {kActionActualSize, {QKeySequence(Qt::CTRL | Qt::Key_1)}},
        {kActionFitToWindow, {QKeySequence(Qt::CTRL | Qt::Key_2)}},
        {kActionPanLeft, {QKeySequence(Qt::CTRL | Qt::Key_Left)}},
        {kActionPanRight, {QKeySequence(Qt::CTRL | Qt::Key_Right)}},
        {kActionPanUp, {QKeySequence(Qt::CTRL | Qt::Key_Up)}},
        {kActionPanDown, {QKeySequence(Qt::CTRL | Qt::Key_Down)}},
        {kActionTurnRight, {QKeySequence(Qt::Key_R)}},
        {kActionTurnLeft, {QKeySequence(Qt::SHIFT | Qt::Key_R)}},
        {kActionFullScreen, {QKeySequence(Qt::Key_F11)}},
        {kActionFolderView, {QKeySequence(Qt::SHIFT | Qt::Key_T)}},
        {kActionThumbnailStrip, {QKeySequence(Qt::Key_T)}},
        {kActionSlideshow, {QKeySequence(Qt::Key_Space)}},
        {kActionSlideshowStop, {QKeySequence(Qt::Key_S)}},
        {kActionStatusBar, {QKeySequence(Qt::CTRL | Qt::Key_I)}},

        // **Play the video this picture carries, from its beginning**, on
        // Ctrl+Enter, by the owner's word of 19 November 2026: in the
        // picture and in Thumbnails view alike, which leaves Enter free to
        // open a picture there. Both Enter keys, because a keyboard has two
        // of them and a program has to answer them apart: the one above the
        // right Shift and the one on the number pad.
        {kActionPlayVideo, {QKeySequence(Qt::CTRL | Qt::Key_Return), QKeySequence(Qt::CTRL | Qt::Key_Enter)}},
        {kActionOpenPicture, {QKeySequence(Qt::CTRL | Qt::Key_O)}},
        {kActionOpenFolder, {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O)}},
        {kActionSaveTheRotation, {QKeySequence(Qt::CTRL | Qt::Key_S)}},
        {kActionShowInFileManager, {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_E)}},
        {kActionCopyPicture, {QKeySequence(Qt::CTRL | Qt::Key_C)}},
        {kActionCopyPath, {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C)}},
        {kActionSettings, {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P)}},
        // **Keyboard shortcuts answers to nothing to begin with**, by the
        // owner's word of 17 November 2026: F1 opens the About box
        // instead. The entry is still in the Help menu, and a person who
        // wants a key for it gives it one here (11.1.3 allows an action
        // with none).
        {kActionKeyboardShortcuts, {}},

        // **F1 opens About**, until there is a Help for it to open.
        {kActionAbout, {QKeySequence(Qt::Key_F1)}},
        {kActionQuit, {QKeySequence(Qt::CTRL | Qt::Key_Q)}},
    };
    return table;
}

QList<QKeySequence> theDefaultKeysFor(const QString &action)
{
    const QVector<KeysOfAnAction> &table = theKeysChapterElevenLists();
    for (const KeysOfAnAction &one : table) {
        if (one.action == action)
            return one.keys;
    }
    return {};
}

bool thereIsSuchAnAction(const QString &action)
{
    const QVector<KeysOfAnAction> &table = theKeysChapterElevenLists();
    for (const KeysOfAnAction &one : table) {
        if (one.action == action)
            return true;
    }
    return false;
}

QString keysWritten(const QList<QKeySequence> &keys)
{
    QStringList written;
    written.reserve(keys.size());
    for (const QKeySequence &key : keys) {
        const QString one = key.toString(QKeySequence::PortableText);
        if (!one.isEmpty())
            written << one;
    }
    return written.join(between());
}

QList<QKeySequence> keysFromWritten(const QString &written)
{
    QList<QKeySequence> keys;
    if (written.trimmed().isEmpty())
        return keys;

    // A settings file may have been written by hand (13.8), so a part that
    // is no key at all is left out rather than kept as a key that answers
    // to nothing.
    const QStringList parts = written.split(between(), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        const QKeySequence key(part.trimmed(), QKeySequence::PortableText);
        if (!key.isEmpty() && !keys.contains(key))
            keys.append(key);
    }
    return keys;
}

QList<QKeySequence> theKeysFor(const TheKeysNow &all, const QString &action)
{
    for (const KeysOfAnAction &one : all) {
        if (one.action == action)
            return one.keys;
    }
    return theDefaultKeysFor(action);
}

QString theActionThatAnswers(const TheKeysNow &all,
                             const QKeySequence &key,
                             const QString &exceptThisOne)
{
    if (key.isEmpty())
        return QString();

    for (const KeysOfAnAction &one : all) {
        if (one.action == exceptThisOne)
            continue;
        if (one.keys.contains(key))
            return one.action;
    }
    return QString();
}

TheKeysNow theDefaultsOfChapterEleven()
{
    return theKeysChapterElevenLists();
}

TheKeysNow theDefaultsWith(const TheKeysNow &theyHaveSet)
{
    // Every action of chapter 11 stands in the answer, in the chapter's own
    // order, with the keys the person set where they set any and the
    // chapter's where they did not. An action they emptied stands in it
    // with no keys, which is the point of 11.1.3.
    QHash<QString, QList<QKeySequence>> set;
    for (const KeysOfAnAction &one : theyHaveSet)
        set.insert(one.action, one.keys);

    TheKeysNow all = theKeysChapterElevenLists();
    for (KeysOfAnAction &one : all) {
        const auto found = set.constFind(one.action);
        if (found != set.constEnd())
            one.keys = *found;
    }

    // **The program never ends up with one key on two actions, because then
    // neither would work and nothing on the screen would say why** (11.1.2).
    // The settings window holds to that rule as a person changes keys — but
    // a settings file can be written by hand, or come from a newer version,
    // and a key given to one action there would otherwise sit beside the
    // same key still standing as another action's default (13.8).
    //
    // **What the person set wins**, and the key is taken from the action
    // that only had it by default; where two actions were both set to it,
    // the first in the chapter's own order keeps it, so the answer never
    // depends on the order a file happened to be written in.
    QHash<QKeySequence, QString> whoAnswers;
    for (KeysOfAnAction &one : all) {
        if (!set.contains(one.action))
            continue;
        QList<QKeySequence> theirs;
        for (const QKeySequence &key : one.keys) {
            if (whoAnswers.contains(key))
                continue; // another action they set already answers to it
            whoAnswers.insert(key, one.action);
            theirs.append(key);
        }
        one.keys = theirs;
    }
    for (KeysOfAnAction &one : all) {
        if (set.contains(one.action))
            continue;
        QList<QKeySequence> left;
        for (const QKeySequence &key : one.keys) {
            if (whoAnswers.contains(key))
                continue; // the person gave this key to another action
            whoAnswers.insert(key, one.action);
            left.append(key);
        }
        one.keys = left;
    }

    return all;
}
