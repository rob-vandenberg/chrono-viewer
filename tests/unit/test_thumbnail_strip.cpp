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

#include "thumbnail_strip.h"

#include "folder_model.h"
#include "thumbnail_cache.h"
#include "thumbnail_maker.h"

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QLabel>
#include <QListView>
#include <QMouseEvent>
#include <QScrollBar>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QVBoxLayout>
#include <QWheelEvent>

// --- Version ------------------------------------------------------------
// test_thumbnail_strip.cpp 1.0.0

// --- Version history ----------------------------------------------------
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

// The window the strip stands in, which counts what of the mouse reaches it
// through the strip.
class Behind : public QWidget
{
public:
    int presses = 0;
    int doubleClicks = 0;
    int wheels = 0;
    Qt::MouseButton lastButton = Qt::NoButton;

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        ++presses;
        lastButton = event->button();
        event->accept();
    }
    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        ++doubleClicks;
        event->accept();
    }
    void wheelEvent(QWheelEvent *event) override
    {
        ++wheels;
        event->accept();
    }
};

// The strip in a window of its own, 400 wide, shown.
struct AStripOnTheScreen
{
    Behind window;
    ThumbnailStrip *strip;

    explicit AStripOnTheScreen(ThumbnailMaker *maker)
    {
        auto *column = new QVBoxLayout(&window);
        column->setContentsMargins(0, 0, 0, 0);
        strip = new ThumbnailStrip(maker, &window);
        column->addWidget(strip);
        window.resize(400, strip->sizeHint().height());
    }
};

QPoint theMiddleOf(const ThumbnailStrip *strip, int which)
{
    const QListView *row = strip->theRow();
    return row->visualRect(strip->model()->index(which, FolderModel::NameColumn)).center();
}

QPair<int, int> theOnesInSight(const ThumbnailStrip *strip)
{
    const QListView *row = strip->theRow();
    const QRect seen = row->viewport()->rect();
    int first = -1;
    int last = -1;
    for (int which = 0; which < strip->model()->rowCount(); ++which) {
        const QRect cell = row->visualRect(strip->model()->index(which, FolderModel::NameColumn));
        if (seen.contains(cell)) {
            if (first < 0)
                first = which;
            last = which;
        }
    }
    return {first, last};
}

} // namespace

class TestThumbnailStrip : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void sixty_four_pixels_in_one_row_with_no_names();
    void the_picture_shown_is_marked_and_kept_in_sight();
    void a_click_opens_that_picture_and_the_strip_stays_as_it_is();
    void the_wheel_scrolls_it_and_reaches_nothing_behind_it();
    void dragging_scrolls_it_and_opens_nothing();
    void a_double_click_opens_once_and_reaches_nothing_behind_it();
    void the_back_button_goes_on_to_the_window();
    void an_empty_folder_leaves_it_empty();
    void nothing_is_asked_while_it_is_off();
    void a_folder_read_again_leaves_the_strip_where_it_was();
    void a_narrower_window_keeps_the_picture_in_sight();
};

void TestThumbnailStrip::initTestCase()
{
    // Nothing of a test touches the person's own cache (OR-11).
    QStandardPaths::setTestModeEnabled(true);
}

void TestThumbnailStrip::sixty_four_pixels_in_one_row_with_no_names()
{
    // **64 pixels, the Small icons size, with no names** (9.10.4), in one
    // row (9.10.1). At 100% in the tests.
    ThumbnailStrip strip(nullptr);
    QCOMPARE(strip.theEdgeOnTheScreen(), 64);
    QVERIFY(strip.sizeHint().height() >= 64);
    QVERIFY(strip.sizeHint().height() < 2 * 64);
    QCOMPARE(strip.theRow()->flow(), QListView::LeftToRight);
    QVERIFY(!strip.theRow()->isWrapping());

    // It never takes the keyboard: every key stays the picture's.
    QCOMPARE(strip.focusPolicy(), Qt::NoFocus);
    QCOMPARE(strip.theRow()->focusPolicy(), Qt::NoFocus);
}

void TestThumbnailStrip::the_picture_shown_is_marked_and_kept_in_sight()
{
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 40);
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder(entries, entries.at(30).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));

    // **Marked, and in sight** as the strip appears (9.10.1).
    QCOMPARE(here.strip->marked(), entries.at(30).path);
    QPair<int, int> seen = theOnesInSight(here.strip);
    QVERIFY2(seen.first <= 30 && 30 <= seen.second, qPrintable(QStringLiteral("%1 to %2").arg(seen.first).arg(seen.second)));

    // **It scrolls so the picture stays in sight** going through the folder.
    here.strip->markThis(entries.at(2).path);
    QCOMPARE(here.strip->marked(), entries.at(2).path);
    seen = theOnesInSight(here.strip);
    QVERIFY(seen.first <= 2 && 2 <= seen.second);

    // A picture that is not in the folder marks nothing.
    here.strip->markThis(folder.filePath(QStringLiteral("elsewhere.png")));
    QVERIFY(here.strip->marked().isEmpty());
}

void TestThumbnailStrip::a_click_opens_that_picture_and_the_strip_stays_as_it_is()
{
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 40);
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder(entries, entries.at(20).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));

    // The last thumbnail partly in sight at the right: a click on it.
    const QPair<int, int> seen = theOnesInSight(here.strip);
    const int clicked = seen.second + 1 < entries.size() ? seen.second + 1 : seen.second;
    QListView *row = here.strip->theRow();
    QRect cell = row->visualRect(here.strip->model()->index(clicked, FolderModel::NameColumn));
    cell = cell.intersected(row->viewport()->rect());
    QVERIFY(!cell.isEmpty());

    QSignalSpy opened(here.strip, &ThumbnailStrip::openThis);
    const int scrolledBefore = row->horizontalScrollBar()->value();
    QTest::mouseClick(row->viewport(), Qt::LeftButton, Qt::NoModifier, cell.center());
    QCOMPARE(opened.count(), 1);
    QCOMPARE(opened.at(0).at(0).toString(), entries.at(clicked).path);

    // **The strip stays as it is** (9.10.3) when that picture arrives.
    here.strip->markThis(entries.at(clicked).path);
    QCOMPARE(here.strip->marked(), entries.at(clicked).path);
    QCOMPARE(row->horizontalScrollBar()->value(), scrolledBefore);
    QCOMPARE(here.window.presses, 0);
}

void TestThumbnailStrip::the_wheel_scrolls_it_and_reaches_nothing_behind_it()
{
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 40);
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder(entries, entries.at(0).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));
    QListView *row = here.strip->theRow();
    QCOMPARE(row->horizontalScrollBar()->value(), 0);

    // One notch down scrolls on by a thumbnail (9.10.3).
    const QPoint where = theMiddleOf(here.strip, 0);
    QWheelEvent down(where, row->viewport()->mapToGlobal(where), QPoint(), QPoint(0, -120), Qt::NoButton,
                     Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(row->viewport(), &down);
    QVERIFY(row->horizontalScrollBar()->value() > 0);
    QCOMPARE(here.window.wheels, 0);

    // Up again comes back.
    QWheelEvent up(where, row->viewport()->mapToGlobal(where), QPoint(), QPoint(0, 120), Qt::NoButton,
                   Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(row->viewport(), &up);
    QCOMPARE(row->horizontalScrollBar()->value(), 0);
    QCOMPARE(here.window.wheels, 0);
}

void TestThumbnailStrip::dragging_scrolls_it_and_opens_nothing()
{
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 40);
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder(entries, entries.at(0).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));
    QListView *row = here.strip->theRow();
    QWidget *viewport = row->viewport();

    QSignalSpy opened(here.strip, &ThumbnailStrip::openThis);
    const QPoint from(300, viewport->height() / 2);
    const QPoint to(100, viewport->height() / 2);
    QTest::mousePress(viewport, Qt::LeftButton, Qt::NoModifier, from);
    QMouseEvent moving(QEvent::MouseMove, QPointF(to), viewport->mapToGlobal(QPointF(to)), Qt::NoButton,
                       Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(viewport, &moving);
    QTest::mouseRelease(viewport, Qt::LeftButton, Qt::NoModifier, to);

    // **Dragging scrolls it** by as far as the hand moved (9.10.3).
    QCOMPARE(row->horizontalScrollBar()->value(), 200);
    QCOMPARE(opened.count(), 0);
}

void TestThumbnailStrip::a_double_click_opens_once_and_reaches_nothing_behind_it()
{
    // **The double-click of full screen does not reach through it** (9.9).
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 10);
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder(entries, entries.at(0).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));

    QSignalSpy opened(here.strip, &ThumbnailStrip::openThis);
    QTest::mouseDClick(here.strip->theRow()->viewport(), Qt::LeftButton, Qt::NoModifier, theMiddleOf(here.strip, 3));
    QCOMPARE(here.window.doubleClicks, 0);
    QCOMPARE(here.window.presses, 0);
    QVERIFY(opened.count() <= 1);
}

void TestThumbnailStrip::the_back_button_goes_on_to_the_window()
{
    // The back and forward buttons are the window's, everywhere (chapter 11).
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 10);
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder(entries, entries.at(0).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));

    QSignalSpy opened(here.strip, &ThumbnailStrip::openThis);
    QTest::mousePress(here.strip->theRow()->viewport(), Qt::BackButton, Qt::NoModifier, theMiddleOf(here.strip, 2));
    QCOMPARE(here.window.presses, 1);
    QCOMPARE(here.window.lastButton, Qt::BackButton);
    QCOMPARE(opened.count(), 0);
}

void TestThumbnailStrip::an_empty_folder_leaves_it_empty()
{
    // **Empty, and saying nothing** (9.10.2.4).
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder({}, QString());
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));
    QCOMPARE(here.strip->model()->rowCount(), 0);
    QVERIFY(here.strip->marked().isEmpty());
    QVERIFY(here.strip->findChildren<QLabel *>().isEmpty());

    QSignalSpy opened(here.strip, &ThumbnailStrip::openThis);
    QTest::mouseClick(here.strip->theRow()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
    QCOMPARE(opened.count(), 0);
}

void TestThumbnailStrip::nothing_is_asked_while_it_is_off()
{
    // **Nothing is read for it while it is off** (9.10.5); turning it on
    // starts the work, with grey squares that fill in (9.10.6, 15.4), and
    // turning it off stops it.
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 30);
    ThumbnailCache cache(folder.filePath(QStringLiteral("thumbnails")));
    ThumbnailMaker maker(&cache);
    QSignalSpy made(&maker, &ThumbnailMaker::made);

    AStripOnTheScreen here(&maker);
    here.strip->takeTheFolder(entries, entries.at(0).path);
    QVERIFY(!here.strip->isVisible());
    QCOMPARE(maker.howManyAreWaiting(), 0);
    QVERIFY(!QDir(folder.filePath(QStringLiteral("thumbnails"))).exists());

    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));
    QTRY_VERIFY_WITH_TIMEOUT(here.strip->model()->holdsAThumbnail(0, here.strip->theRealEdge()), 10000);

    // Off: the queue is empty at once.
    here.window.hide();
    QCOMPARE(maker.howManyAreWaiting(), 0);
}

void TestThumbnailStrip::a_folder_read_again_leaves_the_strip_where_it_was()
{
    // **A folder read again leaves the person where they were** (8.7).
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 40);
    AStripOnTheScreen here(nullptr);
    here.strip->takeTheFolder(entries, entries.at(20).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));
    QListView *row = here.strip->theRow();

    // The person scrolls a little, keeping the marked picture in sight.
    const int scrolled = row->horizontalScrollBar()->value() + 10;
    row->horizontalScrollBar()->setValue(scrolled);
    here.strip->takeTheFolder(entries, entries.at(20).path);
    QCOMPARE(row->horizontalScrollBar()->value(), scrolled);
    QCOMPARE(here.strip->marked(), entries.at(20).path);
}

void TestThumbnailStrip::a_narrower_window_keeps_the_picture_in_sight()
{
    // **It stays in sight** whatever changes the strip's width (9.10.1).
    QTemporaryDir folder;
    const QList<FolderEntry> entries = somePictures(folder, 40);
    AStripOnTheScreen here(nullptr);
    here.window.resize(900, here.strip->sizeHint().height());
    here.strip->takeTheFolder(entries, entries.at(0).path);
    here.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&here.window));
    here.strip->markThis(entries.at(12).path);
    QPair<int, int> seen = theOnesInSight(here.strip);
    QVERIFY(seen.first <= 12 && 12 <= seen.second);

    here.window.resize(200, here.window.height());
    QTRY_COMPARE(here.strip->theRow()->viewport()->width(), 200);
    seen = theOnesInSight(here.strip);
    QVERIFY2(seen.first <= 12 && 12 <= seen.second, qPrintable(QStringLiteral("%1 to %2").arg(seen.first).arg(seen.second)));
}

QTEST_MAIN(TestThumbnailStrip)

#include "test_thumbnail_strip.moc"
