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

#include "shortcuts.h"

#include <QDialog>
#include <QHash>
#include <QKeySequence>
#include <QString>
#include <QWidget>

// --- Version ------------------------------------------------------------
// shortcuts_page.h 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: changed()
// v1.0.2: The rows are said again in the language just chosen
// v1.0.1: The words of the page as the owner asked for them
// v1.0.0: Initial release

class QGridLayout;

// **The box that catches a key** (13.5.5.1): a key is changed by pressing
// the new one, not by typing its name. It takes the next key the person
// presses, whatever it is — Escape included, which is a key of chapter 11
// like any other — so it is left with a Cancel button for the mouse and
// Escape does not close it.
class CatchAKey : public QDialog
{
    Q_OBJECT

public:
    explicit CatchAKey(const QString &forThisAction, QWidget *parent);

    // The key that was pressed, or nothing where the box was cancelled.
    QKeySequence theKey() const;

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    QKeySequence m_key;
};

// **The Keyboard shortcuts page** (13.5.5): every action of chapter 11 on
// its own row, with the keys it answers to and the words it is known by —
// the same words as its menu entry, so the two can never drift apart.
//
// Nothing here touches the settings: the page holds what the person has
// built and the settings window writes it when OK is pressed (13.7).
class ShortcutsPage : public QWidget
{
    Q_OBJECT

public:
    // `theWordsOfActions` is the words of each action's own menu entry, by
    // the name a machine reads. An action with no words is not shown at
    // all: it would be a row a person could not read.
    ShortcutsPage(const QHash<QString, QString> &theWordsOfActions,
                  const TheKeysNow &asTheyAreNow,
                  QWidget *parent = nullptr);

    // What the page holds now, which is what OK writes.
    TheKeysNow theKeysNow() const;

    // **Restore defaults on this page puts every key back** to what chapter
    // 11 lists (13.5.5.3). Like every other change here it takes effect
    // when OK is pressed, so Restore defaults and then Cancel changes
    // nothing.
    void putEveryKeyBack();

    // **The words of the actions in the language just chosen** (13.3): every
    // row is built again in them, with the keys as they stand on the page.
    void takeTheWordsOfActions(const QHash<QString, QString> &theWordsOfActions);

    // For the tests: the one row of this action, and what it shows.
    QString theKeysOfActionWritten(const QString &action) const;

signals:
    // A key was added or taken off, or every key was put back.
    void changed();

private:
    void buildTheRows();
    void showTheKeysOf(const QString &action);
    void addAKeyTo(const QString &action);
    void takeThisKeyOff(const QString &action, const QKeySequence &key);

    // **A key belongs to one action and one only** (11.1.2). Where the key
    // is already taken this asks, and on OK takes that one key from the old
    // action, which keeps its others. False means the person said Cancel
    // and nothing changes.
    bool theKeyMayBeGivenTo(const QString &action, const QKeySequence &key);

    QHash<QString, QString> m_words;
    TheKeysNow m_keys;
    QGridLayout *m_rows = nullptr;

    // The widget each action's keys stand in, so that one row can be built
    // again without the whole page being built again.
    QHash<QString, QWidget *> m_keysOf;
};
