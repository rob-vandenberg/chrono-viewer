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

#include "which_can_be_read.h"

#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_which_can_be_read.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

class TestWhichCanBeRead : public QObject
{
    Q_OBJECT

private slots:
    void a_picture_is_read_and_anything_else_is_not()
    {
        // **The release checks ask which files this copy can read**
        // (17.1.3.3): a picture says yes, and a file that is no picture, a
        // file that is not there and a damaged picture say no, each on its
        // own line in the order given.
        QTemporaryDir folder;
        QVERIFY(folder.isValid());

        const QString picture = folder.filePath(QStringLiteral("picture.png"));
        QImage made(4, 3, QImage::Format_RGB32);
        made.fill(Qt::blue);
        QVERIFY(made.save(picture));

        const QString words = folder.filePath(QStringLiteral("words.png"));
        QFile wordsFile(words);
        QVERIFY(wordsFile.open(QIODevice::WriteOnly));
        wordsFile.write("not a picture at all");
        wordsFile.close();

        const QString damaged = folder.filePath(QStringLiteral("damaged.png"));
        QFile whole(picture);
        QVERIFY(whole.open(QIODevice::ReadOnly));
        const QByteArray half = whole.readAll().left(30);
        QFile damagedFile(damaged);
        QVERIFY(damagedFile.open(QIODevice::WriteOnly));
        damagedFile.write(half);
        damagedFile.close();

        const QString missing = folder.filePath(QStringLiteral("missing.png"));

        const QStringList answers = whichCanBeRead({picture, words, damaged, missing});
        QCOMPARE(answers,
                 QStringList({QStringLiteral("yes\t") + picture,
                              QStringLiteral("no\t") + words,
                              QStringLiteral("no\t") + damaged,
                              QStringLiteral("no\t") + missing}));
    }

    void nothing_given_says_nothing()
    {
        QVERIFY(whichCanBeRead({}).isEmpty());
    }
};

QTEST_MAIN(TestWhichCanBeRead)
#include "test_which_can_be_read.moc"
