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


#include "places_here.h"
#include "this_pc.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QListView>
#include <QSplitter>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>
#include <QTextStream>

// --- Version ------------------------------------------------------------
// test_places_here.cpp 1.0.1

// --- Version history ----------------------------------------------------
// v1.0.1: This PC and the drives on Windows, / on Linux, and the name This PC
// v1.0.0: Initial release

// **The places a picker shows down its left side** (6.5.1.1): read from the
// desktop's own list where there is one. Every one of these writes its own
// file, so none of them depends on what the machine they run on happens to
// have in it (OR-11).
class TestPlacesHere : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_folder;
    int m_number = 0;

    QString aFileHolding(const QString &what)
    {
        const QString where = m_folder.filePath(QStringLiteral("places-%1.xbel").arg(++m_number));
        QFile file(where);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            return QString();
        QTextStream out(&file);
        out << what;
        file.close();
        return where;
    }

    // A list of the shape the desktops of this system write, with one
    // bookmark for every place given.
    static QString aListOf(const QStringList &places)
    {
        QString all = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<xbel>\n");
        for (const QString &one : places) {
            all += QStringLiteral(" <bookmark href=\"%1\">\n  <title>A place</title>\n"
                                  "  <info>\n   <metadata owner=\"http://www.kde.org\">\n"
                                  "    <ID>1/1</ID>\n    <isSystemItem>true</isSystemItem>\n"
                                  "   </metadata>\n  </info>\n </bookmark>\n")
                       .arg(one);
        }
        all += QStringLiteral("</xbel>\n");
        return all;
    }

    static QStringList asPaths(const QList<QUrl> &places)
    {
        QStringList paths;
        for (const QUrl &one : places)
            paths << one.toLocalFile();
        return paths;
    }

private slots:
    void init()
    {
        QVERIFY(m_folder.isValid());
    }

    void only_the_places_that_are_folders_on_this_machine_are_kept()
    {
        // **A folder is broader than a folder of this system's own making**:
        // one mounted here from a cloud drive is an ordinary path and is
        // kept. What the desktop names by a protocol of its own — the
        // trash, the recently used, a share over the network — is not a
        // folder this program can open and is left out.
        const QString file = aFileHolding(aListOf({QStringLiteral("file:///home/someone"),
                                                   QStringLiteral("file:///home/someone/Pictures"),
                                                   QStringLiteral("file:///home/someone/pCloudDrive/"),
                                                   QStringLiteral("trash:/"),
                                                   QStringLiteral("recentlyused:/files"),
                                                   QStringLiteral("remote:/"),
                                                   QStringLiteral("net://a-machine/C$"),
                                                   QStringLiteral("sftp://somewhere.example/")}));
        QVERIFY(!file.isEmpty());

        // In the order the file holds them, which is the order the person
        // put them in.
        QCOMPARE(asPaths(PlacesHere::thePlacesInThisFile(file)),
                 QStringList({QStringLiteral("/home/someone"),
                              QStringLiteral("/home/someone/Pictures"),
                              QStringLiteral("/home/someone/pCloudDrive")}));
    }

    void a_place_the_person_hid_is_left_out()
    {
        // The desktop writes what the person hid in among its own notes
        // about that place. A place hidden in their file manager has no
        // business standing in ours.
        const QString file = aFileHolding(QStringLiteral(
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<xbel>\n"
            " <bookmark href=\"file:///home/someone/Music\">\n  <title>Music</title>\n"
            "  <info>\n   <metadata owner=\"http://www.kde.org\">\n"
            "    <IsHidden>true</IsHidden>\n   </metadata>\n  </info>\n </bookmark>\n"
            " <bookmark href=\"file:///home/someone/Pictures\">\n  <title>Pictures</title>\n"
            "  <info>\n   <metadata owner=\"http://www.kde.org\">\n"
            "    <IsHidden>false</IsHidden>\n   </metadata>\n  </info>\n </bookmark>\n"
            "</xbel>\n"));
        QVERIFY(!file.isEmpty());

        QCOMPARE(asPaths(PlacesHere::thePlacesInThisFile(file)),
                 QStringList({QStringLiteral("/home/someone/Pictures")}));
    }

    void the_same_place_written_twice_stands_once()
    {
        const QString file = aFileHolding(aListOf({QStringLiteral("file:///home/someone/Pictures"),
                                                   QStringLiteral("file:///home/someone/Pictures/"),
                                                   QStringLiteral("file:///home/someone/Pictures")}));
        QCOMPARE(asPaths(PlacesHere::thePlacesInThisFile(file)),
                 QStringList({QStringLiteral("/home/someone/Pictures")}));
    }

    void a_file_that_is_not_there_gives_nothing()
    {
        QVERIFY(PlacesHere::thePlacesInThisFile(m_folder.filePath(QStringLiteral("no-such-file.xbel")))
                    .isEmpty());
        QVERIFY(PlacesHere::thePlacesInThisFile(QString()).isEmpty());
    }

    void a_file_that_is_not_a_list_of_places_gives_nothing()
    {
        // A file from outside is a stranger's writing (OR-4): it fails by
        // itself and nothing else notices.
        QVERIFY(PlacesHere::thePlacesInThisFile(aFileHolding(QStringLiteral("not xml at all <<<")))
                    .isEmpty());
        QVERIFY(PlacesHere::thePlacesInThisFile(aFileHolding(QString())).isEmpty());
        QVERIFY(PlacesHere::thePlacesInThisFile(
                    aFileHolding(QStringLiteral("<?xml version=\"1.0\"?>\n<xbel></xbel>\n")))
                    .isEmpty());

        // A bookmark with no href at all is no place.
        QVERIFY(PlacesHere::thePlacesInThisFile(
                    aFileHolding(QStringLiteral("<xbel>\n <bookmark><title>Nowhere</title></bookmark>\n</xbel>")))
                    .isEmpty());
    }

    void a_file_far_too_large_to_be_a_list_of_places_is_not_read()
    {
        // The numbers in a file from outside never decide how much room a
        // reader takes (14.3.1): a list of places is small, and anything
        // past a megabyte is damaged or is not a list of places at all.
        QStringList many;
        for (int i = 0; i < 20000; ++i)
            many << QStringLiteral("file:///home/someone/folder-%1").arg(i);
        const QString file = aFileHolding(aListOf(many));
        QVERIFY(QFileInfo(file).size() > 1024 * 1024);
        QVERIFY(PlacesHere::thePlacesInThisFile(file).isEmpty());
    }

    void a_list_longer_than_a_sidebar_holds_is_cut()
    {
        QStringList many;
        for (int i = 0; i < 200; ++i)
            many << QStringLiteral("file:///home/someone/folder-%1").arg(i);
        const QList<QUrl> places = PlacesHere::thePlacesInThisFile(aFileHolding(aListOf(many)));
        QCOMPARE(places.size(), 60);
        QCOMPARE(places.first().toLocalFile(), QStringLiteral("/home/someone/folder-0"));
    }

    void the_usual_places_are_this_persons_own_folders()
    {
        // What a machine that keeps no such list shows, Windows among them.
        const QList<QUrl> usual = PlacesHere::theUsualPlaces();
        QVERIFY(!usual.isEmpty());
        for (const QUrl &one : usual) {
            QVERIFY(one.isLocalFile());
            QVERIFY(!one.toLocalFile().isEmpty());
        }

        // The home folder is there, and nothing stands twice.
        const QStringList paths = asPaths(usual);
        QVERIFY(paths.contains(QDir::homePath()));
        QCOMPARE(paths.size(), QSet<QString>(paths.begin(), paths.end()).size());
    }

    void a_picker_is_never_given_nothing_at_all()
    {
        // Whatever this machine keeps or does not keep, the pickers are
        // given places: the desktop's own list, or the usual folders.
        const QList<QUrl> places = PlacesHere::everyPlaceAPickerShows();
        QVERIFY(!places.isEmpty());
        for (const QUrl &one : places)
            QVERIFY(one.isLocalFile());
    }

    void the_list_begins_at_the_top_of_the_machine()
    {
        // By the owner's word of 17 November 2026: a picker always has a way
        // to the top of the machine, first in its list.
        const QList<QUrl> places = PlacesHere::everyPlaceAPickerShows();
        QVERIFY(!places.isEmpty());
#ifdef Q_OS_WIN
        // This PC first, then the person's own folders, then every drive.
        QCOMPARE(places.first(), PlacesHere::theWholeComputer());
        const QList<QUrl> usual = PlacesHere::theUsualPlaces();
        const QList<QUrl> drives = PlacesHere::theDrives();
        QVERIFY(!drives.isEmpty());
        QCOMPARE(places.size(), 1 + usual.size() + drives.size());
        QCOMPARE(places.mid(1, usual.size()), usual);
        QCOMPARE(places.mid(1 + usual.size()), drives);
#else
        // / first, and only once, whatever the desktop's own list holds.
        QCOMPARE(places.first().toLocalFile(), QStringLiteral("/"));
        QCOMPARE(asPaths(places).count(QStringLiteral("/")), 1);
#endif
    }

    void the_whole_machine_is_called_this_pc()
    {
        // Qt names the entry for the whole machine itself; the renaming
        // answers that one word, and leaves every other word alone.
        ThisPc thisPc;
        QVERIFY(QCoreApplication::installTranslator(&thisPc));

        QFileDialog picker;
        picker.setOption(QFileDialog::DontUseNativeDialog, true);
        picker.setSidebarUrls({PlacesHere::theWholeComputer(), QUrl::fromLocalFile(QDir::homePath())});
        auto *side = picker.findChild<QListView *>(QStringLiteral("sidebar"));
        QVERIFY(side != nullptr);
        const QString shown = side->model()->index(0, 0).data().toString();
        const QString another = QCoreApplication::translate("QFileSystemModel", "Name");

        QVERIFY(QCoreApplication::removeTranslator(&thisPc));
        QCOMPARE(shown, QStringLiteral("This PC"));
        QCOMPARE(another, QStringLiteral("Name"));
    }

    void the_places_open_as_wide_as_the_widest_of_them()
    {
        // By the owner's word of 17 November 2026: no name in the list is
        // cut off, and the list never takes more than a third of the picker.
        QFileDialog picker;
        picker.setOption(QFileDialog::DontUseNativeDialog, true);
        picker.setSidebarUrls({QUrl::fromLocalFile(QDir::homePath()),
                               QUrl::fromLocalFile(QDir::tempPath())});
        picker.resize(1200, 700);
        PlacesHere::showEveryPlaceWhole(picker);
        picker.show();
        QVERIFY(QTest::qWaitForWindowExposed(&picker));

        auto *places = picker.findChild<QListView *>(QStringLiteral("sidebar"));
        auto *divider = picker.findChild<QSplitter *>(QStringLiteral("splitter"));
        QVERIFY(places != nullptr && divider != nullptr);
        QVERIFY(places->width() >= places->sizeHintForColumn(0) + 2 * places->frameWidth());
        QVERIFY(places->width() <= divider->width() / 3 + 1);
    }

    void the_places_never_take_more_than_a_third_of_a_narrow_picker()
    {
        QFileDialog picker;
        picker.setOption(QFileDialog::DontUseNativeDialog, true);
        picker.setSidebarUrls({QUrl::fromLocalFile(QDir::homePath() + QStringLiteral("/a-folder-with-a-very-long-name-indeed-that-goes-on-and-on"))});
        picker.resize(500, 400);
        PlacesHere::showEveryPlaceWhole(picker);
        picker.show();
        QVERIFY(QTest::qWaitForWindowExposed(&picker));

        auto *places = picker.findChild<QListView *>(QStringLiteral("sidebar"));
        auto *divider = picker.findChild<QSplitter *>(QStringLiteral("splitter"));
        QVERIFY(places != nullptr && divider != nullptr);
        QVERIFY(places->width() <= divider->width() / 3 + 1);
    }

    void where_the_desktop_keeps_its_places_is_a_file_of_this_persons_own()
    {
        const QString where = PlacesHere::whereTheDesktopKeepsItsPlaces();
#ifdef Q_OS_WIN
        // Windows keeps no such list for anybody to read.
        QVERIFY(where.isEmpty());
#else
        QVERIFY(!where.isEmpty());
        QVERIFY(where.endsWith(QStringLiteral("user-places.xbel")));

        // Under this person's own folder, and nowhere else.
        QVERIFY(where.startsWith(QDir::homePath()));
#endif
    }
};

QTEST_MAIN(TestPlacesHere)
#include "test_places_here.moc"
