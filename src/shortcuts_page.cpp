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


#include "shortcuts_page.h"

#include "c_message_box.h"
#include "program_scale.h"
#include "scaled_sizes.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// shortcuts_page.cpp 2.0.76

// --- Version history ----------------------------------------------------
// v2.0.76: 12 pixels inside the frame it now scrolls in by itself
// v2.0.74: changed(), CMessageBox, a fixed-size key catcher, names that wrap, 24 pixels between the columns
// v1.0.8: Escape on the first line, greyed, in the owner's words
// v1.0.7: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.6: Several keys of one action stand one under the other
// v1.0.5: The rows are said again in the language just chosen
// v1.0.4: The words of the page as the owner asked for them
// v1.0.3: Nothing in the box that catches a key takes the keyboard, so every key reaches it
// v1.0.2: A key is stored exactly as the table of chapter 11 holds it, so a clash is seen
// v1.0.1: A key Shift is needed to type is stored as the key chapter 11 names
// v1.0.0: Initial release

namespace {

// A key on its own that says nothing until another key is pressed with it.
bool itIsOnlyAModifier(int key)
{
    switch (key) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_Meta:
    case Qt::Key_AltGr:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
    case Qt::Key_unknown:
        return true;
    default:
        return false;
    }
}

} // namespace

CatchAKey::CatchAKey(const QString &forThisAction, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Press the new key"));
    // **A dialog box**: a fixed size, only a close button, and modal
    // (application-requirements.md 2.5); the spacing standard of 2.6.
    setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    setModal(true);

    auto *oneUnderTheOther = new QVBoxLayout(this);
    oneUnderTheOther->setSizeConstraint(QLayout::SetFixedSize);
    chrono_viewer::setScaledMargins(oneUnderTheOther, QMargins(12, 12, 12, 12));
    chrono_viewer::setScaledSpacing(oneUnderTheOther, 24);
    auto *says = new QLabel(tr("Press a key for “%1”").arg(forThisAction), this);
    says->setTextFormat(Qt::PlainText);
    says->setWordWrap(true);
    says->setFocusPolicy(Qt::NoFocus);
    oneUnderTheOther->addWidget(says);

    // **Escape cancels this box and is never caught** (10.1.1), by the
    // owner's word of 20 November 2026: it backs out everywhere in the
    // program and is nobody's to set, and a person who presses it here sees
    // exactly that.
    //
    // **The button never takes the keyboard.** A button that had the
    // focus would answer Space and Return itself, and those keys would
    // then be the two keys in the program a person could not set — Space,
    // which chapter 11 gives to Next picture, among them. Tab would move
    // the focus instead of arriving as a key. Every key of the keyboard
    // reaches this box, because that is the whole of what it is for
    // (13.5.5.1).
    auto *cancel = new QPushButton(tr("Cancel"), this);
    cancel->setObjectName(QStringLiteral("cancel_catching_a_key"));
    cancel->setFocusPolicy(Qt::NoFocus);
    cancel->setAutoDefault(false);
    cancel->setDefault(false);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);

    auto *sideBySide = new QHBoxLayout;
    sideBySide->addStretch(1);
    sideBySide->addWidget(cancel);
    oneUnderTheOther->addLayout(sideBySide);
}

QKeySequence CatchAKey::theKey() const
{
    return m_key;
}

void CatchAKey::keyPressEvent(QKeyEvent *event)
{
    if (itIsOnlyAModifier(event->key())) {
        event->accept();
        return; // nothing has been pressed yet
    }
    if (event->key() == Qt::Key_Escape) {
        event->accept();
        reject();
        return;
    }

    // **Stored as the table of chapter 11 holds it** (`theKeyAsTheTableHoldsIt`):
    // on most keyboards a plus is Shift and the equals key, and the machine
    // reports it as a plus with Shift held, or as the equals key itself.
    // Stored as it arrived, the key a person pressed would be a different
    // key from the one chapter 11 names, and a clash with it would go
    // unseen (7.3.1, 11.1.2).
    m_key = theKeyAsTheTableHoldsIt(event->modifiers(), event->key());
    event->accept();
    accept();
}

ShortcutsPage::ShortcutsPage(const QHash<QString, QString> &theWordsOfActions,
                             const TheKeysNow &asTheyAreNow,
                             QWidget *parent)
    : QWidget(parent)
    , m_words(theWordsOfActions)
    , m_keys(theDefaultsWith(asTheyAreNow))
{
    setObjectName(QStringLiteral("the_keyboard_shortcuts_page"));
    m_rows = new QGridLayout(this);
    m_rows->setColumnStretch(0, 1);
    // 12 pixels inside the frame the list scrolls in (application-requirements.md, section 4 item 3).
    chrono_viewer::setScaledMargins(m_rows, QMargins(12, 12, 12, 12));
    buildTheRows();
}

TheKeysNow ShortcutsPage::theKeysNow() const
{
    return m_keys;
}

void ShortcutsPage::putEveryKeyBack()
{
    m_keys = theDefaultsOfChapterEleven();
    for (const KeysOfAnAction &one : m_keys)
        showTheKeysOf(one.action);
    emit changed();
}

QString ShortcutsPage::theKeysOfActionWritten(const QString &action) const
{
    QStringList written;
    const QList<QKeySequence> keys = theKeysFor(m_keys, action);
    for (const QKeySequence &key : keys)
        written << key.toString(QKeySequence::NativeText);
    return written.join(QLatin1String(", "));
}

void ShortcutsPage::takeTheWordsOfActions(const QHash<QString, QString> &theWordsOfActions)
{
    m_words = theWordsOfActions;

    // Everything the rows hold goes, and is built again in the new words;
    // the keys stay as they stand on the page, changed or not (13.1.3).
    while (QLayoutItem *item = m_rows->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }
    m_keysOf.clear();
    buildTheRows();
}

void ShortcutsPage::buildTheRows()
{
    // **Escape stands on the first line, greyed, fixed** (10.1.1), by the
    // owner's word of 20 November 2026: what it does, and no way to change
    // it or take it off.
    auto *escapeSays = new QLabel(tr("Back, stop slideshow, close thumbnails, exit full screen"), this);
    escapeSays->setObjectName(QStringLiteral("what_escape_does"));
    escapeSays->setTextFormat(Qt::PlainText);
    escapeSays->setWordWrap(true);
    escapeSays->setEnabled(false);
    m_rows->addWidget(escapeSays, 0, 0, Qt::AlignTop);
    auto *escapeKey = new QLabel(QKeySequence(Qt::Key_Escape).toString(QKeySequence::NativeText), this);
    escapeKey->setObjectName(QStringLiteral("the_escape_key"));
    escapeKey->setTextFormat(Qt::PlainText);
    escapeKey->setEnabled(false);
    m_rows->addWidget(escapeKey, 0, 1, Qt::AlignTop);

    int row = 1;
    for (const KeysOfAnAction &one : m_keys) {
        const QString words = m_words.value(one.action);
        if (words.isEmpty())
            continue; // an action this version has not got, or one with no entry of its own

        // **A long name wraps onto more lines** (application-requirements.md
        // 19.2).
        auto *says = new QLabel(words, this);
        says->setTextFormat(Qt::PlainText);
        says->setWordWrap(true);
        m_rows->addWidget(says, row, 0, Qt::AlignTop);

        // The keys of this action stand together in one place, so that the
        // row can be built again on its own when a key is added or taken
        // off. **One key to a line, one under the other**, each with its
        // cross at the right edge of the column, so that every cross on the
        // page stands in one line (13.5.5), by the owner's word.
        auto *keys = new QWidget(this);
        keys->setObjectName(QStringLiteral("the_keys_of_") + one.action);
        auto *oneUnderTheOther = new QGridLayout(keys);
        oneUnderTheOther->setContentsMargins(0, 0, 0, 0);
        oneUnderTheOther->setColumnStretch(0, 1);
        // **24 pixels between the key and its buttons** (19.2 item 7).
        chrono_viewer::whenScaled(keys, [oneUnderTheOther] {
            oneUnderTheOther->setHorizontalSpacing(chrono_viewer::scaledSize(24));
        });
        m_rows->addWidget(keys, row, 1, Qt::AlignTop);
        m_keysOf.insert(one.action, keys);

        // **[ + ] adds another key to that action** (13.5.5.1).
        auto *another = new QToolButton(this);
        another->setText(QStringLiteral("+"));
        another->setObjectName(QStringLiteral("add_a_key_to_") + one.action);
        another->setToolTip(tr("Add another key for “%1”").arg(words));
        const QString action = one.action;
        connect(another, &QToolButton::clicked, this, [this, action] { addAKeyTo(action); });
        m_rows->addWidget(another, row, 2, Qt::AlignTop);

        showTheKeysOf(one.action);
        ++row;
    }
}

void ShortcutsPage::showTheKeysOf(const QString &action)
{
    QWidget *holds = m_keysOf.value(action, nullptr);
    if (holds == nullptr)
        return;

    auto *oneUnderTheOther = qobject_cast<QGridLayout *>(holds->layout());
    if (oneUnderTheOther == nullptr)
        return;

    while (QLayoutItem *old = oneUnderTheOther->takeAt(0)) {
        if (QWidget *widget = old->widget())
            widget->deleteLater();
        delete old;
    }

    const QList<QKeySequence> keys = theKeysFor(m_keys, action);

    // **An action with no keys at all is allowed**, and is how a person
    // switches a key off deliberately (11.1.3). It is said in words, so
    // that an empty row cannot be read as something gone wrong.
    if (keys.isEmpty()) {
        auto *none = new QLabel(tr("no key"), holds);
        none->setTextFormat(Qt::PlainText);
        none->setEnabled(false);
        oneUnderTheOther->addWidget(none, 0, 0);
        return;
    }

    int line = 0;
    for (const QKeySequence &key : keys) {
        auto *says = new QLabel(key.toString(QKeySequence::NativeText), holds);
        says->setTextFormat(Qt::PlainText);
        oneUnderTheOther->addWidget(says, line, 0);

        // **Each key has a way to take it off again** (13.5.5.1).
        auto *off = new QToolButton(holds);
        off->setText(QStringLiteral("×")); // a cross
        off->setToolTip(tr("Remove this key"));
        connect(off, &QToolButton::clicked, this, [this, action, key] { takeThisKeyOff(action, key); });
        oneUnderTheOther->addWidget(off, line, 1);
        ++line;
    }
}

void ShortcutsPage::addAKeyTo(const QString &action)
{
    CatchAKey catching(m_words.value(action), this);
    if (catching.exec() != QDialog::Accepted)
        return;

    const QKeySequence key = catching.theKey();
    if (key.isEmpty())
        return;

    const QList<QKeySequence> already = theKeysFor(m_keys, action);
    if (already.contains(key))
        return; // it already answers to this one

    if (!theKeyMayBeGivenTo(action, key))
        return;

    for (KeysOfAnAction &one : m_keys) {
        if (one.action != action)
            continue;
        one.keys.append(key);
        break;
    }
    showTheKeysOf(action);
    emit changed();
}

void ShortcutsPage::takeThisKeyOff(const QString &action, const QKeySequence &key)
{
    for (KeysOfAnAction &one : m_keys) {
        if (one.action != action)
            continue;
        one.keys.removeAll(key);
        break;
    }
    showTheKeysOf(action);
    emit changed();
}

bool ShortcutsPage::theKeyMayBeGivenTo(const QString &action, const QKeySequence &key)
{
    const QString taken = theActionThatAnswers(m_keys, key, action);
    if (taken.isEmpty())
        return true;

    // **A key that is already taken is said so** (11.1.2), with OK and
    // Cancel. OK gives the key to the new action and takes that one key
    // from the old one, which keeps its other keys.
    CMessageBox asking(this);
    asking.setObjectName(QStringLiteral("the_key_is_already_taken"));
    asking.setIcon(CMessageBox::Question);
    asking.setWindowTitle(tr("Keyboard shortcuts"));
    asking.setText(tr("This key has already been assigned"));
    asking.setInformativeText(tr("%1 is assigned to “%2”. Reassign it to “%3”?")
                                  .arg(key.toString(QKeySequence::NativeText),
                                       m_words.value(taken, taken),
                                       m_words.value(action, action)));
    asking.setStandardButtons(CMessageBox::Ok | CMessageBox::Cancel);
    asking.setDefaultButton(CMessageBox::Cancel);
    if (asking.exec() != CMessageBox::Ok)
        return false; // Cancel changes nothing

    for (KeysOfAnAction &one : m_keys) {
        if (one.action != taken)
            continue;
        one.keys.removeAll(key);
        break;
    }
    showTheKeysOf(taken);
    return true;
}
