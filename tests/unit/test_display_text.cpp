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

#include "display_text.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_display_text.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class TestDisplayText : public QObject
{
    Q_OBJECT

private slots:
    void an_ordinary_name_is_left_alone();
    void the_characters_that_move_text_about_are_dropped();
    void a_very_long_name_is_cut_with_an_ellipsis();
    void a_name_holding_mark_up_keeps_its_characters();
};

void TestDisplayText::an_ordinary_name_is_left_alone()
{
    const QString name = QStringLiteral("holiday-0012.jpg");
    QCOMPARE(textForDisplay(name), name);
}

void TestDisplayText::the_characters_that_move_text_about_are_dropped()
{
    QString name = QStringLiteral("one");
    name.append(QChar(u'\n'));
    name.append(QStringLiteral("two"));
    name.append(QChar(u'\t'));
    name.append(QChar(0x202E)); // right-to-left override
    name.append(QStringLiteral("three"));
    name.append(QChar(0x0000)); // the dangerous one

    QCOMPARE(textForDisplay(name), QStringLiteral("onetwothree"));
}

void TestDisplayText::a_very_long_name_is_cut_with_an_ellipsis()
{
    const QString name(5000, QChar(u'a'));
    const QString shown = textForDisplay(name);

    QCOMPARE(shown.size(), kLongestShownText);
    QCOMPARE(shown.at(shown.size() - 1), QChar(0x2026));
}

void TestDisplayText::a_name_holding_mark_up_keeps_its_characters()
{
    // Nothing is stripped here: what keeps mark-up from acting is that the
    // place it is shown in treats it as plain text (14.10).
    const QString name = QStringLiteral("<b>not bold</b> <a href=\"x\">not a link</a>.png");
    QCOMPARE(textForDisplay(name), name);
}

QTEST_APPLESS_MAIN(TestDisplayText)

#include "test_display_text.moc"
