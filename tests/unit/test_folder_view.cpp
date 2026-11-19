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

#include "folder_view.h"

#include "folder_model.h"
#include "thumbnail_cache.h"
#include "thumbnail_maker.h"
#include "thumbnail_rows.h"

#include <QAbstractItemView>
#include <QFileInfo>
#include <QHeaderView>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>
#include <QWheelEvent>

// --- Version ------------------------------------------------------------
// test_folder_view.cpp 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: Rows as tall as their pictures, on black or white blocks, the shapes read first
// v1.0.2: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
// v1.0.1: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.0: Initial release

namespace {

FolderEntry anEntry(const QString &path)
{
    const QFileInfo info(path);
    FolderEntry entry;
    entry.path = path;
    entry.name = info.fileName();
    entry.ending = info.suffix().toLower();
    entry.changed = info.lastModified();
    entry.size = info.size();
    return entry;
}

QList<FolderEntry> somePictures(const QTemporaryDir &folder, int howMany)
{
    QList<FolderEntry> entries;
    for (int which = 0; which < howMany; ++which) {
        QImage made(120, 80, QImage::Format_RGB32);
        made.fill(QColor(which * 10 % 255, 90, 160));
        const QString path = folder.filePath(QStringLiteral("picture%1.png").arg(which, 3, 10, QLatin1Char('0')));
        made.save(path, "PNG");
        entries.append(anEntry(path));
    }
    return entries;
}

void sendAKey(QWidget *to, int key, Qt::KeyboardModifiers held = Qt::NoModifier)
{
    QTest::keyClick(to, Qt::Key(key), held);
}

} // namespace

class TestFolderView : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void the_four_shapes_and_their_sizes();
    void ctrl_wheel_steps_no_further_than_either_end();
    void the_folder_is_shown_and_the_picture_selected();
    void the_keys_that_move_and_ctrl_enter_that_opens();
    void every_other_key_goes_on_to_the_window();
    void a_click_on_a_heading_asks_for_that_order();
    void ctrl_wheel_over_the_view_asks_for_a_step();
    void the_dimensions_column_shows_only_when_it_is_on();
    void the_line_of_5_5_while_nothing_is_open();
    void the_thumbnails_arrive_for_what_is_on_the_screen();
    void a_file_that_failed_is_asked_for_again_once_it_has_changed();
    void a_wide_picture_stands_at_the_bottom_of_a_block_as_low_as_21_by_9();
};

void TestFolderView::initTestCase()
{
    // Nothing of a test touches the person's own cache (OR-11).
    QStandardPaths::setTestModeEnabled(true);
}

void TestFolderView::the_four_shapes_and_their_sizes()
{
    // 256, 128 and 64 pixels at 100%, and Details with the 64 of Small
    // icons (9.0.1, 9.10.4).
    FolderView view(nullptr);
    view.setShape(FolderShape::LargeIcons);
    QCOMPARE(view.theEdgeOnTheScreen(), 256);
    QCOMPARE(view.theViewShown()->objectName(), QStringLiteral("the_grid_of_thumbnails"));
    view.setShape(FolderShape::MediumIcons);
    QCOMPARE(view.theEdgeOnTheScreen(), 128);
    view.setShape(FolderShape::SmallIcons);
    QCOMPARE(view.theEdgeOnTheScreen(), 64);
    view.setShape(FolderShape::Details);
    QCOMPARE(view.theEdgeOnTheScreen(), 64);
    QCOMPARE(view.theViewShown()->objectName(), QStringLiteral("the_details_list"));
    QCOMPARE(view.shape(), FolderShape::Details);
}

void TestFolderView::ctrl_wheel_steps_no_further_than_either_end()
{
    QCOMPARE(theShapeOneStepOn(FolderShape::MediumIcons, true), FolderShape::LargeIcons);
    QCOMPARE(theShapeOneStepOn(FolderShape::LargeIcons, true), FolderShape::LargeIcons);
    QCOMPARE(theShapeOneStepOn(FolderShape::SmallIcons, false), FolderShape::Details);
    QCOMPARE(theShapeOneStepOn(FolderShape::Details, false), FolderShape::Details);
    QCOMPARE(shapeFromName(nameOfShape(FolderShape::Details)), FolderShape::Details);
    QCOMPARE(shapeFromName(QStringLiteral("by moonlight")), FolderShape::LargeIcons);
}

void TestFolderView::the_folder_is_shown_and_the_picture_selected()
{
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 5);
    FolderView view(nullptr);
    view.takeTheFolder(entries, entries.at(3).path);
    QCOMPARE(view.model()->rowCount(), 5);
    QCOMPARE(view.selected(), entries.at(3).path);

    // **The picture selected stays selected** where a new listing still
    // holds it.
    QList<FolderEntry> fewer = entries;
    fewer.removeFirst();
    view.takeTheFolder(fewer, entries.at(1).path);
    QCOMPARE(view.selected(), entries.at(3).path);
}

void TestFolderView::the_keys_that_move_and_ctrl_enter_that_opens()
{
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 6);
    FolderView view(nullptr);
    view.resize(900, 600);
    view.setShape(FolderShape::Details);
    view.takeTheFolder(entries, entries.at(0).path);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    view.takeTheKeyboard();

    QSignalSpy opened(&view, &FolderView::openThis);
    sendAKey(view.theViewShown(), Qt::Key_Down);
    QCOMPARE(view.selected(), entries.at(1).path);
    sendAKey(view.theViewShown(), Qt::Key_End);
    QCOMPARE(view.selected(), entries.at(5).path);
    sendAKey(view.theViewShown(), Qt::Key_Home);
    QCOMPARE(view.selected(), entries.at(0).path);

    // **In Details, Left and Right do nothing** (9.4.1).
    sendAKey(view.theViewShown(), Qt::Key_Right);
    QCOMPARE(view.selected(), entries.at(0).path);

    // **Enter opens**, both Enter keys (9.4.2); Ctrl+Enter is Play video's
    // and goes on to the window.
    sendAKey(view.theViewShown(), Qt::Key_Return, Qt::ControlModifier);
    QCOMPARE(opened.count(), 0);
    sendAKey(view.theViewShown(), Qt::Key_Return);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(opened.first().first().toString(), entries.at(0).path);
    sendAKey(view.theViewShown(), Qt::Key_Enter, Qt::KeypadModifier);
    QCOMPARE(opened.count(), 2);

    // **Enter is the view's own**, before any key of the window's.
    QKeyEvent override(QEvent::ShortcutOverride, Qt::Key_Return, Qt::NoModifier);
    override.ignore();
    QCoreApplication::sendEvent(view.theViewShown(), &override);
    QVERIFY(override.isAccepted());
    QKeyEvent ctrlOverride(QEvent::ShortcutOverride, Qt::Key_Return, Qt::ControlModifier);
    ctrlOverride.ignore();
    QCoreApplication::sendEvent(view.theViewShown(), &ctrlOverride);
    QVERIFY(!ctrlOverride.isAccepted());
}

void TestFolderView::every_other_key_goes_on_to_the_window()
{
    // **Only the keys of 9.4.5 that move the selection are the view's**:
    // typing a name jumps nowhere, and Space moves nothing.
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 4);
    FolderView view(nullptr);
    view.resize(900, 600);
    view.setShape(FolderShape::SmallIcons);
    view.takeTheFolder(entries, entries.at(0).path);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    view.takeTheKeyboard();

    sendAKey(view.theViewShown(), Qt::Key_P);
    sendAKey(view.theViewShown(), Qt::Key_Space);
    QCOMPARE(view.selected(), entries.at(0).path);

    // In the grid, Right moves along the row.
    sendAKey(view.theViewShown(), Qt::Key_Right);
    QCOMPARE(view.selected(), entries.at(1).path);
}

void TestFolderView::a_click_on_a_heading_asks_for_that_order()
{
    // **Clicking a heading sorts by it** (9.0.2): the view asks, and the
    // window decides which way.
    FolderView view(nullptr);
    view.setShape(FolderShape::Details);
    QSignalSpy asked(&view, &FolderView::sortAsked);
    auto *list = qobject_cast<QTreeView *>(view.theViewShown());
    QVERIFY(list != nullptr);
    emit list->header()->sectionClicked(FolderModel::SizeColumn);
    QCOMPARE(asked.count(), 1);
    QCOMPARE(asked.first().first().value<FolderSort>(), FolderSort::Size);

    // The heading shows the order really in use.
    view.showTheOrder(FolderSort::DateModified, SortDirection::Descending);
    QCOMPARE(list->header()->sortIndicatorSection(), int(FolderModel::DateModifiedColumn));
    QCOMPARE(list->header()->sortIndicatorOrder(), Qt::DescendingOrder);
}

void TestFolderView::ctrl_wheel_over_the_view_asks_for_a_step()
{
    FolderView view(nullptr);
    view.resize(600, 400);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    QSignalSpy steps(&view, &FolderView::stepTheShape);

    QWidget *viewport = view.theViewShown()->viewport();
    const QPointF middle(viewport->width() / 2.0, viewport->height() / 2.0);
    QWheelEvent up(middle, viewport->mapToGlobal(middle), QPoint(), QPoint(0, 120), Qt::NoButton,
                   Qt::ControlModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(viewport, &up);
    QCOMPARE(steps.count(), 1);
    QCOMPARE(steps.first().first().toBool(), true);

    // A touchpad's small turns step once a whole notch has gathered.
    for (int turn = 0; turn < 3; ++turn) {
        QWheelEvent little(middle, viewport->mapToGlobal(middle), QPoint(), QPoint(0, -40), Qt::NoButton,
                           Qt::ControlModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(viewport, &little);
    }
    QCOMPARE(steps.count(), 2);
    QCOMPARE(steps.last().first().toBool(), false);
}

void TestFolderView::the_dimensions_column_shows_only_when_it_is_on()
{
    // **Off to begin with** (9.0.4).
    FolderView view(nullptr);
    view.setShape(FolderShape::Details);
    auto *list = qobject_cast<QTreeView *>(view.theViewShown());
    QVERIFY(list->header()->isSectionHidden(FolderModel::DimensionsColumn));
    view.setShowTheDimensions(true);
    QVERIFY(!list->header()->isSectionHidden(FolderModel::DimensionsColumn));

    // **The widths are remembered**, but which columns show is the
    // setting's to say.
    list->header()->resizeSection(FolderModel::TypeColumn, 133);
    const QByteArray record = view.theColumns();
    FolderView again(nullptr);
    again.setShape(FolderShape::Details);
    again.putTheColumnsBack(record);
    auto *otherList = qobject_cast<QTreeView *>(again.theViewShown());
    QCOMPARE(otherList->header()->sectionSize(FolderModel::TypeColumn), 133);
    QVERIFY(otherList->header()->isSectionHidden(FolderModel::DimensionsColumn));
}

void TestFolderView::the_line_of_5_5_while_nothing_is_open()
{
    // **With no folder open at all, it opens empty with the line of 5.5**
    // (9.1.2).
    FolderView view(nullptr);
    view.setLineWhenNothingIsOpen(QStringLiteral("Open a picture"));
    view.setNothingIsOpen(true);
    QVERIFY(view.theLineIsShown());
    view.setNothingIsOpen(false);
    QVERIFY(!view.theLineIsShown());
}

void TestFolderView::the_thumbnails_arrive_for_what_is_on_the_screen()
{
    // **Grey squares that fill in** (9.6, 15.4).
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 8);
    ThumbnailCache cache(folder.filePath(QStringLiteral("thumbnails")));
    ThumbnailMaker maker(&cache);
    FolderView view(&maker);
    view.resize(900, 700);
    view.setShape(FolderShape::SmallIcons);
    view.takeTheFolder(entries, entries.at(0).path);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    QTRY_VERIFY_WITH_TIMEOUT(view.model()->holdsAThumbnail(0, view.theRealEdge()), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(view.model()->holdsAThumbnail(7, view.theRealEdge()), 10000);
}

void TestFolderView::a_file_that_failed_is_asked_for_again_once_it_has_changed()
{
    // A picture still being copied when it was asked for gets its mark; once
    // it has changed, the mark is gone and it is asked for again (9.7.1).
    QTemporaryDir folder;
    QList<FolderEntry> entries = somePictures(folder, 1);
    FolderView view(nullptr);
    view.takeTheFolder(entries, QString());
    auto *model = const_cast<FolderModel *>(view.model());
    model->noThumbnailCanBeMade(0);
    QVERIFY(model->couldNotBeRead(0));

    entries[0].size += 1000;
    entries[0].changed = entries[0].changed.addSecs(5);
    view.takeTheFolder(entries, QString());
    QVERIFY(!model->couldNotBeRead(0));
}

void TestFolderView::a_wide_picture_stands_at_the_bottom_of_a_block_as_low_as_21_by_9()
{
    // **A picture four times as wide as it is tall**: its shape is read from
    // its header, its row is as low as 21:9 allows (110 at 256), its block is
    // black on a dark background and white on a light one, and the
    // thumbnail stands at the bottom of the block (9.2.1).
    QTemporaryDir folder;
    QImage wide(400, 100, QImage::Format_RGB32);
    wide.fill(Qt::red);
    const QString path = folder.filePath(QStringLiteral("wide.png"));
    QVERIFY(wide.save(path, "PNG"));
    ThumbnailCache cache(folder.filePath(QStringLiteral("thumbnails")));
    ThumbnailMaker maker(&cache);
    FolderView view(&maker);
    view.resize(900, 700);
    view.setShape(FolderShape::LargeIcons);
    view.setInFullScreen(true);
    view.takeTheFolder({anEntry(path)}, path);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    QTRY_COMPARE_WITH_TIMEOUT(view.theGrid()->theHeightOfTheRowOf(0), 110, 10000);
    QTRY_VERIFY_WITH_TIMEOUT(view.model()->holdsAThumbnail(0, view.theRealEdge()), 10000);

    const QRect block = view.theGrid()->theBlockOf(0);
    QCOMPARE(block.size(), QSize(256, 110));
    QImage drawn = view.theViewShown()->viewport()->grab().toImage();
    const qreal ratio = drawn.devicePixelRatio();
    const auto at = [&](int x, int y) { return drawn.pixelColor(int(x * ratio), int(y * ratio)); };
    QCOMPARE(at(block.center().x(), block.top() + 3), QColor(Qt::black));
    QVERIFY(at(block.center().x(), block.bottom() - 3).red() > 200);
    QVERIFY(at(block.center().x(), block.bottom() - 3).green() < 60);

    // On a light background the block is white.
    view.setInFullScreen(false);
    if (view.palette().color(QPalette::Base).lightness() >= 128) {
        drawn = view.theViewShown()->viewport()->grab().toImage();
        QVERIFY(at(block.center().x(), block.top() + 3).lightness() > 240);
    }
}

QTEST_MAIN(TestFolderView)

#include "test_folder_view.moc"
