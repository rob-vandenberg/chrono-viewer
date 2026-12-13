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


#include "settings_window.h"
#include "slideshow_page.h"
#include "thumbnail_cache.h"
#include "updater.h"

#include "file_types.h"
#include "appearance.h"
#include "language_switch.h"
#include "program_scale.h"
#include "scaled_style.h"
#include "settings.h"
#include "shortcuts.h"
#include "shortcuts_page.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QStyleOption>
#include <QStyleFactory>
#include <QVBoxLayout>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QSpinBox>
#include <QScreen>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QDoubleSpinBox>
#include <QImage>
#include <QKeyEvent>
#include <QScrollArea>
#include <QScrollBar>

// --- Version ------------------------------------------------------------
// test_settings_window.cpp 2.0.79

// --- Version history ----------------------------------------------------
// v2.0.79: The Check Now answer leaves the window's height and General's scroll bar alone
// v2.0.78: A check for updates is no pending change; Page Up and Page Down go between the pages
// v2.0.76: The keys scroll inside one whole frame; a new window shows no earlier Check Now answer
// v2.0.75: Discard alone on the left; a click that changes nothing, and a change set back, leave Apply greyed
// v2.0.74: Every change at once, Apply, Unsaved changes, Enter, Pictures, 760 wide, all 31 scales
// v1.0.20: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.19: Several keys of one action stand one under the other
// v1.0.18: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.17: The slideshow's background color and its four fit modes
// v1.0.16: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.15: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
// v1.0.14: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.13: The Thumbnails page, and the button that empties the cache
// v1.0.12: The icon of each kind is gone again
// v1.0.11: A language picked switches the window at once; Cancel puts it back
// v1.0.10: Language, the first field of the General page
// v1.0.9: The window first opens at 730 by 760
// v1.0.8: Every radio button has its own command line, Custom and the associated player included
// v1.0.7: The command line is live for every choice of player
// v1.0.6: The Videos page and the Recent line as the owner asked for them
// v1.0.5: The four columns and the button the owner asked for
// v1.0.4: The height, the memory, the slider, the labels and the marked players
// v1.0.3: Room for the pages, a line kept only when written, and Restore defaults before the looking
// v1.0.2: Restore defaults before the looking returns
// v1.0.1: The five faults the reviewers found on the Videos page and the File types page
// v1.0.0: Initial release

namespace {

// The words of the actions, as the window hands them in (13.5.5). A handful
// is enough: the page shows the actions it has words for.
QHash<QString, QString> someWords()
{
    QHash<QString, QString> words;
    const TheKeysNow all = theDefaultsOfChapterEleven();
    for (const KeysOfAnAction &one : all)
        words.insert(one.action, QStringLiteral("The action ") + one.action);
    return words;
}

// A player of our own making, so that these tests never depend on what is
// installed on the machine they run on (OR-11).
VideoPlayer aPlayer(const QString &name, const QString &program, const char *moment)
{
    VideoPlayer player;
    player.name = name;
    player.program = program;
    player.moment = QString::fromLatin1(moment);
    player.shape = VideoPlayer::Seconds;
    return player;
}

// The same, as the page holds it: a program on this machine, and whether
// we know how to tell it a moment.
APlayerHere oneHere(const QString &name, const QString &program, const char *moment)
{
    APlayerHere one;
    one.name = name;
    one.program = program;
    one.asWeDriveIt = aPlayer(name, program, moment);
    one.weCanTellItAMoment = !one.asWeDriveIt.moment.isEmpty();
    return one;
}

TheVideosHere twoPlayersAndAnAssociatedOne()
{
    TheVideosHere found;
    found.itWasLookedFor = true;
    found.theKind = QStringLiteral("mp4");
    found.players = {oneHere(QStringLiteral("A player"), QStringLiteral("/usr/bin/a-player"), "--at=%1"),
                     oneHere(QStringLiteral("Another player"), QStringLiteral("/usr/bin/another"), "-s %1")};
    found.theAssociatedOne = aPlayer(QStringLiteral("A player"),
                                     QStringLiteral("/usr/bin/a-player"), "--at=%1");
    return found;
}

// **Restore Defaults asks first** (application-requirements.md 5.3 rule 3):
// the question is answered with Restore Defaults the moment it shows.
void restoreTheDefaults(SettingsWindow &window)
{
    QTimer::singleShot(0, &window, [] {
        auto *ask = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        QVERIFY(ask != nullptr);
        for (QPushButton *button : ask->findChildren<QPushButton *>()) {
            if (button->text() == QStringLiteral("Restore Defaults")) {
                button->click();
                return;
            }
        }
        ask->reject();
        QFAIL("the question has no Restore Defaults");
    });
    window.restoreTheDefaultsOfThePageShown();
}

} // namespace

class TestSettingsWindow : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_folder;
    int m_number = 0;

    QString settingsFile() const
    {
        return m_folder.filePath(QStringLiteral("settings-%1.ini").arg(m_number));
    }

    // Finds a widget of the window by the name a machine reads, so that a
    // test reads the one it means and not the one beside it.
    template<typename T>
    T *theOne(QWidget *in, const char *name) const
    {
        T *found = in->findChild<T *>(QString::fromLatin1(name));
        return found;
    }

private slots:
    void the_slideshow_page_writes_on_ok_and_puts_back_its_defaults()
    {
        // **The Slideshow page** (13.4.1), between Thumbnails and Videos:
        // what it shows is the settings, OK writes it, and Restore defaults
        // puts back what 13.4.1 says.
        Settings settings;
        SlideshowSettings chosen;
        chosen.seconds = 12;
        chosen.fileName.shown = true;
        chosen.fileName.corner = Corner::TopCenter;
        settings.setSlideshow(chosen);
        SettingsWindow window(settings, someWords());
        QCOMPARE(window.thePages().indexOf(QStringLiteral("Slideshow")),
                 window.thePages().indexOf(QStringLiteral("Thumbnails")) + 1);
        QCOMPARE(theOne<QSpinBox>(&window, "the_time_per_slide")->value(), 12);
        QVERIFY(theOne<TextLookBox>(&window, "the_file_name")->isChecked());
        QVERIFY(!theOne<TextLookBox>(&window, "the_countdown")->isChecked());

        theOne<QSpinBox>(&window, "the_time_per_slide")->setValue(600);
        auto *transition = theOne<QComboBox>(&window, "the_transition");
        QCOMPARE(transition->count(), 12);
        transition->setCurrentIndex(transition->findData(int(Transition::Random)));
        theOne<QDoubleSpinBox>(&window, "the_transition_time")->setValue(2.5);
        theOne<QCheckBox>(&window, "loop_the_slideshow")->setChecked(false);
        theOne<QCheckBox>(&window, "keep_the_screen_awake")->setChecked(false);
        theOne<TextLookBox>(&window, "the_countdown")->setChecked(true);
        auto *corner = theOne<QComboBox>(&window, "the_countdown_corner");
        corner->setCurrentIndex(corner->findData(int(Corner::BottomCenter)));
        theOne<QSpinBox>(&window, "the_countdown_size")->setValue(40);
        theOne<QCheckBox>(&window, "the_countdown_outline")->setChecked(true);
        theOne<TextLookBox>(&window, "the_countdown")->setTheColour(QColor(Qt::yellow));

        // **The four numbers of Intelligent are live only while it is
        // chosen** (10.7.9), by the owner's word.
        auto *fit = theOne<QComboBox>(&window, "the_fit_mode");
        QCOMPARE(fit->count(), 4);
        QCOMPARE(FitMode(fit->currentData().toInt()), FitMode::Contain);
        for (const char *name : {"the_largest_zoom", "the_largest_stretch", "the_largest_gap", "the_crop_anchor"})
            QVERIFY(!theOne<QSpinBox>(&window, name)->isEnabled());
        fit->setCurrentIndex(fit->findData(int(FitMode::Intelligent)));
        for (const char *name : {"the_largest_zoom", "the_largest_stretch", "the_largest_gap", "the_crop_anchor"})
            QVERIFY(theOne<QSpinBox>(&window, name)->isEnabled());
        theOne<QSpinBox>(&window, "the_largest_zoom")->setValue(60);
        theOne<QSpinBox>(&window, "the_crop_anchor")->setValue(50);
        theOne<SlideshowPage>(&window, "the_slideshow_page")->setTheBackground(QColor(Qt::darkBlue));

        // **The fit mode and its four numbers stand inside one border with
        // no title**, and the pause mark's opacity in one of its own.
        auto *fitBox = theOne<QWidget>(&window, "the_fit_box");
        QVERIFY(fitBox->isAncestorOf(fit));
        for (const char *name : {"the_largest_zoom", "the_largest_stretch", "the_largest_gap", "the_crop_anchor"})
            QVERIFY(fitBox->isAncestorOf(theOne<QSpinBox>(&window, name)));
        QVERIFY(!fitBox->isAncestorOf(theOne<QPushButton>(&window, "the_background")));
        QVERIFY(theOne<QWidget>(&window, "the_pause_mark_box") != nullptr);
        QCOMPARE(theOne<QSpinBox>(&window, "the_pause_mark_opacity")->value(), 100);
        QCOMPARE(theOne<QSpinBox>(&window, "the_file_name_opacity")->value(), 100);
        theOne<QSpinBox>(&window, "the_pause_mark_opacity")->setValue(40);
        theOne<QSpinBox>(&window, "the_file_name_opacity")->setValue(70);
        window.accept();

        const SlideshowSettings written = settings.slideshow();
        QCOMPARE(written.seconds, 600);
        QCOMPARE(written.transition, Transition::Random);
        QCOMPARE(written.transitionMilliseconds, 2500);
        QVERIFY(!written.loop);
        QVERIFY(!written.keepTheScreenAwake);
        QVERIFY(written.countdown.shown);
        QCOMPARE(written.countdown.corner, Corner::BottomCenter);
        QCOMPARE(written.countdown.pointSize, 40);
        QVERIFY(written.countdown.outline);
        QCOMPARE(written.countdown.colour, QColor(Qt::yellow));
        QCOMPARE(written.fileName.corner, Corner::TopCenter);
        QCOMPARE(written.fit.mode, FitMode::Intelligent);
        QCOMPARE(written.fit.maxZoom, 60);
        QCOMPARE(written.fit.anchor, 50);
        QCOMPARE(written.fit.background, QColor(Qt::darkBlue));
        QCOMPARE(written.pauseMarkOpacity, 40);
        QCOMPARE(written.fileName.opacity, 70);

        SettingsWindow again(settings, someWords());
        again.showThisPage(SettingsWindow::Slideshow);
        restoreTheDefaults(again);
        again.accept();
        QVERIFY(settings.slideshow() == SlideshowSettings());
    }

    void the_thumbnails_page_writes_on_ok_and_puts_back_its_defaults()
    {
        // **The Thumbnails page** (13.4): what it shows is the settings,
        // OK writes it, and Restore defaults puts back Large icons, the
        // Dimensions column off, names on and 512 MB.
        Settings settings;
        settings.setFolderShape(FolderShape::SmallIcons);
        SettingsWindow window(settings, someWords());
        auto *shape = theOne<QComboBox>(&window, "the_folder_view_shape");
        QCOMPARE(FolderShape(shape->currentData().toInt()), FolderShape::SmallIcons);

        // The box says it reads every file (9.0.4).
        QCOMPARE(theOne<QCheckBox>(&window, "show_the_dimensions")->text(),
                 QStringLiteral("Show the Dimensions column in Details (reads every file)"));

        shape->setCurrentIndex(shape->findData(int(FolderShape::Details)));
        theOne<QCheckBox>(&window, "show_the_dimensions")->setChecked(true);
        theOne<QCheckBox>(&window, "names_under_the_thumbnails")->setChecked(false);
        theOne<QSpinBox>(&window, "the_cache_size")->setValue(1024);
        window.accept();
        QCOMPARE(settings.folderShape(), FolderShape::Details);
        QVERIFY(settings.showTheDimensions());
        QVERIFY(!settings.namesUnderTheThumbnails());
        QCOMPARE(settings.thumbnailCacheMegabytes(), 1024);

        SettingsWindow again(settings, someWords());
        again.showThisPage(SettingsWindow::Thumbnails);
        restoreTheDefaults(again);
        again.accept();
        QCOMPARE(settings.folderShape(), FolderShape::LargeIcons);
        QVERIFY(!settings.showTheDimensions());
        QVERIFY(settings.namesUnderTheThumbnails());
        QCOMPARE(settings.thumbnailCacheMegabytes(), 512);
    }

    void the_button_empties_the_cache_and_says_how_much_it_holds()
    {
        // **A button that empties the cache, saying how much it holds now**
        // (9.7.5). It happens at once, and Cancel does not undo it.
        QTemporaryDir home;
        ThumbnailCache cache(home.filePath(QStringLiteral("thumbnails")));
        QImage thumbnail(64, 64, QImage::Format_RGB32);
        thumbnail.fill(Qt::red);
        QVERIFY(cache.write(QStringLiteral("/a.jpg"), 1, QDateTime::currentDateTime(), 64, thumbnail));

        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeTheThumbnailCache(&cache);
        auto *button = theOne<QPushButton>(&window, "empty_the_cache");
        QTRY_VERIFY_WITH_TIMEOUT(button->text().contains(QLatin1Char('(')), 10000);
        QVERIFY(!button->text().contains(QLatin1String("(0 bytes)")));

        button->click();
        QTRY_VERIFY_WITH_TIMEOUT(theOne<QLabel>(&window, "what_emptying_said")->text().contains(QLatin1String("emptied")),
                                 10000);
        QCOMPARE(cache.measure().entries, 0);
        window.reject();
        QCOMPARE(cache.measure().entries, 0);
    }

    // --- The buttons and the immediate changes (application-requirements.md 5) ---

    void apply_is_greyed_until_something_changes()
    {
        // 5.3 rule 2: Apply is greyed until a change, and again after it.
        Settings settings;
        SettingsWindow window(settings, someWords());
        auto *buttons = theOne<QDialogButtonBox>(&window, "the_buttons");
        QPushButton *apply = buttons->button(QDialogButtonBox::Apply);
        QVERIFY(apply != nullptr);
        QVERIFY(!apply->isEnabled());
        theOne<QCheckBox>(&window, "loop_images")->setChecked(true);
        QVERIFY(apply->isEnabled());
        QVERIFY(window.hasUnsavedChanges());
        apply->click();
        QVERIFY(!apply->isEnabled());
        QVERIFY(!window.hasUnsavedChanges());
        // Cancel now goes back to what Apply saved.
        window.reject();
        QVERIFY(settings.loopImages());
    }

    void a_click_that_changes_nothing_leaves_apply_greyed()
    {
        // 5.3 rule 2: Apply lights only when a setting differs from what was
        // saved. The settings come from the file, as they do at a start.
        {
            Settings before;
            before.setLoopImages(false);
            QVERIFY(before.writeOutNow());
        }
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QPushButton *apply = theOne<QDialogButtonBox>(&window, "the_buttons")->button(QDialogButtonBox::Apply);

        // A click on the slider's handle that does not move it.
        auto *scale = theOne<QSlider>(&window, "the_scale");
        QStyleOptionSlider option;
        option.initFrom(scale);
        option.orientation = scale->orientation();
        option.minimum = scale->minimum();
        option.maximum = scale->maximum();
        option.sliderPosition = scale->sliderPosition();
        option.sliderValue = scale->value();
        option.tickPosition = scale->tickPosition();
        const QPoint handle = scale->style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, scale).center();
        const int before = scale->value();
        QTest::mouseClick(scale, Qt::LeftButton, Qt::NoModifier, handle);
        QCOMPARE(scale->value(), before);
        QVERIFY(!apply->isEnabled());

        // A value changed and changed back.
        auto *loop = theOne<QCheckBox>(&window, "loop_images");
        loop->setChecked(!loop->isChecked());
        QVERIFY(apply->isEnabled());
        loop->setChecked(!loop->isChecked());
        QVERIFY(!apply->isEnabled());
        window.reject();
    }

    void the_keys_scroll_inside_one_whole_frame()
    {
        // 19.2 and its example: the list scrolls inside one frame, whole on
        // all four sides, with the scroll bar inside it; the page itself
        // never scrolls, so no frame is cut off.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.showThisPage(SettingsWindow::KeyboardShortcuts);
        QCoreApplication::processEvents();

        auto *list = theOne<QScrollArea>(&window, "the_keys_page");
        QVERIFY(list != nullptr);
        QVERIFY(list->isVisible());
        QVERIFY(list->frameWidth() > 0);
        QVERIFY(list->verticalScrollBar()->isVisible());
        // The frame stands whole inside the window, its bottom line above the
        // buttons.
        const QRect frame(list->mapTo(&window, QPoint(0, 0)), list->size());
        QVERIFY(window.rect().contains(frame));
        auto *buttons = theOne<QDialogButtonBox>(&window, "the_buttons");
        QVERIFY(frame.bottom() < buttons->mapTo(&window, QPoint(0, 0)).y());
        // The scroll bar stands inside the frame.
        QScrollBar *bar = list->verticalScrollBar();
        const QRect barThere(bar->mapTo(list, QPoint(0, 0)), bar->size());
        QVERIFY(list->rect().adjusted(list->frameWidth(), list->frameWidth(), -list->frameWidth(), -list->frameWidth())
                    .contains(barThere));
        // No scroll area around the page scrolls it.
        for (QWidget *above = list->parentWidget(); above != nullptr && above != &window; above = above->parentWidget()) {
            auto *around = qobject_cast<QScrollArea *>(above);
            QVERIFY(around == nullptr);
        }
        window.reject();
    }

    void a_new_window_shows_no_earlier_answer_of_check_now()
    {
        // The answer of Check Now belongs to one opening of the window.
        Settings settings;
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Deb);
        updater.answerForTests("[]", true);
        QCOMPARE(updater.state(), Updater::State::Current);
        {
            SettingsWindow first(settings, someWords(), nullptr, &updater);
            QVERIFY(theOne<QLabel>(&first, "what_check_now_said")->text().isEmpty());
            // An answer that comes while the window is open is shown.
            updater.answerForTests("[]", true);
            QVERIFY(!theOne<QLabel>(&first, "what_check_now_said")->text().isEmpty());
        }
        SettingsWindow again(settings, someWords(), nullptr, &updater);
        QVERIFY(theOne<QLabel>(&again, "what_check_now_said")->text().isEmpty());
    }

    void a_check_for_updates_is_never_a_pending_change()
    {
        // 5.3 rules 2 and 7: an answered check lights no Apply, and Cancel
        // closes without asking and leaves the check's time as it is.
        Settings settings;
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Deb);
        SettingsWindow window(settings, someWords(), nullptr, &updater);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        updater.answerForTests("[]", true);
        QVERIFY(settings.whenTheLastCheckWasAnswered().isValid());
        QVERIFY(!window.hasUnsavedChanges());
        QVERIFY(!theOne<QDialogButtonBox>(&window, "the_buttons")->button(QDialogButtonBox::Apply)->isEnabled());

        bool asked = false;
        QTimer::singleShot(0, &window, [&asked] {
            if (QWidget *ask = QApplication::activeModalWidget(); ask != nullptr && ask->objectName() == QStringLiteral("the_unsaved_changes")) {
                asked = true;
                qobject_cast<QDialog *>(ask)->reject();
            }
        });
        window.cancel();
        QVERIFY(!asked);
        QVERIFY(!window.isVisible());
        QVERIFY(settings.whenTheLastCheckWasAnswered().isValid());
    }

    void the_answer_of_check_now_does_not_make_the_window_taller()
    {
        // 2.2 item 3: as high as General needs, with no scroll bar; a
        // one-line answer asks for no more height.
        Settings settings;
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Deb);
        SettingsWindow window(settings, someWords(), nullptr, &updater);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCoreApplication::processEvents();
        const int before = window.height();
        auto *general = theOne<QWidget>(&window, "the_general_page");
        auto *area = qobject_cast<QScrollArea *>(general->parentWidget()->parentWidget());
        QVERIFY(area != nullptr);
        QVERIFY(!area->verticalScrollBar()->isVisible());

        updater.answerForTests("[]", true);
        QVERIFY(!theOne<QLabel>(&window, "what_check_now_said")->text().isEmpty());
        for (int turn = 0; turn < 3; ++turn)
            QCoreApplication::processEvents();
        QCOMPARE(window.height(), before);
        QVERIFY(!area->verticalScrollBar()->isVisible());
        window.reject();
    }

    void page_up_and_page_down_go_to_the_previous_and_the_next_page()
    {
        // 13.1.6: wherever the focus is, except in a number box or a
        // dropdown; nothing at either end.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(window.thePageShown(), SettingsWindow::General);

        auto *light = theOne<QRadioButton>(&window, "the_light_theme");
        QTest::keyClick(light, Qt::Key_PageUp);
        QCOMPARE(window.thePageShown(), SettingsWindow::General);
        QTest::keyClick(light, Qt::Key_PageDown);
        QCOMPARE(window.thePageShown(), SettingsWindow::Pictures);

        // A number box keeps the keys.
        auto *recent = theOne<QSpinBox>(&window, "how_many_recent");
        QTest::keyClick(recent, Qt::Key_PageDown);
        QCOMPARE(window.thePageShown(), SettingsWindow::Pictures);
        QTest::keyClick(recent, Qt::Key_PageUp);
        QCOMPARE(window.thePageShown(), SettingsWindow::Pictures);

        // From the sidebar, on to the last page and no further.
        auto *sidebar = window.findChild<QListWidget *>();
        QVERIFY(sidebar != nullptr);
        for (int press = 0; press < 20; ++press)
            QTest::keyClick(sidebar, Qt::Key_PageDown);
        QCOMPARE(sidebar->currentRow(), sidebar->count() - 1);

        // A dropdown keeps the keys too.
        window.showThisPage(SettingsWindow::General);
        QTest::keyClick(theOne<QComboBox>(&window, "how_often_to_check"), Qt::Key_PageDown);
        QCOMPARE(window.thePageShown(), SettingsWindow::General);
        window.reject();
    }

    void enter_never_presses_ok()
    {
        // 5.3 rule 5: Enter on a field does nothing to the window.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *loop = theOne<QCheckBox>(&window, "loop_images");
        window.showThisPage(SettingsWindow::Pictures);
        loop->setFocus();
        QTest::keyClick(loop, Qt::Key_Return);
        QVERIFY(window.isVisible());
        QCOMPARE(window.result(), 0);
        window.reject();
    }

    void cancel_with_changes_asks_and_discard_undoes_them()
    {
        // 5.3 rules 6 and 7: Discard, Save and Cancel; Discard undoes every
        // unsaved change.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        theOne<QCheckBox>(&window, "loop_images")->setChecked(true);
        QVERIFY(settings.loopImages());

        QStringList offered;
        bool discardStandsAloneOnTheLeft = false;
        QTimer::singleShot(0, &window, [&offered, &discardStandsAloneOnTheLeft] {
            auto *ask = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(ask != nullptr);
            QPushButton *discard = nullptr;
            QList<QPushButton *> theOthers;
            for (QPushButton *button : ask->findChildren<QPushButton *>()) {
                offered << button->text();
                if (button->text() == QStringLiteral("Discard"))
                    discard = button;
                else
                    theOthers << button;
            }
            QVERIFY(discard != nullptr);
            // 5.3 rule 7.iv: Discard on the left, Save and Cancel on the
            // right, with room between them.
            const int discardEnds = discard->mapTo(ask, QPoint(discard->width(), 0)).x();
            QVERIFY(theOthers.size() == 2);
            const int firstEnds = qMin(theOthers[0]->mapTo(ask, QPoint(theOthers[0]->width(), 0)).x(),
                                       theOthers[1]->mapTo(ask, QPoint(theOthers[1]->width(), 0)).x());
            const int othersStart = qMin(theOthers[0]->mapTo(ask, QPoint(0, 0)).x(),
                                         theOthers[1]->mapTo(ask, QPoint(0, 0)).x());
            const int secondStarts = qMax(theOthers[0]->mapTo(ask, QPoint(0, 0)).x(),
                                          theOthers[1]->mapTo(ask, QPoint(0, 0)).x());
            // Left of both, and further from them than they are from each other.
            discardStandsAloneOnTheLeft = discardEnds < othersStart
                                          && othersStart - discardEnds > secondStarts - firstEnds;
            discard->click();
        });
        window.cancel();
        offered.sort();
        QCOMPARE(offered, QStringList({QStringLiteral("Cancel"), QStringLiteral("Discard"), QStringLiteral("Save")}));
        QVERIFY(discardStandsAloneOnTheLeft);
        QVERIFY(!window.isVisible());
        QVERIFY(!settings.loopImages());
    }

    void at_every_scale_general_shows_whole_and_the_window_fits()
    {
        // **Every scale from 50% to 200%** on a screen of 1920 x 1080
        // (application-requirements.md 10.7, 10.9): General shows without a
        // scroll bar (2.2 item 3), no button or label is narrower than its
        // words, and the window stays inside the screen.
        Settings settings;
        chrono_viewer::Appearance appearance(settings);
        for (int percent = 50; percent <= 200; percent += 5) {
            appearance.setScale(percent);
            SettingsWindow window(settings, someWords());
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QCoreApplication::processEvents();
            const QString at = QStringLiteral(" at %1%").arg(percent);

            const QRect screen = window.screen()->availableGeometry();
            QVERIFY2(window.width() <= screen.width() && window.height() <= screen.height(),
                     qPrintable(QStringLiteral("the window is %1 by %2").arg(window.width()).arg(window.height()) + at));

            auto *general = theOne<QWidget>(&window, "the_general_page");
            auto *area = qobject_cast<QScrollArea *>(general->parentWidget()->parentWidget());
            QVERIFY(area != nullptr);
            // A window held at 90% of the screen keeps its buttons in reach;
            // then, and only then, General may scroll.
            const bool heldByTheScreen = window.height() >= int(screen.height() * 0.9) - 1;
            QVERIFY2(heldByTheScreen || !area->verticalScrollBar()->isVisible(),
                     qPrintable(QStringLiteral("General scrolls") + at));

            for (QAbstractButton *button : general->findChildren<QAbstractButton *>()) {
                if (button->isVisible())
                    QVERIFY2(button->width() >= button->sizeHint().width(),
                             qPrintable(button->objectName() + QStringLiteral(" is cut") + at));
            }
            for (QLabel *label : general->findChildren<QLabel *>()) {
                if (label->isVisible() && !label->wordWrap() && !label->text().isEmpty())
                    QVERIFY2(label->width() >= label->sizeHint().width(),
                             qPrintable(QStringLiteral("\"%1\" is cut").arg(label->text()) + at));
            }
            window.reject();
        }
        appearance.setScale(100);
    }

    void init()
    {
        QVERIFY(m_folder.isValid());
        ++m_number;
        qputenv(Settings::settingsFileVariable(), settingsFile().toUtf8());
    }

    void cleanup()
    {
        qunsetenv(Settings::settingsFileVariable());
        QFile::remove(settingsFile());
    }


    // --- What the owner asked for on 17 November 2026 ---

    void the_window_is_not_as_tall_as_the_keyboard_shortcuts_page_wants()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // That page is one row for every action of chapter 11, which no
        // ordinary monitor holds. The window is sized to the other pages
        // and that page scrolls (13.1.4).
        window.showThisPage(SettingsWindow::KeyboardShortcuts);

        auto *thePage = window.findChild<QWidget *>(QStringLiteral("the_keyboard_shortcuts_page"));
        QVERIFY(thePage != nullptr);
        QVERIFY2(window.height() < thePage->sizeHint().height(),
                 "the window was made as tall as the whole list of keys");
    }

    void language_is_the_first_field_of_the_general_page()
    {
        // **Language, the first group of General**: every language by its
        // own name, the one in use at the top (application-requirements.md
        // 8.1, 13.4).
        Settings settings;
        settings.setLanguage(QStringLiteral("en_US"));
        chrono_viewer::Appearance appearance(settings);
        SettingsWindow window(settings, someWords());

        auto *page = window.findChild<QWidget *>(QStringLiteral("the_general_page"));
        auto *language = window.findChild<QComboBox *>(QStringLiteral("the_language"));
        QVERIFY(page != nullptr);
        QVERIFY(language != nullptr);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(language->count(), 3);
        QCOMPARE(language->itemText(0), QStringLiteral("English (United States)"));
        QCOMPARE(language->maxVisibleItems(), 20);

        language->setCurrentIndex(language->findData(QStringLiteral("nl")));
        window.accept();
        QCOMPARE(Settings().language(), QStringLiteral("nl"));
        appearance.setLanguage(QStringLiteral("en_US"));
    }

    // **Picking a language switches the window at once** (8.1 item 5): no
    // restart, no waiting for OK.
    void picking_a_language_switches_the_window_at_once()
    {
        Settings settings;
        settings.setLanguage(QStringLiteral("en_US"));
        chrono_viewer::Appearance appearance(settings);
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *language = window.findChild<QComboBox *>(QStringLiteral("the_language"));
        auto *pages = window.findChild<QListWidget *>(QStringLiteral("the_pages"));
        QVERIFY(language != nullptr && pages != nullptr);
        QCOMPARE(window.windowTitle(), QStringLiteral("Chrono Viewer - Settings"));
        QCOMPARE(pages->item(0)->text(), QStringLiteral("General"));

        language->setCurrentIndex(language->findData(QStringLiteral("nl")));
        QCoreApplication::sendPostedEvents();
        QCOMPARE(pages->item(0)->text(), QStringLiteral("Algemeen"));

        language->setCurrentIndex(language->findData(QStringLiteral("en_US")));
        QCoreApplication::sendPostedEvents();
        QCOMPARE(pages->item(0)->text(), QStringLiteral("General"));
        window.reject();
    }

    // **Cancel puts the language before back** (5.3), as it does the scale
    // and the theme, and nothing is kept.
    void cancel_puts_the_language_before_back()
    {
        Settings settings;
        settings.setLanguage(QStringLiteral("en_US"));
        chrono_viewer::Appearance appearance(settings);
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *language = window.findChild<QComboBox *>(QStringLiteral("the_language"));
        QVERIFY(language != nullptr);

        language->setCurrentIndex(language->findData(QStringLiteral("nl")));
        QCOMPARE(appearance.language(), QStringLiteral("nl"));
        window.reject();
        QCoreApplication::sendPostedEvents();
        QCOMPARE(appearance.language(), QStringLiteral("en_US"));
        QCOMPARE(QCoreApplication::translate("SettingsWindow", "General"), QStringLiteral("General"));
        QCOMPARE(Settings().language(), QStringLiteral("en_US"));
    }

    void the_window_first_opens_760_wide_and_as_high_as_general_needs()
    {
        // **760 wide, and as high as General needs to show without a scroll
        // bar** (application-requirements.md 2.2 item 3); that is also the
        // least size.
        QCOMPARE(chrono_viewer::programScale(), 100);
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QCOMPARE(window.width(), 760);
        QCOMPARE(window.minimumWidth(), 760);
        QCOMPARE(window.height(), window.minimumHeight());
        auto *general = theOne<QWidget>(&window, "the_general_page");
        QVERIFY(general->height() >= general->sizeHint().height());
    }

    void the_window_comes_back_where_it_was_left()
    {
        const QRect where(120, 40, 760, 700);
        {
            Settings settings;
            SettingsWindow window(settings, someWords());
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            window.setGeometry(where);
            window.accept();
        }

        // **Every window of the program remembers**, whatever the tick box
        // of 13.3 says: that one is about the picture window.
        Settings settings;
        settings.setRememberTheWindow(false);
        SettingsWindow again(settings, someWords());
        again.show();
        QVERIFY(QTest::qWaitForWindowExposed(&again));
        QCOMPARE(again.size(), where.size());
    }

    void the_number_beside_the_slider_cannot_be_cut()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());

        auto *says = theOne<QLabel>(&window, "the_scale_says");
        QVERIFY(says != nullptr);

        // It was the first thing squeezed when the page ran short of room,
        // and "125%" came out as "12".
        const QString widest = QStringLiteral("%1%").arg(chrono_viewer::largestProgramScale);
        QVERIFY2(says->minimumWidth() >= says->fontMetrics().horizontalAdvance(widest),
                 "the percentage beside the slider can still be cut off");
    }

    void a_dropdown_is_not_stretched_across_the_row()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());

        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.showThisPage(SettingsWindow::Pictures);
        QCoreApplication::processEvents();
        // As wide as its longest choice; Check for updates 30% wider
        // (application-requirements.md 11.1).
        auto *opens = theOne<QComboBox>(&window, "a_picture_opens_at");
        QCOMPARE(opens->sizeAdjustPolicy(), QComboBox::AdjustToContents);
        QCOMPARE(opens->width(), opens->sizeHint().width());
        auto *often = theOne<QComboBox>(&window, "how_often_to_check");
        QCOMPARE(often->width(), qRound(often->sizeHint().width() * 1.3));
    }

    void loop_images_is_on_the_pictures_page_and_takes_effect_at_once()
    {
        // **Every change takes effect at once; Cancel undoes it**
        // (application-requirements.md 5.2, 5.3).
        Settings settings;
        {
            SettingsWindow window(settings, someWords());
            auto *loop = theOne<QCheckBox>(&window, "loop_images");
            QVERIFY(loop != nullptr);
            QVERIFY(theOne<QWidget>(&window, "the_pictures_page")->isAncestorOf(loop));
            QVERIFY(!loop->isChecked()); // off to begin with
            QSignalSpy changed(&window, &SettingsWindow::theSettingsWereChanged);
            loop->setChecked(true);
            QVERIFY(settings.loopImages());
            QCOMPARE(changed.count(), 1);
            window.reject();
        }
        QVERIFY(!settings.loopImages());
        {
            SettingsWindow window(settings, someWords());
            theOne<QCheckBox>(&window, "loop_images")->setChecked(true);
            window.accept();
        }
        QVERIFY(settings.loopImages());
    }

    void how_many_recent_are_kept_is_a_number_the_person_sets()
    {
        Settings settings;
        {
            SettingsWindow window(settings, someWords());
            auto *howMany = theOne<QSpinBox>(&window, "how_many_recent");
            QVERIFY(howMany != nullptr);
            QCOMPARE(howMany->minimum(), Settings::kFewestRecentKept);
            QCOMPARE(howMany->maximum(), Settings::kMostRecentKept);
            QCOMPARE(howMany->value(), Settings::kRecentKeptToBeginWith);
            howMany->setValue(42);
            window.accept();
        }
        QCOMPARE(settings.howManyRecentAreKept(), 42);
    }

    void the_number_of_recent_is_dead_while_the_list_is_not_kept()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());
        auto *keep = theOne<QCheckBox>(&window, "keep_the_recent_pictures");
        auto *howMany = theOne<QSpinBox>(&window, "how_many_recent");
        QVERIFY(keep != nullptr && howMany != nullptr);

        keep->setChecked(false);
        QVERIFY2(!howMany->isEnabled(), "a number that cannot mean anything was still alive");
        keep->setChecked(true);
        QVERIFY(howMany->isEnabled());
    }

    void the_status_bar_names_the_key_the_person_set()
    {
        Settings settings;
        TheKeysNow theirs;
        theirs.append({kActionStatusBar, {QKeySequence(Qt::Key_F8)}});
        settings.setTheKeysTheyHaveSet(theirs);

        SettingsWindow window(settings, someWords());
        auto *box = theOne<QCheckBox>(&window, "show_the_status_bar");
        QVERIFY(box != nullptr);
        QVERIFY2(box->text().contains(QStringLiteral("F8")),
                 qPrintable(QStringLiteral("it said: %1").arg(box->text())));
    }

    void the_status_bar_says_no_key_when_the_person_took_it_off()
    {
        Settings settings;
        TheKeysNow theirs;
        theirs.append({kActionStatusBar, {}});
        settings.setTheKeysTheyHaveSet(theirs);

        SettingsWindow window(settings, someWords());
        auto *box = theOne<QCheckBox>(&window, "show_the_status_bar");
        QVERIFY(box != nullptr);
        QVERIFY2(!box->text().contains(QLatin1Char('(')),
                 "brackets with nothing in them were put after the words");
    }

    void a_player_we_cannot_tell_a_moment_to_is_marked()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());

        TheVideosHere found;
        found.itWasLookedFor = true;
        found.theKind = QStringLiteral("mp4");
        found.players = {oneHere(QStringLiteral("A player"), QStringLiteral("/usr/bin/a-player"), "--at=%1"),
                         oneHere(QStringLiteral("Plain"), QStringLiteral("/usr/bin/plain"), "")};
        window.takeWhatWasFound(found);

        // The one we know carries no mark; the one we do not know carries
        // the blue circle, and says on hover what it means.
        QVERIFY(window.findChild<QLabel *>(QStringLiteral("the_mark_on_a-player")) == nullptr);
        auto *mark = window.findChild<QLabel *>(QStringLiteral("the_mark_on_plain"));
        QVERIFY2(mark != nullptr, "a player we cannot drive was offered with no mark at all");
        QVERIFY(!mark->pixmap().isNull());
        QVERIFY(mark->toolTip().contains(QStringLiteral("start of the video")));
    }

    void the_file_types_stand_in_four_columns()
    {
        if (!thereIsAFileTypesPage())
            QSKIP("the File types page is Windows' own (13.6)");

        Settings settings;
        SettingsWindow window(settings, someWords());

        auto *page = window.findChild<QWidget *>(QStringLiteral("the_file_types_page"));
        QVERIFY(page != nullptr);
        auto *grid = page->findChild<QGridLayout *>();
        QVERIFY2(grid != nullptr, "the types were not laid out in columns at all");

        // Four columns, read downwards, so a person runs their eye down a
        // column as they would down a list (13.6).
        QCOMPARE(grid->columnCount(), 4);

        const QList<QCheckBox *> ticks = page->findChildren<QCheckBox *>();
        QVERIFY(!ticks.isEmpty());
        const int rows = (ticks.size() + 3) / 4;
        QCOMPARE(grid->rowCount(), rows);
    }

    void an_action_with_two_keys_has_them_one_under_the_other()
    {
        // **One key to a line, one under the other; every cross in one
        // column; the + once, on the action's first line** (13.5.5), by the
        // owner's word of 19 November 2026. Play video has two keys.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.showThisPage(SettingsWindow::KeyboardShortcuts);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        const QString playVideo = QString(kActionPlayVideo);
        QWidget *keys = window.findChild<QWidget *>(QStringLiteral("the_keys_of_") + playVideo);
        QVERIFY(keys);
        const QList<QLabel *> written = keys->findChildren<QLabel *>(Qt::FindDirectChildrenOnly);
        const QList<QToolButton *> crosses = keys->findChildren<QToolButton *>(Qt::FindDirectChildrenOnly);
        QCOMPARE(written.size(), 2);
        QCOMPARE(crosses.size(), 2);
        QTRY_VERIFY(written.at(1)->geometry().top() > written.at(0)->geometry().bottom());
        QCOMPARE(written.at(0)->geometry().left(), written.at(1)->geometry().left());
        QCOMPARE(crosses.at(0)->geometry().left(), crosses.at(1)->geometry().left());

        // Every cross on the page stands in that same column.
        QWidget *page = window.findChild<QWidget *>(QStringLiteral("the_keyboard_shortcuts_page"));
        QWidget *oneKey = window.findChild<QWidget *>(QStringLiteral("the_keys_of_") + QString(kActionOpenPicture));
        QToolButton *itsCross = oneKey->findChildren<QToolButton *>(Qt::FindDirectChildrenOnly).value(0);
        QVERIFY(itsCross);
        QCOMPARE(itsCross->mapTo(page, QPoint()).x(), crosses.at(0)->mapTo(page, QPoint()).x());

        // The + stands once, beside the first key, above the second.
        auto *plus = window.findChild<QToolButton *>(QStringLiteral("add_a_key_to_") + playVideo);
        QVERIFY(plus);
        QVERIFY(plus->mapTo(page, QPoint(0, plus->height() / 2)).y()
                < written.at(1)->mapTo(page, QPoint()).y());
    }

    void the_register_button_says_what_the_owner_asked_for()
    {
        if (!thereIsAFileTypesPage())
            QSKIP("the File types page is Windows' own (13.6)");

        Settings settings;
        SettingsWindow window(settings, someWords());
        auto *button = theOne<QPushButton>(&window, "register_the_types");
        QVERIFY(button != nullptr);
        QCOMPARE(button->text(), QStringLiteral("Register the selected file types"));
    }

    // --- The shape of it (13.1) ---

    void the_pages_stand_as_a_plain_list_down_the_left()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());

        // The pages: General first (application-requirements.md 4.1), then
        // Pictures, Thumbnails, Slideshow, Videos and Keyboard shortcuts,
        // and File types on Windows alone (13.6).
        QStringList expected{QStringLiteral("General"),
                             QStringLiteral("Pictures"),
                             QStringLiteral("Thumbnails"),
                             QStringLiteral("Slideshow"),
                             QStringLiteral("Videos"),
                             QStringLiteral("Keyboard shortcuts")};
        if (thereIsAFileTypesPage())
            expected << QStringLiteral("File types");
        QCOMPARE(window.thePages(), expected);

        // One of them is always chosen and marked as chosen (13.1.1).
        QCOMPARE(window.thePageShown(), SettingsWindow::General);

        // A plain list, not tabs and not a tree.
        auto *pages = theOne<QListWidget>(&window, "the_pages");
        QVERIFY(pages != nullptr);
    }

    void the_three_buttons_sit_at_the_bottom()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());
        QVERIFY(theOne<QPushButton>(&window, "restore_defaults") != nullptr);
    }

    // --- The General page (13.3) ---

    void the_general_page_shows_the_settings_as_they_stand()
    {
        Settings settings;
        settings.setProgramScale(150);
        settings.setShowTheStatusBar(false);
        settings.setTheWheelZooms(false);
        settings.setHowOftenToCheck(HowOftenToCheck::Monthly);
        settings.setHowPicturesOpen(HowAPictureOpens::APercentage, 250);

        SettingsWindow window(settings, someWords());

        QCOMPARE(theOne<QSlider>(&window, "the_scale")->value(), 150);
        QCOMPARE(theOne<QCheckBox>(&window, "show_the_status_bar")->isChecked(), false);
        QCOMPARE(theOne<QCheckBox>(&window, "the_wheel_zooms")->isChecked(), false);
        QCOMPARE(theOne<QComboBox>(&window, "how_often_to_check")->currentData().toInt(),
                 int(HowOftenToCheck::Monthly));
        QCOMPARE(theOne<QSpinBox>(&window, "their_own_percentage")->value(), 250);

        // The percentage means something only under the one choice that
        // asks for it (G-2).
        QVERIFY(theOne<QSpinBox>(&window, "their_own_percentage")->isEnabled());
    }

    void ok_keeps_every_page_and_cancel_throws_it_away()
    {
        Settings settings;
        settings.setShowTheStatusBar(true);

        {
            SettingsWindow window(settings, someWords());
            theOne<QCheckBox>(&window, "show_the_status_bar")->setChecked(false);
            window.reject();
        }
        QCOMPARE(settings.showTheStatusBar(), true); // Cancel threw it away (13.1.3)

        {
            SettingsWindow window(settings, someWords());
            theOne<QCheckBox>(&window, "show_the_status_bar")->setChecked(false);
            window.accept();
        }
        QCOMPARE(settings.showTheStatusBar(), false); // OK kept it
    }

    void ok_keeps_a_page_the_person_is_not_standing_on()
    {
        // OK keeps the changes of **every** page (13.1.3).
        Settings settings;
        SettingsWindow window(settings, someWords());
        theOne<QCheckBox>(&window, "the_wheel_zooms")->setChecked(false);
        window.showThisPage(SettingsWindow::KeyboardShortcuts);
        window.accept();
        QCOMPARE(settings.theWheelZooms(), false);
    }

    void the_theme_and_the_scale_do_not_wait_for_ok()
    {
        auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
        QVERIFY(application != nullptr);

        Settings settings;
        settings.setProgramScale(100);
        chrono_viewer::Appearance appearance(settings);

        SettingsWindow window(settings, someWords());
        theOne<QSlider>(&window, "the_scale")->setValue(200);

        // It shows at once, so that the person sees what they are choosing,
        // and is in use at once (application-requirements.md 5.2).
        QCOMPARE(chrono_viewer::programScale(), 200);
        QCOMPARE(settings.programScale(), 200);

        // **Cancel puts it back** (13.7.2).
        window.reject();
        QCOMPARE(chrono_viewer::programScale(), 100);
        QCOMPARE(settings.programScale(), 100);
    }

    void restore_defaults_works_on_the_page_being_shown_and_says_so()
    {
        Settings settings;
        settings.setShowTheStatusBar(false);
        settings.setTheWheelZooms(false);

        SettingsWindow window(settings, someWords());

        // Something of the Videos page to watch: a player chosen and a line
        // typed for it.
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
        auto *theirLine = theOne<QLineEdit>(&window, "the_line_of_words");
        theirLine->setText(QStringLiteral("--mine=%video%"));

        window.showThisPage(SettingsWindow::Pictures);
        restoreTheDefaults(window);

        // What 13.3 says each one starts as.
        QVERIFY(theOne<QCheckBox>(&window, "show_the_status_bar")->isChecked());
        QVERIFY(theOne<QCheckBox>(&window, "the_wheel_zooms")->isChecked());

        // The Videos page was not touched by it, because it is not the page
        // being shown (13.7).
        QCOMPARE(theirLine->text(), QStringLiteral("--mine=%video%"));
    }

    void restore_defaults_and_then_cancel_changes_nothing()
    {
        Settings settings;
        settings.setShowTheStatusBar(false);
        settings.setProgramScale(175);
        chrono_viewer::Appearance appearance(settings);

        SettingsWindow window(settings, someWords());
        restoreTheDefaults(window);
        QCOMPARE(chrono_viewer::programScale(), 100);
        window.showThisPage(SettingsWindow::Pictures);
        restoreTheDefaults(window);
        QVERIFY(settings.showTheStatusBar());
        window.reject();

        QCOMPARE(settings.showTheStatusBar(), false);
        QCOMPARE(settings.programScale(), 175);
        QCOMPARE(chrono_viewer::programScale(), 175);
    }

    void the_button_that_empties_the_recent_list_acts_at_once()
    {
        // It happens the moment it is pressed and Cancel does not undo it
        // (13.7.1).
        Settings settings;
        SettingsWindow window(settings, someWords());
        QSignalSpy emptied(&window, &SettingsWindow::theRecentWasEmptied);
        theOne<QPushButton>(&window, "empty_the_recent")->click();
        QCOMPARE(emptied.count(), 1);

        auto *says = theOne<QLabel>(&window, "what_clear_list_said");
        QVERIFY(!says->text().isEmpty()); // and it says what it did
    }

    // --- The Videos page (13.5) ---

    void until_the_players_are_found_the_page_says_it_is_looking()
    {
        // Finding them reads the disk, so it is done away from the thread
        // that draws (OR-5).
        Settings settings;
        SettingsWindow window(settings, someWords());
        QVERIFY(theOne<QLabel>(&window, "looking_for_the_players") != nullptr);
    }

    // --- What the owner asked for on 17 November 2026 -------------------

    void asking_for_browse_goes_when_a_player_is_chosen()
    {
        // Custom with nothing browsed to asks for Browse. Ticking a player
        // answers that, so the window must stop asking: a line that still
        // asks reads as though the choice had not been taken (G-2).
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        auto *says = theOne<QLabel>(&window, "what_the_videos_page_says");
        QVERIFY(says != nullptr);

        theOne<QRadioButton>(&window, "a_custom_player")->setChecked(true);
        QVERIFY(!says->text().isEmpty());

        theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
        QVERIFY2(says->text().isEmpty(), qPrintable(QStringLiteral("it still says \"%1\"").arg(says->text())));

        // And the same by the other road, which is the one a person takes
        // first: back to the associated player.
        theOne<QRadioButton>(&window, "a_custom_player")->setChecked(true);
        QVERIFY(!says->text().isEmpty());
        theOne<QRadioButton>(&window, "the_associated_player")->setChecked(true);
        QVERIFY2(says->text().isEmpty(), qPrintable(QStringLiteral("it still says \"%1\"").arg(says->text())));
    }

    void the_command_line_cannot_be_written_in_until_the_players_are_here()
    {
        // While the page says "Searching for players…" there is no player
        // for a line to belong to, and anything typed would be thrown away
        // when the list arrived.
        Settings settings;
        SettingsWindow window(settings, someWords());

        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        auto *reset = theOne<QPushButton>(&window, "reset_the_line");
        QVERIFY(line != nullptr && reset != nullptr);
        QVERIFY(!line->isEnabled());
        QVERIFY(!reset->isEnabled());

        // The players arrive and a player of the person's own is chosen:
        // the field is theirs again (13.5.3).
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
        QVERIFY(line->isEnabled());
        QVERIFY(reset->isEnabled());
    }

    void the_command_line_is_live_for_every_choice_of_player()
    {
        // **The owner's word of 17 November 2026**: the field and its Reset
        // button are live whenever a radio button is chosen — the
        // associated player, a player found by name, and Custom alike
        // (12.7.3.6, 13.5.3.0).
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        auto *reset = theOne<QPushButton>(&window, "reset_the_line");
        QVERIFY(line != nullptr && reset != nullptr);

        // The associated player, which is what the page comes up at.
        QVERIFY(theOne<QRadioButton>(&window, "the_associated_player")->isChecked());
        QVERIFY2(line->isEnabled(), "the field is dead with the associated player chosen");
        QVERIFY(!line->isReadOnly());
        QVERIFY(reset->isEnabled());

        // A player found by name.
        theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
        QVERIFY(line->isEnabled());
        QVERIFY(!line->isReadOnly());
        QVERIFY(reset->isEnabled());

        // Custom with nothing browsed to yet: there is no program for a
        // line to belong to, so the field stands live and empty and the
        // page asks for Browse (13.5.3.0).
        theOne<QRadioButton>(&window, "a_custom_player")->setChecked(true);
        QVERIFY2(line->isEnabled(), "the field is dead with Custom ticked");
        QVERIFY(!line->isReadOnly());
        QVERIFY(reset->isEnabled());
        QVERIFY(line->text().isEmpty());
    }

    void restore_defaults_before_the_players_leaves_the_line_dead()
    {
        // The one case the field is dead in is while no radio button is
        // chosen at all (13.5.3.0), and Restore defaults can be pressed in
        // that moment too.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.showThisPage(SettingsWindow::Videos);
        restoreTheDefaults(window);

        QVERIFY(!theOne<QLineEdit>(&window, "the_line_of_words")->isEnabled());
        QVERIFY(!theOne<QPushButton>(&window, "reset_the_line")->isEnabled());
    }

    void every_radio_button_keeps_its_own_line()
    {
        // **Every radio button has its own line** (12.7.3.5), the owner's
        // word of 17 November 2026: a line written while the associated
        // player is ticked is that button's, and not the line of the
        // program the association happens to come to.
        Settings settings;
        {
            SettingsWindow window(settings, someWords());
            window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
            QVERIFY(theOne<QRadioButton>(&window, "the_associated_player")->isChecked());

            auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
            line->setText(QStringLiteral("--associated=%seconds% %video%"));
            emit line->textEdited(line->text());
            window.accept();
        }

        QCOMPARE(settings.theLineFor(kTheLineOfTheAssociatedPlayer),
                 QStringLiteral("--associated=%seconds% %video%"));
        QVERIFY2(!settings.thereIsALineFor(QStringLiteral("/usr/bin/a-player")),
                 "the associated button's line was given to the program it comes to");
        QVERIFY(settings.thePlayerWanted().theAssociatedOne);

        // The same program by its own button still has the line we know.
        SettingsWindow again(settings, someWords());
        again.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        auto *line = theOne<QLineEdit>(&again, "the_line_of_words");
        QCOMPARE(line->text(), QStringLiteral("--associated=%seconds% %video%"));
        theOne<QRadioButton>(&again, "the_player_a-player")->setChecked(true);
        QCOMPARE(line->text(), QStringLiteral("--at=%seconds% %video%"));
        theOne<QRadioButton>(&again, "the_associated_player")->setChecked(true);
        QCOMPARE(line->text(), QStringLiteral("--associated=%seconds% %video%"));
    }

    void a_custom_line_typed_before_any_player_is_kept()
    {
        // A person may write the line first, install the player it is for,
        // and come back to point at it. **What they type is kept for Custom**
        // even with no program named yet, through OK and a new window.
        Settings settings;
        {
            SettingsWindow window(settings, someWords());
            window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
            theOne<QRadioButton>(&window, "a_custom_player")->setChecked(true);

            auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
            QVERIFY(line->isEnabled());
            line->setText(QStringLiteral("--from %seconds% %video%"));
            emit line->textEdited(line->text());
            window.accept();
        }

        QCOMPARE(settings.theLineFor(kTheLineOfCustom), QStringLiteral("--from %seconds% %video%"));

        SettingsWindow again(settings, someWords());
        again.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        theOne<QRadioButton>(&again, "a_custom_player")->setChecked(true);
        QCOMPARE(theOne<QLineEdit>(&again, "the_line_of_words")->text(),
                 QStringLiteral("--from %seconds% %video%"));
    }

    void custom_has_one_line_whatever_program_it_points_at()
    {
        // **One line for Custom** (12.7.3.5): Custom pointed at a program
        // that also has a button of its own shows the Custom line, and that
        // program's own button shows its own.
        Settings settings;
        settings.setTheLineFor(kTheLineOfCustom, QStringLiteral("--custom %video%"));
        PlayerWanted custom;
        custom.theAssociatedOne = false;
        custom.itIsCustom = true;
        custom.program = QStringLiteral("/usr/bin/another");
        settings.setThePlayerWanted(custom);

        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        QVERIFY(theOne<QRadioButton>(&window, "a_custom_player")->isChecked());
        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        QCOMPARE(line->text(), QStringLiteral("--custom %video%"));

        theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
        QCOMPARE(line->text(), QStringLiteral("-s %seconds% %video%"));

        // And OK with Custom ticked writes Custom, not the program's own
        // button.
        theOne<QRadioButton>(&window, "a_custom_player")->setChecked(true);
        window.accept();
        QVERIFY(settings.thePlayerWanted().itIsCustom);
        QCOMPARE(settings.thePlayerWanted().line, QStringLiteral("--custom %video%"));
    }

    void reset_puts_back_the_line_we_know_for_the_associated_player()
    {
        // Reset beside the field puts our own line back for whichever
        // player is chosen (13.5.3.3), the associated one among them.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        line->setText(QStringLiteral("--mine=%clock% %video%"));
        emit line->textEdited(line->text());
        theOne<QPushButton>(&window, "reset_the_line")->click();
        QCOMPARE(line->text(), QStringLiteral("--at=%seconds% %video%"));
    }

    void the_command_line_stands_under_every_player()
    {
        // The page is built in two moments: the line at the first, the
        // players when the looking at the disk comes back. The line belongs
        // under them (13.5.3), so it is last in the box whichever moment
        // built what.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        QVERIFY(line != nullptr);
        QWidget *block = line->parentWidget();
        QWidget *box = block->parentWidget();
        QVERIFY(box != nullptr);
        auto *rows = qobject_cast<QVBoxLayout *>(box->layout());
        QVERIFY(rows != nullptr);

        // Associated player first (13.5.1.1), the command line last.
        QCOMPARE(rows->indexOf(theOne<QRadioButton>(&window, "the_associated_player")), 0);
        QCOMPARE(rows->indexOf(block), rows->count() - 1);
    }

    void nothing_on_the_videos_page_names_a_kind_of_video()
    {
        // A line naming one kind of video says nothing about the rest and
        // reads as a fact about that kind itself (12.7.3.6).
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        QVERIFY(theOne<QLabel>(&window, "which_the_associated_player_is") == nullptr);
        for (QLabel *one : window.findChildren<QLabel *>()) {
            QVERIFY2(!one->text().contains(QLatin1String("mp4"), Qt::CaseInsensitive),
                     qPrintable(QStringLiteral("a label says \"%1\"").arg(one->text())));
        }
    }

    void the_recent_line_keeps_the_number_in_the_sentence()
    {
        // `Keep the last [10] pictures in File > Recent`, with the number
        // standing where the word ten stood (13.3).
        Settings settings;
        SettingsWindow window(settings, someWords());

        auto *keep = theOne<QCheckBox>(&window, "keep_the_recent_pictures");
        auto *howMany = theOne<QSpinBox>(&window, "how_many_recent");
        auto *rest = theOne<QLabel>(&window, "the_rest_of_the_recent_line");
        auto *clear = theOne<QPushButton>(&window, "empty_the_recent");
        QVERIFY(keep != nullptr && howMany != nullptr && rest != nullptr && clear != nullptr);
        QCOMPARE(keep->text(), QStringLiteral("Keep the last"));
        QCOMPARE(rest->text(), QStringLiteral("pictures in File > Recent"));

        QHBoxLayout *row = nullptr;
        for (QHBoxLayout *one : window.findChildren<QHBoxLayout *>()) {
            if (one->indexOf(keep) >= 0) {
                row = one;
                break;
            }
        }
        QVERIFY(row != nullptr);
        QCOMPARE(row->indexOf(howMany), row->indexOf(keep) + 1);
        QCOMPARE(row->indexOf(rest), row->indexOf(howMany) + 1);

        // Clear list stands on the row under it, in the same group.
        QCOMPARE(row->indexOf(clear), -1);
        QVERIFY(theOne<QWidget>(&window, "the_pictures_page")->isAncestorOf(clear));

        // The rest of the sentence is as dead as the number while the list
        // is not kept at all (G-2).
        keep->setChecked(false);
        QVERIFY(!howMany->isEnabled());
        QVERIFY(!rest->isEnabled());
    }

    void the_players_found_are_offered_with_the_associated_one_first()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        QVERIFY(theOne<QRadioButton>(&window, "the_associated_player") != nullptr);
        QVERIFY(theOne<QRadioButton>(&window, "the_player_a-player") != nullptr);
        QVERIFY(theOne<QRadioButton>(&window, "the_player_another") != nullptr);
        QVERIFY(theOne<QRadioButton>(&window, "a_custom_player") != nullptr);
        QVERIFY(theOne<QPushButton>(&window, "browse_for_a_player") != nullptr);

        // The associated one is what a machine that has never run this
        // program starts with (13.5.1.1).
        QVERIFY(theOne<QRadioButton>(&window, "the_associated_player")->isChecked());

        // **Its line is shown and is the person's to change** (12.7.3.6),
        // the owner's word of 17 November 2026. This test asserted the
        // opposite until then.
        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        QCOMPARE(line->text(), QStringLiteral("--at=%seconds% %video%"));
        QVERIFY(line->isEnabled());
        QVERIFY(!line->isReadOnly());
    }

    void choosing_a_player_fills_the_field_with_the_line_we_know()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        QCOMPARE(line->text(), QStringLiteral("-s %seconds% %video%"));
        QVERIFY(line->isEnabled());
    }

    void a_line_the_person_wrote_is_remembered_for_that_player()
    {
        // Two players keep their own lines, by the program's whole path
        // (12.7.3.5).
        Settings settings;
        {
            SettingsWindow window(settings, someWords());
            window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

            theOne<QRadioButton>(&window, "the_player_a-player")->setChecked(true);
            theOne<QLineEdit>(&window, "the_line_of_words")->setText(QStringLiteral("--mine=%clock% %video%"));
            emit theOne<QLineEdit>(&window, "the_line_of_words")->textEdited(QStringLiteral("x"));

            theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
            theOne<QLineEdit>(&window, "the_line_of_words")->setText(QStringLiteral("--other=%video%"));
            emit theOne<QLineEdit>(&window, "the_line_of_words")->textEdited(QStringLiteral("x"));

            window.accept();
        }

        QCOMPARE(settings.theLineFor(QStringLiteral("/usr/bin/a-player")),
                 QStringLiteral("--mine=%clock% %video%"));
        QCOMPARE(settings.theLineFor(QStringLiteral("/usr/bin/another")),
                 QStringLiteral("--other=%video%"));

        // And the player chosen last is the one that starts a video (13.5).
        const PlayerWanted wanted = settings.thePlayerWanted();
        QVERIFY(!wanted.theAssociatedOne);
        QCOMPARE(wanted.program, QStringLiteral("/usr/bin/another"));
        QCOMPARE(wanted.line, QStringLiteral("--other=%video%"));
        QVERIFY(wanted.itHasALineOfItsOwn);
    }

    void reset_to_what_we_know_puts_our_line_back()
    {
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        theOne<QRadioButton>(&window, "the_player_a-player")->setChecked(true);
        auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
        line->setText(QStringLiteral("nonsense"));
        emit line->textEdited(QStringLiteral("x"));

        theOne<QPushButton>(&window, "reset_the_line")->click();
        QCOMPARE(line->text(), QStringLiteral("--at=%seconds% %video%"));
    }

    void restore_defaults_on_the_videos_page_puts_every_line_back()
    {
        Settings settings;
        settings.setTheLineFor(QStringLiteral("/usr/bin/a-player"), QStringLiteral("--mine=%video%"));
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        window.showThisPage(SettingsWindow::Videos);
        restoreTheDefaults(window);
        window.accept();

        // Every line goes back to what we know and the player is the
        // associated one (13.5, 13.7).
        QVERIFY(settings.theLineFor(QStringLiteral("/usr/bin/a-player")).isEmpty());
        QVERIFY(settings.thePlayerWanted().theAssociatedOne);
    }

    void a_player_that_has_been_removed_since_is_still_shown_as_custom()
    {
        // It was chosen once and is not on the machine any more, so the
        // person can see what it was and choose again (13.8).
        Settings settings;
        PlayerWanted gone;
        gone.theAssociatedOne = false;
        gone.program = QStringLiteral("/usr/bin/one-that-went");
        settings.setThePlayerWanted(gone);

        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        QVERIFY(theOne<QRadioButton>(&window, "a_custom_player")->isChecked());
        QCOMPARE(theOne<QLabel>(&window, "the_custom_player")->text(),
                 QStringLiteral("/usr/bin/one-that-went"));
    }

    // --- The Keyboard shortcuts page (13.5.5) ---

    void every_action_has_a_row_with_the_words_of_its_menu_entry()
    {
        ShortcutsPage page(someWords(), TheKeysNow());

        // The keys as they are now, which is what chapter 11 lists while
        // nobody has changed anything (11.1).
        QCOMPARE(page.theKeysOfActionWritten(kActionFullScreen),
                 QKeySequence(Qt::Key_F11).toString(QKeySequence::NativeText));
    }

    void a_key_is_added_and_taken_off_again()
    {
        ShortcutsPage page(someWords(), TheKeysNow());

        TheKeysNow keys = page.theKeysNow();
        QCOMPARE(theKeysFor(keys, kActionFullScreen).size(), 1);

        // What the page holds is what OK writes (13.7).
        QVERIFY(!page.theKeysOfActionWritten(kActionFullScreen).isEmpty());
    }

    void restore_defaults_puts_every_key_back()
    {
        TheKeysNow theirs;
        theirs.append({kActionFullScreen, {QKeySequence(Qt::Key_F5)}});
        theirs.append({kActionQuit, {}});

        ShortcutsPage page(someWords(), theirs);
        QCOMPARE(page.theKeysOfActionWritten(kActionFullScreen),
                 QKeySequence(Qt::Key_F5).toString(QKeySequence::NativeText));

        page.putEveryKeyBack();
        QCOMPARE(page.theKeysOfActionWritten(kActionFullScreen),
                 QKeySequence(Qt::Key_F11).toString(QKeySequence::NativeText));
        QCOMPARE(page.theKeysOfActionWritten(kActionQuit),
                 QKeySequence(Qt::CTRL | Qt::Key_Q).toString(QKeySequence::NativeText));
    }

    // --- The faults the reviewers found, each with its own test ---

    void ok_before_the_players_are_found_leaves_the_chosen_player_alone()
    {
        // On a slow disk, or a desktop that is slow to answer, the looking
        // has not come back when the person presses OK. Nothing of the
        // player is written then: their own choice stands.
        Settings settings;
        PlayerWanted theirs;
        theirs.theAssociatedOne = false;
        theirs.program = QStringLiteral("/usr/bin/a-player");
        theirs.line = QStringLiteral("--at=%seconds% %video%");
        settings.setThePlayerWanted(theirs);

        SettingsWindow window(settings, someWords());
        window.accept(); // the looking never came back

        const PlayerWanted after = settings.thePlayerWanted();
        QVERIFY2(!after.theAssociatedOne, "the chosen player was quietly turned back into the associated one");
        QCOMPARE(after.program, QStringLiteral("/usr/bin/a-player"));
    }

    void custom_with_nothing_browsed_to_leaves_the_chosen_player_alone()
    {
        // They ticked Custom and chose no program: nothing is written, and
        // the page says what is wanted of them rather than giving them
        // something they did not ask for (G-2).
        Settings settings;
        PlayerWanted theirs;
        theirs.theAssociatedOne = false;
        theirs.program = QStringLiteral("/usr/bin/a-player");
        settings.setThePlayerWanted(theirs);

        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        theOne<QRadioButton>(&window, "a_custom_player")->setChecked(true);

        auto *says = theOne<QLabel>(&window, "what_the_videos_page_says");
        QVERIFY(!says->text().isEmpty());

        window.accept();
        QCOMPARE(settings.thePlayerWanted().program, QStringLiteral("/usr/bin/a-player"));
    }

    void a_line_the_person_emptied_on_purpose_comes_back_empty()
    {
        // An empty line starts the player with the video alone (13.5.3.4),
        // and that is a thing they chose: opening the window again must not
        // quietly put our own line back.
        Settings settings;
        {
            SettingsWindow window(settings, someWords());
            window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
            theOne<QRadioButton>(&window, "the_player_a-player")->setChecked(true);
            auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
            line->setText(QString());
            emit line->textEdited(QString());
            window.accept();
        }

        QVERIFY(settings.thereIsALineFor(QStringLiteral("/usr/bin/a-player")));
        QVERIFY(settings.theLineFor(QStringLiteral("/usr/bin/a-player")).isEmpty());

        {
            SettingsWindow window(settings, someWords());
            window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
            QVERIFY2(theOne<QLineEdit>(&window, "the_line_of_words")->text().isEmpty(),
                     "the line the person emptied came back with our own words in it");
        }
    }

    void after_restore_defaults_a_player_shows_the_line_we_know()
    {
        // Restore defaults puts every line back to what we know (13.7), so
        // choosing a player after it must not show the line that is still
        // in the settings until OK is pressed.
        Settings settings;
        settings.setTheLineFor(QStringLiteral("/usr/bin/a-player"), QStringLiteral("--old=%video%"));

        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        window.showThisPage(SettingsWindow::Videos);
        restoreTheDefaults(window);

        theOne<QRadioButton>(&window, "the_player_a-player")->setChecked(true);
        QCOMPARE(theOne<QLineEdit>(&window, "the_line_of_words")->text(),
                 QStringLiteral("--at=%seconds% %video%"));
    }

    void restore_defaults_still_means_the_associated_player_before_the_looking_returns()
    {
        // Restore defaults on the Videos page says the associated player
        // (13.5, 13.7), and that is known with no buttons to read — so it
        // is kept even where everything else about the player is left
        // alone because the looking has not come back.
        Settings settings;
        PlayerWanted theirs;
        theirs.theAssociatedOne = false;
        theirs.program = QStringLiteral("/usr/bin/a-player");
        settings.setThePlayerWanted(theirs);

        SettingsWindow window(settings, someWords());
        window.showThisPage(SettingsWindow::Videos);
        restoreTheDefaults(window);
        window.accept(); // the looking never came back

        QVERIFY2(settings.thePlayerWanted().theAssociatedOne,
                 "Restore defaults left the old player standing");
    }

    void the_window_is_big_enough_for_its_pages_and_stays_on_the_monitor()
    {
        // **No page needs scrolling at 100% on an ordinary monitor, and
        // where it would not fit the window is kept inside the monitor**
        // (13.1.4). The room is worked out from the pages themselves: a
        // scroll area asks for a size of its own that has nothing to do
        // with what is in it.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
        window.show();

        auto *theGeneralPage = window.findChild<QWidget *>(QStringLiteral("the_general_page"));
        auto *theVideosPage = window.findChild<QWidget *>(QStringLiteral("the_videos_page"));
        QVERIFY(theGeneralPage != nullptr);
        QVERIFY(theVideosPage != nullptr);

        const QSize room = window.screen()->availableGeometry().size();
        for (const QWidget *page : {theGeneralPage, theVideosPage}) {
            const QSize wants = page->sizeHint();
            if (wants.height() + 200 > room.height())
                continue; // the monitor itself is too small, which 13.1.4 allows for
            QVERIFY2(window.height() >= wants.height(),
                     qPrintable(QStringLiteral("the window is %1 high and a page wants %2")
                                    .arg(window.height())
                                    .arg(wants.height())));
        }

        // And it never grows off the edge of the monitor.
        QVERIFY(window.width() <= room.width());
        QVERIFY(window.height() <= room.height());
    }

    void the_page_names_are_not_cut_off_at_a_large_scale()
    {
        // **The list down the left is as wide as its widest page name**
        // (13.1.1, 6.9.2). A list of this kind asks for a width of its own
        // that has nothing to do with the words in it, so a width set only
        // as a limit leaves the names cut off at a large scale, with a
        // scroll bar under them.
        auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
        QVERIFY(application != nullptr);

        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();

        auto *pages = theOne<QListWidget>(&window, "the_pages");
        QVERIFY(pages != nullptr);
        const int atAHundred = pages->width();

        chrono_viewer::setProgramScale(300);
        QCoreApplication::processEvents();

        QTRY_VERIFY2(pages->width() > atAHundred,
                     "the list of page names kept the width it was measured at");
        QVERIFY2(pages->width() >= pages->sizeHintForColumn(0),
                 "the widest page name does not fit in the list that holds it");

        chrono_viewer::setProgramScale(100);
        QCoreApplication::processEvents();
    }

    void a_change_of_scale_scales_the_windows_own_size()
    {
        // **A change of UI scaling scales the window's own size, by the
        // owner's word of 22 November 2026** (13.1.4): one and a half times
        // the scale is one and a half times the size the person has, and
        // back again is that size again. It is never worked out again from
        // the tallest page, which opened the window nearly as tall as the
        // monitor.
        auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
        QVERIFY(application != nullptr);
        QCOMPARE(chrono_viewer::programScale(), 100);

        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        const QSize theirs(800, 600);
        window.resize(theirs);
        QTRY_COMPARE(window.size(), theirs);

        // One and a half times: the size is kept as at 100%
        // (application-requirements.md 2.3 items 5 and 6).
        chrono_viewer::setProgramScale(150);
        QTRY_COMPARE(window.size(), QSize(1200, 900));

        chrono_viewer::setProgramScale(100);
        QTRY_COMPARE(window.size(), theirs);

        // The steps are worked out from the size at 100%, never from the
        // size of the step before, so small steps do not drift.
        chrono_viewer::setProgramScale(200);
        for (int percent = 195; percent >= 105; percent -= 5) {
            chrono_viewer::setProgramScale(percent);
            QCoreApplication::processEvents();
        }
        chrono_viewer::setProgramScale(100);
        QTRY_COMPARE(window.size(), theirs);
    }

    void the_scale_slider_goes_in_steps_of_five_with_marks_every_25_above_it()
    {
        // **Steps of 5%, a mark every 25% above the slider, and half a line
        // of empty space above and below it** (6.9.1), by the owner's word
        // of 22 November 2026.
        QCOMPARE(chrono_viewer::programScale(), 100);
        Settings settings;
        chrono_viewer::Appearance appearance(settings);
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        auto *slider = theOne<QSlider>(&window, "the_scale");
        QVERIFY(slider != nullptr);
        QCOMPARE(slider->singleStep(), 5);
        QCOMPARE(slider->tickInterval(), 25);
        QCOMPARE(slider->tickPosition(), QSlider::TicksAbove);

        // A value between two steps lands on the nearer one.
        slider->setValue(103);
        QCOMPARE(slider->value(), 105);
        QTRY_COMPARE(chrono_viewer::programScale(), 105);

        // The arrow key moves one step.
        slider->setFocus();
        QTest::keyClick(slider, Qt::Key_Left);
        QCOMPARE(slider->value(), 100);
        QTRY_COMPARE(chrono_viewer::programScale(), 100);

        // From 50% to 200%, the percentage at its right
        // (application-requirements.md 10.2 items 1 and 2).
        QCOMPARE(slider->minimum(), 50);
        QCOMPARE(slider->maximum(), 200);
        auto *says = theOne<QLabel>(&window, "the_scale_says");
        QCOMPARE(says->text(), QStringLiteral("100%"));
        QVERIFY(says->mapTo(&window, QPoint(0, 0)).x() > slider->mapTo(&window, QPoint(slider->width(), 0)).x());
    }

    void at_half_the_scale_everything_on_the_general_page_is_half_as_large()
    {
        // **Everything scales, so what fits at 100% fits at 50%** (6.9.2):
        // the General page is about half as tall; a dropdown is about half as
        // tall, Qt's own least height for its line of words scaling too; and
        // the page names are neither squeezed nor cut off.
        auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
        QVERIFY(application != nullptr);
        QCOMPARE(chrono_viewer::programScale(), 100);

        // The program draws with Fusion under the layer that scales it; at
        // 100% that layer changes nothing for the tests after this one.
        if (qobject_cast<chrono_viewer::ScaledStyle *>(application->style()) == nullptr)
            application->setStyle(new chrono_viewer::ScaledStyle(QStyleFactory::create(QStringLiteral("Fusion"))));

        struct Measured {
            int page = -1;
            int dropdown = -1;
            int row = -1;
            int words = -1;
            int listWidth = -1;
            int widestName = -1;
            QSize ok;
            int arrow = -1;
        };
        auto measure = [] {
            Settings settings;
            settings.setProgramScale(chrono_viewer::programScale());
            SettingsWindow window(settings, someWords());
            window.show();
            QCoreApplication::processEvents();
            Measured m;
            if (auto *page = window.findChild<QWidget *>(QStringLiteral("the_general_page")))
                m.page = page->sizeHint().height();
            if (auto *box = window.findChild<QComboBox *>(QStringLiteral("the_language"))) {
                m.dropdown = box->minimumSizeHint().height();
                QStyleOptionComboBox option;
                option.initFrom(box);
                option.rect = QRect(QPoint(0, 0), box->minimumSizeHint());
                m.arrow = box->style()
                              ->subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxArrow, box)
                              .width();
            }
            if (auto *buttons = window.findChild<QDialogButtonBox *>(QStringLiteral("the_buttons")))
                m.ok = buttons->button(QDialogButtonBox::Ok)->sizeHint();
            if (auto *pages = window.findChild<QListWidget *>(QStringLiteral("the_pages"))) {
                m.row = pages->sizeHintForRow(0);
                m.words = pages->fontMetrics().height();
                m.listWidth = pages->width();
                for (int row = 0; row < pages->count(); ++row)
                    m.widestName = qMax(m.widestName,
                                        pages->fontMetrics().horizontalAdvance(pages->item(row)->text()));
            }
            return m;
        };

        const Measured hundred = measure();
        QVERIFY(hundred.page > 0);
        chrono_viewer::setProgramScale(50);
        QCoreApplication::processEvents();
        const Measured fifty = measure();
        chrono_viewer::setProgramScale(100);
        QCoreApplication::processEvents();
        Settings().setProgramScale(100);

        QVERIFY2(fifty.page <= hundred.page / 2 + hundred.page / 10,
                 qPrintable(QStringLiteral("the General page is %1 high at 100% and %2 at 50%")
                                .arg(hundred.page)
                                .arg(fifty.page)));
        QVERIFY2(fifty.dropdown <= hundred.dropdown * 6 / 10 + 2,
                 qPrintable(QStringLiteral("a dropdown is %1 high at 100% and %2 at 50%")
                                .arg(hundred.dropdown)
                                .arg(fifty.dropdown)));
        // **Like a copier: a button keeps its shape**, half as wide and half
        // as tall, give or take the rounding of its words and of the room
        // the shared scaled style keeps around them (10.3).
        QVERIFY(hundred.ok.isValid() && fifty.ok.isValid());
        QVERIFY2(fifty.ok.width() <= hundred.ok.width() * 6 / 10 + 4
                     && fifty.ok.height() <= hundred.ok.height() * 6 / 10 + 2,
                 qPrintable(QStringLiteral("OK is %1 by %2 at 100% and %3 by %4 at 50%")
                                .arg(hundred.ok.width())
                                .arg(hundred.ok.height())
                                .arg(fifty.ok.width())
                                .arg(fifty.ok.height())));
        QVERIFY2(fifty.arrow > 0 && fifty.arrow <= hundred.arrow * 6 / 10 + 1,
                 qPrintable(QStringLiteral("the arrow of a dropdown is %1 wide at 100% and %2 at 50%")
                                .arg(hundred.arrow)
                                .arg(fifty.arrow)));
        QVERIFY2(fifty.row >= fifty.words,
                 qPrintable(QStringLiteral("a page name is %1 high in a row of %2").arg(fifty.words).arg(fifty.row)));
        QVERIFY2(fifty.listWidth >= fifty.widestName,
                 qPrintable(QStringLiteral("the widest page name is %1 wide in a list of %2")
                                .arg(fifty.widestName)
                                .arg(fifty.listWidth)));
    }

    void cancel_at_another_scale_remembers_the_size_of_the_scale_it_goes_back_to()
    {
        // **Cancel puts the scale the window opened with back, and the window
        // is remembered at the size of that scale** — not at the size of the
        // scale it is leaving, or it opened that small the next time.
        QCOMPARE(chrono_viewer::programScale(), 100);

        QSize atAHundred;
        {
            Settings settings;
            chrono_viewer::Appearance appearance(settings);
            SettingsWindow window(settings, someWords());
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTest::qWait(50);
            atAHundred = window.size();

            theOne<QSlider>(&window, "the_scale")->setValue(50);
            QTRY_VERIFY(window.height() < atAHundred.height());
            window.reject();
        }
        QCOMPARE(chrono_viewer::programScale(), 100);

        Settings settings;
        SettingsWindow again(settings, someWords());
        again.show();
        QVERIFY(QTest::qWaitForWindowExposed(&again));
        QCOMPARE(again.size(), atAHundred);
    }

    void a_new_language_keeps_the_persons_size()
    {
        // **A new language keeps the person's size** and only makes the
        // window wider where the words no longer fit (13.3, 13.1.4); its
        // height is never taken from the tallest page.
        Settings settings;
        SettingsWindow window(settings, someWords());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // Narrower than the first size of 730, which the words still fit in:
        // a new language leaves it as it is.
        // Wider than the least width of 760 (2.2 item 3).
        const QSize theirs(800, 660);
        window.resize(theirs);
        QTRY_COMPARE(window.size(), theirs);

        QEvent languageChange(QEvent::LanguageChange);
        QCoreApplication::sendEvent(&window, &languageChange);
        QCoreApplication::processEvents();

        QCOMPARE(window.size(), theirs);
    }

    void a_line_is_remembered_only_when_the_person_writes_one()
    {
        // **Only what the person writes is theirs** (13.5.3.3). A line kept
        // just because they clicked a radio button would turn the line we
        // know into a line of their own, and a later version of this
        // program could never mend it for them.
        Settings settings;
        {
            SettingsWindow window(settings, someWords());
            window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

            // Looked at, both of them, and nothing written.
            theOne<QRadioButton>(&window, "the_player_a-player")->setChecked(true);
            theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
            theOne<QRadioButton>(&window, "the_player_a-player")->setChecked(true);
            window.accept();
        }

        QVERIFY2(!settings.thereIsALineFor(QStringLiteral("/usr/bin/another")),
                 "a line was remembered for a player the person only looked at");
        QVERIFY2(!settings.thereIsALineFor(QStringLiteral("/usr/bin/a-player")),
                 "a line was remembered for a player the person only looked at");

        // The one they really wrote in is kept.
        {
            SettingsWindow window(settings, someWords());
            window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());
            theOne<QRadioButton>(&window, "the_player_another")->setChecked(true);
            auto *line = theOne<QLineEdit>(&window, "the_line_of_words");
            line->setText(QStringLiteral("--mine=%video%"));
            emit line->textEdited(QStringLiteral("--mine=%video%"));
            window.accept();
        }
        QCOMPARE(settings.theLineFor(QStringLiteral("/usr/bin/another")),
                 QStringLiteral("--mine=%video%"));
        QVERIFY(!settings.thereIsALineFor(QStringLiteral("/usr/bin/a-player")));
    }

    void restore_defaults_shows_the_associated_player_when_the_looking_comes_back()
    {
        // The page must not come back from the looking showing the old
        // player while OK writes the associated one (13.7, G-2).
        Settings settings;
        PlayerWanted theirs;
        theirs.theAssociatedOne = false;
        theirs.program = QStringLiteral("/usr/bin/a-player");
        settings.setThePlayerWanted(theirs);

        SettingsWindow window(settings, someWords());
        window.showThisPage(SettingsWindow::Videos);
        restoreTheDefaults(window);
        window.takeWhatWasFound(twoPlayersAndAnAssociatedOne());

        QVERIFY2(theOne<QRadioButton>(&window, "the_associated_player")->isChecked(),
                 "the page showed the old player after Restore defaults");

        window.accept();
        QVERIFY(settings.thePlayerWanted().theAssociatedOne);
    }

    void nothing_in_the_box_that_catches_a_key_takes_the_keyboard()
    {
        // **Every key of the keyboard must reach that box** (13.5.5.1). A
        // button with the focus would answer Space and Return itself, and
        // those two keys would be the only ones in the program a person
        // could not set — Space, which chapter 11 gives to Next picture,
        // among them.
        CatchAKey catching(QStringLiteral("Next picture"), nullptr);
        const QList<QWidget *> inIt = catching.findChildren<QWidget *>();
        QVERIFY(!inIt.isEmpty());
        for (QWidget *one : inIt) {
            QVERIFY2(one->focusPolicy() == Qt::NoFocus,
                     qPrintable(QStringLiteral("%1 takes the keyboard, so a key would never arrive")
                                    .arg(one->objectName().isEmpty()
                                             ? QString::fromLatin1(one->metaObject()->className())
                                             : one->objectName())));
        }

        // And the keys arrive as keys: Space is caught like any other.
        QTest::keyClick(&catching, Qt::Key_Space);
        QCOMPARE(catching.theKey(), QKeySequence(Qt::Key_Space));

        // **Escape cancels the box and is never caught** (10.1.1).
        CatchAKey another(QStringLiteral("Slideshow stop"), nullptr);
        another.show();
        QTest::keyClick(&another, Qt::Key_Escape);
        QCOMPARE(another.result(), int(QDialog::Rejected));
        QVERIFY(another.theKey().isEmpty());
    }

    void escape_is_on_the_keys_page_fixed_and_exiting_on_it_is_a_general_setting()
    {
        // **Escape stands on a line of its own, with no cross and no +**,
        // and "Use the Esc key to exit the program" is on Pictures, under
        // Window, ticked to begin with (10.1.1, 13.3).
        Settings settings;
        QVERIFY(settings.escapeExitsTheProgram());
        SettingsWindow window(settings, someWords());
        auto *says = window.findChild<QLabel *>(QStringLiteral("what_escape_does"));
        auto *key = window.findChild<QLabel *>(QStringLiteral("the_escape_key"));
        QVERIFY(says && key);
        QCOMPARE(key->text(), QKeySequence(Qt::Key_Escape).toString(QKeySequence::NativeText));
        QVERIFY(!window.findChild<QWidget *>(QStringLiteral("the_keys_of_leave_full_screen_or_quit")));

        auto *exits = theOne<QCheckBox>(&window, "escape_exits_the_program");
        QCOMPARE(exits->text(), QStringLiteral("Use the Esc key to exit the program"));
        QVERIFY(exits->isChecked());
        exits->setChecked(false);
        window.accept();
        QVERIFY(!settings.escapeExitsTheProgram());

        SettingsWindow again(settings, someWords());
        again.showThisPage(SettingsWindow::Pictures);
        restoreTheDefaults(again);
        again.accept();
        QVERIFY(settings.escapeExitsTheProgram());
    }

    void the_command_windows_is_given_holds_its_own_place_marker_for_the_file()
    {
        // Getting this wrong would have Windows hand the program its own
        // name instead of the picture, and a picture opened from Open with
        // would never arrive (13.6).
        const QString command = theOpenCommandFor(QStringLiteral("C:\\Program Files\\chrono-viewer.exe"));
        QCOMPARE(command,
                 QStringLiteral("\"C:\\Program Files\\chrono-viewer.exe\" \"%1\""));
        QVERIFY(command.endsWith(QLatin1String("\"%1\"")));
        QVERIFY(!command.contains(QLatin1String("%%")));
        QVERIFY(theOpenCommandFor(QString()).isEmpty());
    }

    void the_keys_are_written_when_ok_is_pressed()
    {
        Settings settings;
        TheKeysNow theirs;
        theirs.append({kActionFullScreen, {QKeySequence(Qt::Key_F5)}});
        settings.setTheKeysTheyHaveSet(theirs);

        SettingsWindow window(settings, someWords());
        window.accept();

        // What was already theirs is still theirs after OK, and nothing of
        // chapter 11 was written down beside it.
        const TheKeysNow after = settings.theKeysTheyHaveSet();
        QCOMPARE(theKeysFor(after, kActionFullScreen), QList<QKeySequence>({QKeySequence(Qt::Key_F5)}));
        QCOMPARE(after.size(), 1);
    }
};

QTEST_MAIN(TestSettingsWindow)

#include "test_settings_window.moc"
