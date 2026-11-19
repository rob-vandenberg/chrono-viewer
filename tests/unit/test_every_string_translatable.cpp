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

#include "main_window.h"
#include "settings.h"
#include "settings_window.h"
#include "shortcuts.h"

#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QFile>
#include <QGroupBox>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// test_every_string_translatable.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: Typefaces are names, as languages are: only the program's own is translated
// v1.0.1: The words of the file pickers are gathered for the translator
// v1.0.0: Initial release

namespace {

// **Every string the person can see goes through Qt's translation call**
// (16.7.1, 18.10). A translator is put in use that marks everything it is
// asked to translate; then every text a person can see in the windows is
// read, and a text without the mark never went through the call.
const QString kMark = QStringLiteral("⟦");

class MarkingTranslator : public QTranslator
{
public:
    bool isEmpty() const override { return false; }

    QString translate(const char *, const char *sourceText, const char *, int) const override
    {
        if (sourceText == nullptr || *sourceText == '\0')
            return {};
        return kMark + QString::fromUtf8(sourceText);
    }
};

// Text that is no sentence of ours: nothing at all, nothing but digits,
// signs and spaces, or the name of a key as the Keyboard shortcuts page shows
// it, which is the machine's own naming of a key and not a word of ours.
bool isNoSentence(const QString &text)
{
    const QKeySequence asAKey = QKeySequence::fromString(text, QKeySequence::NativeText);
    if (!asAKey.isEmpty() && asAKey.toString(QKeySequence::NativeText) == text)
        return true;
    for (const QChar c : text) {
        if (c.isLetter())
            return false;
    }
    return true;
}

void look(const QString &where, const QString &text, QStringList &unmarked)
{
    QString shown = text;
    shown.remove(QLatin1Char('&'));
    if (isNoSentence(shown) || shown.contains(kMark))
        return;
    unmarked.append(where + QStringLiteral(": ") + shown);
}

void lookAtTheActions(const QList<QAction *> &actions, QStringList &unmarked)
{
    for (QAction *action : actions) {
        if (action->isSeparator())
            continue;
        look(QStringLiteral("menu entry"), action->text(), unmarked);
        if (action->menu() != nullptr)
            lookAtTheActions(action->menu()->actions(), unmarked);
    }
}

QStringList everyUnmarkedText(QWidget *window)
{
    QStringList unmarked;
    look(QStringLiteral("window title"), window->windowTitle(), unmarked);
    for (QLabel *label : window->findChildren<QLabel *>())
        look(QStringLiteral("label ") + label->objectName(), label->text(), unmarked);
    for (QAbstractButton *button : window->findChildren<QAbstractButton *>())
        look(QStringLiteral("button ") + button->objectName(), button->text(), unmarked);
    for (QGroupBox *box : window->findChildren<QGroupBox *>())
        look(QStringLiteral("group ") + box->objectName(), box->title(), unmarked);
    for (QComboBox *choice : window->findChildren<QComboBox *>()) {
        // The languages are listed each by its own name, deliberately never
        // translated, so a person finds their own language (13.3).
        if (choice->objectName() == QLatin1String("the_language"))
            continue;

        // **Typefaces are names, as languages are**: only the first line,
        // the program's own, is words to translate (13.4.1).
        const bool typefaces = choice->objectName().endsWith(QLatin1String("_typeface"));
        for (int i = 0; i < (typefaces ? qMin(1, choice->count()) : choice->count()); ++i)
            look(QStringLiteral("choice ") + choice->objectName(), choice->itemText(i), unmarked);
    }
    for (QListWidget *list : window->findChildren<QListWidget *>()) {
        for (int i = 0; i < list->count(); ++i)
            look(QStringLiteral("list ") + list->objectName(), list->item(i)->text(), unmarked);
    }
    for (QMenu *menu : window->findChildren<QMenu *>()) {
        look(QStringLiteral("menu"), menu->title(), unmarked);
        lookAtTheActions(menu->actions(), unmarked);
    }
    unmarked.removeDuplicates();
    return unmarked;
}

} // namespace

class TestEveryStringTranslatable : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_folder.isValid());
        qputenv(Settings::settingsFileVariable(), m_folder.filePath(QStringLiteral("settings.ini")).toUtf8());
        QVERIFY(QCoreApplication::installTranslator(&m_translator));
    }

    void cleanupTestCase()
    {
        QCoreApplication::removeTranslator(&m_translator);
        qunsetenv(Settings::settingsFileVariable());
    }

    void every_text_of_the_main_window_is_translatable()
    {
        Settings settings;
        MainWindow window(settings);
        window.show();

        // The marking is really in use: the first menu went through it.
        QVERIFY(window.menuBar()->actions().first()->text().contains(kMark));

        const QStringList unmarked = everyUnmarkedText(&window);
        QVERIFY2(unmarked.isEmpty(), qPrintable(unmarked.join(QLatin1Char('\n'))));
    }

    void every_text_of_the_settings_window_is_translatable()
    {
        // The words of the actions come from the main window, translated
        // there; here they are given already marked.
        QHash<QString, QString> words;
        for (const KeysOfAnAction &one : theDefaultsOfChapterEleven())
            words.insert(one.action, kMark + one.action);

        Settings settings;
        SettingsWindow window(settings, words);
        window.show();
        const QStringList unmarked = everyUnmarkedText(&window);
        QVERIFY2(unmarked.isEmpty(), qPrintable(unmarked.join(QLatin1Char('\n'))));
    }

    // **The words of the file pickers are gathered too** (16.7): they go
    // through a helper of their own, which the gatherer cannot read through,
    // so each is marked where it is written. Without that mark the picker
    // shows them in a translation's language at run time, yet they never
    // reach the file the translator is given.
    void the_words_of_the_pickers_are_gathered_for_the_translator()
    {
        QFile gathered(QStringLiteral(CHRONO_VIEWER_GATHERED_WORDS));
        QVERIFY2(gathered.open(QIODevice::ReadOnly), qPrintable(gathered.fileName()));
        const QString words = QString::fromUtf8(gathered.readAll());
        const qsizetype context = words.indexOf(QStringLiteral("<name>FilePickers</name>"));
        QVERIFY(context >= 0);
        const qsizetype end = words.indexOf(QStringLiteral("</context>"), context);
        const QString pickers = words.mid(context, end - context);
        for (const char *one : {"Open folder", "Open picture", "Include sub-folders", "Choose a player"}) {
            const QString source = QStringLiteral("<source>") + QString::fromUtf8(one) + QStringLiteral("</source>");
            QVERIFY2(pickers.contains(source), one);
        }
    }

private:
    QTemporaryDir m_folder;
    MarkingTranslator m_translator;
};

QTEST_MAIN(TestEveryStringTranslatable)
#include "test_every_string_translatable.moc"
