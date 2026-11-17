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

#include "save_turn.h"

#include "a_sheet.h"

#include <QBuffer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageWriter>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_save_turn.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

QString aPictureIn(const QTemporaryDir &folder, const QString &name, int width, int height, const char *format)
{
    QImage picture(width, height, QImage::Format_RGB32);
    picture.fill(Qt::white);
    picture.setPixel(0, 0, qRgb(255, 0, 0));
    const QString path = folder.filePath(name);
    QImageWriter writer(path, format);
    writer.setQuality(95);
    return writer.write(picture) ? path : QString();
}

QByteArray theBytesOf(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

class TestSaveTurn : public QObject
{
    Q_OBJECT

private slots:
    void a_png_is_written_turned()
    {
        // **Every other format is written again, turned** (7.12.6.2).
        QTemporaryDir folder;
        const QString path = aPictureIn(folder, QStringLiteral("a.png"), 4, 2, "png");
        QVERIFY(!path.isEmpty());
        QCOMPARE(saveTheTurn(path, 1, WhenNotWhole::Ask).kind, SaveTurnAnswer::Kind::Saved);
        const QImage read(path);
        QCOMPARE(read.size(), QSize(2, 4));
        QCOMPARE(read.pixel(1, 0), qRgb(255, 0, 0)); // the top left went to the top right
    }

    void a_png_keeps_its_text_and_its_compression()
    {
        // **Nothing stripped, and nothing grown for nothing** (7.12.6.0,
        // 7.12.6.2): a PNG's text goes with it, and it is written compressed.
        QTemporaryDir folder;
        QImage picture(400, 300, QImage::Format_RGB32);
        picture.fill(Qt::darkGreen);
        picture.setText(QStringLiteral("Title"), QStringLiteral("A green field"));
        const QString path = folder.filePath(QStringLiteral("text.png"));
        QVERIFY(picture.save(path, "png"));
        const qint64 before = QFileInfo(path).size();

        QCOMPARE(saveTheTurn(path, 1, WhenNotWhole::Ask).kind, SaveTurnAnswer::Kind::Saved);
        const QImage read(path);
        QCOMPARE(read.size(), QSize(300, 400));
        QCOMPARE(read.text(QStringLiteral("Title")), QStringLiteral("A green field"));
        QVERIFY2(QFileInfo(path).size() < before * 3,
                 qPrintable(QStringLiteral("%1 bytes became %2").arg(before).arg(QFileInfo(path).size())));
    }

    void a_jpeg_of_whole_blocks_is_turned_without_asking()
    {
        QTemporaryDir folder;
        const QString path = aPictureIn(folder, QStringLiteral("a.jpg"), 64, 48, "jpeg");
        QCOMPARE(saveTheTurn(path, 1, WhenNotWhole::Ask).kind, SaveTurnAnswer::Kind::Saved);
        QCOMPARE(QImage(path).size(), QSize(48, 64));
    }

    void a_jpeg_that_cannot_be_exact_asks_first()
    {
        // **It never trims silently** (7.12.6.1): the person is asked, and
        // their answer is carried out.
        QTemporaryDir folder;
        const QString path = aPictureIn(folder, QStringLiteral("a.jpg"), 60, 44, "jpeg");
        const QByteArray before = theBytesOf(path);

        QCOMPARE(saveTheTurn(path, 1, WhenNotWhole::Ask).kind, SaveTurnAnswer::Kind::AskFirst);
        QCOMPARE(theBytesOf(path), before);
        QCOMPARE(saveTheTurn(path, 1, WhenNotWhole::LeaveIt).kind, SaveTurnAnswer::Kind::LeftAsItWas);
        QCOMPARE(theBytesOf(path), before);
        QCOMPARE(saveTheTurn(path, 1, WhenNotWhole::EncodeAgain).kind, SaveTurnAnswer::Kind::Saved);
        QCOMPARE(QImage(path).size(), QSize(44, 60));
    }

    void a_sheet_is_never_saved_over()
    {
        // **A thumbnail sheet is never saved over** (7.12.4.1), and its
        // block is still there afterwards.
        QTemporaryDir folder;
        const QString path = ASheet::aPictureCarryingOne(folder.path(), QStringLiteral("sheet.png"));
        QVERIFY(!path.isEmpty());
        const QByteArray before = theBytesOf(path);
        const SaveTurnAnswer answer = saveTheTurn(path, 1, WhenNotWhole::Ask);
        QCOMPARE(answer.kind, SaveTurnAnswer::Kind::Refused);
        QVERIFY(answer.why.contains(QStringLiteral("thumbnail sheet")));
        QCOMPARE(theBytesOf(path), before);
    }

    void a_link_is_never_followed()
    {
        QTemporaryDir folder;
        const QString path = aPictureIn(folder, QStringLiteral("a.png"), 4, 2, "png");
        const QString link = folder.filePath(QStringLiteral("link.png"));
        if (!QFile::link(path, link))
            QSKIP("This machine cannot make a link here.");
        const QByteArray before = theBytesOf(path);
        QCOMPARE(saveTheTurn(link, 1, WhenNotWhole::Ask).kind, SaveTurnAnswer::Kind::Refused);
        QCOMPARE(theBytesOf(path), before);
    }

    void a_file_that_is_not_ours_to_write_is_refused()
    {
        QTemporaryDir folder;
        const QString path = aPictureIn(folder, QStringLiteral("a.png"), 4, 2, "png");
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner));
        if (QFileInfo(path).isWritable())
            QSKIP("Whoever runs this may write every file.");
        const QByteArray before = theBytesOf(path);
        QCOMPARE(saveTheTurn(path, 1, WhenNotWhole::Ask).kind, SaveTurnAnswer::Kind::Refused);
        QCOMPARE(theBytesOf(path), before);
        QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }

    void only_a_kind_that_can_be_written_can_be_saved()
    {
        QVERIFY(aTurnCanBeSavedInto(QStringLiteral("/somewhere/a.png")));
        QVERIFY(aTurnCanBeSavedInto(QStringLiteral("/somewhere/A.JPG")));
        QVERIFY(!aTurnCanBeSavedInto(QStringLiteral("/somewhere/a.svg")));
        QVERIFY(!aTurnCanBeSavedInto(QStringLiteral("/somewhere/no-ending")));
    }
};

QTEST_MAIN(TestSaveTurn)
#include "test_save_turn.moc"
