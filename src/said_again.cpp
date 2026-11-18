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

#include "said_again.h"

#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QGroupBox>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QStringList>
#include <QVariantMap>

// --- Version ------------------------------------------------------------
// said_again.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// The names the remembered words are kept under, on the object itself, so
// that they go with it and nothing has to be told when it goes. Read by a
// machine, never translated (16.7.4).
const char *const kText = "said_again_text";
const char *const kToolTip = "said_again_tool_tip";
const char *const kWindowTitle = "said_again_window_title";
const char *const kItems = "said_again_items";

const char *propertyFor(SaidAgain::Where where)
{
    switch (where) {
    case SaidAgain::Where::ToolTip:
        return kToolTip;
    case SaidAgain::Where::WindowTitle:
        return kWindowTitle;
    case SaidAgain::Where::Text:
        break;
    }
    return kText;
}

QString inTheLanguageInUse(const QStringList &remembered)
{
    if (remembered.size() != 2)
        return QString();
    return QCoreApplication::translate(remembered.at(0).toUtf8().constData(),
                                       remembered.at(1).toUtf8().constData());
}

void putTheText(QObject *object, const QString &words)
{
    if (auto *menu = qobject_cast<QMenu *>(object))
        menu->setTitle(words);
    else if (auto *group = qobject_cast<QGroupBox *>(object))
        group->setTitle(words);
    else if (auto *button = qobject_cast<QAbstractButton *>(object))
        button->setText(words);
    else if (auto *label = qobject_cast<QLabel *>(object))
        label->setText(words);
    else if (auto *action = qobject_cast<QAction *>(object))
        action->setText(words);
}

void put(QObject *object, SaidAgain::Where where, const QString &words)
{
    switch (where) {
    case SaidAgain::Where::ToolTip:
        if (auto *widget = qobject_cast<QWidget *>(object))
            widget->setToolTip(words);
        else if (auto *action = qobject_cast<QAction *>(object))
            action->setToolTip(words);
        return;
    case SaidAgain::Where::WindowTitle:
        if (auto *widget = qobject_cast<QWidget *>(object))
            widget->setWindowTitle(words);
        return;
    case SaidAgain::Where::Text:
        putTheText(object, words);
        return;
    }
}

void rememberAnItem(QObject *holder, int index, const char *context, const char *source)
{
    QVariantMap items = holder->property(kItems).toMap();
    items.insert(QString::number(index), QStringList{QString::fromUtf8(context), QString::fromUtf8(source)});
    holder->setProperty(kItems, items);
}

void sayTheItemsAgain(QObject *holder)
{
    const QVariantMap items = holder->property(kItems).toMap();
    auto *box = qobject_cast<QComboBox *>(holder);
    auto *list = qobject_cast<QListWidget *>(holder);
    for (auto one = items.constBegin(); one != items.constEnd(); ++one) {
        const int index = one.key().toInt();
        const QString words = inTheLanguageInUse(one.value().toStringList());
        if (box != nullptr && index < box->count())
            box->setItemText(index, words);
        else if (list != nullptr && index < list->count())
            list->item(index)->setText(words);
    }
}

void sayItAgain(QObject *object)
{
    for (const SaidAgain::Where where : {SaidAgain::Where::Text, SaidAgain::Where::ToolTip,
                                         SaidAgain::Where::WindowTitle}) {
        const QVariant remembered = object->property(propertyFor(where));
        if (remembered.isValid())
            put(object, where, inTheLanguageInUse(remembered.toStringList()));
    }
    if (object->property(kItems).isValid())
        sayTheItemsAgain(object);
}

} // namespace

namespace SaidAgain {

void say(QObject *object, const char *context, const char *source, Where where)
{
    if (object == nullptr)
        return;
    const QStringList remembered{QString::fromUtf8(context), QString::fromUtf8(source)};
    object->setProperty(propertyFor(where), remembered);
    put(object, where, inTheLanguageInUse(remembered));
}

void sayItem(QComboBox *box, int index, const char *context, const char *source)
{
    if (box == nullptr || index < 0 || index >= box->count())
        return;
    rememberAnItem(box, index, context, source);
    box->setItemText(index, QCoreApplication::translate(context, source));
}

void sayItem(QListWidget *list, int row, const char *context, const char *source)
{
    if (list == nullptr || row < 0 || row >= list->count())
        return;
    rememberAnItem(list, row, context, source);
    list->item(row)->setText(QCoreApplication::translate(context, source));
}

void sayEverythingAgain(QObject *top)
{
    if (top == nullptr)
        return;
    sayItAgain(top);
    const QList<QObject *> under = top->findChildren<QObject *>();
    for (QObject *one : under)
        sayItAgain(one);
}

} // namespace SaidAgain
