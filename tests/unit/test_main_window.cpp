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

#include "about_box.h"
#include "about_box_parts.h"
#include "image_view.h"
#include "message_line.h"
#include "update_available_dialog.h"
#include "updater.h"
#include "view_scale.h"
#include <QSignalSpy>
#include "a_sheet.h"
#include "file_pickers.h"
#include "main_window.h"
#include "slideshow.h"
#include "slideshow_layers.h"
#include "slide_fit.h"
#include "image_view.h"
#include "folder_model.h"
#include "folder_view.h"
#include "thumbnail_strip.h"
#include "appearance.h"
#include "c_message_box.h"
#include "language_switch.h"
#include "video_start.h"

#include "message_line.h"
#include "program_scale.h"
#include "settings_window.h"
#include "shortcuts.h"
#include "settings.h"
#include "theme.h"
#include "start_request.h"
#include "window_geometry.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QStyleHints>
#include <QContextMenuEvent>
#include <QHash>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMimeData>
#include <QImage>
#include <QLabel>
#include <QLocale>
#include <QScreen>
#include <QDesktopServices>
#include <QSettings>
#include <QUrl>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QAction>
#include <QClipboard>
#include <QGuiApplication>
#include <QMenu>
#include <QMenuBar>
#include <QTest>
#include <QStandardPaths>
#include <QTimer>
#include <QFileDialog>
#include <QHeaderView>
#include <QListView>
#include <QSplitter>
#include <QTreeView>
#include <QPushButton>
#include <QTextBlock>
#include <QScrollBar>
#include <QTextCursor>
#include <QTextEdit>

#include <algorithm>
#include <functional>

// --- Version ------------------------------------------------------------
// test_main_window.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: CMessageBox, sizes in KB, the About box of 640 by 480 with its minimize button, the shared theme and language
// v1.2.71: A copy not installed from a package has no Check for update, its warning where the button was
// v1.2.70: The About box of the application requirements 6: every size, the scroll bar and the keys, 11 points
//          and the colours
// v1.2.69: The About box measured by what shows (16 beside the icon, as tall as the icon, 16 above the licence);
//          the licence field holds only the licence file
// v1.2.68: The About box of Chrono Vault: its three lines as tall as the icon, the licence, 555 by 440; a newer
//          version offered in its own box, never in a line
// v1.0.29: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
// v1.0.28: The picture holds the keyboard focus, so the menu bar never keeps Escape
// v1.0.27: The slideshow's background color and its four fit modes
// v1.0.26: Paused, a pause mark stands over the picture, and no words are said
// v1.0.25: Space in Thumbnails with nothing selected starts at the first picture
// v1.0.24: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.23: With no folder known a picker never opens in the program's folder
// v1.0.22: Plus and Minus step through the four views in Thumbnails
// v1.0.21: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
// v1.0.20: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.19: The strip under the picture (9.10)
// v1.0.18: The folder view: Shift+T, Escape, the View menu, the keys, the headings and Dimensions
// v1.0.17: A language chosen changes the menus at once
// v1.0.16: The play button as tall as the bar, and a folder with its sub-folders staying whole
// v1.0.15: Save the rotation
// v1.0.14: Edit > Preferences…
// v1.0.13: The menu order the owner asked for
// v1.0.12: The two sizes of the mark, its room, and its corner
// v1.0.11: Play video, the mark, and a click or a key the moment a picture opens
// v1.0.10: Loop images, the number of recent, F1, and the words as they are now
// v1.0.9: The double-click now goes through the sheet behind the picture (chapter 12)
// v1.0.8: Full screen, the line over the picture, and the three places of the status bar
// v1.0.7: The window is made active the way Qt 6 asks for
// v1.0.6: The words of the question, and that Ignore is not a lasting trap
// v1.0.5: What Retry and Ignore really do to the file, and the exact reason shown
// v1.0.4: A whole path at the door, the system's own reason, the settings question, Escape
// v1.0.3: The menus, Recent, the clipboard, and what is greyed when it cannot be done
// v1.0.2: The folder, going through it, dropping, and a damaged picture in the way
// v1.0.1: The new words, and a folder given on the command line
// v1.0.0: Initial release

namespace {

// Answers the one question this program puts to a person while these tests
// run: the box of 14.7, when the settings cannot be written. It watches for
// the box standing in front, remembers which buttons it offered, and presses
// the one it was asked for — so that no test ever leaves a window waiting
// for somebody, and none of them is answered by a timer running out (OR-11).
//
// After the first answer it presses Ignore for anything further, so that a
// Retry which fails again cannot keep the test here for ever.
class AnswersTheQuestion
{
public:
    explicit AnswersTheQuestion(CMessageBox::StandardButton with,
                                std::function<void()> firstDoThis = {},
                                int pressItThisManyTimes = 1)
        : m_with(with)
        , m_firstDoThis(std::move(firstDoThis))
        , m_pressesLeft(pressItThisManyTimes)
    {
        m_timer.setInterval(5);
        QObject::connect(&m_timer, &QTimer::timeout, &m_timer, [this] { look(); });
        m_timer.start();
    }

    int howManyTimes() const { return m_answered; }
    CMessageBox::StandardButtons theButtonsItOffered() const { return m_offered; }
    CMessageBox::StandardButton whichItPressed() const { return m_pressed; }

    // The words the person reads: the program's own sentence, and the
    // system's words under it (14.4).
    QString theSentence() const { return m_sentence; }
    QString theReasonUnderIt() const { return m_reason; }

private:
    void look()
    {
        auto *box = qobject_cast<CMessageBox *>(QApplication::activeModalWidget());
        if (!box)
            return;

        m_offered = box->standardButtons();
        m_sentence = box->text();
        m_reason = box->informativeText();
        ++m_answered;
        if (m_firstDoThis) {
            m_firstDoThis();
            m_firstDoThis = {};
        }
        QAbstractButton *button = box->button(m_with);
        if (m_pressed == CMessageBox::NoButton)
            m_pressed = button ? m_with : CMessageBox::Ignore;
        if (--m_pressesLeft <= 0)
            m_with = CMessageBox::Ignore; // never ask for ever
        if (!button)
            button = box->button(CMessageBox::Ignore);
        if (button)
            button->click();
    }

    QTimer m_timer;
    CMessageBox::StandardButton m_with;
    std::function<void()> m_firstDoThis;
    CMessageBox::StandardButtons m_offered = CMessageBox::NoButton;
    QString m_sentence;
    QString m_reason;
    CMessageBox::StandardButton m_pressed = CMessageBox::NoButton;
    int m_pressesLeft = 1;
    int m_answered = 0;
};


// What is **really** in the settings file, as bytes. Asking another
// QSettings would not do: two of them on one path share what Qt has parsed,
// so a value still waiting to be written reads back as though it had been
// (measured with Qt 6.10.2). The file itself cannot lie.
static QByteArray whatIsReallyInTheFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QByteArray("<the file could not be read>");
    return file.readAll();
}

} // namespace

// The window itself, with a settings file of its own (13.2.1), on the
// screenless platform.
class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void a_language_chosen_changes_the_menus_at_once();
    void initTestCase();
    void init();
    void space_starts_the_slideshow_pauses_resumes_it_and_escape_stops_it();
    void the_slideshow_goes_on_when_the_time_is_up_and_ends_at_the_last_without_loop();
    void with_loop_the_slideshow_goes_on_at_the_first();
    void the_slideshow_passes_a_picture_that_cannot_be_read();
    void the_slideshow_shows_the_texts_it_is_asked_for();
    void space_in_thumbnails_starts_the_slideshow_from_the_selected_picture();
    void the_slideshow_change_gets_its_transition();
    void opening_thumbnails_stops_the_slideshow();
    void the_slideshow_fills_the_screen_as_the_page_says_on_its_background();
    void escape_backs_out_one_level_at_a_time_and_exits_only_if_the_person_says_so();
    void s_stops_the_slideshow();
    void escape_reaches_the_window_from_wherever_the_keyboard_is();
    void space_in_thumbnails_with_nothing_selected_starts_at_the_first_picture();
    void the_folder_view_opens_and_closes_and_escape_closes_it_before_full_screen();
    void choosing_a_shape_from_the_view_menu_opens_the_folder_view();
    void opening_a_picture_from_the_folder_view_closes_it_and_shows_that_picture();
    void while_the_folder_view_is_open_the_keys_of_the_picture_do_nothing();
    void a_heading_clicked_twice_turns_the_order_round();
    void a_dimensions_order_with_the_column_off_becomes_by_name();
    void sorting_by_dimensions_waits_for_the_sizes_and_then_sorts();
    void opening_a_picture_closes_the_folder_view();
    void enter_in_thumbnails_view_opens_the_selected_picture();
    void plus_and_minus_step_through_the_four_views_in_thumbnails();
    void t_turns_the_strip_on_and_off_and_it_takes_its_own_room();
    void the_strip_is_not_shown_while_the_folder_view_is_open();
    void in_full_screen_the_strip_lies_over_the_picture_under_the_bands_and_the_line();
    void a_click_on_the_strip_opens_that_picture();
    void the_strip_appears_with_the_picture_in_its_middle();
    void cleanup();

    void save_the_rotation_is_greyed_until_the_picture_is_turned();
    void a_picture_given_on_the_command_line_is_shown();
    void started_with_nothing_the_window_is_empty();
    void a_path_that_is_not_there_is_said_and_the_window_stays_empty();
    void several_paths_say_how_many_were_left();
    void a_picture_that_cannot_be_read_leaves_the_one_on_the_screen_alone();
    void a_folder_with_no_pictures_in_it_says_so();
    void a_chosen_folder_that_is_gone_leaves_the_person_where_they_were();
    void a_listing_still_on_its_way_does_not_take_over_the_folder();
    void a_hand_over_with_nothing_in_it_changes_nothing();
    void a_hand_over_of_several_files_says_how_many_were_left();
    void next_and_previous_walk_the_folder();
    void a_folder_with_a_damaged_picture_in_it_can_be_walked_through();
    void a_file_the_folder_does_not_list_leaves_the_place_where_it_was();
    void going_to_the_number_already_shown_says_nothing();
    void the_ends_say_why_for_home_and_end_too();
    void turning_the_number_of_recent_down_shortens_the_menu_at_once();
    void turning_loop_images_on_gives_the_arrows_somewhere_to_go_at_once();
    void going_round_a_folder_of_one_picture_does_not_read_it_again();
    void with_loop_images_on_the_folder_goes_round_at_the_ends();
    void with_loop_images_off_the_ends_still_say_so();
    void with_loop_images_on_both_arrows_always_have_somewhere_to_go();
    void a_folder_of_one_picture_has_no_arrows_at_all();
    void files_dropped_on_the_window_are_opened();
    void the_ends_of_the_folder_say_so_and_do_nothing();
    void the_title_bar_says_which_picture_of_how_many();
    void a_folder_shows_its_first_picture();
    void a_number_goes_to_that_picture();
    void several_files_dropped_open_the_first_picture_among_them();
    void the_pictures_either_side_are_read_before_they_are_asked_for();
    void the_keys_of_the_view_do_what_the_table_says();
    void a_held_zoom_key_takes_smaller_steps();
    void the_zoom_in_the_status_bar_says_what_the_eye_sees();
    void the_busy_mark_comes_and_goes_with_the_reading();
    void the_window_comes_back_where_it_was_left();
    void a_window_left_maximised_comes_back_maximised();
    void the_size_before_being_maximised_survives_the_new_size_coming_first();
    void a_window_left_maximised_comes_back_maximised_the_next_time();
    void with_nothing_remembered_the_window_opens_at_its_own_size();
    void un_maximising_gives_back_the_size_it_had();

    void the_status_bar_says_the_five_things_of_the_brief();
    void the_size_on_disk_is_written_as_the_brief_writes_it();
    void the_status_bar_entry_shows_whether_it_is_on();
    void a_folder_with_nothing_in_it_says_so_rather_than_naming_an_end();
    void the_status_bar_is_hidden_and_shown_and_remembered();
    void the_menus_hold_only_entries_whose_actions_exist();
    void the_about_box_shows_what_the_brief_lists_and_nothing_else();
    void the_three_lines_beside_the_icon_are_exactly_as_tall_as_the_icon();
    void the_about_box_has_every_size_of_the_application_requirements();
    void the_about_box_holds_only_the_licence_file();
    void the_about_box_first_opens_at_640_by_480_which_is_its_least_size();
    void the_licence_scroll_bar_and_the_keys_move_the_text();
    void the_about_box_has_its_own_colours_and_11_points();
    void check_for_update_answers_in_the_about_box_itself();
    void an_installed_copy_shows_check_for_update_and_its_answer_beside_it();
    void an_update_found_by_hand_closes_the_about_box_and_comes_forward();
    void the_right_click_menu_holds_the_small_list_of_chapter_eleven();
    void a_right_click_on_the_picture_opens_that_menu();
    void a_chosen_theme_does_not_follow_the_desktop();
    void the_zoom_entries_show_their_key_without_owning_it();
    void the_go_menu_holds_the_five_entries_the_brief_lists();
    void no_menu_holds_an_entry_that_does_nothing();
    void a_held_zoom_key_with_no_picture_says_it_once();
    void no_two_actions_fight_over_the_same_key();

    // The settings window, the keys the person set, and the program's own
    // size (chapter 13, 11.1, 6.9).
    void the_settings_window_opens_and_only_one_stands_at_a_time();
    void the_keys_the_person_set_reach_the_actions();
    void a_key_the_person_set_for_zooming_is_the_one_that_zooms();
    void a_key_the_person_set_for_leaving_full_screen_is_the_one_that_leaves_it();
    void the_busy_marks_place_is_measured_again_when_the_scale_changes();
    void the_window_is_not_written_down_while_that_setting_is_off();
    void a_plus_typed_with_shift_still_zooms_in();
    void a_message_survives_the_status_bar_being_turned_off_in_the_settings();
    void a_newer_version_is_offered_in_its_own_box_and_never_in_a_line();
    void what_cannot_be_done_now_is_greyed();
    void nothing_ever_does_nothing_in_silence();
    void holding_a_key_does_it_again_only_where_that_is_the_point();
    void a_key_while_a_picture_is_opening_does_not_say_to_open_one();
    void recent_comes_back_after_being_opened_while_it_was_empty();
    void recent_lists_the_newest_first_and_stops_at_ten();
    void a_recent_picture_that_is_gone_is_said_and_taken_off_the_list();
    void clear_empties_the_recent_list_at_once();
    void a_name_holding_an_ampersand_is_shown_as_it_is_written();
    void turned_off_nothing_is_added_to_recent_and_the_menu_is_greyed();
    void clear_then_more_pictures_leaves_only_the_new_ones();
    void copy_path_puts_the_whole_path_on_the_clipboard();
    void copy_picture_carries_the_turn_and_the_pictures_own_size();
    void sorting_the_other_way_changes_where_next_goes();

    // The work of 16 November: a whole path at the door, the system's own
    // reason for a failed read, the settings question, and Escape.
    void a_path_with_a_dot_in_it_opens_in_its_right_place_in_the_folder();
    void a_picture_that_cannot_be_read_says_the_systems_own_reason();
    void nothing_on_the_screen_changes_when_the_picture_is_deleted();
    void a_hidden_picture_is_shown_with_no_count_in_the_title();
    void the_settings_question_while_closing_offers_three_answers();
    void cancel_means_the_close_never_happened();
    void ignore_closes_the_window_and_loses_the_settings();
    void retry_writes_again_and_the_window_closes();
    void the_question_outside_closing_offers_no_cancel();
    void escape_is_a_second_key_on_quit();
    void the_title_carries_the_version_with_a_picture_and_without_one();
    void retry_that_fails_again_asks_again();
    void a_damaged_settings_file_asks_nothing_at_all();
    void escape_closes_the_window();
    void after_ignore_the_next_change_is_written_once_it_can_be();

    // Full screen (chapter 10), and the title bar and status bar of 6.2
    // and 6.3.
    void the_status_bar_holds_the_path_the_count_and_the_details();
    void a_message_takes_the_details_place_and_gives_it_back();
    void f_eleven_enters_and_leaves_full_screen();
    void full_screen_hides_the_menu_bar_and_the_status_bar();
    void leaving_full_screen_puts_the_window_back_where_it_was();
    void a_window_left_maximised_comes_back_maximised_after_full_screen();
    void full_screen_is_never_remembered();
    void escape_leaves_full_screen_and_quits_outside_it();
    void with_no_status_bar_the_words_go_over_the_picture();
    void ctrl_i_in_full_screen_touches_only_the_setting();
    void a_double_click_that_no_band_claimed_toggles_full_screen();
    void a_double_click_on_a_picture_that_is_not_there_still_toggles_full_screen();
    void a_double_click_in_an_edge_band_still_reaches_the_sheet();
    void the_mark_over_the_picture_never_hangs_off_the_window();
    void the_mark_over_the_picture_is_four_times_the_one_in_the_bar();
    void the_mark_in_the_bar_is_as_tall_as_the_bar();
    void the_mark_in_the_status_bar_is_no_wider_than_itself();
    void the_mark_in_the_bar_follows_the_program_size();
    void open_folder_and_open_picture_first_open_at_their_first_size();
    void each_picker_keeps_its_own_record();
    void the_pickers_open_in_details_and_then_as_they_were_left();
    void with_no_folder_known_a_picker_never_opens_in_the_programs_folder();
    void a_folder_with_its_sub_folders_stays_whole_when_its_first_picture_shows();
    void a_picture_outside_the_folder_still_changes_the_folder();
    void only_open_folder_reads_what_is_below();
    void an_empty_folder_chosen_with_the_tick_leaves_the_folder_browsed_alone();
    void two_clicks_on_the_mark_play_the_video_once();
    void full_screen_lets_go_of_a_play_that_was_waiting();
    void a_click_on_the_mark_never_reaches_the_picture_under_it();
    void full_screen_puts_the_mark_over_the_picture();
    void the_mark_appearing_moves_nothing_else_in_the_status_bar();
    void a_double_click_the_moment_a_picture_opens_is_not_lost();
    void play_video_the_moment_a_picture_opens_is_not_lost();
    void a_picture_written_again_is_asked_about_again();
    void a_picture_that_carries_a_video_shows_the_mark();
    void a_picture_that_carries_nothing_shows_no_mark();
    void the_mark_moves_over_the_picture_when_the_status_bar_is_not_there();
    void the_mark_goes_when_the_next_picture_carries_nothing();
    void play_video_on_a_picture_that_carries_nothing_says_nothing();
    void play_video_with_no_picture_open_says_how_to_open_one();
    void the_busy_mark_shows_while_a_player_starts_and_goes_when_its_window_comes();
    void the_busy_mark_goes_when_the_video_cannot_be_started();
    void the_busy_mark_goes_after_ten_seconds_at_most();
    void play_video_answers_to_both_enter_keys();
    void a_double_click_on_the_same_picture_does_not_read_the_file_again();
    void the_busy_mark_goes_where_the_messages_go();
    void the_fit_is_worked_out_again_for_the_room_full_screen_gives();
    void what_is_being_said_follows_the_status_bar_both_ways();
    void entering_full_screen_keeps_a_message_the_line_was_already_saying();
    void the_busy_mark_follows_full_screen_while_a_picture_is_being_read();
    void a_stale_reading_message_is_not_left_standing_after_full_screen();
    void a_message_that_replaced_the_reading_one_is_not_wiped_by_the_picture();
    void a_window_taken_out_of_full_screen_by_the_desktop_gets_its_menus_back();
    void full_screen_entered_by_the_desktop_still_knows_what_the_window_was();
    void a_resize_does_not_start_a_standing_message_over_again();
    void ctrl_i_in_full_screen_puts_a_failed_write_to_the_person_too();
    void full_screen_covers_the_monitor_the_window_is_on();
    void a_message_in_the_status_bar_does_not_take_the_busy_mark_with_it();
    void the_count_stays_in_the_middle_whatever_is_said_beside_it();
    void a_long_path_and_a_long_message_push_nothing_out_of_the_bar();

private:
    // A settings folder of this test's own, which it then makes unwritable
    // so that a write really fails (14.7). Put back in `cleanup` as well as
    // in the test, so that a test which failed half way leaves nothing
    // behind (OR-11).
    QString aSettingsFolderOfItsOwn();
    bool lockTheSettingsFolder();
    void unlockTheSettingsFolder();
    QString m_settingsFolder;
    QString m_settingsFile;

    QString writePicture(const QString &name, int width, int height) const;
    QString aFolderOfThree();
    QString aFolderOfOne();
    QString aPictureWorthZooming();
    static QString messageIn(const MainWindow &window);

    // What the window says it is showing: the name of the picture and which
    // of how many it is. Both used to stand in the title bar (6.2) and now
    // stand in the status bar, where the picture's own things are (6.3), so
    // the tests that watched the title watch these two fields.
    static QString whatIsShown(const MainWindow &window);

    // What the program calls itself in a title: the same name and version
    // the program itself uses, built from the version the test was given.
    static QString theProgramAndItsVersion();
    static void waitUntilItIsReallyThere(const MainWindow &window, const QString &path);
    static QStringList theRecentListOf(MainWindow &window);
    static QMenu *menuCalled(const MainWindow &window, const QString &title);
    static QString fieldCalled(const MainWindow &window, const QString &name);
    static QAction *entryCalled(const QMenu *menu, const QString &text);

    QTemporaryDir m_folder;
    QString m_where;
    int m_number = 0;
};

QString TestMainWindow::writePicture(const QString &name, int width, int height) const
{
    const QString path = m_where + QLatin1Char('/') + name;
    QImage picture(width, height, QImage::Format_RGB32);
    picture.fill(Qt::green);
    return picture.save(path, "PNG") ? path : QString();
}

QMenu *TestMainWindow::menuCalled(const MainWindow &window, const QString &title)
{
    // The ampersand of a menu's keyboard letter is not part of its name.
    for (QAction *top : window.menuBar()->actions()) {
        if (top->menu() && top->text().remove(QLatin1Char('&')) == title)
            return top->menu();
    }
    return nullptr;
}

QString TestMainWindow::fieldCalled(const MainWindow &window, const QString &name)
{
    const QLabel *field = window.statusBar()->findChild<QLabel *>(name);
    return field ? field->text() : QStringLiteral("<there is no such field>");
}

QAction *TestMainWindow::entryCalled(const QMenu *menu, const QString &text)
{
    if (!menu)
        return nullptr;
    for (QAction *entry : menu->actions()) {
        // An entry showing its key carries it after a tab (6.5.6).
        if (entry->text().section(QLatin1Char('\t'), 0, 0) == text)
            return entry;
        if (entry->menu() && entry->menu()->title() == text)
            return entry;
    }
    return nullptr;
}

QStringList TestMainWindow::theRecentListOf(MainWindow &window)
{
    // The list as a person reads it: opening the File menu is what builds
    // it, and Clear and the line above it are not part of the list.
    QMenu *file = menuCalled(window, QStringLiteral("File"));
    if (!file)
        return {QStringLiteral("<there is no File menu>")};
    QAction *entry = entryCalled(file, QStringLiteral("Recent"));
    if (!entry || !entry->menu())
        return {QStringLiteral("<there is no Recent menu>")};

    file->aboutToShow();
    QStringList shown;
    for (QAction *one : entry->menu()->actions()) {
        if (!one->isSeparator() && one->text() != QStringLiteral("Clear"))
            shown << one->text();
    }
    file->aboutToHide();
    return shown;
}

void TestMainWindow::waitUntilItIsReallyThere(const MainWindow &window, const QString &path)
{
    // **Not** `folder().current()`: the place in the folder moves when the
    // picture is asked for, and the list of recent pictures is brought up to
    // date when the picture **arrives**. Waiting on the first of those let a
    // test read the list a moment too early, which is a test whose result
    // depends on timing (OR-11).
    QTRY_VERIFY(!window.somethingIsBeingRead());
    QCOMPARE(window.folder().current(), path);
}

QString TestMainWindow::theProgramAndItsVersion()
{
    return QStringLiteral("Chrono Viewer %1").arg(QLatin1String(CHRONO_VIEWER_VERSION));
}

QString TestMainWindow::messageIn(const MainWindow &window)
{
    return window.messageNow();
}

QString TestMainWindow::whatIsShown(const MainWindow &window)
{
    const QString path = fieldCalled(window, QStringLiteral("the_path"));
    if (path.isEmpty())
        return QString();
    const QString name = QFileInfo(path).fileName();
    const QString count = fieldCalled(window, QStringLiteral("which_picture"));
    return count.isEmpty() ? name : QStringLiteral("%1 \u2014 %2").arg(name, count);
}

QString TestMainWindow::aPictureWorthZooming()
{
    // Larger than the window the key tests use, so that "fit to window" and
    // "never enlarging" are the same thing and the numbers mean something.
    return writePicture(QStringLiteral("large.png"), 1600, 1200);
}

QString TestMainWindow::aFolderOfThree()
{
    const QString where = m_where;
    if (!QDir().mkpath(where))
        return QString();
    for (const QLatin1String name : {QLatin1String("a.png"),
                                     QLatin1String("b.png"),
                                     QLatin1String("c.png")}) {
        QImage picture(16, 12, QImage::Format_RGB32);
        picture.fill(Qt::darkCyan);
        if (!picture.save(where + QLatin1Char('/') + QString(name), "PNG"))
            return QString();
    }
    return where;
}

QString TestMainWindow::aFolderOfOne()
{
    const QString where = m_where;
    if (!QDir().mkpath(where))
        return QString();
    QImage picture(16, 12, QImage::Format_RGB32);
    picture.fill(Qt::darkMagenta);
    if (!picture.save(where + QStringLiteral("/only.png"), "PNG"))
        return QString();
    return where;
}

void TestMainWindow::initTestCase()
{
    // **Nothing of a test touches the person's own thumbnails** (OR-11):
    // the machine's cache place is a place of the tests' own.
    QStandardPaths::setTestModeEnabled(true);

    // **A test never keeps the machine it runs on awake** (OR-11).
    KeepAwake::neverTellTheSystem(true);
}

namespace {

// A slideshow that stays in the window, with nothing moving over the
// picture, unless a test asks for more.
SlideshowSettings aQuietSlideshow()
{
    SlideshowSettings quiet;
    quiet.startInFullScreen = false;
    quiet.transition = Transition::None;
    return quiet;
}

} // namespace

void TestMainWindow::space_starts_the_slideshow_pauses_resumes_it_and_escape_stops_it()
{
    // **Space starts it, in full screen with the screen kept awake as the
    // page starts; Space again pauses and resumes it; Escape stops it and
    // does nothing else** (10.7.1 to 10.7.3, 10.7.6).
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    QAction *entry = entryCalled(menuCalled(window, QStringLiteral("View")), QStringLiteral("Slideshow start/pause"));
    QVERIFY(entry);
    QVERIFY(!entry->isChecked());

    QTest::keyClick(&window, Qt::Key_Space);
    QVERIFY(window.theSlideshowIsOn());
    QVERIFY(!window.theSlideshowIsPaused());
    QVERIFY(window.inFullScreen());
    QVERIFY(window.theScreenIsKeptAwake());
    QVERIFY(entry->isChecked());
    QCOMPARE(window.folder().currentNumber(), 1);

    // **Paused, the pause mark says so, and no words do** (10.7.2).
    const QString saidBefore = window.messageNow();
    QTest::keyClick(&window, Qt::Key_Space);
    QVERIFY(window.theSlideshowIsPaused());
    QVERIFY(window.theSlideshowTexts()->thePauseMarkIsShown());
    QCOMPARE(window.messageNow(), saidBefore);
    QVERIFY(entry->isChecked());
    QTest::keyClick(&window, Qt::Key_Space);
    QVERIFY(!window.theSlideshowIsPaused());
    QVERIFY(window.theSlideshowIsOn());
    QVERIFY(!window.theSlideshowTexts()->thePauseMarkIsShown());
    QCOMPARE(window.messageNow(), saidBefore);

    // Paused, Escape stops it, and the mark goes with it.
    QTest::keyClick(&window, Qt::Key_Space);
    QVERIFY(window.theSlideshowTexts()->thePauseMarkIsShown());

    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &escape);
    QVERIFY(!window.theSlideshowIsOn());
    QVERIFY(!window.inFullScreen());
    QVERIFY(!window.theScreenIsKeptAwake());
    QVERIFY(!entry->isChecked());
    QVERIFY(!window.theSlideshowTexts()->thePauseMarkIsShown());
    QVERIFY(window.isVisible());
}

void TestMainWindow::the_slideshow_goes_on_when_the_time_is_up_and_ends_at_the_last_without_loop()
{
    const QString folder = aFolderOfThree();
    Settings settings;
    SlideshowSettings chosen = aQuietSlideshow();
    chosen.loop = false;
    settings.setSlideshow(chosen);
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();
    QVERIFY(!window.inFullScreen());

    // **No time passes until the next picture is on the screen** (10.7.4).
    window.theSlideshow()->theTimeIsUpNow();
    QTRY_COMPARE(window.folder().currentNumber(), 2);
    QTRY_VERIFY(!window.theSlideshow()->isWaitingForThePicture());
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png — 2 of 3"));
    window.theSlideshow()->theTimeIsUpNow();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png — 3 of 3"));
    QTRY_VERIFY(!window.theSlideshow()->isWaitingForThePicture());

    // **At the last picture, without Loop, it ends there** (10.7.5).
    window.theSlideshow()->theTimeIsUpNow();
    QVERIFY(!window.theSlideshowIsOn());
    QCOMPARE(window.messageNow(), QStringLiteral("Slideshow ended"));
    QCOMPARE(window.folder().currentNumber(), 3);
}

void TestMainWindow::with_loop_the_slideshow_goes_on_at_the_first()
{
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/c.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();
    window.theSlideshow()->theTimeIsUpNow();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png — 1 of 3"));
    QVERIFY(window.theSlideshowIsOn());
}

void TestMainWindow::the_slideshow_passes_a_picture_that_cannot_be_read()
{
    // **A picture that cannot be read has its turn, with its message, and
    // the slideshow goes on** (10.7.4, OR-4).
    QVERIFY(!writePicture(QStringLiteral("a.png"), 16, 12).isEmpty());
    QFile damaged(m_where + QStringLiteral("/b.png"));
    QVERIFY(damaged.open(QIODevice::WriteOnly));
    damaged.write("this is no picture at all");
    damaged.close();
    QVERIFY(!writePicture(QStringLiteral("c.png"), 16, 12).isEmpty());

    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({m_where + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();
    window.theSlideshow()->theTimeIsUpNow();
    QTRY_VERIFY(window.messageNow().startsWith(QStringLiteral("The picture could not be read: b.png.")));
    QTRY_VERIFY(!window.theSlideshow()->isWaitingForThePicture());
    QVERIFY(window.theSlideshowIsOn());
    window.theSlideshow()->theTimeIsUpNow();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png — 3 of 3"));
}

void TestMainWindow::the_slideshow_shows_the_texts_it_is_asked_for()
{
    // **The file name and the countdown, where the page puts them**
    // (10.7.8), and nothing over the picture once it stops.
    const QString folder = aFolderOfThree();
    Settings settings;
    SlideshowSettings chosen = aQuietSlideshow();
    chosen.seconds = 7;
    chosen.fileName.shown = true;
    chosen.countdown.shown = true;
    chosen.details.shown = true;
    settings.setSlideshow(chosen);
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();

    const SlideshowTexts *texts = window.theSlideshowTexts();
    QVERIFY(texts->isVisible());
    QCOMPARE(texts->theWords(SlideshowTexts::Which::FileName), QStringLiteral("a.png"));
    QCOMPARE(texts->theWords(SlideshowTexts::Which::Countdown), QStringLiteral("7"));
    QVERIFY(!texts->whereItStands(SlideshowTexts::Which::FileName).isNull());

    // A picture that carries no details shows no line of them.
    QTRY_VERIFY(texts->theWords(SlideshowTexts::Which::Details).isEmpty());

    window.theSlideshow()->theTimeIsUpNow();
    QTRY_COMPARE(texts->theWords(SlideshowTexts::Which::FileName), QStringLiteral("b.png"));

    window.stopTheSlideshow();
    QVERIFY(!texts->isVisible());
}

void TestMainWindow::space_in_thumbnails_starts_the_slideshow_from_the_selected_picture()
{
    // **In Thumbnails view Space opens the picture selected there and
    // starts from it** (10.7.1, 9.4.5).
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    window.openTheFolderView();
    window.theFolderView()->select(folder + QStringLiteral("/c.png"));
    QTest::keyClick(window.theFolderView()->theViewShown(), Qt::Key_Space);
    QVERIFY(!window.theFolderViewIsOpen());
    QVERIFY(window.theSlideshowIsOn());
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png — 3 of 3"));
}

void TestMainWindow::the_slideshow_change_gets_its_transition()
{
    // **The slideshow's own change runs the transition the page names**,
    // and Random runs one of the ten others (10.7.7).
    const QString folder = aFolderOfThree();
    Settings settings;
    SlideshowSettings chosen = aQuietSlideshow();
    chosen.transition = Transition::Random;
    chosen.transitionMilliseconds = SlideshowSettings::kLongestTransition;
    settings.setSlideshow(chosen);
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();
    QVERIFY(!window.theTransition()->isRunning());

    window.theSlideshow()->theTimeIsUpNow();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png — 2 of 3"));
    QVERIFY(window.theTransition()->isRunning());
    QVERIFY(theTransitionsRandomChoosesFrom().contains(window.theTransition()->kindRunning()));

    // Stopping takes it away at once.
    window.stopTheSlideshow();
    QVERIFY(!window.theTransition()->isRunning());
}

void TestMainWindow::space_in_thumbnails_with_nothing_selected_starts_at_the_first_picture()
{
    // **With nothing selected it starts at the first picture of the folder**
    // (10.7.1), by the owner's word of 19 November 2026.
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/b.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.openTheFolderView();
    window.theFolderView()->theViewShown()->selectionModel()->clear();
    QVERIFY(window.theFolderView()->selected().isEmpty());
    QTest::keyClick(window.theFolderView()->theViewShown(), Qt::Key_Space);
    QVERIFY(!window.theFolderViewIsOpen());
    QVERIFY(window.theSlideshowIsOn());
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
}

void TestMainWindow::the_slideshow_fills_the_screen_as_the_page_says_on_its_background()
{
    // **The fit mode and the background color** (10.7.9): a wide picture,
    // contained, has bars of the slideshow's color above and below it; a
    // zoom by hand leaves the fit; stopping puts the window's own back.
    const QString path = writePicture(QStringLiteral("wide.png"), 400, 50);
    QVERIFY(!path.isEmpty());
    Settings settings;
    SlideshowSettings chosen = aQuietSlideshow();
    chosen.fit.mode = FitMode::Contain;
    chosen.fit.background = QColor(Qt::red);
    settings.setSlideshow(chosen);
    MainWindow window(settings);
    window.resize(800, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openFromStart(requestFromPaths({path}));
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();

    const ImageView *view = window.view();
    QVERIFY(view->theSlideFitHolds());
    const QRectF expected = whereTheSlideStands(QSizeF(400, 50), QSizeF(view->size()), chosen.fit);
    QCOMPARE(view->whereThePictureStandsNow(), expected);
    QCOMPARE(expected.width(), qreal(view->width()));
    const QImage drawn = const_cast<ImageView *>(view)->grab().toImage();
    QCOMPARE(QColor(drawn.pixel(drawn.width() / 2, 1)), QColor(Qt::red));
    QCOMPARE(QColor(drawn.pixel(drawn.width() / 2, drawn.height() / 2)), QColor(Qt::green));

    // The zoom the status bar says is the size the slide is shown at.
    QCOMPARE(view->zoomAsAPercentage(), qRound(expected.width() / 400.0 * view->devicePixelRatioF() * 100.0));

    QTest::keyClick(&window, Qt::Key_Plus);
    QVERIFY(!view->theSlideFitHolds());

    window.stopTheSlideshow();
    QVERIFY(!view->theSlideFitHolds());
    const QImage after = const_cast<ImageView *>(view)->grab().toImage();
    QVERIFY(QColor(after.pixel(after.width() / 2, 1)) != QColor(Qt::red));
}

void TestMainWindow::escape_reaches_the_window_from_wherever_the_keyboard_is()
{
    // **The picture holds the keyboard focus, and Escape, sent where a real
    // keyboard sends it, stops the slideshow** (10.7.3). The menu bar held
    // the focus before, kept Escape for itself, and the slideshow ran on.
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    QCOMPARE(window.focusWidget(), static_cast<const QWidget *>(window.view()));

    window.startOrPauseTheSlideshow();
    QVERIFY(window.theSlideshowIsOn());
    QWidget *theKeyboard = window.focusWidget();
    QVERIFY(theKeyboard != window.menuBar());
    QTest::keyClick(theKeyboard, Qt::Key_Escape);
    QVERIFY(!window.theSlideshowIsOn());
}

void TestMainWindow::escape_backs_out_one_level_at_a_time_and_exits_only_if_the_person_says_so()
{
    // **Escape backs out, one level at a time** (10.1.1), by the owner's
    // word of 20 November 2026: the slideshow, then Thumbnails, then full
    // screen, and then the program — only while "Use the Esc key to exit
    // the program" is ticked.
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    settings.setEscapeExitsTheProgram(false);
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    const auto escape = [&window] { QTest::keyClick(window.focusWidget(), Qt::Key_Escape); };

    window.toggleFullScreen(); // full screen of the person's own
    window.startOrPauseTheSlideshow();
    QVERIFY(window.theSlideshowIsOn());
    QVERIFY(window.inFullScreen());
    escape();
    QVERIFY(!window.theSlideshowIsOn());
    QVERIFY(window.inFullScreen());

    window.openTheFolderView();
    escape();
    QVERIFY(!window.theFolderViewIsOpen());
    QVERIFY(window.inFullScreen());

    escape();
    QVERIFY(!window.inFullScreen());

    // Nothing left to back out of, and the box not ticked: it stays.
    escape();
    QVERIFY(window.isVisible());

    // Ticked, Escape exits.
    settings.setEscapeExitsTheProgram(true);
    escape();
    QTRY_VERIFY(!window.isVisible());
}

void TestMainWindow::s_stops_the_slideshow()
{
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();
    QVERIFY(window.theSlideshowIsOn());
    QTest::keyClick(&window, Qt::Key_S);
    QVERIFY(!window.theSlideshowIsOn());
}

void TestMainWindow::opening_thumbnails_stops_the_slideshow()
{
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setSlideshow(aQuietSlideshow());
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    window.startOrPauseTheSlideshow();
    QVERIFY(window.theSlideshowIsOn());
    window.openTheFolderView();
    QVERIFY(!window.theSlideshowIsOn());
}

void TestMainWindow::the_folder_view_opens_and_closes_and_escape_closes_it_before_full_screen()
{
    const QString folder = aFolderOfThree();
    QVERIFY(!folder.isEmpty());
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/b.png")}));
    QTRY_COMPARE(window.folder().count(), 3);

    // **Shift+T opens it, and the picture that was open is selected**
    // (9.1, 9.4.4).
    window.showOrHideTheFolderView();
    QVERIFY(window.theFolderViewIsOpen());
    QTRY_COMPARE(window.theFolderView()->selected(), folder + QStringLiteral("/b.png"));
    window.showOrHideTheFolderView();
    QVERIFY(!window.theFolderViewIsOpen());

    // **Escape: the folder view first, then full screen** (10.1.1).
    window.toggleFullScreen();
    window.openTheFolderView();
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &escape);
    QVERIFY(!window.theFolderViewIsOpen());
    QVERIFY(window.inFullScreen());
    QKeyEvent again(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &again);
    QVERIFY(!window.inFullScreen());
    QVERIFY(window.isVisible());
}

void TestMainWindow::choosing_a_shape_from_the_view_menu_opens_the_folder_view()
{
    // **Somebody choosing Details is asking to see the folder** (9.0.3.1).
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    QAction *details = entryCalled(menuCalled(window, QStringLiteral("View")), QStringLiteral("Details"));
    QVERIFY(details);
    details->trigger();
    QVERIFY(window.theFolderViewIsOpen());
    QCOMPARE(window.theFolderView()->shape(), FolderShape::Details);
    QCOMPARE(settings.folderShape(), FolderShape::Details);
    QVERIFY(details->isChecked());

    // One step of Ctrl+wheel, towards the larger: Small icons (9.0.1).
    window.stepTheShape(true);
    QCOMPARE(settings.folderShape(), FolderShape::SmallIcons);
}

void TestMainWindow::opening_a_picture_from_the_folder_view_closes_it_and_shows_that_picture()
{
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);

    window.openTheFolderView();
    emit window.theFolderView()->openThis(folder + QStringLiteral("/c.png"));
    QVERIFY(!window.theFolderViewIsOpen());
    QTRY_COMPARE(window.folder().currentNumber(), 3);
}

void TestMainWindow::while_the_folder_view_is_open_the_keys_of_the_picture_do_nothing()
{
    // **Only the keys of 9.4.5 act** while it is open.
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);

    const auto action = [&window](const QString &words) -> QAction * {
        for (QAction *one : window.actions()) {
            if (one->text().section(QLatin1Char('\t'), 0, 0) == words)
                return one;
        }
        return nullptr;
    };
    window.openTheFolderView();
    QVERIFY(action(QStringLiteral("Next picture")) && !action(QStringLiteral("Next picture"))->isEnabled());
    QVERIFY(!action(QStringLiteral("Copy picture"))->isEnabled());
    QVERIFY(!action(QStringLiteral("Turn right"))->isEnabled());
    QVERIFY(action(QStringLiteral("Open picture…"))->isEnabled());
    QVERIFY(action(QStringLiteral("Full screen toggle"))->isEnabled());
    QVERIFY(action(QStringLiteral("Play video"))->isEnabled());
    QVERIFY(action(QStringLiteral("Thumbnails"))->isEnabled());

    // Zoom keys do nothing, and say nothing (9.4.5).
    const QString zoomBefore = window.zoomNow();
    QKeyEvent plus(QEvent::KeyPress, Qt::Key_Plus, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &plus);
    QCOMPARE(window.zoomNow(), zoomBefore);

    window.closeTheFolderView();
    QVERIFY(action(QStringLiteral("Next picture"))->isEnabled());
}

void TestMainWindow::a_heading_clicked_twice_turns_the_order_round()
{
    // **Clicking a heading sorts by it; the same heading again turns the
    // order round** (9.0.2), for the whole program (8.2.0).
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);

    window.sortAskedInDetails(FolderSort::Size);
    QCOMPARE(settings.folderSort(), FolderSort::Size);
    QCOMPARE(settings.folderSortDirection(), SortDirection::Ascending);
    window.sortAskedInDetails(FolderSort::Size);
    QCOMPARE(settings.folderSortDirection(), SortDirection::Descending);
    window.sortAskedInDetails(FolderSort::Name);
    QCOMPARE(settings.folderSort(), FolderSort::Name);
    QCOMPARE(settings.folderSortDirection(), SortDirection::Ascending);
}

void TestMainWindow::a_dimensions_order_with_the_column_off_becomes_by_name()
{
    // **A remembered order by dimensions with the column off becomes by
    // name, upwards** (9.0.4.3).
    {
        Settings settings;
        settings.setFolderOrder(FolderSort::Dimensions, SortDirection::Descending);
        settings.setShowTheDimensions(false);
    }
    Settings settings;
    MainWindow window(settings);
    QCOMPARE(window.folder().sort(), FolderSort::Name);
    QCOMPARE(settings.folderSort(), FolderSort::Name);
    QCOMPARE(settings.folderSortDirection(), SortDirection::Ascending);
    QVERIFY(window.messageNow().contains(QLatin1String("Dimensions")));
}

void TestMainWindow::sorting_by_dimensions_waits_for_the_sizes_and_then_sorts()
{
    const QString where = m_where;
    for (const auto &one : {qMakePair(QStringLiteral("a.png"), QSize(300, 300)),
                            qMakePair(QStringLiteral("b.png"), QSize(10, 10)),
                            qMakePair(QStringLiteral("c.png"), QSize(100, 100))}) {
        QImage picture(one.second, QImage::Format_RGB32);
        picture.fill(Qt::darkCyan);
        QVERIFY(picture.save(where + QLatin1Char('/') + one.first, "PNG"));
    }
    Settings settings;
    settings.setShowTheDimensions(true);
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({where + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);

    // **It sorts the moment every size is in** (9.0.4.1), smallest first.
    window.sortAskedInDetails(FolderSort::Dimensions);
    QTRY_COMPARE(window.folder().sort(), FolderSort::Dimensions);
    QCOMPARE(window.folder().entries().first().name, QStringLiteral("b.png"));
    QCOMPARE(window.folder().entries().last().name, QStringLiteral("a.png"));

    // **Turned off while sorted by it**, the order goes back to by name
    // (9.0.4.3).
    settings.setShowTheDimensions(false);
    window.showTheDimensions(false);
    QCOMPARE(window.folder().sort(), FolderSort::Name);
    QCOMPARE(settings.folderSort(), FolderSort::Name);
}

void TestMainWindow::opening_a_picture_closes_the_folder_view()
{
    // **Opening a picture closes it** (9.1), and so does whatever a second
    // start hands over (5.6.2.1.1).
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openTheFolderView();
    QVERIFY(window.theFolderViewIsOpen());
    window.takeHandOver(requestFromPaths({folder + QStringLiteral("/b.png")}));
    QVERIFY(!window.theFolderViewIsOpen());
}

void TestMainWindow::plus_and_minus_step_through_the_four_views_in_thumbnails()
{
    // **Plus towards Large icons, Minus towards Details, no further than
    // either end; a held key steps once** (9.0.1, 9.4.5).
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setFolderShape(FolderShape::LargeIcons);
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/b.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    const QString zoomBefore = window.zoomNow();
    window.openTheFolderView();
    window.theFolderView()->select(folder + QStringLiteral("/b.png"));

    const auto press = [&window](int key, bool held = false) {
        QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, QString(), held);
        QCoreApplication::sendEvent(window.theFolderView()->theViewShown(), &event);
    };

    press(Qt::Key_Plus);
    QCOMPARE(window.theFolderView()->shape(), FolderShape::LargeIcons);
    press(Qt::Key_Minus);
    QCOMPARE(window.theFolderView()->shape(), FolderShape::MediumIcons);
    QCOMPARE(settings.folderShape(), FolderShape::MediumIcons);
    press(Qt::Key_Minus, true);
    QCOMPARE(window.theFolderView()->shape(), FolderShape::MediumIcons);
    press(Qt::Key_Minus);
    press(Qt::Key_Minus);
    press(Qt::Key_Minus);
    QCOMPARE(window.theFolderView()->shape(), FolderShape::Details);
    press(Qt::Key_Plus);
    QCOMPARE(window.theFolderView()->shape(), FolderShape::SmallIcons);

    // Up and Down still move the selection, and the picture's zoom is
    // untouched.
    // In Details, where each picture is a row of its own.
    press(Qt::Key_Minus);
    QCOMPARE(window.theFolderView()->shape(), FolderShape::Details);
    window.theFolderView()->select(folder + QStringLiteral("/b.png"));
    QTest::keyClick(window.theFolderView()->theViewShown(), Qt::Key_Down);
    QCOMPARE(window.theFolderView()->selected(), folder + QStringLiteral("/c.png"));
    QTest::keyClick(window.theFolderView()->theViewShown(), Qt::Key_Up);
    QCOMPARE(window.theFolderView()->selected(), folder + QStringLiteral("/b.png"));
    QCOMPARE(window.theFolderView()->shape(), FolderShape::Details);
    QVERIFY(window.theFolderViewIsOpen());
    QCOMPARE(window.zoomNow(), zoomBefore);
}

void TestMainWindow::enter_in_thumbnails_view_opens_the_selected_picture()
{
    // **Enter opens the selected picture as a single image and closes
    // Thumbnails view** (9.4.2); it plays no video.
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    window.openTheFolderView();
    window.theFolderView()->select(folder + QStringLiteral("/c.png"));
    QTest::keyClick(window.theFolderView()->theViewShown(), Qt::Key_Return);
    QVERIFY(!window.theFolderViewIsOpen());
    QVERIFY(!window.aVideoIsStarting());
    QTRY_COMPARE(window.folder().currentNumber(), 3);
}

void TestMainWindow::t_turns_the_strip_on_and_off_and_it_takes_its_own_room()
{
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.resize(900, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/b.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    // **Off to begin with** (9.10.2, 13.9).
    QVERIFY(!window.theStripIsShown());
    QCOMPARE(window.view()->geometry(), window.centralWidget()->rect());

    // **T turns it on**, through the action every key goes through (11.1).
    QAction *strip = entryCalled(menuCalled(window, QStringLiteral("View")), QStringLiteral("Thumbnail strip"));
    QVERIFY(strip);
    strip->trigger();
    QVERIFY(window.theStripIsShown());
    QVERIFY(strip->isChecked());
    QVERIFY(settings.showTheStrip());

    // **In a window it takes its own room**: the picture has that much less,
    // and nothing lies over it (9.10.2.1).
    const int stripHigh = window.theStrip()->height();
    QVERIFY(stripHigh > 0);
    QCOMPARE(window.view()->height(), window.centralWidget()->height() - stripHigh);
    QCOMPARE(window.theStrip()->geometry().top(), window.view()->geometry().bottom() + 1);
    QCOMPARE(window.view()->bandsNow().left.height(), window.view()->height());

    // **The picture on the screen is marked** (9.10.1).
    QTRY_COMPARE(window.theStrip()->marked(), folder + QStringLiteral("/b.png"));
    window.goNext();
    QTRY_COMPARE(window.theStrip()->marked(), folder + QStringLiteral("/c.png"));

    // Off again: the picture has its room back.
    strip->trigger();
    QVERIFY(!window.theStripIsShown());
    QVERIFY(!settings.showTheStrip());
    QCOMPARE(window.view()->geometry(), window.centralWidget()->rect());
}

void TestMainWindow::the_strip_is_not_shown_while_the_folder_view_is_open()
{
    // **Not shown while the folder view is open; T does nothing there; and
    // closing it brings the strip back** (9.10.2.3).
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setShowTheStrip(true);
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QVERIFY(window.theStripIsShown());

    window.openTheFolderView();
    QVERIFY(!window.theStripIsShown());
    QAction *strip = entryCalled(menuCalled(window, QStringLiteral("View")), QStringLiteral("Thumbnail strip"));
    QVERIFY(strip);
    QVERIFY(!strip->isEnabled());
    window.showOrHideTheStrip();
    QVERIFY(!window.theStripIsShown());
    QVERIFY(settings.showTheStrip());

    window.closeTheFolderView();
    QVERIFY(window.theStripIsShown());
    QVERIFY(strip->isEnabled());
}

void TestMainWindow::in_full_screen_the_strip_lies_over_the_picture_under_the_bands_and_the_line()
{
    // **Over the bottom of the picture, half-transparent; the line of text
    // above it, and the bands stopping above it** (9.10.2.2, 7.11.3.2).
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setShowTheStrip(true);
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/b.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    window.toggleFullScreen();
    QTRY_VERIFY(window.inFullScreen());
    QVERIFY(window.theStripIsShown());
    QVERIFY(window.theStrip()->inFullScreen());

    const QWidget *area = window.centralWidget();
    QTRY_COMPARE(window.view()->geometry(), area->rect());
    const QRect strip = window.theStrip()->geometry();
    QCOMPARE(strip.bottom(), area->rect().bottom());
    QCOMPARE(window.view()->bandsNow().left.bottom(), strip.top() - 1);

    window.say(QStringLiteral("A message in full screen"));
    const QRect line = window.theLineOverThePicture()->geometry();
    QVERIFY(window.theLineOverThePicture()->isVisible());
    QCOMPARE(line.bottom(), strip.top() - 1);

    // Out of full screen it takes its own room again.
    window.toggleFullScreen();
    QTRY_VERIFY(!window.inFullScreen());
    QTRY_COMPARE(window.view()->height(), area->height() - window.theStrip()->height());
    QVERIFY(!window.theStrip()->inFullScreen());
}

void TestMainWindow::a_click_on_the_strip_opens_that_picture()
{
    // **A single click opens that picture** (9.10.3).
    const QString folder = aFolderOfThree();
    Settings settings;
    settings.setShowTheStrip(true);
    MainWindow window(settings);
    window.resize(900, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_COMPARE(window.theStrip()->model()->rowCount(), 3);

    QListView *row = window.theStrip()->theRow();
    const QRect third = row->visualRect(window.theStrip()->model()->index(2, FolderModel::NameColumn));
    QTest::mouseClick(row->viewport(), Qt::LeftButton, Qt::NoModifier, third.center());
    QTRY_COMPARE(window.folder().currentNumber(), 3);
    QTRY_COMPARE(window.theStrip()->marked(), folder + QStringLiteral("/c.png"));
    QVERIFY(!window.inFullScreen());
}

void TestMainWindow::the_strip_appears_with_the_picture_in_its_middle()
{
    // **Turned on, it appears with the picture on the screen in its middle**
    // at its real width (9.10.1).
    for (int which = 0; which < 40; ++which)
        QVERIFY(!writePicture(QStringLiteral("p%1.png").arg(which, 2, 10, QLatin1Char('0')), 16, 12).isEmpty());
    Settings settings;
    MainWindow window(settings);
    window.resize(900, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QString shown = m_where + QStringLiteral("/p30.png");
    window.openFromStart(requestFromPaths({shown}));
    QTRY_COMPARE(window.folder().count(), 40);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    window.showOrHideTheStrip();
    QVERIFY(window.theStripIsShown());
    QCOMPARE(window.theStrip()->marked(), shown);
    QListView *row = window.theStrip()->theRow();
    QCOMPARE(row->viewport()->width(), window.centralWidget()->width());
    const QRect cell = row->visualRect(window.theStrip()->model()->index(30, FolderModel::NameColumn));
    QVERIFY2(qAbs(cell.center().x() - row->viewport()->width() / 2) <= cell.width(),
             qPrintable(QStringLiteral("cell at %1, strip %2 wide").arg(cell.center().x()).arg(row->viewport()->width())));
}

void TestMainWindow::init()
{
    QVERIFY(m_folder.isValid());
    // Each test gets a folder of its own, so that none of them ever depends
    // on what another one left behind (OR-11).
    m_where = m_folder.filePath(QStringLiteral("t%1").arg(++m_number));
    QVERIFY(QDir().mkpath(m_where));
    qputenv(Settings::settingsFileVariable(),
            m_folder.filePath(QStringLiteral("chrono-viewer.ini")).toUtf8());
}

void TestMainWindow::cleanup()
{
    unlockTheSettingsFolder();
    QFile::remove(m_folder.filePath(QStringLiteral("chrono-viewer.ini")));
    qunsetenv(Settings::settingsFileVariable());
}

QString TestMainWindow::aSettingsFolderOfItsOwn()
{
    m_settingsFolder = m_folder.filePath(QStringLiteral("settings%1").arg(m_number));
    if (!QDir().mkpath(m_settingsFolder))
        return QString();
    m_settingsFile = m_settingsFolder + QLatin1String("/chrono-viewer.ini");
    qputenv(Settings::settingsFileVariable(), m_settingsFile.toUtf8());
    return m_settingsFolder;
}

bool TestMainWindow::lockTheSettingsFolder()
{
    if (!QFile::setPermissions(m_settingsFile, QFile::ReadOwner))
        return false;
    if (!QFile::setPermissions(m_settingsFolder, QFile::ReadOwner | QFile::ExeOwner))
        return false;

    // An account that may write whatever it likes would make the question
    // never appear, and a green mark for a check that never ran is a lie.
    QFile probe(m_settingsFolder + QLatin1String("/probe"));
    if (probe.open(QIODevice::WriteOnly)) {
        probe.close();
        probe.remove();
        unlockTheSettingsFolder();
        return false;
    }
    return true;
}

void TestMainWindow::unlockTheSettingsFolder()
{
    if (m_settingsFolder.isEmpty())
        return;
    QFile::setPermissions(m_settingsFolder,
                          QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    if (QFile::exists(m_settingsFile))
        QFile::setPermissions(m_settingsFile, QFile::ReadOwner | QFile::WriteOwner);
    m_settingsFolder.clear();
    m_settingsFile.clear();
}

// **A language chosen takes effect at once** (13.3): the menus of the window
// already open speak it, with no restart, and go back with it.
void TestMainWindow::a_language_chosen_changes_the_menus_at_once()
{
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QList<QAction *> menus = window.menuBar()->actions();
    QVERIFY(!menus.isEmpty());
    QCOMPARE(menus.first()->text(), QStringLiteral("&File"));

    chrono_viewer::showLanguage(QStringLiteral("nl"));
    QCoreApplication::sendPostedEvents();
    QCOMPARE(menus.first()->text(), QStringLiteral("&Bestand"));

    chrono_viewer::showLanguage(QStringLiteral("en_US"));
    QCoreApplication::sendPostedEvents();
    QCOMPARE(menus.first()->text(), QStringLiteral("&File"));
}

void TestMainWindow::save_the_rotation_is_greyed_until_the_picture_is_turned()
{
    // **There only while the picture on the screen is turned, and greyed
    // otherwise** (7.12.1).
    const QString path = writePicture(QStringLiteral("turn.png"), 64, 48);
    QVERIFY(!path.isEmpty());
    Settings settings;
    MainWindow window(settings);
    window.show();
    QAction *save = entryCalled(menuCalled(window, QStringLiteral("File")), QStringLiteral("Save the rotation"));
    QVERIFY(save);
    QVERIFY(!save->isEnabled());

    window.openFromStart(requestFromPaths({path}));
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("turn.png \u2014 1 of 1"));
    QVERIFY(!save->isEnabled());

    QTest::keyClick(&window, Qt::Key_R);
    QVERIFY(save->isEnabled());
    QTest::keyClick(&window, Qt::Key_R, Qt::ShiftModifier);
    QVERIFY(!save->isEnabled());

    // **Saved once, never twice** (7.12.5): from the moment it is saved
    // until the picture has been read again and stands unturned, the
    // command is greyed, so a second Ctrl+S cannot turn the file again.
    QTest::keyClick(&window, Qt::Key_R);
    QVERIFY(save->isEnabled());
    save->trigger();
    QVERIFY(!save->isEnabled());
    QTRY_COMPARE(QImage(path).size(), QSize(48, 64));
    QTRY_COMPARE(window.findChild<ImageView *>()->quarterTurns(), 0);
    QVERIFY(!save->isEnabled());
}

void TestMainWindow::a_picture_given_on_the_command_line_is_shown()
{
    const QString path = writePicture(QStringLiteral("one.png"), 64, 48);
    QVERIFY(!path.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();

    // The title still describes what is on the screen until the picture is
    // really there (7.7.1).
    QVERIFY(whatIsShown(window).isEmpty());

    window.openFromStart(requestFromPaths({path}));

    QTRY_COMPARE(whatIsShown(window), QStringLiteral("one.png \u2014 1 of 1"));
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::started_with_nothing_the_window_is_empty()
{
    Settings settings;
    MainWindow window(settings);
    window.show();

    window.openFromStart(StartRequest());

    QVERIFY(whatIsShown(window).isEmpty());
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::a_path_that_is_not_there_is_said_and_the_window_stays_empty()
{
    const QString missing = m_where + QLatin1String("/nowhere.png");

    Settings settings;
    MainWindow window(settings);
    window.show();

    window.openFromStart(requestFromPaths({missing}));

    QTRY_VERIFY(!messageIn(window).isEmpty());
    QVERIFY(messageIn(window).contains(missing));
    QVERIFY(whatIsShown(window).isEmpty());
}

void TestMainWindow::several_paths_say_how_many_were_left()
{
    const QString path = writePicture(QStringLiteral("first.png"), 20, 20);
    QVERIFY(!path.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();

    window.openFromStart(requestFromPaths({path,
                          m_folder.filePath(QStringLiteral("a.png")),
                          m_folder.filePath(QStringLiteral("b.png"))}));

    QTRY_VERIFY(!messageIn(window).isEmpty());
    QCOMPARE(messageIn(window),
             QStringLiteral("Opened the first picture; 2 not opened"));
}

void TestMainWindow::a_picture_that_cannot_be_read_leaves_the_one_on_the_screen_alone()
{
    const QString good = writePicture(QStringLiteral("good.png"), 32, 32);
    QVERIFY(!good.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();

    window.openFromStart(requestFromPaths({good}));
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("good.png \u2014 1 of 1"));

    // A damaged picture fails by itself and leaves the previous one on the
    // screen, and the title goes on describing it (7.7.1, 14.2).
    const QString broken = m_where + QLatin1String("/broken.png");
    QFile file(broken);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("not a picture of any kind");
    file.close();

    const ImageView *view = window.findChild<ImageView *>();
    QVERIFY(view);
    QCOMPARE(view->pictureSize(), QSize(32, 32));

    window.openFromStart(requestFromPaths({broken}));

    QTRY_VERIFY(messageIn(window).contains(QStringLiteral("broken.png")));
    QCOMPARE(whatIsShown(window), QStringLiteral("good.png \u2014 1 of 1"));
    // The picture itself is still the one that was there (7.7.1, 14.2).
    QCOMPARE(view->pictureSize(), QSize(32, 32));
}

void TestMainWindow::a_folder_with_no_pictures_in_it_says_so()
{
    const QString folder = m_where + QLatin1String("/a-folder.png");
    QVERIFY(QDir().mkpath(folder));

    Settings settings;
    MainWindow window(settings);
    window.show();

    window.openFromStart(requestFromPaths({folder}));

    QTRY_VERIFY(!messageIn(window).isEmpty());
    QCOMPARE(messageIn(window), QStringLiteral("No pictures in that folder: %1").arg(folder));
    QVERIFY(whatIsShown(window).isEmpty());
}

void TestMainWindow::a_chosen_folder_that_is_gone_leaves_the_person_where_they_were()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/b.png"));
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));

    // A folder chosen that is not there says so, and leaves the person with
    // the picture and the folder they had (8.8).
    window.openThisFolder(folder + QStringLiteral("/no-such-folder"));
    QTRY_VERIFY(messageIn(window).contains(QStringLiteral("no longer exists")));

    QCOMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));
    QCOMPARE(window.folder().folderPath(), folder);

    // And going through it still works.
    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
}

void TestMainWindow::a_listing_still_on_its_way_does_not_take_over_the_folder()
{
    const QString here = aFolderOfThree();
    const QString elsewhere = m_where + QLatin1String("/another");
    QVERIFY(QDir().mkpath(elsewhere));
    QImage one(10, 10, QImage::Format_RGB32);
    one.fill(Qt::magenta);
    QVERIFY(one.save(elsewhere + QStringLiteral("/z.png"), "PNG"));

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(here + QStringLiteral("/b.png"));
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));

    // Another folder is chosen, and before its listing can arrive the person
    // asks for a picture of the folder they are in. The listing then arrives
    // and must change nothing: it is not what they asked for any more.
    window.openThisFolder(elsewhere);
    window.openThisPicture(here + QStringLiteral("/a.png"));

    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
    QTest::qWait(250); // long enough for the other listing to have arrived

    QCOMPARE(window.folder().folderPath(), here);
    QCOMPARE(window.folder().count(), 3);
    QCOMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
}

void TestMainWindow::a_hand_over_with_nothing_in_it_changes_nothing()
{
    const QString good = writePicture(QStringLiteral("shown.png"), 24, 24);
    QVERIFY(!good.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({good}));
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("shown.png \u2014 1 of 1"));

    const ImageView *view = window.findChild<ImageView *>();
    QVERIFY(view);

    // Somebody starting the program again from its icon: it opens nothing
    // and changes nothing (5.6.2.1.2).
    window.takeHandOver(StartRequest());

    // Long enough that an answer would have come back from the reader if
    // anything had been asked of it. Nothing ever makes this fail by being
    // slow: a window that changes nothing has nothing to say, late or not.
    QTest::qWait(250);

    QVERIFY(whatIsShown(window).startsWith(QStringLiteral("shown.png")));
    QCOMPARE(view->pictureSize(), QSize(24, 24));
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::a_hand_over_of_several_files_says_how_many_were_left()
{
    const QString good = writePicture(QStringLiteral("handed.png"), 18, 18);
    QVERIFY(!good.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();

    StartRequest handed;
    handed.path = good;
    handed.othersLeft = 3;
    window.takeHandOver(handed);

    QTRY_VERIFY(whatIsShown(window).startsWith(QStringLiteral("handed.png")));
    QCOMPARE(messageIn(window),
             QStringLiteral("Opened the first picture; 3 not opened"));
}

void TestMainWindow::next_and_previous_walk_the_folder()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));

    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));

    window.goPrevious();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));

    window.goFirst();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));

    window.goLast();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
}

void TestMainWindow::a_folder_with_a_damaged_picture_in_it_can_be_walked_through()
{
    // A folder full of damaged files can be walked through from end to end
    // (14.2): a picture that cannot be read fails by itself and must never
    // block the way past it.
    const QString folder = aFolderOfThree();
    QFile broken(folder + QStringLiteral("/b.png"));
    QVERIFY(broken.open(QIODevice::WriteOnly | QIODevice::Truncate));
    broken.write("nothing of a picture here");
    broken.close();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));

    // One step onto the damaged one: it is said, and the picture that can be
    // seen stays where it was (14.2, 7.7.1).
    window.goNext();
    QTRY_VERIFY(messageIn(window).contains(QStringLiteral("b.png")));
    QCOMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));

    // And one step more goes past it, rather than asking for it again.
    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
}

void TestMainWindow::a_file_the_folder_does_not_list_leaves_the_place_where_it_was()
{
    // Asking for something the folder does not list — a name that is not
    // there — must not move the person: next goes on from the picture they
    // are looking at, and not back to the first of the folder.
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/b.png"));
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));

    window.openThisPicture(folder + QStringLiteral("/nowhere.png"));
    QTRY_VERIFY(messageIn(window).contains(QStringLiteral("nowhere.png")));
    QCOMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));

    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
}

void TestMainWindow::going_to_the_number_already_shown_says_nothing()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/b.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    // The Go to dialog offers the number of the picture already shown as its
    // own answer, so pressing Enter at once must not be told off for it.
    window.goToNumber(2);
    QVERIFY(messageIn(window).isEmpty());
    QCOMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));

    // A number outside the folder altogether is worth saying.
    window.goToNumber(9);
    QCOMPARE(messageIn(window),
             QStringLiteral("No picture number 9 in this folder"));
}

void TestMainWindow::turning_the_number_of_recent_down_shortens_the_menu_at_once()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(window.folder().count(), 3);
    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));
    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
    QTRY_COMPARE(theRecentListOf(window).size(), 3);

    // **The menu follows the number the moment OK is pressed**, not at the
    // next picture: the window keeps a list of its own, and the settings
    // cutting what is written down is not enough (13.3).
    settings.setHowManyRecentAreKept(1);
    window.applyTheSettingsAgain();
    QCOMPARE(theRecentListOf(window).size(), 1);
}

void TestMainWindow::turning_loop_images_on_gives_the_arrows_somewhere_to_go_at_once()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/c.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    // At the last picture, with looping off, there is nowhere forward.
    QTRY_VERIFY(!window.view()->oneCanGoForward());

    // **Turned on while they sit there**, the forward arrow has somewhere
    // to go from that moment, not from the next step (8.5.4.1).
    settings.setLoopImages(true);
    window.applyTheSettingsAgain();
    QVERIFY(window.view()->oneCanGoForward());
    QVERIFY(window.view()->oneCanGoBack());

    // And off again, the dead end comes back at once rather than leaving
    // an arrow that does nothing.
    settings.setLoopImages(false);
    window.applyTheSettingsAgain();
    QVERIFY(!window.view()->oneCanGoForward());
}

void TestMainWindow::going_round_a_folder_of_one_picture_does_not_read_it_again()
{
    // Going round one picture arrives where it started. Reading it again
    // would throw away the zoom and the pan the person had set, and nothing
    // would seem to have happened, so it is an end like any other.
    const QString folder = aFolderOfOne();

    Settings settings;
    settings.setLoopImages(true);

    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/only.png"));
    QTRY_COMPARE(window.folder().count(), 1);
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("only.png \u2014 1 of 1"));

    window.goNext();
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));

    window.goPrevious();
    QCOMPARE(messageIn(window), QStringLiteral("First picture of this folder"));
}

void TestMainWindow::with_loop_images_on_the_folder_goes_round_at_the_ends()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    settings.setLoopImages(true);

    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/c.png"));
    QTRY_COMPARE(window.folder().count(), 3);
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));

    // **At the last picture, next goes to the first**, so there is no end
    // to say anything about.
    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
    QVERIFY2(messageIn(window).isEmpty(), "it said where the folder ends while going round it");

    // And the other way about.
    window.goPrevious();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::with_loop_images_off_the_ends_still_say_so()
{
    // The setting is off to begin with, and 8.5.4 is what happens then.
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/c.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    window.goNext();
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));
    QCOMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
}

void TestMainWindow::with_loop_images_on_both_arrows_always_have_somewhere_to_go()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    settings.setLoopImages(true);

    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    // At the first picture, with nothing before it, the back arrow still
    // leads somewhere: round to the last.
    QTRY_VERIFY(window.view()->oneCanGoBack());
    QVERIFY(window.view()->oneCanGoForward());
}

void TestMainWindow::a_folder_of_one_picture_has_no_arrows_at_all()
{
    // **Neither side has anywhere to go**, with looping on or off: going
    // round one picture arrives where it started.
    const QString folder = aFolderOfOne();

    Settings settings;
    settings.setLoopImages(true);

    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/only.png"));
    QTRY_COMPARE(window.folder().count(), 1);

    QTRY_VERIFY(!window.view()->oneCanGoBack());
    QVERIFY(!window.view()->oneCanGoForward());
}

void TestMainWindow::the_ends_say_why_for_home_and_end_too()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    // Nothing is dead without the person being told why (6.5.8).
    window.goFirst();
    QCOMPARE(messageIn(window), QStringLiteral("First picture of this folder"));

    window.goLast();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));
    window.goLast();
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));
}

void TestMainWindow::files_dropped_on_the_window_are_opened()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();

    // What a file manager really sends: a drop carrying the addresses of
    // files on this machine (5.7).
    auto *what = new QMimeData;
    what->setUrls({QUrl::fromLocalFile(folder + QStringLiteral("/b.png")),
                   QUrl(QStringLiteral("https://example.invalid/not-on-this-machine.png"))});

    QDragEnterEvent entering(QPoint(10, 10), Qt::CopyAction, what, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &entering);
    QVERIFY(entering.isAccepted());

    QDropEvent dropping(QPointF(10, 10), Qt::CopyAction, what, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &dropping);

    // The one on this machine is opened; nothing is ever fetched from
    // anywhere else (2.1).
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));
    delete what;
}

void TestMainWindow::the_ends_of_the_folder_say_so_and_do_nothing()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/c.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    // At the last picture, next does nothing and says so: the folder does
    // not wrap round (8.5.4, 19.3).
    window.goNext();
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));
    QCOMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));

    window.goFirst();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
    window.goPrevious();
    QCOMPARE(messageIn(window), QStringLiteral("First picture of this folder"));
    QCOMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
}

void TestMainWindow::the_title_bar_says_which_picture_of_how_many()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/b.png"));

    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));
}

void TestMainWindow::a_folder_shows_its_first_picture()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();

    // Started with the path of a folder: the first picture of it, in the
    // order being used (5.2).
    window.openFromStart(requestFromPaths({folder}));

    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::a_number_goes_to_that_picture()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    window.goToNumber(3);
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("c.png \u2014 3 of 3"));

    window.goToNumber(9);
    QCOMPARE(messageIn(window),
             QStringLiteral("No picture number 9 in this folder"));
}

void TestMainWindow::several_files_dropped_open_the_first_picture_among_them()
{
    const QString folder = aFolderOfThree();
    QFile notAPicture(folder + QStringLiteral("/words.png"));
    QVERIFY(notAPicture.open(QIODevice::WriteOnly));
    notAPicture.write("nothing of a picture here");
    notAPicture.close();

    Settings settings;
    MainWindow window(settings);
    window.show();

    // The first picture among them is opened, and the status bar says how
    // many were left (5.7).
    window.openTheseDropped({folder + QStringLiteral("/words.png"),
                             folder + QStringLiteral("/nowhere.png"),
                             folder + QStringLiteral("/b.png")});

    QTRY_VERIFY(whatIsShown(window).startsWith(QStringLiteral("b.png")));
    QTRY_COMPARE(messageIn(window), QStringLiteral("Opened the first picture; 2 not opened"));
}

void TestMainWindow::the_pictures_either_side_are_read_before_they_are_asked_for()
{
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(window.folder().count(), 3);

    // The next two are decoded in the background and kept, so that going
    // through a folder is instant (8.6, 15.3).
    QTRY_VERIFY(window.readerHolds(folder + QStringLiteral("/b.png")));
    QTRY_VERIFY(window.readerHolds(folder + QStringLiteral("/c.png")));
}

void TestMainWindow::the_keys_of_the_view_do_what_the_table_says()
{
    const QString large = aPictureWorthZooming();
    QVERIFY(!large.isEmpty());
    Settings settings;
    MainWindow window(settings);
    window.resize(400, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(large);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    const ImageView *view = window.view();

    // Ctrl+1 is actual size, 100% (chapter 11).
    QTest::keyClick(&window, Qt::Key_1, Qt::ControlModifier);
    QTRY_COMPARE(view->zoomAsAPercentage(), 100);

    // Plus zooms in by a half, Minus back out again.
    QTest::keyClick(&window, Qt::Key_Plus);
    QTRY_COMPARE(view->zoomAsAPercentage(), 150);
    QTest::keyClick(&window, Qt::Key_Minus);
    QTRY_COMPARE(view->zoomAsAPercentage(), 100);

    // Up and Down do the same, since there are no scroll bars for them to
    // work on (11, 19.7).
    QTest::keyClick(&window, Qt::Key_Up);
    QTRY_COMPARE(view->zoomAsAPercentage(), 150);
    QTest::keyClick(&window, Qt::Key_Down);
    QTRY_COMPARE(view->zoomAsAPercentage(), 100);

    // R turns the picture a quarter to the right, Shift+R to the left.
    QTest::keyClick(&window, Qt::Key_R);
    QTRY_COMPARE(view->quarterTurns(), 1);
    QTest::keyClick(&window, Qt::Key_R, Qt::ShiftModifier);
    QTRY_COMPARE(view->quarterTurns(), 0);

    // Ctrl+2 fits the picture to the window, and Ctrl+0 puts it back to what
    // the setting says a picture opens at — which for this picture, larger
    // than the window, is the same fit (7.1.1.1, 7.1.1.2).
    QTest::keyClick(&window, Qt::Key_2, Qt::ControlModifier);
    const int fitted = view->zoomAsAPercentage();
    QVERIFY(fitted < 100);
    QTest::keyClick(&window, Qt::Key_1, Qt::ControlModifier);
    QTRY_COMPARE(view->zoomAsAPercentage(), 100);
    QTest::keyClick(&window, Qt::Key_0, Qt::ControlModifier);
    QTRY_COMPARE(view->zoomAsAPercentage(), fitted);

    // Ctrl with an arrow pans a picture larger than the window (7.4.2).
    QTest::keyClick(&window, Qt::Key_1, Qt::ControlModifier);
    QTRY_VERIFY(view->canBePanned());
    QTest::keyClick(&window, Qt::Key_Left, Qt::ControlModifier);
    QTRY_VERIFY(view->panNow().x() > 0);
}

void TestMainWindow::a_held_zoom_key_takes_smaller_steps()
{
    const QString large = aPictureWorthZooming();
    QVERIFY(!large.isEmpty());
    Settings settings;
    MainWindow window(settings);
    window.resize(400, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(large);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    QTest::keyClick(&window, Qt::Key_1, Qt::ControlModifier);
    QTRY_COMPARE(window.view()->zoomAsAPercentage(), 100);

    // The first press of the key is a step of a half (7.3.2).
    QKeyEvent pressed(QEvent::KeyPress, Qt::Key_Plus, Qt::NoModifier, QStringLiteral("+"));
    QCoreApplication::sendEvent(&window, &pressed);
    QTRY_COMPARE(window.view()->zoomAsAPercentage(), 150);

    // While the key stays down the machine repeats it, and every repeat is a
    // smaller step, so that holding the key zooms smoothly instead of
    // jumping. A repeat says so in the event itself.
    QKeyEvent again(QEvent::KeyPress,
                    Qt::Key_Plus,
                    Qt::NoModifier,
                    QStringLiteral("+"),
                    true);
    QCoreApplication::sendEvent(&window, &again);
    QTRY_COMPARE(window.view()->zoomAsAPercentage(), 165);
}

void TestMainWindow::the_zoom_in_the_status_bar_says_what_the_eye_sees()
{
    const QString large = aPictureWorthZooming();
    QVERIFY(!large.isEmpty());
    Settings settings;
    MainWindow window(settings);
    window.resize(400, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    // Nothing open, nothing said (6.3.4).
    QVERIFY(window.zoomNow().isEmpty());

    window.openThisPicture(large);
    QTRY_VERIFY(!window.zoomNow().isEmpty());

    QTest::keyClick(&window, Qt::Key_1, Qt::ControlModifier);
    QTRY_COMPARE(window.zoomNow(), QStringLiteral("100%"));

    QTest::keyClick(&window, Qt::Key_Plus);
    QTRY_COMPARE(window.zoomNow(), QStringLiteral("150%"));
}

void TestMainWindow::the_busy_mark_comes_and_goes_with_the_reading()
{
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();

    // Nothing is being read, so nothing says so (7.7).
    QVERIFY(!window.somethingIsBeingRead());

    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QVERIFY(window.somethingIsBeingRead());

    // And it is gone the moment the picture is there, message and all: a
    // person must never be told a picture is being read that they are
    // already looking at (7.7, 7.7.1).
    QTRY_VERIFY(!window.somethingIsBeingRead());
    QVERIFY(!messageIn(window).contains(QStringLiteral("Reading")));

    // The same when it cannot be read at all.
    const QString broken = m_where + QLatin1String("/broken.png");
    QFile file(broken);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("nothing of a picture");
    file.close();

    window.openThisPicture(broken);
    QVERIFY(window.somethingIsBeingRead());
    QTRY_VERIFY(!window.somethingIsBeingRead());
}

void TestMainWindow::the_window_comes_back_where_it_was_left()
{
    const QRect where(40, 30, 500, 400);

    {
        WindowState state;
        state.remembered = true;
        state.maximised = false;
        state.normalGeometry = where;
        Settings settings;
        settings.setWindowState(state);
    }

    Settings settings;
    MainWindow window(settings);
    window.show();

    // It came back where it was left.
    QCOMPARE(window.geometry(), where);

    // And what it is left at now is something else again, so that what is
    // written afterwards can only have come from this window.
    const QRect movedTo(90, 70, 560, 460);
    window.setGeometry(movedTo);
    QTRY_COMPARE(window.geometry(), movedTo);

    const QString onThisMonitor = window.screen() ? window.screen()->name() : QString();

    window.close();

    const Settings afterwards;
    const WindowState written = afterwards.windowState();
    QVERIFY(written.remembered);
    QCOMPARE(written.maximised, false);
    QCOMPARE(written.normalGeometry, movedTo);
    // And on which monitor, so that it goes back to the same one (6.6).
    // Where the platform gives its monitors no name — the screenless one
    // used by the tests is such a platform — both sides of this are empty,
    // and it is `geometryForRestore` that is held to the name instead.
    QCOMPARE(written.screenName, onThisMonitor);
}

void TestMainWindow::with_nothing_remembered_the_window_opens_at_its_own_size()
{
    // 1200 by 800, or four fifths of the monitor if that is smaller, in the
    // middle of it (6.6.1). The monitor here is whatever the screenless
    // platform gives, so the figures are worked out from it.
    const QScreen *screen = QGuiApplication::primaryScreen();
    QVERIFY(screen);
    const QRect area = screen->availableGeometry();
    const QSize expected(qMin(1200, (area.width() * 4) / 5),
                         qMin(800, (area.height() * 4) / 5));

    Settings settings;
    QVERIFY(!settings.windowState().remembered);

    MainWindow window(settings);
    window.show();

    QCOMPARE(window.geometry().size(), expected);
    QCOMPARE(window.geometry().center(), area.center());
}

void TestMainWindow::un_maximising_gives_back_the_size_it_had()
{
    const QRect before(60, 50, 520, 420);

    {
        WindowState state;
        state.remembered = true;
        state.maximised = true;
        state.normalGeometry = before;
        Settings settings;
        settings.setWindowState(state);
    }

    Settings settings;
    MainWindow window(settings);
    window.show();
    QTRY_VERIFY(window.isMaximized());

    window.showNormal();

    QTRY_COMPARE(window.geometry(), before);
}

void TestMainWindow::a_window_left_maximised_comes_back_maximised()
{
    const QRect before(60, 50, 520, 420);

    // It was left as an ordinary window, so a maximised state written
    // afterwards can only have come from this window being maximised here.
    {
        WindowState state;
        state.remembered = true;
        state.maximised = false;
        state.normalGeometry = before;
        Settings settings;
        settings.setWindowState(state);
    }

    Settings settings;
    MainWindow window(settings);
    window.show();
    QCOMPARE(window.geometry(), before);
    QVERIFY(!window.isMaximized());

    window.showMaximized();
    QTRY_VERIFY(window.isMaximized());
    // Being told to be maximised is not being maximised: wait until it
    // really is a different size, or the check below cannot fail.
    QTRY_VERIFY(window.geometry().size() != before.size());

    window.close();

    const Settings afterwards;
    const WindowState written = afterwards.windowState();
    QVERIFY(written.maximised);
    // The size it had before being maximised is remembered too, so that
    // un-maximising gives it back (6.6).
    QCOMPARE(written.normalGeometry.size(), before.size());
}

void TestMainWindow::the_size_before_being_maximised_survives_the_new_size_coming_first()
{
    // This machine's own window manager sometimes makes the window its new
    // size **before** Qt says it is maximised, and the maximised size was
    // then remembered as the ordinary one (6.6, decisions/D-003.md 4.1).
    // Here that order is produced by hand, which the screenless platform
    // never does of its own accord.
    const QRect ordinary(40, 30, 500, 400);

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.setGeometry(ordinary);
    QTRY_COMPARE(window.geometry(), ordinary);
    QTest::qWait(20); // long enough for that size to be believed

    // The new size first, while Qt still calls it an ordinary window.
    window.resize(900, 700);
    // And the word about being maximised after it, in the same breath.
    window.setWindowState(Qt::WindowMaximized);
    QCoreApplication::processEvents();

    // Waited for, so that this says something about the program and not
    // about how quickly the platform answers (OR-11).
    QTRY_VERIFY(window.isMaximized());

    window.close();

    const Settings afterwards;
    const WindowState written = afterwards.windowState();
    QVERIFY(written.maximised);
    QCOMPARE(written.normalGeometry.size(), ordinary.size());
}

void TestMainWindow::a_window_left_maximised_comes_back_maximised_the_next_time()
{
    const QRect before(60, 50, 520, 420);

    {
        WindowState state;
        state.remembered = true;
        state.maximised = true;
        state.normalGeometry = before;
        Settings settings;
        settings.setWindowState(state);
    }

    Settings settings;
    MainWindow window(settings);
    window.show();

    QTRY_VERIFY(window.isMaximized());
}

void TestMainWindow::the_status_bar_says_the_five_things_of_the_brief()
{
    const QString folder = aFolderOfThree();
    QVERIFY(!folder.isEmpty());
    const QString path = folder + QStringLiteral("/a.png");

    Settings settings;
    MainWindow window(settings);
    window.show();

    // With nothing open every field is empty (6.3).
    QVERIFY(fieldCalled(window, QStringLiteral("the_path")).isEmpty());
    QVERIFY(fieldCalled(window, QStringLiteral("the_size_in_pixels")).isEmpty());
    QVERIFY(fieldCalled(window, QStringLiteral("the_size_on_disk")).isEmpty());
    QVERIFY(fieldCalled(window, QStringLiteral("the_zoom")).isEmpty());

    window.openFromStart(requestFromPaths({path}));
    QTRY_COMPARE(fieldCalled(window, QStringLiteral("the_path")), path);

    // The size in pixels (6.3.3) and the zoom as a whole percentage (6.3.4).
    QCOMPARE(fieldCalled(window, QStringLiteral("the_size_in_pixels")),
             QStringLiteral("16 \u00d7 12"));
    QCOMPARE(fieldCalled(window, QStringLiteral("the_zoom")),
             QStringLiteral("%1%").arg(window.view()->zoomAsAPercentage()));

    // **Left to right**, in the order 6.3 lists them — where they really
    // stand on the screen, which is the only order a person can see. The
    // details stand inside a place of their own at the right, so where each
    // field stands is asked in the status bar's own terms.
    const auto whereItStands = [&window](const QString &name) {
        const QWidget *field = window.statusBar()->findChild<QWidget *>(name);
        return field ? field->mapTo(window.statusBar(), QPoint(0, 0)).x() : -1;
    };
    const QStringList leftToRight{QStringLiteral("the_path"),
                                  QStringLiteral("which_picture"),
                                  QStringLiteral("the_size_in_pixels"),
                                  QStringLiteral("the_size_on_disk"),
                                  QStringLiteral("the_zoom")};
    for (int which = 0; which + 1 < leftToRight.size(); ++which) {
        const int left = whereItStands(leftToRight.at(which));
        const int right = whereItStands(leftToRight.at(which + 1));
        QVERIFY2(left >= 0 && right > left,
                 qPrintable(QStringLiteral("%1 does not stand left of %2")
                                .arg(leftToRight.at(which), leftToRight.at(which + 1))));
    }

    // The size on disk comes from the folder listing, which is read away
    // from this thread, so it arrives with the listing and not before
    // (6.3.2, 1.4.2).
    //
    // It is written as 6.3.3 writes it — `2.4 MB`, thousand-based with one
    // figure after the point — so the expected text is spelled out here and
    // not built by the same call the program makes, which could not catch
    // the program using the wrong units.
    QTRY_VERIFY(!fieldCalled(window, QStringLiteral("the_size_on_disk")).isEmpty());
    const qint64 bytes = QFileInfo(path).size();
    QVERIFY(bytes > 0 && bytes < 1000);
    QCOMPARE(fieldCalled(window, QStringLiteral("the_size_on_disk")),
             QStringLiteral("%1 bytes").arg(bytes));
}

void TestMainWindow::the_size_on_disk_is_written_as_the_brief_writes_it()
{
    // A picture big enough that its size is not written in bytes, because
    // under a thousand bytes the two ways of writing a size agree and
    // nothing can be told apart.
    const QString path = m_where + QStringLiteral("/big.png");
    {
        QImage picture(400, 400, QImage::Format_RGB32);
        for (int down = 0; down < picture.height(); ++down) {
            for (int across = 0; across < picture.width(); ++across)
                picture.setPixel(across, down, (across * 7919 + down * 104729) & 0xffffff);
        }
        QVERIFY(picture.save(path, "PNG"));
    }
    const qint64 bytes = QFileInfo(path).size();
    QVERIFY(bytes > 1000);

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({path}));

    // **Units of 1024, written KB, MB and GB** (application-requirements.md
    // 3), with one figure after the point. Qt's own default would say
    // `KiB`, so what the **window** shows is read here.
    QTRY_VERIFY(!fieldCalled(window, QStringLiteral("the_size_on_disk")).isEmpty());
    const QString shown = fieldCalled(window, QStringLiteral("the_size_on_disk"));
    QVERIFY2(shown.endsWith(QStringLiteral(" KB")) || shown.endsWith(QStringLiteral(" MB")),
             qPrintable(QStringLiteral("the size on disk reads \"%1\"").arg(shown)));
    QVERIFY2(!shown.contains(QStringLiteral("iB")),
             qPrintable(QStringLiteral("the size on disk reads \"%1\"").arg(shown)));

    // One figure after the point, and a point rather than whatever this
    // machine would otherwise use (16.7).
    QVERIFY2(shown.contains(QLatin1Char('.')), qPrintable(shown));
    QCOMPARE(shown.section(QLatin1Char('.'), 1, 1).section(QLatin1Char(' '), 0, 0).size(), 1);

    // And it is really counted in 1024s: dividing by 1000 would give the
    // same shape of text. The number is read back and compared, with room
    // for the last figure, because this test is about the units.
    bool aNumber = false;
    const double saidToBe = shown.section(QLatin1Char(' '), 0, 0).toDouble(&aNumber);
    QVERIFY(aNumber);
    const double thousands = double(bytes) / 1024.0;
    QVERIFY2(qAbs(saidToBe - thousands) <= 0.06,
             qPrintable(QStringLiteral("%1 kB was said of %2 bytes")
                            .arg(saidToBe)
                            .arg(bytes)));

    // And an example, through the same call the window makes.
    QCOMPARE(QLocale::c().formattedDataSize(2'516'582, 1, QLocale::DataSizeTraditionalFormat),
             QStringLiteral("2.4 MB"));
}

void TestMainWindow::the_status_bar_is_hidden_and_shown_and_remembered()
{
    {
        Settings settings;
        MainWindow window(settings);
        window.show();

        // It shows to begin with (13.3).
        QVERIFY(window.statusBar()->isVisible());

        // The key of 6.4, pressed as a person presses it, and the entry
        // triggered as a person clicks it: the slot alone would leave the
        // wiring between them untested.
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::keyClick(&window, Qt::Key_I, Qt::ControlModifier);
        QVERIFY(!window.statusBar()->isVisible());
        QVERIFY(!settings.showTheStatusBar());

        QTest::keyClick(&window, Qt::Key_I, Qt::ControlModifier);
        QVERIFY(window.statusBar()->isVisible());
        QVERIFY(settings.showTheStatusBar());

        QAction *entry = entryCalled(menuCalled(window, QStringLiteral("View")),
                                     QStringLiteral("Status bar"));
        QVERIFY(entry);
        entry->trigger();
        QVERIFY(!window.statusBar()->isVisible());
        QVERIFY(!entry->isChecked());
        entry->trigger();
        QVERIFY(window.statusBar()->isVisible());
        QVERIFY(entry->isChecked());

        // And the key of 6.4 is on the action that does it.
        QCOMPARE(entryCalled(menuCalled(window, QStringLiteral("View")),
                             QStringLiteral("Status bar"))
                     ->shortcut(),
                 QKeySequence(Qt::CTRL | Qt::Key_I));

        window.showOrHideTheStatusBar();
    }

    // Whether it is shown is remembered always (6.4).
    Settings again;
    MainWindow window(again);
    window.show();
    QVERIFY(!window.statusBar()->isVisible());
}

void TestMainWindow::the_status_bar_entry_shows_whether_it_is_on()
{
    Settings settings;
    MainWindow window(settings);
    window.show();

    // A thing that is on or off shows which it is (6.4).
    QAction *entry = entryCalled(menuCalled(window, QStringLiteral("View")),
                                 QStringLiteral("Status bar"));
    QVERIFY(entry);
    QVERIFY(entry->isCheckable());
    QVERIFY(entry->isChecked());

    window.showOrHideTheStatusBar();
    QVERIFY(!entry->isChecked());
    QVERIFY(!window.statusBar()->isVisible());

    window.showOrHideTheStatusBar();
    QVERIFY(entry->isChecked());

    // And a window that opens with it hidden says so from the start.
    settings.setShowTheStatusBar(false);
    MainWindow again(settings);
    again.show();
    QVERIFY(!entryCalled(menuCalled(again, QStringLiteral("View")),
                         QStringLiteral("Status bar"))
                 ->isChecked());
}

void TestMainWindow::a_folder_with_nothing_in_it_says_so_rather_than_naming_an_end()
{
    // A folder whose only picture is deleted while it is being shown: the
    // picture stays on the screen (8.7), and the folder holds nothing.
    const QString only = writePicture(QStringLiteral("only.png"), 16, 12);
    QVERIFY(!only.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openFromStart(requestFromPaths({only}));
    QTRY_COMPARE(window.folder().count(), 1);

    QVERIFY(QFile::remove(only));
    QTRY_COMPARE(window.folder().count(), 0);

    // "Last picture of this folder" would be untrue here, and Go to… used
    // to do nothing at all and say nothing (8.5.4, 6.5.8).
    for (const auto &key : {QKeySequence(Qt::Key_Right),
                            QKeySequence(Qt::Key_Left),
                            QKeySequence(Qt::Key_Home),
                            QKeySequence(Qt::Key_End),
                            QKeySequence(Qt::Key_PageDown),
                            QKeySequence(Qt::Key_PageUp),
                            QKeySequence(Qt::CTRL | Qt::Key_G)}) {
        window.say(QString());
        QTest::keyClick(&window,
                        Qt::Key(key[0].key()),
                        key[0].keyboardModifiers());
        QVERIFY2(messageIn(window) == QStringLiteral("No pictures in this folder"),
                 qPrintable(QStringLiteral("%1 said \"%2\"")
                                .arg(key.toString(QKeySequence::NativeText),
                                     messageIn(window))));
    }
}

void TestMainWindow::the_menus_hold_only_entries_whose_actions_exist()
{
    Settings settings;
    MainWindow window(settings);

    // The five menus of 6.5, and no others.
    QStringList titles;
    for (QAction *top : window.menuBar()->actions())
        titles << top->text().remove(QLatin1Char('&'));
    QCOMPARE(titles,
             QStringList({QStringLiteral("File"),
                          QStringLiteral("Edit"),
                          QStringLiteral("View"),
                          QStringLiteral("Go"),
                          QStringLiteral("Help")}));

    // Each entry the brief lists for an action that exists is there, with
    // the first key of chapter 11 on it (6.5.6).
    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QVERIFY(file);
    QAction *open = entryCalled(file, QStringLiteral("Open picture\u2026"));
    QVERIFY(open);
    QCOMPARE(open->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_O));
    QVERIFY(entryCalled(file, QStringLiteral("Show in file manager")));
    QVERIFY(entryCalled(file, QStringLiteral("Recent")));
    QAction *quit = entryCalled(file, QStringLiteral("Quit"));
    QVERIFY(quit);
    QCOMPARE(quit->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_Q));

    // Save the rotation is built now (7.12), on Ctrl+S (chapter 11).
    QAction *save = entryCalled(file, QStringLiteral("Save the rotation"));
    QVERIFY(save);
    QCOMPARE(save->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_S));
    QMenu *view = menuCalled(window, QStringLiteral("View"));
    QVERIFY(view);
    QVERIFY(entryCalled(view, QStringLiteral("Full screen toggle")));

    // **The strip is built now** (9.10.2), on T, between Slideshow and
    // Thumbnails (6.5.2); the slideshow stands right after Full screen, on
    // Space (10.7.1).
    QAction *strip = entryCalled(view, QStringLiteral("Thumbnail strip"));
    QVERIFY(strip);
    QCOMPARE(strip->shortcut(), QKeySequence(Qt::Key_T));
    const QList<QAction *> inTheView = view->actions();
    const qsizetype stripAt = inTheView.indexOf(strip);
    QVERIFY(stripAt > 0 && stripAt + 1 < inTheView.size());
    QAction *slideshow = entryCalled(view, QStringLiteral("Slideshow start/pause"));
    QVERIFY(slideshow);
    QCOMPARE(slideshow->shortcut(), QKeySequence(Qt::Key_Space));
    QAction *slideshowStop = entryCalled(view, QStringLiteral("Slideshow stop"));
    QVERIFY(slideshowStop);
    QCOMPARE(slideshowStop->shortcut(), QKeySequence(Qt::Key_S));
    QCOMPARE(inTheView.at(stripAt - 1), slideshowStop);
    QCOMPARE(inTheView.at(stripAt - 2), slideshow);
    QCOMPARE(inTheView.at(stripAt - 3), entryCalled(view, QStringLiteral("Full screen toggle")));
    QCOMPARE(inTheView.at(stripAt + 1), entryCalled(view, QStringLiteral("Thumbnails")));
    QVERIFY(entryCalled(view, QStringLiteral("Status bar")));
    QVERIFY(entryCalled(view, QStringLiteral("Sort by")));

    // Preferences… is built now (chapter 13), and it carries the key of
    // chapter 11 (6.5.6). It was Settings… until the owner's word of
    // 17 November 2026.
    QMenu *edit = menuCalled(window, QStringLiteral("Edit"));
    QVERIFY(edit);
    QAction *theSettings = entryCalled(edit, QStringLiteral("Preferences\u2026"));
    QVERIFY(theSettings);
    QCOMPARE(theSettings->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P));

    // Help holds two entries and nothing else: no address of any kind
    // (6.5.5).
    QMenu *help = menuCalled(window, QStringLiteral("Help"));
    QVERIFY(help);
    QCOMPARE(help->actions().size(), 2);
    QAction *keys = entryCalled(help, QStringLiteral("Keyboard shortcuts…"));
    QVERIFY(keys);

    // **F1 opens About**, and Keyboard shortcuts answers to no key at all
    // (the owner's word of 17 November 2026). The entry stands in the menu
    // and opens the settings on the page where the keys are set.
    QCOMPARE(keys->shortcut(), QKeySequence());
    QAction *about = entryCalled(help, QStringLiteral("About Chrono Viewer"));
    QVERIFY(about);
    QCOMPARE(about->shortcut(), QKeySequence(Qt::Key_F1));
}

namespace {

// GitHub's list with one release above every version this program will have
// for a long time, carrying both Linux packages. Nothing of a test reaches
// GitHub: the updater is handed this as its answer (OR-11).
QByteArray aNewerRelease()
{
    const QString file = QStringLiteral("{\"name\":\"chrono-viewer-99.0.0-%1\",\"browser_download_url\":"
                                        "\"https://github.com/x/chrono-viewer-99.0.0-%1\",\"digest\":\"sha256:"
                                        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\","
                                        "\"size\":5}");
    return QStringLiteral("[{\"tag_name\":\"99.0.0\",\"html_url\":"
                          "\"https://github.com/rob-vandenberg/chrono-viewer/releases/tag/99.0.0\",\"assets\":[%1,%2]}]")
        .arg(file.arg(QStringLiteral("amd64.deb")), file.arg(QStringLiteral("x86_64.rpm")))
        .toUtf8();
}

// Help > About Chrono Viewer, which F1 opens (6.5.5), at 100%, as the brief
// measures it (16.5).
AboutBox *theAboutBoxOf(MainWindow &window)
{
    chrono_viewer::setProgramScale(100);
    for (QAction *entry : window.findChildren<QAction *>()) {
        if (entry->shortcut() == QKeySequence(Qt::Key_F1)) {
            entry->trigger();
            return window.aboutBox();
        }
    }
    return nullptr;
}

// Every word the About box shows, in its labels and on its buttons.
QString everyWordOf(const QWidget &box)
{
    QStringList texts;
    for (const QLabel *label : box.findChildren<QLabel *>())
        texts.append(label->text());
    for (const QAbstractButton *button : box.findChildren<QAbstractButton *>())
        texts.append(button->text());
    return texts.join(QLatin1Char('\n'));
}

} // namespace

void TestMainWindow::the_about_box_shows_what_the_brief_lists_and_nothing_else()
{
    // The name and version, the copyright, the link to GitHub, the licence,
    // Check for update and Close (16.5) — and no list of formats, no Qt, no
    // Release page any more.
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QString was = QCoreApplication::applicationVersion();
    QCoreApplication::setApplicationVersion(QStringLiteral("9.8.7"));
    AboutBox *box = theAboutBoxOf(window);
    QCoreApplication::setApplicationVersion(was);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));

    QCOMPARE(box->windowTitle(), QStringLiteral("About Chrono Viewer"));
    QVERIFY(!box->isModal());
    QCOMPARE(box->nameLine()->text(), QStringLiteral("Chrono Viewer 9.8.7"));
    QVERIFY(box->nameLine()->font().bold());
    if (box->font().pointSizeF() > 0.0)
        QCOMPARE(box->nameLine()->font().pointSizeF(), box->font().pointSizeF() * 1.4);
    else
        QCOMPARE(box->nameLine()->font().pixelSize(), qRound(box->font().pixelSize() * 1.4));
    QCOMPARE(box->copyrightLine()->text(), QStringLiteral("Copyright © 2026 Rob Vandenberg"));
    QVERIFY(box->linkLine()->text().contains(QStringLiteral("https://github.com/rob-vandenberg/chrono-viewer")));
    QVERIFY(box->linkLine()->openExternalLinks());
    QCOMPARE(box->checkButton()->text(), QStringLiteral("Check for Update"));
    QCOMPARE(box->closeButton()->text(), QStringLiteral("Close"));

    // Check for update at the left, Close at the right.
    QVERIFY(box->checkButton()->geometry().right() < box->closeButton()->geometry().left());
    QVERIFY(box->closeButton()->mapTo(box, QPoint(box->closeButton()->width(), 0)).x() > box->width() * 3 / 4);

    const QString words = everyWordOf(*box);
    for (const QString &never : {QStringLiteral("Formats:"), QStringLiteral("Built against Qt"),
                                 QStringLiteral("Release page")}) {
        QVERIFY2(!words.contains(never),
                 qPrintable(QStringLiteral("the About box says \"%1\"").arg(never)));
    }

    // Asked for again, the same box comes forward rather than a second one.
    QCOMPARE(theAboutBoxOf(window), box);
    QCOMPARE(window.findChildren<AboutBox *>().size(), 1);

    box->closeButton()->click();
    QTRY_VERIFY(window.aboutBox() == nullptr);
}

// What shows of a part of the About box, in the box's coordinates: the part
// drawn alone on a transparent picture, every pixel not fully transparent.
QRect whatShowsOf(QWidget *part, QWidget *box)
{
    QImage image(part->size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    part->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    QRect shows;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) != 0)
                shows |= QRect(x, y, 1, 1);
        }
    }
    // Clipped to where the part's parent lets it show.
    const QRect inItsParent = QRect(part->pos(), part->size()).intersected(part->parentWidget()->rect());
    shows = shows.translated(part->pos()).intersected(inItsParent);
    return shows.translated(part->parentWidget()->mapTo(box, QPoint(0, 0)));
}

void TestMainWindow::the_three_lines_beside_the_icon_are_exactly_as_tall_as_the_icon()
{
    // **Measured by what shows** (16.5): the text starts 18 pixels after the
    // icon's last column; the name's first row is level with the icon's first
    // row and the link's underline with the icon's last row, the copyright in
    // the middle between them; and the licence field starts 18 pixels below
    // the icon's last row. The icon is 80 pixels at 100%.
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));

    QCOMPARE(box->iconLine()->size(), QSize(80, 80));
    QVERIFY(!box->iconLine()->pixmap().isNull());
    const QRect icon = whatShowsOf(box->iconLine(), box);
    const QRect name = whatShowsOf(box->nameLine(), box);
    const QRect copyright = whatShowsOf(box->copyrightLine(), box);
    const QRect link = whatShowsOf(box->linkLine(), box);
    QVERIFY(!icon.isEmpty() && !name.isEmpty() && !copyright.isEmpty() && !link.isEmpty());

    QVERIFY2(name.height() + copyright.height() + link.height() <= icon.height(),
             "the lines are taller than the icon, and this test needs a font that fits");
    QCOMPARE(std::min({name.left(), copyright.left(), link.left()}) - icon.right() - 1, 18);
    QCOMPARE(name.top(), icon.top());
    QCOMPARE(link.bottom(), icon.bottom());
    const double middle = (name.center().y() + link.center().y()) / 2.0;
    QVERIFY(qAbs(copyright.center().y() - middle) <= 1.0);
    QCOMPARE(box->nameLine()->x(), box->copyrightLine()->x());
    QCOMPARE(box->nameLine()->x(), box->linkLine()->x());

    const int licenceTop = box->licenceBox()->mapTo(box, QPoint(0, 0)).y();
    QCOMPARE(licenceTop - icon.bottom() - 1, 18);

    box->close();
}

void TestMainWindow::the_about_box_holds_only_the_licence_file()
{
    // **The whole licence, from the project's own LICENSE, and nothing
    // else**, in a field that scrolls and cannot be changed (16.5).
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);

    QTextEdit *licence = box->licenceField();
    QVERIFY(licence->isReadOnly());
    QCOMPARE(licence->document()->firstBlock().text(),
             QStringLiteral("GNU AFFERO GENERAL PUBLIC LICENSE Version 3, 19 November 2007"));
    const QString text = licence->toPlainText();
    QVERIFY(!text.contains(QStringLiteral("Chrono Viewer")));
    QVERIFY(text.contains(QStringLiteral("END OF TERMS AND CONDITIONS")));

    box->close();
}

void TestMainWindow::the_about_box_has_every_size_of_the_application_requirements()
{
    // **Every part where the application requirements 6.1 put it, at 100%**
    // (16.5): 18 around, the icon 80 by 80 in the top-left corner, the text
    // box 580 by 286 with its border, a gap of 6 and a scroll bar 18 wide as
    // tall as the box, 24 down to the buttons, which are 36 high, 150 and 100
    // wide, and the check's answer 16 after its button in a room 320 wide.
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.updater().setInstallKindForTests(InstallKind::Deb);
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));
    QCOMPARE(box->size(), QSize(640, 480));
    const auto inTheBox = [box](const QWidget *part) { return QRect(part->mapTo(box, QPoint(0, 0)), part->size()); };

    const QRect icon = whatShowsOf(box->iconLine(), box);
    QCOMPARE(icon, QRect(18, 18, 80, 80));

    const QRect field = inTheBox(box->licenceBox());
    const QRect bar = inTheBox(box->licenceScrollBar());
    QCOMPARE(field, QRect(18, 18 + 80 + 18, 580, 286));
    QCOMPARE(bar, QRect(field.right() + 1 + 6, field.top(), 18, 286));
    QCOMPARE(box->width() - 1 - bar.right(), 18);
    QCOMPARE(box->licenceScrollBar()->isVisible(), true);

    // The text stands 12 inside the border on every side.
    const QRect text = inTheBox(box->licenceField());
    QCOMPARE(text, field.adjusted(13, 13, -13, -13));

    const QRect check = inTheBox(box->checkButton());
    const QRect close = inTheBox(box->closeButton());
    QCOMPARE(check, QRect(18, field.bottom() + 1 + 24, 150, 36));
    QCOMPARE(close, QRect(box->width() - 18 - 100, check.top(), 100, 36));
    QCOMPARE(box->height() - 1 - check.bottom(), 18);
    QVERIFY(box->closeButton()->isDefault());

    const QRect answer = inTheBox(box->answerLabel());
    QCOMPARE(answer.left(), check.right() + 1);
    QCOMPARE(box->answerLabel()->contentsMargins().left(), 16);
    QCOMPARE(answer.width(), 16 + 320);
    QVERIFY(box->answerLabel()->wordWrap());

    // **Enlarged, the licence field takes all the room**; the icon stays
    // top left and the buttons in the bottom corners.
    box->resize(800, 600);
    QTRY_COMPARE(inTheBox(box->licenceBox()).size(), QSize(580 + 800 - 640, 286 + 600 - 480));
    QCOMPARE(whatShowsOf(box->iconLine(), box).topLeft(), QPoint(18, 18));
    QCOMPARE(inTheBox(box->closeButton()).bottomRight(), QPoint(800 - 19, 600 - 19));
    QCOMPARE(inTheBox(box->checkButton()).topLeft(), QPoint(18, 600 - 18 - 36));
    box->close();
}

void TestMainWindow::the_about_box_first_opens_at_640_by_480_which_is_its_least_size()
{
    // **640 by 480 for the window's content at 100%, which is also its least
    // size** (16.5): without the title bar and frame. It can be resized, and
    // is remembered where it was left (6.6.1.1).
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));
    QCOMPARE(AboutBox::firstSizeAtAHundred(), QSize(640, 480));
    QCOMPARE(box->size(), QSize(640, 480));
    // A window that can be minimized (application-requirements.md 2.1).
    QVERIFY(box->windowFlags() & Qt::WindowMinimizeButtonHint);
    QCOMPARE(box->minimumSize(), QSize(640, 480));
    QVERIFY(box->maximumWidth() > 640);
    QVERIFY(box->maximumHeight() > 480);

    // Made larger and closed, it comes back at that size.
    box->resize(760, 540);
    QCOMPARE(box->size(), QSize(760, 540));
    box->closeButton()->click();
    QTRY_VERIFY(window.aboutBox() == nullptr);
    box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QCOMPARE(box->size(), QSize(760, 540));

    // Never smaller than its least size.
    box->resize(300, 200);
    QCOMPARE(box->size(), QSize(640, 480));
    box->close();
}

void TestMainWindow::the_licence_scroll_bar_and_the_keys_move_the_text()
{
    // **The scroll bar beside the field and the text move together**, and
    // with the text holding the keyboard: Up and Down scroll a line, Page Up
    // and Page Down a page, Home and End go to the start and the end; Escape
    // closes the window (16.5).
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));
    QTextEdit *text = box->licenceField();
    QScrollBar *bar = box->licenceScrollBar();
    QScrollBar *own = text->verticalScrollBar();
    QTRY_VERIFY(text->hasFocus());
    QVERIFY(!own->isVisible());
    QVERIFY(bar->maximum() > 0);
    QCOMPARE(bar->maximum(), own->maximum());
    QCOMPARE(bar->value(), 0);

    const int line = text->fontMetrics().lineSpacing();
    QTest::keyClick(text, Qt::Key_Down);
    QCOMPARE(own->value(), line);
    QCOMPARE(bar->value(), line);
    QTest::keyClick(text, Qt::Key_Up);
    QCOMPARE(bar->value(), 0);
    QTest::keyClick(text, Qt::Key_PageDown);
    QCOMPARE(bar->value(), own->pageStep());
    QTest::keyClick(text, Qt::Key_PageUp);
    QCOMPARE(bar->value(), 0);
    QTest::keyClick(text, Qt::Key_End);
    QCOMPARE(bar->value(), bar->maximum());
    QTest::keyClick(text, Qt::Key_Home);
    QCOMPARE(bar->value(), 0);

    // The bar moves the text.
    bar->setValue(bar->maximum() / 2);
    QCOMPARE(own->value(), bar->maximum() / 2);

    // Text selected with the mouse is copied with Ctrl+C.
    QTextCursor selection(text->document());
    selection.movePosition(QTextCursor::NextWord, QTextCursor::KeepAnchor);
    text->setTextCursor(selection);
    QGuiApplication::clipboard()->clear();
    QTest::keyClick(text, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QGuiApplication::clipboard()->text(), selection.selectedText());
    // And Ctrl+A selects the whole licence.
    QTest::keyClick(text, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(text->textCursor().selectedText().size(), text->document()->characterCount() - 1);

    QTest::keyClick(text, Qt::Key_Escape);
    QTRY_VERIFY(window.aboutBox() == nullptr);
}

void TestMainWindow::the_about_box_has_its_own_colours_and_11_points()
{
    // **11 points for every word, the name 1.4 times that and bold, and the
    // colours of the theme in use, mandatory** (16.5).
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));
    QCOMPARE(box->font().pointSizeF(), 11.0);
    QCOMPARE(box->copyrightLine()->font().pointSizeF(), 11.0);
    QCOMPARE(box->licenceField()->font().pointSizeF(), 11.0);
    QCOMPARE(box->nameLine()->font().pointSizeF(), 11.0 * 1.4);
    QVERIFY(box->nameLine()->font().bold());

    const AboutColours colours = AboutColours::ofTheThemeInUse();
    const QImage drawn = box->grab().toImage();
    const QRect field = QRect(box->licenceBox()->mapTo(box, QPoint(0, 0)), box->licenceBox()->size());
    const QRect bar = QRect(box->licenceScrollBar()->mapTo(box, QPoint(0, 0)), box->licenceScrollBar()->size());
    const auto at = [&drawn](int x, int y) { return QColor(drawn.pixel(x, y)); };
    QCOMPARE(at(4, 4), colours.window);
    QCOMPARE(at(field.left(), field.center().y()), colours.border);
    QCOMPARE(at(field.left() + 5, field.bottom() - 5), colours.fieldBackground);
    QCOMPARE(at(bar.right(), bar.center().y()), colours.border);
    QCOMPARE(box->linkLine()->palette().color(QPalette::Link), colours.link);
    QCOMPARE(box->licenceField()->palette().color(QPalette::Highlight), colours.selectedBackground);
    QCOMPARE(box->licenceField()->palette().color(QPalette::HighlightedText), colours.selectedText);
    QCOMPARE(box->copyrightLine()->palette().color(QPalette::WindowText), colours.text);

    // The buttons: the outline, and the gradient from top to bottom.
    const QRect close = QRect(box->closeButton()->mapTo(box, QPoint(0, 0)), box->closeButton()->size());
    QCOMPARE(at(close.center().x(), close.top()), colours.buttonOutline);
    // One row inside the outline the gradient has gone a step from its end.
    const auto near = [](const QColor &one, const QColor &other) {
        return qAbs(one.red() - other.red()) <= 3 && qAbs(one.green() - other.green()) <= 3
               && qAbs(one.blue() - other.blue()) <= 3;
    };
    QVERIFY(near(at(close.left() + 6, close.top() + 1), colours.buttonTop));
    QVERIFY(near(at(close.left() + 6, close.bottom() - 1), colours.buttonBottom));
    box->close();
}

void TestMainWindow::check_for_update_answers_in_the_about_box_itself()
{
    // **The About box shows the other answers itself** (16.8.9). A copy run
    // from a build folder was not installed with an installer and says so as
    // the box opens, and nothing at all is asked of GitHub (16.8.4.2, OR-11).
    Settings settings;
    settings.setHowOftenToCheck(HowOftenToCheck::Never);
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);

    QVERIFY(QTest::qWaitForWindowExposed(box));

    // **No Check for update at all**: the copy says at once that it cannot
    // update itself, starting where the button would stand, and running to
    // the same right edge as the answer of an installed copy (16.5.3).
    QVERIFY(!box->checkButton()->isVisible());
    QCOMPARE(box->answerLabel()->text(), Updater::notInstalledText());
    QVERIFY(box->answerLabel()->text().contains(QStringLiteral("not installed from a package")));
    const QRect answer(box->answerLabel()->mapTo(box, QPoint(0, 0)), box->answerLabel()->size());
    QCOMPARE(answer.left(), 18);
    QCOMPARE(box->answerLabel()->contentsMargins().left(), 0);
    QCOMPARE(answer.width(), 150 + 16 + 320);
    QVERIFY(box->closeButton()->isVisible());

    // Its two or three lines stand centred on the row of buttons, and take
    // nothing from the licence field or the buttons.
    const QRect close(box->closeButton()->mapTo(box, QPoint(0, 0)), box->closeButton()->size());
    QVERIFY(qAbs(answer.center().y() - close.center().y()) <= 1);
    QCOMPARE(close.height(), 36);
    QCOMPARE(box->licenceBox()->height(), 286);

    // Should the system's package records answer later that it is
    // installed after all, the button comes back, its answer after it.
    window.updater().setInstallKindForTests(InstallKind::Rpm);
    QVERIFY(box->checkButton()->isVisible());
    QVERIFY(box->answerLabel()->text().isEmpty());
    QCOMPARE(box->answerLabel()->contentsMargins().left(), 16);
    box->close();
}

void TestMainWindow::an_installed_copy_shows_check_for_update_and_its_answer_beside_it()
{
    // **An installed copy keeps the button**, with its answer 16 after it
    // (16.5.3); nothing is said before the person asks.
    Settings settings;
    settings.setHowOftenToCheck(HowOftenToCheck::Never);
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.updater().setInstallKindForTests(InstallKind::Deb);
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));
    QVERIFY(box->checkButton()->isVisible());
    QVERIFY(box->checkButton()->isEnabled());
    QVERIFY(box->answerLabel()->text().isEmpty());
    QCOMPARE(box->answerLabel()->contentsMargins().left(), 16);
    QCOMPARE(box->answerLabel()->width(), 16 + 320);
    box->close();
}

void TestMainWindow::an_update_found_by_hand_closes_the_about_box_and_comes_forward()
{
    // **When Check for update finds one, the About box closes and the
    // window comes forward** (16.8.5.2).
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    AboutBox *box = theAboutBoxOf(window);
    QVERIFY(box != nullptr);
    QVERIFY(QTest::qWaitForWindowExposed(box));

    Updater &updater = window.updater();
    updater.setInstallKindForTests(InstallKind::Deb);
    updater.answerForTests(aNewerRelease(), true);
    QCOMPARE(updater.state(), Updater::State::Available);
    QTRY_VERIFY(window.aboutBox() == nullptr);
    UpdateAvailableDialog *offer = window.updateDialog();
    QVERIFY(offer != nullptr);
    QVERIFY(offer->isVisible());
    QCOMPARE(offer->windowTitle(), QStringLiteral("Update available"));

    offer->reject();
    QCOMPARE(updater.state(), Updater::State::Idle);
    QVERIFY(!offer->isVisible());
}

void TestMainWindow::the_right_click_menu_holds_the_small_list_of_chapter_eleven()
{
    Settings settings;
    MainWindow window(settings);

    // The small menu of chapter 11, whole: every one of its entries is
    // built now (6.5 with 6.5.8).
    QMenu *found = window.findChild<QMenu *>(QStringLiteral("the_right_click_menu"));
    QVERIFY(found);

    QStringList entries;
    for (QAction *entry : found->actions()) {
        if (!entry->isSeparator())
            entries << entry->text().section(QLatin1Char('\t'), 0, 0);
    }
    QCOMPARE(entries,
             QStringList({QStringLiteral("Open picture\u2026"),
                          QStringLiteral("Copy picture"),
                          QStringLiteral("Copy path"),
                          QStringLiteral("Show in file manager"),
                          QStringLiteral("Full screen toggle"),
                          QStringLiteral("Slideshow start/pause"),
                          QStringLiteral("Preferences\u2026")}));

    // They are the very same actions the menu bar holds, not copies of them:
    // one action, one key, one place it can be switched off (6.5.7).
    QMenu *edit = menuCalled(window, QStringLiteral("Edit"));
    QCOMPARE(found->actions().at(1), entryCalled(edit, QStringLiteral("Copy picture")));
}

void TestMainWindow::a_right_click_on_the_picture_opens_that_menu()
{
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    QMenu *rightClick = window.findChild<QMenu *>(QStringLiteral("the_right_click_menu"));
    QVERIFY(rightClick);

    // Nothing has greyed it yet, because no menu has been opened.
    QAction *copy = nullptr;
    for (QAction *entry : rightClick->actions()) {
        if (entry->text() == QStringLiteral("Copy picture"))
            copy = entry;
    }
    QVERIFY(copy);
    QVERIFY(copy->isEnabled());

    // A right-click brings the menu up (chapter 11): the window's own
    // `contextMenuEvent` is what answers the click, and nothing else did
    // this before. The screenless platform shows no popup window, so what
    // is looked at is what the opening **does** — the menu asks what can be
    // done, and with no picture open Copy picture is greyed (6.5.8).
    QContextMenuEvent clicked(QContextMenuEvent::Mouse,
                              QPoint(40, 40),
                              window.mapToGlobal(QPoint(40, 40)));
    QCoreApplication::sendEvent(&window, &clicked);
    QVERIFY(clicked.isAccepted());
    QTRY_VERIFY(!copy->isEnabled());

    // And it is put away again, because a test answers every window it opens
    // (OR-11).
    rightClick->close();
    QTRY_VERIFY(copy->isEnabled());
}

void TestMainWindow::a_chosen_theme_does_not_follow_the_desktop()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    QVERIFY(hints);
    const Qt::ColorScheme was = hints->colorScheme();

    Settings settings;
    settings.setTheme(chrono_viewer::Theme::Light);
    chrono_viewer::Appearance appearance(settings);
    MainWindow window(settings);
    window.show();

    const QColor light = chrono_viewer::themeColour(chrono_viewer::ThemeColour::Window, false);
    QCOMPARE(QApplication::palette().color(QPalette::Window), light);

    // The desktop changes its mind, and the person's choice stands (6.7.1):
    // the window follows the desktop **only** while Follow the system is
    // chosen (6.7.3).
    hints->setColorScheme(Qt::ColorScheme::Dark);
    if (hints->colorScheme() != Qt::ColorScheme::Dark) {
        // Said out loud rather than passed quietly: where the machine will
        // not say it has gone dark, nothing here has been checked at all,
        // and a green mark would be a lie.
        hints->setColorScheme(was);
        QSKIP("this platform does not report a dark colour scheme, so a "
              "desktop changing its mind cannot be acted out here");
    }
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::palette().color(QPalette::Window), light);

    hints->setColorScheme(was);
    QCoreApplication::processEvents();
}

void TestMainWindow::the_zoom_entries_show_their_key_without_owning_it()
{
    Settings settings;
    MainWindow window(settings);

    QMenu *view = menuCalled(window, QStringLiteral("View"));
    QVERIFY(view);

    // **Both** of them: the key is shown, and the entry does not own it.
    // Owning it would take the key away from the handler that alone can tell
    // a repeat (7.3.2, decisions/D-007.md).
    const QList<QPair<QString, Qt::Key>> both{{QStringLiteral("Zoom in"), Qt::Key_Plus},
                                              {QStringLiteral("Zoom out"), Qt::Key_Minus}};
    for (const auto &one : both) {
        QAction *entry = entryCalled(view, one.first);
        QVERIFY2(entry, qPrintable(QStringLiteral("there is no entry %1").arg(one.first)));
        QVERIFY2(entry->shortcut().isEmpty(),
                 qPrintable(QStringLiteral("%1 owns a key").arg(one.first)));
        const QString shown = QKeySequence(one.second).toString(QKeySequence::NativeText);
        QVERIFY2(entry->text().endsWith(shown),
                 qPrintable(QStringLiteral("%1 shows \"%2\"").arg(one.first, entry->text())));
    }
}

void TestMainWindow::the_go_menu_holds_the_five_entries_the_brief_lists()
{
    Settings settings;
    MainWindow window(settings);

    // 6.5.3 lists five, and the builder adds none unasked (6.5). Page down
    // and Page up are keys of chapter 11 and have no entry.
    QMenu *go = menuCalled(window, QStringLiteral("Go"));
    QVERIFY(go);
    QStringList entries;
    for (QAction *entry : go->actions()) {
        if (!entry->isSeparator())
            entries << entry->text().section(QLatin1Char('\t'), 0, 0);
    }
    QCOMPARE(entries,
             QStringList({QStringLiteral("Next picture"),
                          QStringLiteral("Previous picture"),
                          QStringLiteral("First picture"),
                          QStringLiteral("Last picture"),
                          QStringLiteral("Go to\u2026")}));
}

void TestMainWindow::no_menu_holds_an_entry_that_does_nothing()
{
    Settings settings;
    MainWindow window(settings);

    // The menus are built from the window's table of actions by name, and a
    // name that is not in the table hands a menu nothing at all. Every entry
    // of every menu, and of the right-click menu, must be a real action with
    // words on it.
    QList<const QMenu *> every;
    for (QAction *top : window.menuBar()->actions()) {
        if (top->menu())
            every << top->menu();
    }
    for (const QMenu *menu : window.findChildren<QMenu *>())
        every << menu;
    QVERIFY(every.size() > 5);

    for (const QMenu *menu : every) {
        const QList<QAction *> entries = menu->actions();
        for (QAction *entry : entries) {
            QVERIFY2(entry != nullptr, "a menu holds nothing where an entry should be");
            if (entry->isSeparator())
                continue;
            QVERIFY2(!entry->text().isEmpty(), "a menu entry has no words on it");
        }
    }
}

void TestMainWindow::a_held_zoom_key_with_no_picture_says_it_once()
{
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    // The first press says what to do about it (6.5.8).
    QKeyEvent pressed(QEvent::KeyPress, Qt::Key_Plus, Qt::NoModifier, QStringLiteral("+"));
    QCoreApplication::sendEvent(&window, &pressed);
    QCOMPARE(messageIn(window),
             QStringLiteral("No picture open (%1 to open one)")
                 .arg(QKeySequence(Qt::CTRL | Qt::Key_O).toString(QKeySequence::NativeText)));

    // The machine's own repeats of the held key say nothing more: the status
    // bar would otherwise be rewritten forty times a second.
    window.say(QString());
    QKeyEvent again(QEvent::KeyPress,
                    Qt::Key_Plus,
                    Qt::NoModifier,
                    QStringLiteral("+"),
                    true);
    QCoreApplication::sendEvent(&window, &again);
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::no_two_actions_fight_over_the_same_key()
{
    Settings settings;
    MainWindow window(settings);

    // Two actions on one key is two actions that both stop working: Qt
    // cannot tell which was meant, so it fires neither. Nothing on the
    // screen would say why.
    QHash<QString, QString> who;

    // Every action of the window, the ones a menu owns included: the two
    // zoom entries belong to the View menu and are not in `actions()`.
    QList<QAction *> all = window.actions();
    for (QAction *action : window.findChildren<QAction *>()) {
        if (!all.contains(action))
            all << action;
    }
    for (QMenu *menu : window.findChildren<QMenu *>()) {
        for (QAction *action : menu->actions()) {
            if (action && !all.contains(action))
                all << action;
        }
    }

    for (QAction *action : all) {
        const QList<QKeySequence> keys = action->shortcuts();
        for (const QKeySequence &key : keys) {
            const QString written = key.toString(QKeySequence::PortableText);
            QVERIFY2(!who.contains(written),
                     qPrintable(QStringLiteral("%1 is on both \"%2\" and \"%3\"")
                                    .arg(written, who.value(written), action->text())));
            who.insert(written, action->text());
        }
    }
    QVERIFY(who.size() > 20);

    // And the keys the window answers itself are on no action at all — not
    // even one a menu owns — or the action would take the press away from
    // the handler that alone can tell a repeat (7.3.2, decisions/D-007.md).
    for (const QKeySequence &key : {QKeySequence(Qt::Key_Plus),
                                    QKeySequence(Qt::Key_Minus),
                                    QKeySequence(Qt::Key_Up),
                                    QKeySequence(Qt::Key_Down),
                                    QKeySequence(Qt::Key_Equal),
                                    QKeySequence(Qt::Key_Underscore)}) {
        QVERIFY2(!who.contains(key.toString(QKeySequence::PortableText)),
                 qPrintable(QStringLiteral("%1 has been given to an action")
                                .arg(key.toString(QKeySequence::NativeText))));
    }
}


void TestMainWindow::what_cannot_be_done_now_is_greyed()
{
    const QString folder = aFolderOfThree();
    QVERIFY(!folder.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QMenu *edit = menuCalled(window, QStringLiteral("Edit"));
    QMenu *go = menuCalled(window, QStringLiteral("Go"));

    // What is greyed is decided as a menu opens, which is the only time a
    // person can see it; outside that every key is live, so that it reaches
    // the action and says why (6.5.8).
    file->aboutToShow();
    edit->aboutToShow();
    go->aboutToShow();

    // With no picture, the four that need one are greyed (6.5.8).
    QVERIFY(!entryCalled(file, QStringLiteral("Show in file manager"))->isEnabled());
    QVERIFY(!entryCalled(edit, QStringLiteral("Copy picture"))->isEnabled());
    QVERIFY(!entryCalled(edit, QStringLiteral("Copy path"))->isEnabled());
    QVERIFY(!entryCalled(go, QStringLiteral("Next picture"))->isEnabled());

    file->aboutToHide();
    edit->aboutToHide();
    go->aboutToHide();

    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);
    file->aboutToShow();
    edit->aboutToShow();
    go->aboutToShow();
    QVERIFY(entryCalled(edit, QStringLiteral("Copy picture"))->isEnabled());
    QVERIFY(entryCalled(edit, QStringLiteral("Copy path"))->isEnabled());
    QVERIFY(entryCalled(file, QStringLiteral("Show in file manager"))->isEnabled());
    QVERIFY(entryCalled(go, QStringLiteral("Go to\u2026"))->isEnabled());

    // At the first picture there is nowhere back and somewhere forward.
    QVERIFY(entryCalled(go, QStringLiteral("Next picture"))->isEnabled());
    QVERIFY(!entryCalled(go, QStringLiteral("Previous picture"))->isEnabled());
    QVERIFY(!entryCalled(go, QStringLiteral("First picture"))->isEnabled());
    QVERIFY(entryCalled(file, QStringLiteral("Show in file manager"))->isEnabled());

    go->aboutToHide();
    window.goLast();
    QTRY_VERIFY(window.folder().isAtLast());
    go->aboutToShow();
    QVERIFY(!entryCalled(go, QStringLiteral("Next picture"))->isEnabled());
    QVERIFY(entryCalled(go, QStringLiteral("Previous picture"))->isEnabled());

    // The other half of 6.5.8, and the half that is easy to lose: the key
    // still reaches the action and the status bar still says why. A menu
    // that left its entries greyed behind it would take the key away, since
    // Qt does not fire a disabled action's shortcut.
    go->aboutToHide();
    QTest::keyClick(&window, Qt::Key_Right);
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));

    window.goFirst();
    QTRY_VERIFY(window.folder().isAtFirst());
    go->aboutToShow();
    QVERIFY(!entryCalled(go, QStringLiteral("Previous picture"))->isEnabled());
    go->aboutToHide();
    QTest::keyClick(&window, Qt::Key_Left);
    QCOMPARE(messageIn(window), QStringLiteral("First picture of this folder"));
}

void TestMainWindow::nothing_ever_does_nothing_in_silence()
{
    Settings settings;
    MainWindow window(settings);
    window.show();

    // A key reaches a window's own actions only once the window is really
    // there, so the test waits for it rather than pressing into nothing.
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    // With no picture open, every key of the view and every key that moves
    // through the folder says what to do about it, and the entry beside it
    // is greyed (6.5.8).
    const QList<QPair<Qt::Key, Qt::KeyboardModifiers>> keys{
        {Qt::Key_1, Qt::ControlModifier},
        {Qt::Key_2, Qt::ControlModifier},
        {Qt::Key_0, Qt::ControlModifier},
        {Qt::Key_R, Qt::NoModifier},
        {Qt::Key_R, Qt::ShiftModifier},
        {Qt::Key_Left, Qt::ControlModifier},
        {Qt::Key_Right, Qt::ControlModifier},
        {Qt::Key_Up, Qt::ControlModifier},
        {Qt::Key_Down, Qt::ControlModifier},
        {Qt::Key_Plus, Qt::NoModifier},
        {Qt::Key_Minus, Qt::NoModifier},
        {Qt::Key_Up, Qt::NoModifier},
        {Qt::Key_Down, Qt::NoModifier},
        {Qt::Key_Right, Qt::NoModifier},
        {Qt::Key_Left, Qt::NoModifier},
        {Qt::Key_Home, Qt::NoModifier},
        {Qt::Key_End, Qt::NoModifier},
        {Qt::Key_PageDown, Qt::NoModifier},
        {Qt::Key_PageUp, Qt::NoModifier},
        {Qt::Key_G, Qt::ControlModifier},
        {Qt::Key_C, Qt::ControlModifier},
        {Qt::Key_C, Qt::ControlModifier | Qt::ShiftModifier},
        {Qt::Key_E, Qt::ControlModifier | Qt::ShiftModifier},
        {Qt::Key_Equal, Qt::NoModifier},
        {Qt::Key_Underscore, Qt::NoModifier},
    };

    // The key the message names is the real key of the action, never one
    // written into the sentence by hand (6.5.6).
    const QString expected =
        QStringLiteral("No picture open (%1 to open one)")
            .arg(QKeySequence(Qt::CTRL | Qt::Key_O).toString(QKeySequence::NativeText));

    for (const auto &one : keys) {
        window.say(QString());
        QVERIFY(messageIn(window).isEmpty());
        QTest::keyClick(&window, one.first, one.second);
        QVERIFY2(messageIn(window) == expected,
                 qPrintable(QStringLiteral("%1 said \"%2\"")
                                .arg(QKeySequence(one.first | one.second)
                                         .toString(QKeySequence::NativeText),
                                     messageIn(window))));
    }

    // The line in the empty window names the real key too (5.5, 6.5.6).
    QCOMPARE(window.view()->lineWhenEmpty(),
             QStringLiteral("Open a picture (%1) or drop one here")
                 .arg(QKeySequence(Qt::CTRL | Qt::Key_O).toString(QKeySequence::NativeText)));

    // And the entries of the View menu are greyed while that is so.
    QMenu *view = menuCalled(window, QStringLiteral("View"));
    view->aboutToShow();
    for (const QString &which : {QStringLiteral("Zoom in"),
                                 QStringLiteral("Zoom out"),
                                 QStringLiteral("Actual size"),
                                 QStringLiteral("Fit to window"),
                                 QStringLiteral("Reset the view"),
                                 QStringLiteral("Turn right"),
                                 QStringLiteral("Turn left")}) {
        QAction *entry = entryCalled(view, which);
        QVERIFY2(entry, qPrintable(QStringLiteral("there is no entry %1").arg(which)));
        QVERIFY2(!entry->isEnabled(), qPrintable(QStringLiteral("%1 is not greyed").arg(which)));
    }

    // With a picture open they are live again.
    const QString path = writePicture(QStringLiteral("one.png"), 64, 48);
    QVERIFY(!path.isEmpty());
    view->aboutToHide();
    window.openFromStart(requestFromPaths({path}));
    QTRY_COMPARE(window.view()->pictureSize(), QSize(64, 48));
    view->aboutToShow();
    QVERIFY(entryCalled(view, QStringLiteral("Zoom in"))->isEnabled());
    QVERIFY(entryCalled(view, QStringLiteral("Turn right"))->isEnabled());
}

void TestMainWindow::holding_a_key_does_it_again_only_where_that_is_the_point()
{
    Settings settings;
    MainWindow window(settings);

    // Holding Ctrl+I would otherwise hide and show the status bar, and write
    // the settings file, about thirty times a second.
    QMenu *view = menuCalled(window, QStringLiteral("View"));
    QVERIFY(!entryCalled(view, QStringLiteral("Status bar"))->autoRepeat());

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QVERIFY(!entryCalled(file, QStringLiteral("Open picture…"))->autoRepeat());
    QVERIFY(!entryCalled(file, QStringLiteral("Quit"))->autoRepeat());

    QMenu *edit = menuCalled(window, QStringLiteral("Edit"));
    QVERIFY(!entryCalled(edit, QStringLiteral("Copy picture"))->autoRepeat());

    // Going through the folder and panning are where holding a key means
    // "again".
    QMenu *go = menuCalled(window, QStringLiteral("Go"));
    QVERIFY(entryCalled(go, QStringLiteral("Next picture"))->autoRepeat());
    QVERIFY(entryCalled(go, QStringLiteral("Previous picture"))->autoRepeat());

    // **Every** action of the window, not a chosen handful: Qt's own default
    // is to repeat, so an action left out of the rule repeats by accident. A
    // held Ctrl+Shift+E would start the file manager thirty times a second.
    const QList<QKeySequence> theOnesThatRepeat{
        QKeySequence(Qt::Key_Right),
        QKeySequence(Qt::Key_Left),
        QKeySequence(Qt::Key_PageDown),
        QKeySequence(Qt::Key_PageUp),
        QKeySequence(Qt::CTRL | Qt::Key_Left),
        QKeySequence(Qt::CTRL | Qt::Key_Right),
        QKeySequence(Qt::CTRL | Qt::Key_Up),
        QKeySequence(Qt::CTRL | Qt::Key_Down),
    };

    int counted = 0;
    for (QAction *action : window.actions()) {
        if (action->shortcuts().isEmpty())
            continue;
        ++counted;
        bool shouldRepeat = false;
        for (const QKeySequence &key : theOnesThatRepeat) {
            if (action->shortcuts().contains(key)) {
                shouldRepeat = true;
                break;
            }
        }
        QVERIFY2(action->autoRepeat() == shouldRepeat,
                 qPrintable(QStringLiteral("\"%1\" (%2) repeats the wrong way")
                                .arg(action->text(),
                                     action->shortcut().toString(QKeySequence::NativeText))));
    }
    QVERIFY2(counted >= 20, "the window has lost most of its keys");

    // And the two that are deliberately not actions at all.
    for (const QKeySequence &key : theOnesThatRepeat) {
        bool answered = false;
        for (QAction *action : window.actions()) {
            if (action->shortcuts().contains(key)) {
                answered = true;
                break;
            }
        }
        QVERIFY2(answered,
                 qPrintable(QStringLiteral("no action answers %1")
                                .arg(key.toString(QKeySequence::NativeText))));
    }
}

void TestMainWindow::a_key_while_a_picture_is_opening_does_not_say_to_open_one()
{
    const QString folder = aFolderOfThree();
    QVERIFY(!folder.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    // The picture is asked for and is on its way in: nothing is on the
    // screen yet, and the folder has not been listed.
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QVERIFY(window.somethingIsBeingRead());

    // A person who presses a key at that moment has not been told to open a
    // picture, because one is opening (6.5.8 read honestly).
    const QString wrong =
        QStringLiteral("No picture open (%1 to open one)")
            .arg(QKeySequence(Qt::CTRL | Qt::Key_O).toString(QKeySequence::NativeText));

    QTest::keyClick(&window, Qt::Key_Right);
    QVERIFY(messageIn(window) != wrong);
    QCOMPARE(messageIn(window), QStringLiteral("Reading the folder…"));

    window.say(QString());
    QTest::keyClick(&window, Qt::Key_R);
    QVERIFY(messageIn(window) != wrong);
    QCOMPARE(messageIn(window), QStringLiteral("Reading the picture…"));

    // The three entries of 6.5.9 ask about the path rather than the picture,
    // so they are their own case and they make the same answer.
    int checked = 0;
    for (const QKeySequence &key : {QKeySequence(Qt::CTRL | Qt::Key_C),
                                    QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C),
                                    QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_E)}) {
        if (!window.somethingIsBeingRead())
            break;
        ++checked;
        window.say(QString());
        QTest::keyClick(&window, Qt::Key(key[0].key()), key[0].keyboardModifiers());
        // The real words, not merely "not the wrong words": a key that says
        // nothing at all would otherwise pass, and that is the very thing
        // 6.5.8 forbids.
        QVERIFY2(messageIn(window) == QStringLiteral("Reading the picture…"),
                 qPrintable(QStringLiteral("%1 said \"%2\"")
                                .arg(key.toString(QKeySequence::NativeText),
                                     messageIn(window))));
        QVERIFY(messageIn(window) != wrong);
    }

    // The zoom keys are answered in the window's own key handler and not by
    // an action (decisions/D-007.md), so they are their own case and they
    // make the same answer.
    for (const Qt::Key key : {Qt::Key_Plus, Qt::Key_Minus, Qt::Key_Up, Qt::Key_Down}) {
        if (!window.somethingIsBeingRead())
            break; // the picture arrived; the rest of this is checked below
        ++checked;
        window.say(QString());
        QTest::keyClick(&window, key);
        QVERIFY2(messageIn(window) == QStringLiteral("Reading the picture…"),
                 qPrintable(QStringLiteral("%1 said \"%2\"")
                                .arg(QKeySequence(key).toString(QKeySequence::NativeText),
                                     messageIn(window))));
        QVERIFY(messageIn(window) != wrong);
    }

    // Every one of those keys was really pressed while the picture was being
    // read. A loop that quietly broke at once would have checked nothing.
    QCOMPARE(checked, 7);

    // And once it is really there, the keys do their work — and the sentence
    // about it being read is taken back, rather than standing beside the
    // picture the person is already looking at.
    QTRY_COMPARE(window.view()->pictureSize(), QSize(16, 12));
    QVERIFY(messageIn(window).isEmpty());
    QCOMPARE(window.view()->quarterTurns(), 0);
    QTest::keyClick(&window, Qt::Key_R);
    QCOMPARE(window.view()->quarterTurns(), 1);
}

void TestMainWindow::recent_comes_back_after_being_opened_while_it_was_empty()
{
    Settings settings;
    MainWindow window(settings);
    window.show();

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QAction *entry = entryCalled(file, QStringLiteral("Recent"));
    QVERIFY(entry);

    // Nothing opened yet, so the sub-menu is empty and greyed.
    file->aboutToShow();
    QVERIFY(!entry->menu()->isEnabled());
    file->aboutToHide();

    const QString path = writePicture(QStringLiteral("one.png"), 8, 8);
    QVERIFY(!path.isEmpty());
    window.openFromStart(requestFromPaths({path}));
    waitUntilItIsReallyThere(window, path);

    // A greyed sub-menu cannot be opened from the menu bar, so if it were
    // the sub-menu itself that rebuilt the list, it would stay greyed for
    // good. The File menu is what rebuilds it.
    file->aboutToShow();
    QVERIFY(entry->menu()->isEnabled());
    QCOMPARE(entry->menu()->actions().constFirst()->text(), path);
}

void TestMainWindow::recent_lists_the_newest_first_and_stops_at_ten()
{
    Settings settings;
    MainWindow window(settings);
    window.show();

    QStringList written;
    for (int which = 1; which <= 12; ++which) {
        const QString path =
            writePicture(QStringLiteral("p%1.png").arg(which, 2, 10, QLatin1Char('0')), 8, 8);
        QVERIFY(!path.isEmpty());
        written << path;
        window.openFromStart(requestFromPaths({path}));
        waitUntilItIsReallyThere(window, path);
    }

    // The last ten, newest first, by their whole path (6.5.9.2).
    QStringList expected;
    for (int which = written.size() - 1; which >= written.size() - 10; --which)
        expected << written.at(which);

    // The list as a person reads it, waited for rather than guessed at: what
    // puts a picture in it is the picture **arriving**, and nothing else the
    // test can see says when that is (OR-11).
    QTRY_COMPARE(theRecentListOf(window), expected);
    QCOMPARE(theRecentListOf(window).size(), 10);

    // **Nothing has been written yet.** Writing on every picture is what the
    // list is kept in memory to avoid (1.4.2, OR-5).
    QVERIFY(settings.recentPictures().isEmpty());

    // A picture opened again moves to the front rather than being listed
    // twice (6.5.9.2).
    QStringList expectedAgain = expected;
    expectedAgain.removeAll(written.constFirst());
    expectedAgain.prepend(written.constFirst());
    while (expectedAgain.size() > 10)
        expectedAgain.removeLast();

    window.openThisPicture(written.constFirst());
    QTRY_COMPARE(theRecentListOf(window), expectedAgain);
    QCOMPARE(theRecentListOf(window).count(written.constFirst()), 1);
    expected = expectedAgain;

    // The list is written when the window closes, and not on every picture:
    // writing it on every step would put a settings file on the thread that
    // draws the window (1.4.2, OR-5).
    window.close();
    QCOMPARE(settings.recentPictures(), expected);
}

void TestMainWindow::a_recent_picture_that_is_gone_is_said_and_taken_off_the_list()
{
    const QString here = writePicture(QStringLiteral("here.png"), 8, 8);
    const QString gone = writePicture(QStringLiteral("gone.png"), 8, 8);
    QVERIFY(!here.isEmpty());
    QVERIFY(!gone.isEmpty());

    Settings settings;
    settings.setRecentPictures({gone, here});

    MainWindow window(settings);
    window.show();
    QVERIFY(QFile::remove(gone));

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QMenu *recent = entryCalled(file, QStringLiteral("Recent"))->menu();
    file->aboutToShow();

    // It is still listed (6.5.9.2).
    QAction *entry = recent->actions().constFirst();
    QCOMPARE(entry->text(), gone);

    // Choosing it opens it; the reader is what finds out that it is gone,
    // away from the window's thread, and then it is said and taken off the
    // list (6.5.9.2).
    entry->trigger();
    QTRY_COMPARE(messageIn(window),
                 QStringLiteral("Cannot find that file: %1").arg(gone));

    file->aboutToHide();
    file->aboutToShow();
    QStringList left;
    for (QAction *one : recent->actions()) {
        if (!one->isSeparator() && one->text() != QStringLiteral("Clear"))
            left << one->text();
    }
    QCOMPARE(left, QStringList({here}));

    window.close();
    QCOMPARE(settings.recentPictures(), QStringList({here}));
}

void TestMainWindow::a_name_holding_an_ampersand_is_shown_as_it_is_written()
{
    // A file name is somebody else's writing (14.10), and Qt reads a single
    // & in an entry's text as the marker before a keyboard letter.
    const QString path = writePicture(QStringLiteral("Tom & Jerry.png"), 8, 8);
    QVERIFY(!path.isEmpty());

    Settings settings;
    settings.setRecentPictures({path});

    MainWindow window(settings);
    window.show();

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QMenu *recent = entryCalled(file, QStringLiteral("Recent"))->menu();
    file->aboutToShow();

    // The whole path as it is written (6.5.9.2): what Qt draws is the text
    // with the doubled marker taken out again.
    QAction *entry = recent->actions().constFirst();
    QString expected = path;
    expected.replace(QLatin1Char('&'), QLatin1String("&&"));
    QCOMPARE(entry->text(), expected);

    // What Qt draws is that text with the doubled marker taken out again,
    // which is the path as it is written.
    QCOMPARE(QString(entry->text()).replace(QLatin1String("&&"), QLatin1String("&")), path);

    // And it still opens the right file.
    entry->trigger();
    waitUntilItIsReallyThere(window, path);
}

void TestMainWindow::clear_empties_the_recent_list_at_once()
{
    const QString path = writePicture(QStringLiteral("one.png"), 8, 8);
    QVERIFY(!path.isEmpty());

    Settings settings;
    settings.setRecentPictures({path});

    MainWindow window(settings);
    window.show();

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QMenu *recent = entryCalled(file, QStringLiteral("Recent"))->menu();
    file->aboutToShow();
    QAction *clear = recent->actions().constLast();
    QCOMPARE(clear->text(), QStringLiteral("Clear"));

    // At once, with no question (6.5.9.2).
    clear->trigger();
    QVERIFY(settings.recentPictures().isEmpty());
}

void TestMainWindow::turned_off_nothing_is_added_to_recent_and_the_menu_is_greyed()
{
    const QString path = writePicture(QStringLiteral("one.png"), 8, 8);
    QVERIFY(!path.isEmpty());

    Settings settings;
    settings.setKeepTheRecentPictures(false);
    settings.setRecentPictures({QStringLiteral("/somewhere/from-before.png")});

    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({path}));
    waitUntilItIsReallyThere(window, path);

    // Nothing is added any more, and File > Recent is empty and greyed
    // (13.3).
    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QAction *entry = entryCalled(file, QStringLiteral("Recent"));
    file->aboutToShow();
    QVERIFY(entry->menu()->actions().isEmpty());
    QVERIFY(!entry->menu()->isEnabled());

    // And what was there before is left alone when the window closes: the
    // setting says nothing is to be kept, not that what is kept is to be
    // thrown away (13.3).
    window.close();
    QCOMPARE(settings.recentPictures(), QStringList({QStringLiteral("/somewhere/from-before.png")}));
}

void TestMainWindow::clear_then_more_pictures_leaves_only_the_new_ones()
{
    const QString first = writePicture(QStringLiteral("one.png"), 8, 8);
    const QString second = writePicture(QStringLiteral("two.png"), 8, 8);
    QVERIFY(!first.isEmpty());
    QVERIFY(!second.isEmpty());

    Settings settings;
    settings.setRecentPictures({QStringLiteral("/gone/old.png")});

    {
        MainWindow window(settings);
        window.show();

        QMenu *file = menuCalled(window, QStringLiteral("File"));
        QMenu *recent = entryCalled(file, QStringLiteral("Recent"))->menu();
        file->aboutToShow();
        recent->actions().constLast()->trigger(); // Clear
        file->aboutToHide();

        window.openFromStart(requestFromPaths({first}));
        waitUntilItIsReallyThere(window, first);
        window.openThisPicture(second);
        waitUntilItIsReallyThere(window, second);

        // Opening the one already first changes nothing at all.
        window.openThisPicture(second);
        waitUntilItIsReallyThere(window, second);

        file->aboutToShow();
        QStringList shown;
        for (QAction *one : recent->actions()) {
            if (!one->isSeparator() && one->text() != QStringLiteral("Clear"))
                shown << one->text();
        }
        QCOMPARE(shown, QStringList({second, first}));

        file->aboutToHide();
        window.close();
    }

    // What the window wrote when it closed, and nothing of what Clear took
    // away.
    QCOMPARE(settings.recentPictures(), QStringList({second, first}));
}

void TestMainWindow::copy_path_puts_the_whole_path_on_the_clipboard()
{
    const QString path = writePicture(QStringLiteral("one.png"), 8, 8);
    QVERIFY(!path.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({path}));
    waitUntilItIsReallyThere(window, path);

    QClipboard *clipboard = QGuiApplication::clipboard();
    QVERIFY(clipboard);
    clipboard->clear();

    entryCalled(menuCalled(window, QStringLiteral("Edit")), QStringLiteral("Copy path"))
        ->trigger();

    // The whole path, written as this machine writes a path (6.5.9.4).
    QCOMPARE(clipboard->text(), QDir::toNativeSeparators(path));

    // Nothing is left behind, the clipboard included (OR-11).
    clipboard->clear();
}

void TestMainWindow::copy_picture_carries_the_turn_and_the_pictures_own_size()
{
    // A picture that is not square, so that a quarter turn shows, with one
    // corner marked so that the direction of the turn shows too.
    const QString path = m_where + QStringLiteral("/wide.png");
    {
        QImage picture(40, 20, QImage::Format_RGB32);
        picture.fill(Qt::green);
        picture.setPixelColor(0, 0, Qt::red); // the top left corner
        QVERIFY(picture.save(path, "PNG"));
    }

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({path}));
    QTRY_COMPARE(window.view()->pictureSize(), QSize(40, 20));

    QClipboard *clipboard = QGuiApplication::clipboard();
    QVERIFY(clipboard);
    clipboard->clear();

    QAction *copy =
        entryCalled(menuCalled(window, QStringLiteral("Edit")), QStringLiteral("Copy picture"));
    copy->trigger();

    // At its own size, **not as it is zoomed** (6.5.9.3), and the marked
    // corner where it was. The zoom is deliberately changed first, or a
    // picture copied at the zoom could not be told from one copied at its
    // own size.
    window.actualSize();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTest::keyClick(&window, Qt::Key_Plus);
    QTRY_VERIFY(window.view()->zoomAsAPercentage() > 100);
    clipboard->clear();
    copy->trigger();
    QCOMPARE(clipboard->image().size(), QSize(40, 20));
    QCOMPARE(clipboard->image().pixelColor(0, 0), QColor(Qt::red));

    // Turned as the person turned it (7.10): a quarter to the right carries
    // the top left corner to the top right. What they see upright is what
    // they paste (6.5.9.3).
    window.turnRight();
    clipboard->clear();
    copy->trigger();
    const QImage pasted = clipboard->image();
    QCOMPARE(pasted.size(), QSize(20, 40));
    QCOMPARE(pasted.pixelColor(pasted.width() - 1, 0), QColor(Qt::red));
    QCOMPARE(pasted.pixelColor(0, 0), QColor(Qt::green));

    // And a quarter to the left from there is back where it started.
    window.turnLeft();
    clipboard->clear();
    copy->trigger();
    QCOMPARE(clipboard->image().pixelColor(0, 0), QColor(Qt::red));

    // Nothing is left behind, the clipboard included (OR-11).
    clipboard->clear();
}

void TestMainWindow::sorting_the_other_way_changes_where_next_goes()
{
    const QString folder = aFolderOfThree();
    QVERIFY(!folder.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openFromStart(requestFromPaths({folder + QStringLiteral("/a.png")}));
    QTRY_COMPARE(window.folder().count(), 3);

    QMenu *sort = entryCalled(menuCalled(window, QStringLiteral("View")),
                              QStringLiteral("Sort by"))
                      ->menu();
    QVERIFY(sort);
    QAction *descending = entryCalled(sort, QStringLiteral("Descending"));
    QVERIFY(descending);
    descending->trigger();

    // It is the one order the whole program uses, so next walks the other
    // way now (8.2, 8.2.0).
    QCOMPARE(settings.folderSortDirection(), SortDirection::Descending);
    QTRY_VERIFY(window.folder().isAtLast());
    QVERIFY(descending->isChecked());

    QAction *ascending = entryCalled(sort, QStringLiteral("Ascending"));
    QVERIFY(ascending);
    ascending->trigger();
    QCOMPARE(settings.folderSortDirection(), SortDirection::Ascending);
    QVERIFY(ascending->isChecked());
    QVERIFY(!descending->isChecked());
    QTRY_VERIFY(window.folder().isAtFirst());

    // Each of the four orders is the one it says it is, and the mark shows
    // which (8.2). An entry wired to the wrong order would otherwise pass.
    const QList<QPair<QString, FolderSort>> four{
        {QStringLiteral("Name"), FolderSort::Name},
        {QStringLiteral("Date modified"), FolderSort::DateModified},
        {QStringLiteral("Type"), FolderSort::Type},
        {QStringLiteral("Size"), FolderSort::Size}};
    for (const auto &one : four) {
        QAction *entry = entryCalled(sort, one.first);
        QVERIFY2(entry, qPrintable(QStringLiteral("there is no entry %1").arg(one.first)));
        entry->trigger();
        QVERIFY2(settings.folderSort() == one.second,
                 qPrintable(QStringLiteral("%1 set the wrong order").arg(one.first)));
        QCOMPARE(window.folder().sort(), one.second);
        QVERIFY2(entry->isChecked(),
                 qPrintable(QStringLiteral("%1 is not marked").arg(one.first)));
    }

    // And a window that opens afterwards comes up marked the same way.
    MainWindow again(settings);
    QMenu *sortAgain = entryCalled(menuCalled(again, QStringLiteral("View")),
                                   QStringLiteral("Sort by"))
                           ->menu();
    QVERIFY(entryCalled(sortAgain, QStringLiteral("Size"))->isChecked());
    QVERIFY(entryCalled(sortAgain, QStringLiteral("Ascending"))->isChecked());
}

void TestMainWindow::a_path_with_a_dot_in_it_opens_in_its_right_place_in_the_folder()
{
    // Every path is made whole and absolute at the door (D-009), so a path
    // written with a `.` in it is the same string the folder listing holds —
    // and the picture is therefore a member of its folder, with a number of
    // its own, rather than a picture the folder does not list (8.7.1).
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();

    window.openThisPicture(folder + QStringLiteral("/./b.png"));

    QTRY_COMPARE(whatIsShown(window),
                 QStringLiteral("b.png \u2014 2 of 3"));
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::a_picture_that_cannot_be_read_says_the_systems_own_reason()
{
#ifdef Q_OS_WIN
    QSKIP("What may be read is another matter on this system");
#else
    // The program's own sentence, always the same, and the system's words
    // after it as a sentence of their own (14.4).
    const QString path = writePicture(QStringLiteral("locked.png"), 32, 32);
    QVERIFY(!path.isEmpty());
    QVERIFY(QFile::setPermissions(path, QFile::Permissions()));

    QFile shouldNotOpen(path);
    if (shouldNotOpen.open(QIODevice::ReadOnly)) {
        shouldNotOpen.close();
        QVERIFY(QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner));
        QSKIP("This account may read a file whatever its permissions say");
    }

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(path);

    const QString ownSentence = QStringLiteral("The picture could not be read: locked.png.");
    QTRY_VERIFY(messageIn(window).startsWith(ownSentence));

    // And **the system's own words** follow it, which the test already
    // holds: they are what the failed open above gave it.
    const QString whyTheSystemSays = shouldNotOpen.errorString();
    QVERIFY(!whyTheSystemSays.isEmpty());
    QVERIFY(messageIn(window).contains(whyTheSystemSays));

    QVERIFY(QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner));
#endif
}

void TestMainWindow::nothing_on_the_screen_changes_when_the_picture_is_deleted()
{
    // **Nothing on the screen changes because of a listing that no longer
    // holds the picture being shown** (8.7.0): the picture stays, the title
    // keeps its number, the status bar keeps its count, and not a word is
    // said about it. The person finds out by moving, and the move lands them
    // on a picture that is really there.
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/b.png"));
    const QString shownThen = QStringLiteral("b.png \u2014 2 of 3");
    QTRY_COMPARE(whatIsShown(window), shownThen);

    const QString pathThen = fieldCalled(window, QStringLiteral("the_path"));
    const QString pixelsThen = fieldCalled(window, QStringLiteral("the_size_in_pixels"));
    QVERIFY(pathThen.endsWith(QStringLiteral("b.png")));

    QVERIFY(QFile::remove(folder + QStringLiteral("/b.png")));

    // The folder is watched, so a listing without it arrives of its own
    // accord (8.7). Waiting for the count to change is waiting for that
    // listing, which is what makes this test unambiguous (OR-11).
    QTRY_COMPARE(window.folder().count(), 2);

    QCOMPARE(whatIsShown(window), shownThen);
    QVERIFY(messageIn(window).isEmpty());

    window.goNext();
    QTRY_COMPARE(whatIsShown(window),
                 QStringLiteral("c.png \u2014 2 of 2"));
}

void TestMainWindow::a_hidden_picture_is_shown_with_no_count_in_the_title()
{
    // A hidden file is shown like any other picture and is no member of the
    // folder (8.7.1), so there is no number to show and the name alone is
    // the honest title (6.2).
    const QString folder = aFolderOfThree();
    QImage made(16, 12, QImage::Format_RGB32);
    made.fill(Qt::magenta);
    const QString hidden = folder + QStringLiteral("/.hidden.png");
    QVERIFY(made.save(hidden, "PNG"));

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(hidden);

    QTRY_COMPARE(whatIsShown(window),
                 QStringLiteral(".hidden.png"));
    QTRY_COMPARE(window.folder().count(), 3);
    QCOMPARE(whatIsShown(window),
             QStringLiteral(".hidden.png"));
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::the_settings_question_while_closing_offers_three_answers()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // A write that fails while the person is closing the program offers
    // three: Retry; Ignore, which closes it and loses the settings; and
    // Cancel, which means the close never happened (14.7.2).
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(false);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    AnswersTheQuestion answering(CMessageBox::Ignore);
    window.close();

    QCOMPARE(answering.howManyTimes(), 1);
    QVERIFY(answering.theButtonsItOffered() & CMessageBox::Retry);
    QVERIFY(answering.theButtonsItOffered() & CMessageBox::Ignore);
    QVERIFY(answering.theButtonsItOffered() & CMessageBox::Cancel);

    // **And the words the person reads**: the program's own sentence, always
    // the same, and the system's own words under it as a second string, so
    // the sentence is translated once however many reasons there turn out to
    // be (14.4, 14.7.1).
    QCOMPARE(answering.theSentence(), QStringLiteral("The settings could not be written."));
    QVERIFY(!answering.theReasonUnderIt().isEmpty());

    unlockTheSettingsFolder();
#endif
}

void TestMainWindow::cancel_means_the_close_never_happened()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(false);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    AnswersTheQuestion answering(CMessageBox::Cancel);

    // The settings are written while the window is still there, so there is
    // somewhere to put the question, and Cancel leaves the person exactly
    // where they were (14.7.2).
    QVERIFY(!window.close());
    QCOMPARE(answering.howManyTimes(), 1);
    QVERIFY(window.isVisible());

    unlockTheSettingsFolder();
#endif
}

void TestMainWindow::ignore_closes_the_window_and_loses_the_settings()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(true);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    // Set after the locking, because every setter writes at once: this is
    // the value the person is about to lose.
    const QString file = m_settingsFile;
    settings.setShowTheStatusBar(false);

    AnswersTheQuestion answering(CMessageBox::Ignore);

    QVERIFY(window.close());
    QCOMPARE(answering.howManyTimes(), 1);
    QCOMPARE(answering.whichItPressed(), CMessageBox::Ignore);
    QVERIFY(!window.isVisible());

    // **Ignore goes on as though the writing had worked**, so the window is
    // gone and the setting is lost: the file still says what it said before
    // (14.7.1).
    const QByteArray held = whatIsReallyInTheFile(file);
    QVERIFY(held.contains("show_the_status_bar=true"));
    QVERIFY(!held.contains("show_the_status_bar=false"));

    unlockTheSettingsFolder();
#endif
}

void TestMainWindow::retry_writes_again_and_the_window_closes()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // Retry writes again (14.7.1). Here the folder is given back before the
    // button is pressed, which is the full disk being emptied while the
    // question stands — and the second write works.
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(true);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    // The value the person would lose, set after the locking so that it is
    // really waiting to be written.
    const QString file = m_settingsFile;
    settings.setShowTheStatusBar(false);

    AnswersTheQuestion answering(CMessageBox::Retry, [this] { unlockTheSettingsFolder(); });

    QVERIFY(window.close());
    QCOMPARE(answering.howManyTimes(), 1);
    QCOMPARE(answering.whichItPressed(), CMessageBox::Retry);
    QVERIFY(!window.isVisible());

    // **Retry really wrote**, which is the whole point of it: the value is
    // in the file afterwards, and this is what tells Retry from Ignore.
    QVERIFY(whatIsReallyInTheFile(file).contains("show_the_status_bar=false"));
#endif
}

void TestMainWindow::the_question_outside_closing_offers_no_cancel()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // Cancel means "the close never happened", so it is offered only while
    // closing (14.7.1). Hiding the status bar writes the settings there and
    // then, and a failure there offers two answers, not three.
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(true);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    AnswersTheQuestion answering(CMessageBox::Ignore);
    window.showOrHideTheStatusBar();

    QCOMPARE(answering.howManyTimes(), 1);
    QVERIFY(answering.theButtonsItOffered() & CMessageBox::Retry);
    QVERIFY(answering.theButtonsItOffered() & CMessageBox::Ignore);
    QVERIFY(!(answering.theButtonsItOffered() & CMessageBox::Cancel));

    unlockTheSettingsFolder();
#endif
}

void TestMainWindow::escape_is_a_second_key_on_quit()
{
    // The owner asked for Escape to quit on 16 November 2026, as his own
    // choice, standing in for the Keyboard shortcuts page that is not built
    // (`TODO.md` 12.1). **It is no longer one of the Quit action's keys**,
    // because in full screen it leaves full screen instead (10.1.1), and
    // one key may never belong to two actions (11.1.2): the window answers
    // it itself and decides which of the two the moment asks for.
    Settings settings;
    MainWindow window(settings);
    window.show();

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QVERIFY(file);
    QAction *quit = entryCalled(file, QStringLiteral("Quit"));
    QVERIFY(quit);

    QCOMPARE(quit->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_Q));
    QCOMPARE(quit->shortcuts().size(), 1);

    // And no action anywhere claims Escape, which is what would make it
    // answer twice.
    for (const QAction *action : window.actions()) {
        for (const QKeySequence &key : action->shortcuts())
            QVERIFY(key != QKeySequence(Qt::Key_Escape));
    }
}

void TestMainWindow::the_title_carries_the_version_with_a_picture_and_without_one()
{
    // **The title bar reads the program and its version and nothing else**
    // (6.2), so that a person can see at a glance which one they are
    // running (6.2.1) — with nothing open, while the folder has not been
    // read, and with a picture of a folder that has.
    const QString folder = aFolderOfThree();

    Settings settings;
    MainWindow window(settings);
    window.show();

    QCOMPARE(window.windowTitle(), theProgramAndItsVersion());
    QVERIFY(window.windowTitle().endsWith(QLatin1String(CHRONO_VIEWER_VERSION)));

    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QCOMPARE(window.windowTitle(), theProgramAndItsVersion());

    // The picture arrives, the folder is listed, and the title has still
    // not moved: the name and the number are the status bar's (6.3).
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("a.png \u2014 1 of 3"));
    QCOMPARE(window.windowTitle(), theProgramAndItsVersion());

    // A picture the folder does not list changes nothing about it either.
    window.openThisPicture(folder + QStringLiteral("/b.png"));
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b.png \u2014 2 of 3"));
    QCOMPARE(window.windowTitle(), theProgramAndItsVersion());
}

void TestMainWindow::retry_that_fails_again_asks_again()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // The person presses Retry while the disk is still full. The question
    // comes again rather than the program giving up or pretending: Retry
    // writes again, and again (14.7.1).
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(true);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    const QString file = m_settingsFile;
    settings.setShowTheStatusBar(false);

    // Retry once, with nothing put right in between, and then Ignore.
    AnswersTheQuestion answering(CMessageBox::Retry);

    QVERIFY(window.close());
    QCOMPARE(answering.howManyTimes(), 2);
    QCOMPARE(answering.whichItPressed(), CMessageBox::Retry);
    QVERIFY(!window.isVisible());

    // Nothing was written, because nothing could be.
    const QByteArray held = whatIsReallyInTheFile(file);
    QVERIFY(held.contains("show_the_status_bar=true"));

    unlockTheSettingsFolder();
#endif
}

void TestMainWindow::a_damaged_settings_file_asks_nothing_at_all()
{
    // A damaged settings file is used as far as it can be read and never
    // stops the program (13.8). **It must not turn every close into a
    // question either**: measured with Qt 6.10.2, a settings object that
    // has read a damaged file says its write failed although the file
    // really was written over, and the person would be asked at every
    // close for ever.
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    {
        QFile damaged(m_settingsFile);
        QVERIFY(damaged.open(QIODevice::WriteOnly));
        damaged.write("\x01 this is not a settings file [[[ \n= = =\n");
        damaged.close();
    }

    Settings settings;
    MainWindow window(settings);
    window.show();

    AnswersTheQuestion answering(CMessageBox::Ignore);
    QVERIFY(window.close());

    QCOMPARE(answering.howManyTimes(), 0);
    QVERIFY(!window.isVisible());
    QVERIFY(!whatIsReallyInTheFile(m_settingsFile).contains("this is not a settings file"));
}

void TestMainWindow::escape_closes_the_window()
{
    // Escape quits, which for this window means closing it (the owner's own
    // choice of 16 November 2026). **Two things make that true**, and this
    // is the second of them: `escape_is_a_second_key_on_quit` holds that
    // Escape is one of the Quit action's keys, and this holds that the Quit
    // action really closes the window.
    //
    // The key itself is not pressed here, and that is deliberate: a key
    // belonging to a window answers only while the window is active, and the
    // screenless platform these tests run on makes no window active. A test
    // that pressed the key would pass or fail on the platform rather than on
    // the program.
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(window.isVisible());

    QMenu *file = menuCalled(window, QStringLiteral("File"));
    QVERIFY(file);
    QAction *quit = entryCalled(file, QStringLiteral("Quit"));
    QVERIFY(quit);

    quit->trigger();

    QVERIFY(!window.isVisible());
}

void TestMainWindow::after_ignore_the_next_change_is_written_once_it_can_be()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // Somebody presses Ignore on a full disk, makes room, and goes on using
    // the program. **The next thing they change has to be written**: a
    // settings object that stayed sour after the failure would be a trap
    // nobody could see (14.7.1).
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(true);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    const QString file = m_settingsFile;
    settings.setShowTheStatusBar(false);

    AnswersTheQuestion answering(CMessageBox::Ignore);
    window.showOrHideTheStatusBar();
    QCOMPARE(answering.howManyTimes(), 1);

    // The disk has room again.
    unlockTheSettingsFolder();

    window.sortBy(FolderSort::DateModified);

    QVERIFY(whatIsReallyInTheFile(file).contains("sorted_on=date"));
#endif
}

void TestMainWindow::the_status_bar_holds_the_path_the_count_and_the_details()
{
    // **Which picture of how many stands in the middle of the status bar**
    // (6.3), where the title bar used to say it. It is empty while the
    // folder has not been read, and empty for a picture the folder does not
    // list (8.7.1).
    const QString folder = aFolderOfThree();
    QVERIFY(!folder.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();

    // With nothing open there is no number, as there is no path (6.3).
    QVERIFY(fieldCalled(window, QStringLiteral("which_picture")).isEmpty());

    window.openThisPicture(folder + QStringLiteral("/b.png"));
    QTRY_COMPARE(fieldCalled(window, QStringLiteral("which_picture")),
                 QStringLiteral("2 of 3"));
    QCOMPARE(fieldCalled(window, QStringLiteral("the_path")),
             folder + QStringLiteral("/b.png"));

    // A hidden picture is shown like any other and is no member of the
    // folder, so there is no number for it (8.7.1).
    const QString hidden = m_where + QStringLiteral("/.hidden.png");
    {
        QImage picture(8, 8, QImage::Format_RGB32);
        picture.fill(Qt::blue);
        QVERIFY(picture.save(hidden, "PNG"));
    }
    window.openThisPicture(hidden);
    QTRY_COMPARE(fieldCalled(window, QStringLiteral("the_path")), hidden);
    QTRY_VERIFY(fieldCalled(window, QStringLiteral("which_picture")).isEmpty());
}

void TestMainWindow::a_message_takes_the_details_place_and_gives_it_back()
{
    // A message stands where the picture's details stand, for its eight
    // seconds, and then the details come back (6.3, 14.1.1).
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_VERIFY(!fieldCalled(window, QStringLiteral("the_zoom")).isEmpty());

    QWidget *details = window.statusBar()->findChild<QWidget *>(QStringLiteral("the_details"));
    QWidget *said = window.statusBar()->findChild<QWidget *>(QStringLiteral("what_is_said"));
    QVERIFY(details);
    QVERIFY(said);
    QVERIFY(details->isVisible());
    QVERIFY(!said->isVisible());

    window.say(QStringLiteral("Last picture of this folder"));
    QVERIFY(said->isVisible());
    QVERIFY(!details->isVisible());
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));

    // The eight seconds themselves are not waited out — a test that slept
    // for them would be eight seconds of nothing (OR-11). What is held here
    // is that the wait really is the brief's eight seconds, once, and that
    // when it is over the details are back and nothing is still being said.
    QTimer *afterwards =
        window.findChild<QTimer *>(QStringLiteral("what_is_said_timer"));
    QVERIFY(afterwards);
    QVERIFY(afterwards->isSingleShot());
    QCOMPARE(afterwards->interval(), kHowLongAMessageStands);
    QVERIFY(afterwards->isActive());

    QMetaObject::invokeMethod(afterwards, "timeout");
    QVERIFY(details->isVisible());
    QVERIFY(!said->isVisible());
    QVERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::f_eleven_enters_and_leaves_full_screen()
{
    // F11 enters and leaves full screen (10.1), and the entry says which it
    // is (6.4).
    Settings settings;
    MainWindow window(settings);
    window.show();

    QMenu *view = menuCalled(window, QStringLiteral("View"));
    QVERIFY(view);
    QAction *entry = entryCalled(view, QStringLiteral("Full screen toggle"));
    QVERIFY(entry);
    QCOMPARE(entry->shortcut(), QKeySequence(Qt::Key_F11));
    QVERIFY(!entry->isChecked());
    QVERIFY(!window.inFullScreen());

    entry->trigger();
    QVERIFY(window.inFullScreen());
    QVERIFY(entry->isChecked());

    // The picture stands on black there (10.2).
    QVERIFY(window.view()->fullScreenNow());

    entry->trigger();
    QVERIFY(!window.inFullScreen());
    QVERIFY(!entry->isChecked());
    QVERIFY(!window.view()->fullScreenNow());
}

void TestMainWindow::full_screen_hides_the_menu_bar_and_the_status_bar()
{
    // The menu bar and the status bar are hidden (10.3), and every key
    // still works, because the actions own the keys and not the menu bar
    // (6.5.7).
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(window.menuBar()->isVisible());
    QVERIFY(window.statusBar()->isVisible());

    window.toggleFullScreen();
    QVERIFY(!window.menuBar()->isVisible());
    QVERIFY(!window.statusBar()->isVisible());

    // The actions are still there to be reached, keys and all.
    QMenu *go = menuCalled(window, QStringLiteral("Go"));
    QVERIFY(go);
    QAction *next = entryCalled(go, QStringLiteral("Next picture"));
    QVERIFY(next);
    QVERIFY(next->shortcuts().contains(QKeySequence(Qt::Key_Right)));

    window.leaveFullScreen();
    QVERIFY(window.menuBar()->isVisible());
    QVERIFY(window.statusBar()->isVisible());
}

void TestMainWindow::leaving_full_screen_puts_the_window_back_where_it_was()
{
    // Leaving full screen puts the window back exactly where and how it was
    // (10.5).
    Settings settings;
    MainWindow window(settings);
    window.show();

    const QRect where(60, 50, 520, 420);
    window.setGeometry(where);
    QTRY_COMPARE(window.geometry(), where);

    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());

    window.leaveFullScreen();
    QVERIFY(!window.inFullScreen());
    QVERIFY(!window.isMaximized());
    QTRY_COMPARE(window.geometry(), where);
}

void TestMainWindow::a_window_left_maximised_comes_back_maximised_after_full_screen()
{
    // A maximised window that goes full screen comes back maximised (10.5).
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.showMaximized();
    QTRY_VERIFY(window.isMaximized());

    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());

    window.leaveFullScreen();
    QVERIFY(!window.inFullScreen());
    QTRY_VERIFY(window.isMaximized());
}

void TestMainWindow::full_screen_is_never_remembered()
{
    // **A program closed while in full screen comes back as an ordinary
    // window**, in the state it had before full screen (10.5.1).
    const QRect where(70, 60, 540, 440);

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.setGeometry(where);
    QTRY_COMPARE(window.geometry(), where);

    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());

    window.close();

    const Settings afterwards;
    const WindowState written = afterwards.windowState();
    QVERIFY(written.remembered);
    QCOMPARE(written.maximised, false);
    QCOMPARE(written.normalGeometry, where);

    // And a window built from it is an ordinary window again.
    Settings again;
    MainWindow back(again);
    back.show();
    QVERIFY(!back.inFullScreen());
    QCOMPARE(back.geometry(), where);

    // **And the other half of it**: a window that was maximised before it
    // went full screen is written down as maximised, not as the ordinary
    // window full screen makes it look like (10.5.1 with 6.6).
    Settings third;
    MainWindow maximised(third);
    maximised.show();
    maximised.showMaximized();
    QTRY_VERIFY(maximised.isMaximized());
    maximised.toggleFullScreen();
    QVERIFY(maximised.inFullScreen());
    QVERIFY(!maximised.isMaximized());
    maximised.close();

    const Settings afterThat;
    QVERIFY(afterThat.windowState().maximised);
}

void TestMainWindow::escape_leaves_full_screen_and_quits_outside_it()
{
    // **Escape does one thing at a time** (10.1.1): in full screen it
    // leaves full screen, and outside it quits, which is the owner's own
    // choice of 16 November 2026 (`TODO.md` 12.1).
    //
    // The key is sent to the window itself rather than pressed, because a
    // key belonging to a window answers only while the window is active and
    // the screenless platform makes no window active: a test that pressed
    // it would pass or fail on the platform rather than on the program.
    Settings settings;
    MainWindow window(settings);
    window.show();

    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());

    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &escape);
    QVERIFY(!window.inFullScreen());
    QVERIFY(window.isVisible());

    // Outside full screen the same key quits.
    QKeyEvent again(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &again);
    QVERIFY(!window.isVisible());
}

void TestMainWindow::with_no_status_bar_the_words_go_over_the_picture()
{
    // **A person is never left without the message** (10.3.1): whenever the
    // status bar is not on the screen — in full screen, and equally in a
    // window whose status bar the person turned off with Ctrl+I — what
    // would have been said there is said in the line over the picture.
    Settings settings;
    MainWindow window(settings);
    window.show();

    window.showOrHideTheStatusBar();
    QVERIFY(!window.statusBar()->isVisible());

    window.say(QStringLiteral("Last picture of this folder"));
    QVERIFY(window.theLineOverThePicture());
    QCOMPARE(window.theLineOverThePicture()->wordsNow(),
             QStringLiteral("Last picture of this folder"));
    QVERIFY(window.theLineOverThePicture()->isVisible());

    // And it is the same message `messageNow` answers with, wherever it is
    // standing.
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));

    // With the status bar back, the words go back into it and the line is
    // not there at all.
    window.showOrHideTheStatusBar();
    QVERIFY(window.statusBar()->isVisible());
    window.say(QStringLiteral("something else"));
    QCOMPARE(fieldCalled(window, QStringLiteral("what_is_said")),
             QStringLiteral("something else"));
    QVERIFY(window.theLineOverThePicture()->wordsNow().isEmpty());

    // In full screen it is the line again, and what was being said goes
    // with it rather than being lost.
    window.toggleFullScreen();
    QCOMPARE(window.theLineOverThePicture()->wordsNow(), QStringLiteral("something else"));
    QCOMPARE(messageIn(window), QStringLiteral("something else"));
}

void TestMainWindow::ctrl_i_in_full_screen_touches_only_the_setting()
{
    // **Ctrl+I in full screen changes the setting of 13.3 and nothing
    // else** (10.3.2): the status bar is not brought over the picture, and
    // the change is seen when full screen is left.
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(settings.showTheStatusBar());

    window.toggleFullScreen();
    QVERIFY(!window.statusBar()->isVisible());

    window.showOrHideTheStatusBar();
    QVERIFY(!window.statusBar()->isVisible()); // not brought over the picture
    QVERIFY(!settings.showTheStatusBar());     // but the setting has changed

    QMenu *view = menuCalled(window, QStringLiteral("View"));
    QVERIFY(view);
    QAction *entry = entryCalled(view, QStringLiteral("Status bar"));
    QVERIFY(entry);
    QVERIFY(!entry->isChecked());

    // **And the other way round**: in full screen with the setting already
    // off, Ctrl+I turns it on and the status bar still does not come over
    // the picture (10.3.2).
    window.showOrHideTheStatusBar();
    QVERIFY(!window.statusBar()->isVisible());
    QVERIFY(settings.showTheStatusBar());
    QVERIFY(entry->isChecked());

    // Whether the status bar is shown is remembered always (6.4), so the
    // change made in full screen reaches **the disk**, which is read as
    // its own bytes because two `QSettings` on one file share what Qt has
    // parsed (D-010). That the person is asked when the writing fails is
    // the next test's question, not this one's: the setting writes itself
    // out (`Settings::setShowTheStatusBar`), so these bytes would be here
    // either way.
    window.showOrHideTheStatusBar();
    QVERIFY(!settings.showTheStatusBar());
    const QByteArray onDisk =
        whatIsReallyInTheFile(m_folder.filePath(QStringLiteral("chrono-viewer.ini")));
    QVERIFY2(onDisk.contains("show_the_status_bar=false"),
             qPrintable(QStringLiteral("the file says: %1").arg(QString::fromUtf8(onDisk))));

    // Leaving full screen is where it is seen.
    window.leaveFullScreen();
    QVERIFY(!window.statusBar()->isVisible());

    window.showOrHideTheStatusBar();
    QVERIFY(window.statusBar()->isVisible());
    QVERIFY(settings.showTheStatusBar());
}

void TestMainWindow::a_double_click_that_no_band_claimed_toggles_full_screen()
{
    // A double-click on a picture that is not a sheet, or on a part of a
    // sheet that is not a thumbnail, enters and leaves full screen (10.1,
    // 12.2.2). The middle of the picture is no band's (7.11.3).
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.resize(600, 400);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    QWidget *view = const_cast<ImageView *>(window.view());
    QVERIFY(view);
    const QPoint middle(view->width() / 2, view->height() / 2);
    QVERIFY(!window.view()->bandsNow().left.contains(middle));
    QVERIFY(!window.view()->bandsNow().right.contains(middle));

    // It does nothing at the instant it is made: the block behind the
    // picture is read away from the window's thread, and the toggle happens
    // the moment that answer is there (12.3.1.1).
    QTest::mouseDClick(view, Qt::LeftButton, Qt::NoModifier, middle);
    QTRY_VERIFY(window.inFullScreen());

    QTest::mouseDClick(view, Qt::LeftButton, Qt::NoModifier, middle);
    QTRY_VERIFY(!window.inFullScreen());
}

void TestMainWindow::a_double_click_on_a_picture_that_is_not_there_still_toggles_full_screen()
{
    // A picture that carries nothing, one that is damaged, and one that is
    // not there at all are the same thing to chapter 12: no block, nothing
    // said, and the double-click is the toggle of 12.2.2 (12.6.3, 12.8.4).
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.resize(600, 400);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    QVERIFY(QFile::remove(folder + QStringLiteral("/a.png")));

    QWidget *view = const_cast<ImageView *>(window.view());
    QVERIFY(view);
    const QPoint middle(view->width() / 2, view->height() / 2);

    QTest::mouseDClick(view, Qt::LeftButton, Qt::NoModifier, middle);
    QTRY_VERIFY(window.inFullScreen());

    // And nothing was said about it: reading a block never says anything on
    // the screen (12.6.3).
    QVERIFY(window.messageNow().isEmpty());
}

void TestMainWindow::the_mark_over_the_picture_never_hangs_off_the_window()
{
    // It is four times the words, so at a large scale in a narrow window
    // the corner it would like is further left than the window begins.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    settings.setShowTheStatusBar(false);

    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_over_the_picture"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    window.resize(120, 120);
    QTRY_VERIFY(window.view()->width() < 200);

    QVERIFY2(mark->x() >= 0, "the mark hung off the left of the picture");
    QVERIFY2(mark->y() >= 0, "the mark hung off the top of the picture");
}

void TestMainWindow::the_mark_over_the_picture_is_four_times_the_one_in_the_bar()
{
    // 12.11.2.0: a mark the size of a line of words is lost on a picture
    // that fills a monitor.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.resize(900, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *inTheBar = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    auto *overThePicture = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_over_the_picture"));
    QVERIFY(inTheBar != nullptr && overThePicture != nullptr);
    QTRY_VERIFY(inTheBar->isVisible());

    // Four times a line of words, which is what the mark over the picture
    // is measured from; the one in the bar is as tall as the bar, which is
    // a few pixels more than the words and far less than four times them.
    const int theWordsAreThisTall = inTheBar->fontMetrics().height();
    QVERIFY2(overThePicture->sizeHint().width() >= theWordsAreThisTall * 4,
             "the mark over the picture is not four times the one in the bar");
    QVERIFY(inTheBar->width() < overThePicture->sizeHint().width());

    // And it is still in the corner, whole, inside the picture area.
    window.showOrHideTheStatusBar();
    QTRY_VERIFY(overThePicture->isVisible());
    QVERIFY(overThePicture->geometry().right() < window.view()->width());
    QVERIFY(overThePicture->geometry().bottom() < window.view()->height());
    QVERIFY(overThePicture->x() > window.view()->width() / 2);
}

void TestMainWindow::the_mark_in_the_bar_is_as_tall_as_the_bar()
{
    // 12.11.2: in the status bar it is as tall as the bar, a pixel under
    // its top and a pixel above its bottom. Held to the row of words with
    // room taken off every side, it came out a speck that had to be aimed
    // at. **And the bar is no taller for carrying it** (6.3).
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    QVERIFY(plain.save(m_where + QStringLiteral("/a-plain.png"), "PNG"));

    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.resize(900, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(m_where + QStringLiteral("/a-plain.png"));
    QTRY_COMPARE(window.folder().count(), 2);
    QTest::qWait(50);
    const int theBarWithoutIt = window.statusBar()->height();

    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("sheet.png \u2014 2 of 2"));
    auto *inTheBar = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(inTheBar != nullptr);
    QTRY_VERIFY(inTheBar->isVisible());

    const QRect inside = window.statusBar()->contentsRect();
    QCOMPARE(inTheBar->parentWidget(), window.statusBar());
    QCOMPARE(inTheBar->height(), inside.height() - 2);
    QCOMPARE(inTheBar->y(), inside.top() + 1);
    QCOMPARE(inTheBar->width(), inTheBar->height());
    QVERIFY(inTheBar->height() > inTheBar->fontMetrics().height());
    QCOMPARE(window.statusBar()->height(), theBarWithoutIt);
}

void TestMainWindow::the_mark_in_the_status_bar_is_no_wider_than_itself()
{
    // 6.3.6: it stands at the far right. Left to take whatever room the
    // row had to spare, the plate floated in the middle of a widget a
    // third of the bar wide, and a click anywhere in all that empty room
    // started the video.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.resize(1000, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    // The row keeps a place exactly as wide as the mark, and the mark
    // stands over that place and nowhere else.
    auto *itsPlace = window.findChild<QWidget *>(QStringLiteral("the_place_of_the_video_mark"));
    QVERIFY(itsPlace != nullptr);
    QTRY_COMPARE(itsPlace->width(), mark->width());
    QCOMPARE(mark->x(), itsPlace->mapTo(window.statusBar(), QPoint(0, 0)).x());
    QCOMPARE(mark->width(), mark->height());
}

void TestMainWindow::the_mark_in_the_bar_follows_the_program_size()
{
    // 6.9: the program's size changes the words, the bar grows with them,
    // and the mark grows with the bar — it is measured again, not left at
    // the size it had when the window was built.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.resize(900, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());
    const int wasThisTall = mark->height();

    QFont larger = window.font();
    larger.setPointSizeF(larger.pointSizeF() * 2);
    window.setFont(larger);

    QTRY_VERIFY(mark->height() > wasThisTall);
    QTRY_COMPARE(mark->height(), window.statusBar()->contentsRect().height() - 2);
    QCOMPARE(mark->width(), mark->height());
}

namespace {
// What one of the two pickers looked like while it was open, and what it
// was left at, measured while it is on the screen and then closed.
struct APickerSeen
{
    QSize size;
    QRect place;
    int places = -1;
    bool sizesShown = false;
};

APickerSeen whileItIsOpen(const std::function<void()> &open,
                          const std::function<void(QFileDialog *)> &change = {})
{
    APickerSeen seen;
    QTimer::singleShot(0, [&] {
        auto *picker = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        if (picker == nullptr)
            return;
        QTRY_VERIFY(picker->isVisible());
        seen.size = picker->size();
        seen.place = picker->geometry();
        if (auto *list = picker->findChild<QListView *>(QStringLiteral("sidebar")))
            seen.places = list->width();
        if (auto *details = picker->findChild<QTreeView *>(QStringLiteral("treeView")))
            seen.sizesShown = !details->header()->isSectionHidden(1);
        if (change)
            change(picker);
        picker->reject();
    });
    open();
    return seen;
}

// 880 by 640 (6.5.1.1.1), never larger than the screen the test runs on:
// the offscreen screen is only 800 wide.
QSize theFirstSizeHere()
{
    const QRect room = QGuiApplication::primaryScreen()->availableGeometry();
    return QSize(qMin(880, room.width()), qMin(640, room.height()));
}
} // namespace

void TestMainWindow::open_folder_and_open_picture_first_open_at_their_first_size()
{
    // 6.5.1.1, by the owner's word of 17 November 2026: both first open at
    // 880 by 640, the list of places at its first width, and only Open
    // picture shows the Size column. Offscreen there is no frame, so the
    // whole window is the window itself.
    Settings settings;
    const APickerSeen folder = whileItIsOpen([&] {
        FilePickers::askForAFolder(nullptr, settings, m_where);
    });
    const APickerSeen picture = whileItIsOpen([&] {
        FilePickers::askForAPicture(nullptr, settings, m_where);
    });

#ifdef Q_OS_WIN
    const int thePlaces = 200;
#else
    const int thePlaces = 160;
#endif
    QCOMPARE(folder.size, theFirstSizeHere());
    QCOMPARE(picture.size, theFirstSizeHere());
    QCOMPARE(folder.places, thePlaces);
    QCOMPARE(picture.places, thePlaces);
    QVERIFY(!folder.sizesShown);
    QVERIFY(picture.sizesShown);
}

void TestMainWindow::each_picker_keeps_its_own_record()
{
    // Each of the two remembers where and how large it was left and how wide
    // its list of places was — exactly there, never a title bar lower — and
    // the other is not touched by it. (The place fits the offscreen screen,
    // which is 800 wide.)
    Settings settings;
    whileItIsOpen([&] { FilePickers::askForAFolder(nullptr, settings, m_where); },
                  [](QFileDialog *picker) {
                      picker->setGeometry(40, 30, 700, 500);
                      auto *divider = picker->findChild<QSplitter *>(QStringLiteral("splitter"));
                      divider->setSizes({240, divider->width() - 240});
                  });

    const APickerSeen folderAgain = whileItIsOpen([&] {
        FilePickers::askForAFolder(nullptr, settings, m_where);
    });
    const APickerSeen folderOnceMore = whileItIsOpen([&] {
        FilePickers::askForAFolder(nullptr, settings, m_where);
    });
    const APickerSeen picture = whileItIsOpen([&] {
        FilePickers::askForAPicture(nullptr, settings, m_where);
    });

    QCOMPARE(folderAgain.place, QRect(40, 30, 700, 500));
    QCOMPARE(folderOnceMore.place, QRect(40, 30, 700, 500));
    QCOMPARE(folderAgain.places, 240);
    QVERIFY(!folderAgain.sizesShown);
    QCOMPARE(picture.size, theFirstSizeHere());
    QVERIFY(picture.places != 240);
}

void TestMainWindow::with_no_folder_known_a_picker_never_opens_in_the_programs_folder()
{
    // **With no folder known, never the program's own folder** (6.5.1.1):
    // the Pictures folder on Windows, the home folder elsewhere. The test
    // starts in another folder, as a program started from the menu does.
    Settings settings;
    QVERIFY(settings.theLastFolderPicked().isEmpty());
    const QString wasCurrent = QDir::currentPath();
    QVERIFY(QDir::setCurrent(m_where));
    QString expected = QDir::homePath();
#ifdef Q_OS_WIN
    expected = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
#endif
    QString folder;
    QString picture;
    whileItIsOpen([&] { FilePickers::askForAFolder(nullptr, settings, QString()); },
                  [&folder](QFileDialog *picker) { folder = picker->directory().absolutePath(); });
    whileItIsOpen([&] { FilePickers::askForAPicture(nullptr, settings, QString()); },
                  [&picture](QFileDialog *picker) { picture = picker->directory().absolutePath(); });
    QDir::setCurrent(wasCurrent);
    QCOMPARE(folder, QDir(expected).absolutePath());
    QCOMPARE(picture, QDir(expected).absolutePath());
}

void TestMainWindow::the_pickers_open_in_details_and_then_as_they_were_left()
{
    // **Details to begin with, and after that the view last used**, each
    // picker on its own (6.5.1.1.1).
    Settings settings;
    QFileDialog::ViewMode first = QFileDialog::List;
    whileItIsOpen([&] { FilePickers::askForAPicture(nullptr, settings, m_where); },
                  [&first](QFileDialog *picker) {
                      first = picker->viewMode();
                      picker->setViewMode(QFileDialog::List);
                  });
    QCOMPARE(first, QFileDialog::Detail);

    QFileDialog::ViewMode again = QFileDialog::Detail;
    whileItIsOpen([&] { FilePickers::askForAPicture(nullptr, settings, m_where); },
                  [&again](QFileDialog *picker) { again = picker->viewMode(); });
    QCOMPARE(again, QFileDialog::List);

    QFileDialog::ViewMode folder = QFileDialog::List;
    whileItIsOpen([&] { FilePickers::askForAFolder(nullptr, settings, m_where); },
                  [&folder](QFileDialog *picker) { folder = picker->viewMode(); });
    QCOMPARE(folder, QFileDialog::Detail);
}

void TestMainWindow::a_folder_with_its_sub_folders_stays_whole_when_its_first_picture_shows()
{
    // 8.1.1: a folder opened with everything below it is browsed whole.
    // Its first picture lies in a sub-folder, and showing it used to take
    // that sub-folder for "another folder" and narrow the listing to it.
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    const QString top = m_where + QStringLiteral("/top");
    QVERIFY(QDir().mkpath(top + QStringLiteral("/one")));
    QVERIFY(QDir().mkpath(top + QStringLiteral("/two")));
    QVERIFY(plain.save(top + QStringLiteral("/one/a.png"), "PNG"));
    QVERIFY(plain.save(top + QStringLiteral("/two/b.png"), "PNG"));

    Settings settings;
    settings.setIncludeSubFolders(true);

    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisFolder(top, true); // as Open folder does, with its tick

    QTRY_COMPARE(window.folder().current(), top + QStringLiteral("/one/a.png"));
    QTest::qWait(100);
    QCOMPARE(window.folder().folderPath(), top);
    QCOMPARE(window.folder().count(), 2);

    // **And moving on stays in it**, into the other sub-folder and back.
    window.goNext();
    QTRY_COMPARE(window.folder().current(), top + QStringLiteral("/two/b.png"));
    QTest::qWait(100);
    QCOMPARE(window.folder().folderPath(), top);
    QCOMPARE(window.folder().count(), 2);
}

void TestMainWindow::only_open_folder_reads_what_is_below()
{
    // 8.1.1, by the owner's word of 18 November 2026: the tick of Open folder
    // is for the folder chosen there and nothing else. A folder or a picture
    // opened any other way — a drop, the command line — is that folder alone,
    // even with the tick stored as ticked.
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    const QString top = m_where + QStringLiteral("/top");
    QVERIFY(QDir().mkpath(top + QStringLiteral("/below")));
    QVERIFY(plain.save(top + QStringLiteral("/a.png"), "PNG"));
    QVERIFY(plain.save(top + QStringLiteral("/below/b.png"), "PNG"));

    Settings settings;
    settings.setIncludeSubFolders(true);

    // From the command line: the folder alone.
    {
        MainWindow window(settings);
        window.show();
        window.openThisFolder(top);
        QTRY_COMPARE(window.folder().current(), top + QStringLiteral("/a.png"));
        QTest::qWait(100);
        QCOMPARE(window.folder().count(), 1);
    }

    MainWindow window(settings);
    window.show();

    // From Open folder with its tick: the folder and what is below it.
    window.openThisFolder(top, true);
    QTRY_COMPARE(window.folder().count(), 2);

    // A folder dropped afterwards: that folder alone.
    window.openTheseDropped({top});
    QTRY_COMPARE(window.folder().count(), 1);

    // A single picture dropped from inside the sub-folder: its folder alone.
    window.openThisFolder(top, true);
    QTRY_COMPARE(window.folder().count(), 2);
    window.openTheseDropped({m_where + QStringLiteral("/../") + QFileInfo(m_where).fileName()
                             + QStringLiteral("/top/below/b.png")});
    QTRY_COMPARE(window.folder().current(), QDir::cleanPath(top + QStringLiteral("/below/b.png")));
    QTRY_COMPARE(window.folder().folderPath(), top + QStringLiteral("/below"));
    QCOMPARE(window.folder().count(), 1);
}

void TestMainWindow::an_empty_folder_chosen_with_the_tick_leaves_the_folder_browsed_alone()
{
    // 8.1.1: a folder chosen in Open folder with the tick that holds no
    // picture leaves the person where they were — and the folder they are in
    // goes on being read as it was opened, alone, when something in it
    // changes.
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    const QString solo = m_where + QStringLiteral("/solo");
    const QString empty = m_where + QStringLiteral("/empty");
    QVERIFY(QDir().mkpath(solo + QStringLiteral("/below")));
    QVERIFY(QDir().mkpath(empty));
    QVERIFY(plain.save(solo + QStringLiteral("/a.png"), "PNG"));
    QVERIFY(plain.save(solo + QStringLiteral("/below/b.png"), "PNG"));

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisFolder(solo);
    QTRY_COMPARE(window.folder().count(), 1);

    window.openThisFolder(empty, true);
    QTRY_VERIFY(messageIn(window).startsWith(QStringLiteral("No pictures in that folder")));

    // Something changes in the folder being browsed, and it is read again.
    QVERIFY(plain.save(solo + QStringLiteral("/c.png"), "PNG"));
    QTRY_COMPARE(window.folder().count(), 2);
    QTest::qWait(500);
    QCOMPARE(window.folder().count(), 2);
}

void TestMainWindow::a_picture_outside_the_folder_still_changes_the_folder()
{
    // 8.1: opening a picture that the folder being browsed does not hold
    // still makes its own folder the one browsed.
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    const QString top = m_where + QStringLiteral("/top");
    const QString elsewhere = m_where + QStringLiteral("/elsewhere");
    QVERIFY(QDir().mkpath(top + QStringLiteral("/one")));
    QVERIFY(QDir().mkpath(elsewhere));
    QVERIFY(plain.save(top + QStringLiteral("/one/a.png"), "PNG"));
    QVERIFY(plain.save(elsewhere + QStringLiteral("/c.png"), "PNG"));

    Settings settings;
    settings.setIncludeSubFolders(true);

    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisFolder(top, true); // as Open folder does, with its tick
    QTRY_COMPARE(window.folder().current(), top + QStringLiteral("/one/a.png"));

    window.openThisPicture(elsewhere + QStringLiteral("/c.png"));
    QTRY_COMPARE(window.folder().folderPath(), elsewhere);
    QTRY_COMPARE(window.folder().count(), 1);
}

void TestMainWindow::two_clicks_on_the_mark_play_the_video_once()
{
    // A double-click on a little button is a reflex. Qt sends press,
    // release, double-click, release, so saying "play" at each of them
    // started the video two or three times, and the person would be looking
    // at three players.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    QSignalSpy played(mark, &VideoMark::clicked);
    const QPoint middleOfIt(mark->width() / 2, mark->height() / 2);

    // **A real double-click, as a machine sends one**: a whole click, and
    // then a double-click where the second press would have been — which
    // is what Qt puts there — and the release after it. `mouseDClick` by
    // itself sends only the last two of those.
    QTest::mouseClick(mark, Qt::LeftButton, Qt::NoModifier, middleOfIt);
    QTest::mouseDClick(mark, Qt::LeftButton, Qt::NoModifier, middleOfIt);

    QCOMPARE(played.count(), 1);
}

void TestMainWindow::full_screen_lets_go_of_a_play_that_was_waiting()
{
    // 12.3.1.2: an answer that arrives after the person has gone into or
    // out of full screen is dropped, and no video starts. The double-click
    // was held to that by the state it was made in; Play video was not.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    // Asked for, and then full screen asked for instead, before any answer
    // could have come back.
    window.playTheVideo();
    window.toggleFullScreen();
    QTRY_VERIFY(window.inFullScreen());

    // Nothing of the video: the video is not on this machine, so had the
    // press survived, the message of 12.8.1 would be standing here.
    QCOMPARE(messageIn(window), QString());
}

void TestMainWindow::a_click_on_the_mark_never_reaches_the_picture_under_it()
{
    // 12.11.2.1: over the picture the click is the mark's own. Left to
    // Qt's own handling the press went to the picture under it, and two
    // clicks on the mark arrived there as a double-click — which entered
    // full screen, or started a video at whatever thumbnail happened to be
    // under the corner.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    settings.setShowTheStatusBar(false);

    MainWindow window(settings);
    window.resize(600, 400);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_over_the_picture"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    const QPoint middleOfTheMark(mark->width() / 2, mark->height() / 2);
    QTest::mouseClick(mark, Qt::LeftButton, Qt::NoModifier, middleOfTheMark);
    QTest::mouseDClick(mark, Qt::LeftButton, Qt::NoModifier, middleOfTheMark);

    // Two clicks on the mark ask for the video twice and for nothing else.
    // The video is not on this machine, so the message of 12.8.1 is what
    // comes of it — and full screen must not have moved.
    QTRY_VERIFY(!messageIn(window).isEmpty());
    QVERIFY2(!window.inFullScreen(),
             "two clicks on the mark entered full screen under it");
}

void TestMainWindow::full_screen_puts_the_mark_over_the_picture()
{
    // **F11 with the status bar on** hides that bar, and the mark in it
    // goes with it: without this the person had no mark anywhere at all,
    // although 10.3.1 and 12.11.2 promise it in the corner of the picture.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *inTheBar = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    auto *overThePicture = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_over_the_picture"));
    QVERIFY(inTheBar != nullptr && overThePicture != nullptr);
    QTRY_VERIFY(inTheBar->isVisible());

    window.toggleFullScreen();
    QTRY_VERIFY2(overThePicture->isVisible(),
                 "full screen left the person with no mark anywhere");
    QVERIFY(!inTheBar->isVisible());

    window.toggleFullScreen();
    QTRY_VERIFY(inTheBar->isVisible());
    QVERIFY(!overThePicture->isVisible());
}

void TestMainWindow::the_mark_appearing_moves_nothing_else_in_the_status_bar()
{
    // 6.3.6: the mark stands after everything else and nothing moves
    // sideways when it appears, as the busy mark's own place does for it.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    QVERIFY(plain.save(m_where + QStringLiteral("/a-plain.png"), "PNG"));

    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.resize(900, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(m_where + QStringLiteral("/a-plain.png"));
    QTRY_COMPARE(window.folder().count(), 2);
    QTest::qWait(50);

    auto *busy = window.findChild<QWidget *>(QStringLiteral("the_busy_place"));
    QVERIFY(busy != nullptr);
    const int wasAt = busy->x();

    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("sheet.png \u2014 2 of 2"));
    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    QCOMPARE(busy->x(), wasAt);
}

void TestMainWindow::a_double_click_the_moment_a_picture_opens_is_not_lost()
{
    // **Every picture is read as it opens, for the mark** (12.11.1), and a
    // double-click made in that moment — the commonest thing there is,
    // right after a picture appears — must not be thrown away with that
    // reading. It used to do nothing at all: no video and no full screen.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.resize(600, 400);
    window.show();
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    QWidget *view = const_cast<ImageView *>(window.view());
    QVERIFY(view);

    // Not waited for: the double-click is made while the mark's reading
    // may still be in flight, which is exactly the case this is about.
    const QPoint middle(view->width() / 2, view->height() / 2);
    QTest::mouseDClick(view, Qt::LeftButton, Qt::NoModifier, middle);

    // The middle of this sheet is no thumbnail, so what it asks for is the
    // full-screen toggle of 12.2.2 — and it must happen.
    QTRY_VERIFY2(window.inFullScreen(),
                 "a double-click made as the picture opened did nothing at all");
}

void TestMainWindow::play_video_the_moment_a_picture_opens_is_not_lost()
{
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    // Pressed while the mark's reading may still be in flight. The video
    // itself is not on this machine, so what it comes to is the message of
    // 12.8.1 — and that message is the proof that the key was not dropped.
    window.playTheVideo();
    QTRY_VERIFY2(!messageIn(window).isEmpty(),
                 "Play video pressed as the picture opened did nothing at all");
}

void TestMainWindow::a_picture_written_again_is_asked_about_again()
{
    // The mark belongs to the file, not to its name (12.3.2): a picture
    // written again under the same name must not keep a mark that was true
    // of the file before it.
    const QString plain = m_where + QStringLiteral("/one.png");
    QImage picture(16, 12, QImage::Format_RGB32);
    picture.fill(Qt::darkYellow);
    QVERIFY(picture.save(plain, "PNG"));

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(plain);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTest::qWait(50);
    QVERIFY(!mark->isVisible());

    // The same name, now carrying a video. **Its moment of last change is
    // set rather than waited for** (OR-11): a test may never depend on a
    // length of time, and some file systems count whole seconds.
    QFile::remove(plain);
    QVERIFY(!ASheet::aPictureCarryingOne(m_where, QStringLiteral("one.png")).isEmpty());
    {
        QFile written(plain);
        QVERIFY(written.open(QIODevice::ReadWrite));
        QVERIFY(written.setFileTime(QDateTime::currentDateTime().addSecs(5),
                                    QFileDevice::FileModificationTime));
    }

    window.openThisPicture(plain);
    QTRY_VERIFY2(mark->isVisible(),
                 "the mark still said what was true of the file before it");
}

void TestMainWindow::a_picture_that_carries_a_video_shows_the_mark()
{
    // **The block is read as the picture opens** (12.11.1), and the mark
    // says there is a video behind it (12.11.2). Nothing waits on the
    // reading: the picture is on the screen first.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY2(mark->isVisible(), "the mark was not shown on a picture that carries a video");
}

void TestMainWindow::a_picture_that_carries_nothing_shows_no_mark()
{
    // **Waited for by something that really happens**, not by a length of
    // time (OR-11): the sheet is opened first, so that the mark is there to
    // begin with, and the ordinary picture must take it away.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("a-sheet.png"));
    QVERIFY(!sheet.isEmpty());
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    QVERIFY(plain.save(m_where + QStringLiteral("/b-plain.png"), "PNG"));

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_COMPARE(window.folder().count(), 2);

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b-plain.png \u2014 2 of 2"));
    QTRY_VERIFY2(!mark->isVisible(), "a picture with no video behind it showed the mark");

    // And it is not there a moment later either: the reading for this
    // picture has been and gone.
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());
    QVERIFY(!mark->isVisible());
}

void TestMainWindow::the_mark_moves_over_the_picture_when_the_status_bar_is_not_there()
{
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    auto *inTheBar = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    auto *overThePicture = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_over_the_picture"));
    QVERIFY(inTheBar != nullptr && overThePicture != nullptr);
    QTRY_VERIFY(inTheBar->isVisible());
    QVERIFY(!overThePicture->isVisible());

    // **The same rule the line of 10.3.1 follows**: with the status bar off
    // the mark stands over the picture instead, and never in both places.
    window.showOrHideTheStatusBar();
    QTRY_VERIFY(overThePicture->isVisible());
    QVERIFY(!inTheBar->isVisible());

    // In the top right corner of the picture area.
    QVERIFY(overThePicture->geometry().right() <= window.view()->width());
    QVERIFY(overThePicture->x() > window.view()->width() / 2);
    QVERIFY(overThePicture->y() < window.view()->height() / 2);

    window.showOrHideTheStatusBar();
    QTRY_VERIFY(inTheBar->isVisible());
    QVERIFY(!overThePicture->isVisible());
}

void TestMainWindow::the_mark_goes_when_the_next_picture_carries_nothing()
{
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("a-sheet.png"));
    QVERIFY(!sheet.isEmpty());
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    QVERIFY(plain.save(m_where + QStringLiteral("/b-plain.png"), "PNG"));

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_COMPARE(window.folder().count(), 2);

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    // **The mark belongs to the picture, not to the window.**
    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b-plain.png \u2014 2 of 2"));
    QTRY_VERIFY2(!mark->isVisible(), "the mark stayed on a picture that carries no video");

    window.goPrevious();
    QTRY_VERIFY(mark->isVisible());
}

void TestMainWindow::play_video_on_a_picture_that_carries_nothing_says_nothing()
{
    // The mark is the answer to "is there a video here", and it is not
    // there, so the key does nothing and says nothing (12.11.3).
    //
    // **The reading is waited out by something that really happens**
    // (OR-11): the sheet first, so the mark is there, then the ordinary
    // picture, whose own reading has answered the moment the mark goes.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("a-sheet.png"));
    QVERIFY(!sheet.isEmpty());
    QImage plain(16, 12, QImage::Format_RGB32);
    plain.fill(Qt::darkYellow);
    QVERIFY(plain.save(m_where + QStringLiteral("/b-plain.png"), "PNG"));

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_COMPARE(window.folder().count(), 2);

    auto *mark = window.findChild<VideoMark *>(QStringLiteral("the_video_mark_in_the_bar"));
    QVERIFY(mark != nullptr);
    QTRY_VERIFY(mark->isVisible());

    window.goNext();
    QTRY_COMPARE(whatIsShown(window), QStringLiteral("b-plain.png \u2014 2 of 2"));
    QTRY_VERIFY(!mark->isVisible());

    // The answer about this picture is kept, so the press is answered in
    // the same breath and there is nothing to wait for.
    window.playTheVideo();
    QCOMPARE(messageIn(window), QString());
    QVERIFY(!window.inFullScreen());
    QVERIFY(!mark->isVisible());
}

void TestMainWindow::play_video_with_no_picture_open_says_how_to_open_one()
{
    Settings settings;
    MainWindow window(settings);
    window.show();

    window.playTheVideo();
    QCOMPARE(messageIn(window),
             QStringLiteral("No picture open (%1 to open one)")
                 .arg(QKeySequence(Qt::CTRL | Qt::Key_O).toString(QKeySequence::NativeText)));
}

void TestMainWindow::the_busy_mark_shows_while_a_player_starts_and_goes_when_its_window_comes()
{
    // By the owner's word of 17 November 2026: from the moment a video is
    // handed to its player until the
    // player's window takes the focus, the busy mark and the busy pointer
    // say something is happening. No player is started here (OR-11): the
    // window's own steps are driven as a start would drive them.
    Settings settings;
    settings.setShowTheStatusBar(true);
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *busy = window.findChild<QWidget *>(QStringLiteral("the_busy_mark"));
    QVERIFY(busy != nullptr);

    QVERIFY(QMetaObject::invokeMethod(&window, "showThatTheVideoIsStarting"));
    QVERIFY(window.aVideoIsStarting());
    QVERIFY(busy->isVisible());
    QVERIFY(QGuiApplication::overrideCursor() != nullptr);
    QCOMPARE(QGuiApplication::overrideCursor()->shape(), Qt::BusyCursor);

    // The player was started: it is on its way, so the mark stays.
    QVERIFY(QMetaObject::invokeMethod(&window, "onTheVideoWasAskedFor", Q_ARG(quint64, 1),
                                      Q_ARG(int, int(VideoStartResult::Started)),
                                      Q_ARG(QString, QStringLiteral("/videos/a.mp4")),
                                      Q_ARG(QString, QString())));
    QVERIFY(window.aVideoIsStarting());

    // Its window comes up and takes the focus: another window of the same
    // kind stands in for the player's.
    QWidget thePlayersWindow;
    thePlayersWindow.show();
    thePlayersWindow.activateWindow();
    QTRY_VERIFY(!window.isActiveWindow());
    QTRY_VERIFY(!window.aVideoIsStarting());
    QVERIFY(!busy->isVisible());
    QVERIFY(QGuiApplication::overrideCursor() == nullptr);
}

void TestMainWindow::the_busy_mark_goes_when_the_video_cannot_be_started()
{
    // By the owner's word of 17 November 2026: no player is coming, so the mark goes at once and the
    // message says why (12.8.1). The sheet's video is from another machine.
    const QString sheet = ASheet::aPictureCarryingOne(m_where, QStringLiteral("sheet.png"));
    QVERIFY(!sheet.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(sheet);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    window.playTheVideo();
    QTRY_VERIFY(messageIn(window).startsWith(QStringLiteral("Video not found")));
    QVERIFY(!window.aVideoIsStarting());
    QVERIFY(QGuiApplication::overrideCursor() == nullptr);
}

void TestMainWindow::the_busy_mark_goes_after_ten_seconds_at_most()
{
    // By the owner's word of 17 November 2026: where a desktop never hands the focus to the player's window,
    // ten seconds end it. The ten seconds are shortened here, so the test
    // does not wait them out.
    Settings settings;
    MainWindow window(settings);
    window.show();
    auto *tenSeconds = window.findChild<QTimer *>(QStringLiteral("the_video_is_starting_timer"));
    QVERIFY(tenSeconds != nullptr);
    QCOMPARE(tenSeconds->interval(), 10000);

    tenSeconds->setInterval(1);
    QVERIFY(QMetaObject::invokeMethod(&window, "showThatTheVideoIsStarting"));
    QVERIFY(QGuiApplication::overrideCursor() != nullptr);
    QTRY_VERIFY(!window.aVideoIsStarting());
    QVERIFY(QGuiApplication::overrideCursor() == nullptr);
}

void TestMainWindow::play_video_answers_to_both_enter_keys()
{
    Settings settings;
    MainWindow window(settings);

    // **Ctrl+Enter, with both Enter keys** (12.11), in the picture and in
    // Thumbnails view alike; Enter alone plays nothing.
    const QList<QKeySequence> keys = theKeysFor(theDefaultsOfChapterEleven(), kActionPlayVideo);
    QVERIFY2(keys.contains(QKeySequence(Qt::CTRL | Qt::Key_Return)), "Ctrl with the Enter above the right Shift does not play");
    QVERIFY2(keys.contains(QKeySequence(Qt::CTRL | Qt::Key_Enter)), "Ctrl with the Enter on the number pad does not play");
    QVERIFY(!keys.contains(QKeySequence(Qt::Key_Return)));
    QVERIFY(!keys.contains(QKeySequence(Qt::Key_Enter)));
    for (QAction *one : window.actions())
        QVERIFY2(!one->shortcuts().contains(QKeySequence(Qt::Key_Return)), qPrintable(one->text()));
}

void TestMainWindow::a_double_click_in_an_edge_band_still_reaches_the_sheet()
{
    // 7.11.6 and 19.17 say in so many words that a click in a band waits
    // out the double-click time **so that a double-click near the edge of a
    // sheet still starts the video**. On a picture that is no sheet that
    // means the toggle of 12.2.2: what it may never do is nothing at all.
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.resize(600, 400);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/b.png"));
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    QWidget *view = const_cast<ImageView *>(window.view());
    QVERIFY(view);

    // The middle of the left band, which a single click would step with.
    const QRect band = window.view()->bandsNow().left;
    QVERIFY(!band.isEmpty());

    QTest::mouseDClick(view, Qt::LeftButton, Qt::NoModifier, band.center());
    QTRY_VERIFY(window.inFullScreen());
}

void TestMainWindow::a_double_click_on_the_same_picture_does_not_read_the_file_again()
{
    // The answer is kept for that one picture (12.3.2), so the second
    // double-click is answered without the file being touched and the
    // window toggles back as it should.
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.resize(600, 400);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    QWidget *view = const_cast<ImageView *>(window.view());
    QVERIFY(view);
    const QPoint middle(view->width() / 2, view->height() / 2);

    QTest::mouseDClick(view, Qt::LeftButton, Qt::NoModifier, middle);
    QTRY_VERIFY(window.inFullScreen());

    // Taking the file away cannot change the answer, because the answer is
    // the one already kept.
    QVERIFY(QFile::remove(folder + QStringLiteral("/a.png")));
    QTest::mouseDClick(view, Qt::LeftButton, Qt::NoModifier, middle);
    QTRY_VERIFY(!window.inFullScreen());
}

void TestMainWindow::the_busy_mark_goes_where_the_messages_go()
{
    // The busy mark of 7.7 stands wherever the messages are going: in the
    // status bar while it is there, and in the line over the picture while
    // it is not (10.3.1).
    const QString big = aPictureWorthZooming();
    QVERIFY(!big.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.showOrHideTheStatusBar();
    QVERIFY(!window.statusBar()->isVisible());

    window.openThisPicture(big);

    // While it is being read the line carries the mark, and the status
    // bar's own mark is not shown at all.
    const QLabel *mark =
        window.statusBar()->findChild<QLabel *>(QStringLiteral("the_busy_mark"));
    QVERIFY(mark);
    QVERIFY(!mark->isVisible());
    QVERIFY(window.theLineOverThePicture()->theBusyMarkIsShown());

    QTRY_VERIFY(!window.somethingIsBeingRead());
    QVERIFY(!window.theLineOverThePicture()->theBusyMarkIsShown());
}


void TestMainWindow::the_fit_is_worked_out_again_for_the_room_full_screen_gives()
{
    // Entering and leaving full screen changes the room the picture has —
    // the menu bar and the status bar go, and the window becomes the
    // monitor — so a picture standing at a fit is fitted again for the new
    // room (7.9, 6.9.3.1).
    const QString big = aPictureWorthZooming();
    QVERIFY(!big.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.resize(600, 400);
    window.show();
    window.openThisPicture(big);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    // It opens at "fit to window, never enlarging", which for a picture
    // larger than the window is the fitting scale (7.1.0.1).
    QCOMPARE(window.view()->zoom(), window.view()->fittingScale());

    window.toggleFullScreen();
    QTRY_COMPARE(window.view()->zoom(), window.view()->fittingScale());

    window.leaveFullScreen();
    QTRY_COMPARE(window.view()->zoom(), window.view()->fittingScale());
}

void TestMainWindow::what_is_being_said_follows_the_status_bar_both_ways()
{
    // **Ctrl+I must not take a message away with it** (10.3.1): the words
    // move to the line over the picture, and back again when the status bar
    // comes back — and they are never in both places at once.
    Settings settings;
    MainWindow window(settings);
    window.show();
    QVERIFY(window.statusBar()->isVisible());

    window.say(QStringLiteral("Last picture of this folder"));
    QCOMPARE(fieldCalled(window, QStringLiteral("what_is_said")),
             QStringLiteral("Last picture of this folder"));
    QVERIFY(window.theLineOverThePicture()->wordsNow().isEmpty());

    // Off: the words are over the picture now, and nowhere else.
    window.showOrHideTheStatusBar();
    QVERIFY(!window.statusBar()->isVisible());
    QCOMPARE(window.theLineOverThePicture()->wordsNow(),
             QStringLiteral("Last picture of this folder"));
    QVERIFY(fieldCalled(window, QStringLiteral("what_is_said")).isEmpty());
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));

    // On again: back in the status bar, and the line is not left saying it
    // over the picture.
    window.showOrHideTheStatusBar();
    QVERIFY(window.statusBar()->isVisible());
    QCOMPARE(fieldCalled(window, QStringLiteral("what_is_said")),
             QStringLiteral("Last picture of this folder"));
    QVERIFY(window.theLineOverThePicture()->wordsNow().isEmpty());

    // And with nothing being said, Ctrl+I says nothing of its own.
    QTimer *afterwards = window.findChild<QTimer *>(QStringLiteral("what_is_said_timer"));
    QVERIFY(afterwards);
    QMetaObject::invokeMethod(afterwards, "timeout");
    QVERIFY(messageIn(window).isEmpty());

    window.showOrHideTheStatusBar();
    QVERIFY(messageIn(window).isEmpty());
    QVERIFY(window.theLineOverThePicture()->wordsNow().isEmpty());
}

void TestMainWindow::entering_full_screen_keeps_a_message_the_line_was_already_saying()
{
    // With the status bar already off, a message is standing in the line
    // over the picture. Entering full screen must not throw it away
    // (10.3.1).
    Settings settings;
    MainWindow window(settings);
    window.show();

    window.showOrHideTheStatusBar();
    QVERIFY(!window.statusBar()->isVisible());

    window.say(QStringLiteral("That picture could not be read: broken.png"));
    QCOMPARE(window.theLineOverThePicture()->wordsNow(),
             QStringLiteral("That picture could not be read: broken.png"));

    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());
    QCOMPARE(window.theLineOverThePicture()->wordsNow(),
             QStringLiteral("That picture could not be read: broken.png"));
    QCOMPARE(messageIn(window),
             QStringLiteral("That picture could not be read: broken.png"));

    // And leaving full screen with the status bar still off leaves it
    // standing there as well.
    window.leaveFullScreen();
    QVERIFY(!window.statusBar()->isVisible());
    QCOMPARE(window.theLineOverThePicture()->wordsNow(),
             QStringLiteral("That picture could not be read: broken.png"));
}

void TestMainWindow::the_busy_mark_follows_full_screen_while_a_picture_is_being_read()
{
    // The busy mark of 7.7 stands in the status bar while the bar is there,
    // and in the line over the picture while it is not — and it moves with
    // full screen rather than disappearing mid-read (10.3.1).
    const QString big = writePicture(QStringLiteral("enormous.png"), 4000, 3000);
    QVERIFY(!big.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();

    const QLabel *mark =
        window.statusBar()->findChild<QLabel *>(QStringLiteral("the_busy_mark"));
    QVERIFY(mark);

    // The mark stands in exactly one place, and which one depends on where
    // the messages are going. Asked at every step, so that nothing is left
    // without a mark and nothing shows two.
    const auto theMarkIsInItsPlace = [&window, mark] {
        const bool reading = window.somethingIsBeingRead();
        const bool inTheBar = window.statusBar()->isVisible();
        return mark->isVisible() == (reading && inTheBar)
               && window.theLineOverThePicture()->theBusyMarkIsShown()
                      == (reading && !inTheBar);
    };

    window.openThisPicture(big);

    // The read is in flight: the window is told it has finished through the
    // event loop, and this test does not turn it until the end.
    QVERIFY(window.somethingIsBeingRead());
    QVERIFY(mark->isVisible());
    QVERIFY(theMarkIsInItsPlace());

    // Into full screen while it is still being read: the mark goes over the
    // picture with it.
    window.toggleFullScreen();
    QVERIFY(theMarkIsInItsPlace());
    if (window.somethingIsBeingRead())
        QVERIFY(window.theLineOverThePicture()->theBusyMarkIsShown());

    window.leaveFullScreen();
    QVERIFY(theMarkIsInItsPlace());
    if (window.somethingIsBeingRead())
        QVERIFY(mark->isVisible());

    // And Ctrl+I mid-read takes the mark over the picture with it, and
    // brings it back.
    window.showOrHideTheStatusBar();
    QVERIFY(theMarkIsInItsPlace());
    if (window.somethingIsBeingRead())
        QVERIFY(window.theLineOverThePicture()->theBusyMarkIsShown());
    window.showOrHideTheStatusBar();
    QVERIFY(theMarkIsInItsPlace());

    // The picture arrives and the mark goes, wherever it was standing.
    QTRY_VERIFY(!window.somethingIsBeingRead());
    QVERIFY(!mark->isVisible());
    QVERIFY(!window.theLineOverThePicture()->theBusyMarkIsShown());
}

void TestMainWindow::a_stale_reading_message_is_not_left_standing_after_full_screen()
{
    // "Reading x" is said while a picture is being read and is taken away
    // the moment the picture is there (7.7). **Moving it between the status
    // bar and the line must not lose the fact that it is that message**, or
    // a person would be told a picture is being read while they are looking
    // at it.
    const QString big = writePicture(QStringLiteral("enormous.png"), 4000, 3000);
    QVERIFY(!big.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(big);

    // The half second of 7.7, fired by hand: the read is still in flight,
    // because the window hears that it has finished through the event loop
    // and nothing here turns it until the end.
    QTimer *sayIt = window.findChild<QTimer *>(QStringLiteral("say_what_is_being_read"));
    QVERIFY(sayIt);
    QVERIFY(sayIt->isSingleShot());
    QCOMPARE(sayIt->interval(), 500);
    QVERIFY(sayIt->isActive());
    QVERIFY(window.somethingIsBeingRead());

    QMetaObject::invokeMethod(sayIt, "timeout");
    QVERIFY(messageIn(window).startsWith(QStringLiteral("Reading")));

    window.toggleFullScreen();
    QVERIFY(messageIn(window).startsWith(QStringLiteral("Reading")));
    window.leaveFullScreen();
    QVERIFY(messageIn(window).startsWith(QStringLiteral("Reading")));

    // The picture is there, so it is no longer true, and it goes — which is
    // the whole of this test: it would stand for its eight seconds over a
    // picture the person is already looking at.
    QTRY_VERIFY(!window.somethingIsBeingRead());
    QTRY_VERIFY(messageIn(window).isEmpty());
}

void TestMainWindow::a_message_that_replaced_the_reading_one_is_not_wiped_by_the_picture()
{
    // "Reading x" is the program's own message and is taken away when the
    // picture arrives (7.7). **Anything said in the meantime is somebody
    // else's and stands** (14.1.3): a new message replaces the one before
    // it, and the picture arriving must not wipe it as though it were still
    // the reading message.
    const QString big = writePicture(QStringLiteral("enormous.png"), 4000, 3000);
    QVERIFY(!big.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(big);

    QTimer *sayIt = window.findChild<QTimer *>(QStringLiteral("say_what_is_being_read"));
    QVERIFY(sayIt);
    QVERIFY(window.somethingIsBeingRead());
    QMetaObject::invokeMethod(sayIt, "timeout");
    QVERIFY(messageIn(window).startsWith(QStringLiteral("Reading")));

    // Something else is said over it.
    window.say(QStringLiteral("Last picture of this folder"));
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));

    // The picture arrives: the reading message is no longer true, but this
    // one was never it.
    QTRY_VERIFY(!window.somethingIsBeingRead());
    QCOMPARE(messageIn(window), QStringLiteral("Last picture of this folder"));
}

void TestMainWindow::a_window_taken_out_of_full_screen_by_the_desktop_gets_its_menus_back()
{
    // **A desktop can take a window out of full screen without asking** —
    // its own shortcut, or anything that resizes the window, which on some
    // systems clears full screen. The menu bar, the status bar and the
    // black background follow the window itself (10.3), so nobody is ever
    // left with an ordinary window that has no menus in it.
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());
    QVERIFY(!window.menuBar()->isVisible());
    QVERIFY(window.view()->fullScreenNow());

    // Something that is not this program makes the window an ordinary one.
    window.resize(900, 700);
    QTRY_VERIFY(!window.inFullScreen());

    QVERIFY(window.menuBar()->isVisible());
    QVERIFY(window.statusBar()->isVisible());
    QVERIFY(!window.view()->fullScreenNow());
    QMenu *view = menuCalled(window, QStringLiteral("View"));
    QVERIFY(view);
    QAction *entry = entryCalled(view, QStringLiteral("Full screen toggle"));
    QVERIFY(entry);
    QVERIFY(!entry->isChecked());

    // And the other way about: full screen asked for by the desktop rather
    // than by F11 hides them again.
    window.setWindowState(window.windowState() | Qt::WindowFullScreen);
    QTRY_VERIFY(window.inFullScreen());
    QVERIFY(!window.menuBar()->isVisible());
    QVERIFY(!window.statusBar()->isVisible());
    QVERIFY(window.view()->fullScreenNow());
    QVERIFY(entry->isChecked());

    window.leaveFullScreen();
}

void TestMainWindow::full_screen_entered_by_the_desktop_still_knows_what_the_window_was()
{
    // Full screen can be entered by the desktop as well as by F11, and
    // then there is no moment at which this program could write down what
    // the window was. **So what the window is while it is an ordinary
    // window is kept up to date**, and leaving full screen puts it back
    // exactly as it was (10.5), whoever asked for full screen.
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.showMaximized();
    QTRY_VERIFY(window.isMaximized());

    // The desktop's own doing, not ours. (Whether the window still calls
    // itself maximised underneath full screen is the platform's business
    // and is not asked here.)
    window.setWindowState(window.windowState() | Qt::WindowFullScreen);
    QTRY_VERIFY(window.inFullScreen());

    // Escape leaves it, and the window is maximised again.
    window.leaveFullScreen();
    QVERIFY(!window.inFullScreen());
    QTRY_VERIFY(window.isMaximized());

    // And the same for an ordinary window of its own size and place.
    const QRect where(80, 70, 520, 420);
    window.showNormal();
    window.setGeometry(where);
    QTRY_COMPARE(window.geometry(), where);

    // That size is believed on the next turn of the event loop and not
    // before (6.6, decisions/D-003.md 4.1), so the turn is waited for
    // rather than a length of time (OR-11).
    QTimer *believing = window.findChild<QTimer *>(QStringLiteral("believe_the_geometry"));
    QVERIFY(believing);
    QTRY_VERIFY(!believing->isActive());

    window.setWindowState(window.windowState() | Qt::WindowFullScreen);
    QTRY_VERIFY(window.inFullScreen());
    window.leaveFullScreen();
    QTRY_COMPARE(window.geometry(), where);

    // Closed in a full screen the desktop asked for, it is still the
    // ordinary window that is remembered (10.5.1).
    window.showMaximized();
    QTRY_VERIFY(window.isMaximized());
    window.setWindowState(window.windowState() | Qt::WindowFullScreen);
    QTRY_VERIFY(window.inFullScreen());
    window.close();

    const Settings afterwards;
    const WindowState written = afterwards.windowState();
    QVERIFY(written.remembered);
    QVERIFY(written.maximised);
}

void TestMainWindow::a_resize_does_not_start_a_standing_message_over_again()
{
    // The window is asked about full screen at every resize and every
    // change of its state, and it answers "nothing has changed" nearly
    // every time. **It must then really do nothing**: saying a message
    // again starts its eight seconds again, so a window being dragged or
    // resized would hold a message on the screen for ever (14.1.1).
    //
    // What a person would see is asked for here: a message that has begun
    // to fade is **still** fading after a resize, rather than standing
    // bright again. The timers are fired by hand, so nothing waits and
    // nothing depends on how quickly this machine answers (OR-11).
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.resize(600, 400);

    // With the status bar off, the words stand in the line over the
    // picture, where how far a message has faded can be seen (10.3.1).
    window.showOrHideTheStatusBar();
    QVERIFY(!window.statusBar()->isVisible());
    window.say(QStringLiteral("Last picture of this folder"));

    const MessageLine *line = window.theLineOverThePicture();
    QVERIFY(line);
    QTimer *stands = line->findChild<QTimer *>(QStringLiteral("it_stands"));
    QTimer *fades = line->findChild<QTimer *>(QStringLiteral("it_fades"));
    QVERIFY(stands);
    QVERIFY(fades);

    // The eight seconds are up and the fade has begun.
    QMetaObject::invokeMethod(stands, "timeout");
    stands->stop();
    QMetaObject::invokeMethod(fades, "timeout");
    fades->stop();
    const qreal halfWay = line->howVisible();
    QVERIFY(halfWay < 1.0);
    QVERIFY(halfWay > 0.0);

    // The window is resized, and its state is set to what it already is.
    window.resize(700, 500);
    QTRY_COMPARE(window.size(), QSize(700, 500));
    window.setWindowState(Qt::WindowNoState);

    // Still the same words, still as far through their fade as they were:
    // nothing was said again.
    QCOMPARE(line->wordsNow(), QStringLiteral("Last picture of this folder"));
    QCOMPARE(line->howVisible(), halfWay);
}

void TestMainWindow::ctrl_i_in_full_screen_puts_a_failed_write_to_the_person_too()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // In full screen Ctrl+I changes only the setting (10.3.2) — and that
    // setting is still remembered always (6.4), so a write that fails is
    // put to the person there as it is anywhere else (14.7). It would
    // otherwise be the one place in the program where the settings fail in
    // silence.
    QVERIFY(!aSettingsFolderOfItsOwn().isEmpty());
    Settings settings;
    settings.setShowTheStatusBar(true);
    QVERIFY(settings.writeOutNow());

    MainWindow window(settings);
    window.show();
    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());

    if (!lockTheSettingsFolder())
        QSKIP("This account may write whatever the permissions say");

    AnswersTheQuestion answering(CMessageBox::Ignore);
    window.showOrHideTheStatusBar();

    QCOMPARE(answering.howManyTimes(), 1);
    QVERIFY(answering.theButtonsItOffered() & CMessageBox::Retry);
    QVERIFY(answering.theButtonsItOffered() & CMessageBox::Ignore);

    // Cancel means "the close never happened", so it is not offered here
    // (14.7.1).
    QVERIFY(!(answering.theButtonsItOffered() & CMessageBox::Cancel));

    // And the status bar still did not come over the picture.
    QVERIFY(!window.statusBar()->isVisible());

    unlockTheSettingsFolder();
#endif
}

void TestMainWindow::full_screen_covers_the_monitor_the_window_is_on()
{
    // Full screen uses the monitor the window is on and covers it
    // completely (10.2).
    Settings settings;
    MainWindow window(settings);
    window.show();
    window.setGeometry(QRect(50, 40, 400, 300));

    const QScreen *monitor = window.screen();
    QVERIFY(monitor);

    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());
    QTRY_COMPARE(window.geometry(), monitor->geometry());
    QCOMPARE(window.screen(), monitor);

    window.leaveFullScreen();
}

void TestMainWindow::a_message_in_the_status_bar_does_not_take_the_busy_mark_with_it()
{
    // A message stands in the picture's details' place (6.3.5) — **and the
    // busy mark stands beside them** (6.3.4, 7.7). A picture being read is
    // still being read while something is being said, and the commonest
    // message of all is "Reading x" itself.
    const QString big = writePicture(QStringLiteral("enormous.png"), 4000, 3000);
    QVERIFY(!big.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.show();
    window.openThisPicture(big);

    const QLabel *mark =
        window.statusBar()->findChild<QLabel *>(QStringLiteral("the_busy_mark"));
    QWidget *details = window.statusBar()->findChild<QWidget *>(QStringLiteral("the_details"));
    QVERIFY(mark);
    QVERIFY(details);
    QVERIFY(window.somethingIsBeingRead());
    QVERIFY(mark->isVisible());

    // The half second of 7.7 is up and the program says what it is reading.
    QTimer *sayIt = window.findChild<QTimer *>(QStringLiteral("say_what_is_being_read"));
    QVERIFY(sayIt);
    QMetaObject::invokeMethod(sayIt, "timeout");
    QVERIFY(messageIn(window).startsWith(QStringLiteral("Reading")));

    // The details have given up their place, and the mark has not.
    QVERIFY(!details->isVisible());
    QVERIFY(mark->isVisible());

    QTRY_VERIFY(!window.somethingIsBeingRead());
    QVERIFY(!mark->isVisible());
    QVERIFY(details->isVisible());
}

void TestMainWindow::the_count_stays_in_the_middle_whatever_is_said_beside_it()
{
    // `12 of 318` stands **in the middle** of the status bar (6.3.2), and
    // it stays there: a person reading it must not have it jump under
    // their eye because a message came, because a picture is being read,
    // or because the picture's details grew by a digit.
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.resize(900, 600);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/b.png"));
    QTRY_COMPARE(fieldCalled(window, QStringLiteral("which_picture")),
                 QStringLiteral("2 of 3"));

    const QWidget *count =
        window.statusBar()->findChild<QWidget *>(QStringLiteral("which_picture"));
    const QWidget *places =
        window.statusBar()->findChild<QWidget *>(QStringLiteral("the_three_places"));
    QVERIFY(count);
    QVERIFY(places);

    const auto howFarFromTheMiddle = [count, places] {
        const QPoint at = count->mapTo(const_cast<QWidget *>(places), QPoint(0, 0));
        const int middleOfIt = at.x() + count->width() / 2;
        return qAbs(middleOfIt - places->width() / 2);
    };

    const int atFirst = howFarFromTheMiddle();
    QVERIFY2(atFirst <= 2, qPrintable(QStringLiteral("it stands %1 from the middle")
                                          .arg(atFirst)));

    // A message stands in the details' place.
    window.say(QStringLiteral("That picture could not be read: a-rather-long-name.png"));
    QCOMPARE(howFarFromTheMiddle(), atFirst);

    // And a short one.
    window.say(QStringLiteral("Last"));
    QCOMPARE(howFarFromTheMiddle(), atFirst);
}

void TestMainWindow::a_long_path_and_a_long_message_push_nothing_out_of_the_bar()
{
    // A path and a message are both somebody else's writing and can be
    // longer than the room there is (14.10). **Neither may push the others
    // out of the status bar**: what is too long is drawn cut, and every
    // place keeps its room.
    const QString folder = aFolderOfThree();
    Settings settings;
    MainWindow window(settings);
    window.resize(700, 500);
    window.show();
    window.openThisPicture(folder + QStringLiteral("/a.png"));
    QTRY_COMPARE(fieldCalled(window, QStringLiteral("which_picture")),
                 QStringLiteral("1 of 3"));

    const QWidget *path = window.statusBar()->findChild<QWidget *>(QStringLiteral("the_path"));
    const QWidget *count =
        window.statusBar()->findChild<QWidget *>(QStringLiteral("which_picture"));
    QVERIFY(path);
    QVERIFY(count);
    const int roomForThePath = path->width();
    const int whereTheCountStands = count->x();
    QVERIFY(roomForThePath > 50);

    // The longest message the program will ever show (14.10 cuts at 300).
    window.say(QString(300, QLatin1Char('x')));
    QCOMPARE(path->width(), roomForThePath);
    QCOMPARE(count->x(), whereTheCountStands);
    QVERIFY(count->isVisible());

    // And the whole path is still what the field holds, however it is
    // drawn: nothing in the program is handed a shortened path.
    QCOMPARE(fieldCalled(window, QStringLiteral("the_path")),
             folder + QStringLiteral("/a.png"));
}


// --- The settings window, the keys and the scale ------------------------

void TestMainWindow::the_settings_window_opens_and_only_one_stands_at_a_time()
{
    Settings settings;
    MainWindow window(settings);
    window.show();

    QVERIFY(window.findChild<SettingsWindow *>() == nullptr);

    window.openTheSettings();
    SettingsWindow *standing = window.findChild<SettingsWindow *>();
    QVERIFY(standing != nullptr);

    // Asked for again, the one already standing is brought forward rather
    // than a second one being opened (13.1).
    window.openTheSettings();
    QCOMPARE(window.findChildren<SettingsWindow *>().size(), 1);

    // It shuts nothing out: the window behind it goes on being a viewer.
    QVERIFY(!standing->isModal());

    standing->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void TestMainWindow::the_keys_the_person_set_reach_the_actions()
{
    Settings settings;

    TheKeysNow theirs;
    theirs.append({kActionFullScreen, {QKeySequence(Qt::Key_F5)}});
    theirs.append({kActionCopyPath, {}});
    settings.setTheKeysTheyHaveSet(theirs);

    MainWindow window(settings);

    // The table of chapter 11 with what they set laid over it (11.1), and
    // the list behind F1 says what the keys really are.
    QMenu *view = menuCalled(window, QStringLiteral("View"));
    QAction *fullScreen = entryCalled(view, QStringLiteral("Full screen toggle"));
    QVERIFY(fullScreen);
    QCOMPARE(fullScreen->shortcut(), QKeySequence(Qt::Key_F5));

    QMenu *edit = menuCalled(window, QStringLiteral("Edit"));
    QAction *copyPath = entryCalled(edit, QStringLiteral("Copy path"));
    QVERIFY(copyPath);
    QVERIFY2(copyPath->shortcuts().isEmpty(),
             "an action the person emptied still answers to a key");

    // The list of keys lives on the Keyboard shortcuts page of the
    // settings now, and is tested there; what matters here is that the
    // menus answer to the keys the person set.
}

void TestMainWindow::a_key_the_person_set_for_zooming_is_the_one_that_zooms()
{
    // The four keys the window answers itself are changed like any others
    // (11.1.4).
    const QString large = aPictureWorthZooming();
    QVERIFY(!large.isEmpty());

    Settings settings;
    TheKeysNow theirs;
    theirs.append({kActionZoomIn, {QKeySequence(Qt::Key_X)}});
    settings.setTheKeysTheyHaveSet(theirs);

    MainWindow window(settings);
    window.resize(400, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(large);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    const ImageView *view = window.view();
    QTest::keyClick(&window, Qt::Key_1, Qt::ControlModifier);
    QTRY_COMPARE(view->zoomAsAPercentage(), 100);

    QTest::keyClick(&window, Qt::Key_X);
    QTRY_COMPARE(view->zoomAsAPercentage(), 150);

    // And the key of chapter 11 is not answered any more, because it is not
    // theirs.
    QTest::keyClick(&window, Qt::Key_Plus);
    QCOMPARE(view->zoomAsAPercentage(), 150);
}

void TestMainWindow::a_key_the_person_set_for_leaving_full_screen_is_the_one_that_leaves_it()
{
    // The person's own key for Full screen toggle leaves it, and **an
    // Escape saved on an action before Escape was fixed is dropped** as the
    // keys are read (10.1.1): the slideshow's Stop keeps only its S.
    Settings settings;
    TheKeysNow theirs;
    theirs.append({kActionFullScreen, {QKeySequence(Qt::Key_Z)}});
    theirs.append({kActionSlideshowStop, {QKeySequence(Qt::Key_S), QKeySequence(Qt::Key_Escape)}});
    settings.setTheKeysTheyHaveSet(theirs);
    QCOMPARE(theKeysFor(settings.theKeysTheyHaveSet(), kActionSlideshowStop),
             QList<QKeySequence>({QKeySequence(Qt::Key_S)}));

    MainWindow window(settings);
    window.show();
    window.toggleFullScreen();
    QVERIFY(window.inFullScreen());
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));

    QTest::keyClick(&window, Qt::Key_Z);
    QTRY_VERIFY2(!window.inFullScreen(), "the key the person set did not leave full screen");
}

void TestMainWindow::the_busy_marks_place_is_measured_again_when_the_scale_changes()
{
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    QVERIFY(application != nullptr);

    Settings settings;
    MainWindow window(settings);
    window.show();

    QWidget *place = window.findChild<QWidget *>(QStringLiteral("the_busy_place"));
    QVERIFY(place != nullptr);
    const int atAHundred = place->width();
    QVERIFY(atAHundred > 0);

    // At another size the mark is another size, and the place it stands in
    // has to be measured again, or the details would slide sideways at
    // every picture (6.9.4, 7.7).
    chrono_viewer::setProgramScale(300);
    QCoreApplication::processEvents();
    QVERIFY2(place->width() > atAHundred,
             "the busy mark's place was still the width it was measured at");

    chrono_viewer::setProgramScale(100);
    QCoreApplication::processEvents();
}

void TestMainWindow::the_window_is_not_written_down_while_that_setting_is_off()
{
    // Turned off, the window opens at 6.6.1 every time and nothing is
    // written down (13.3).
    Settings settings;
    settings.setRememberTheWindow(false);

    {
        MainWindow window(settings);
        window.show();
        window.resize(640, 480);
        window.close();
    }

    QVERIFY2(!settings.windowState().remembered,
             "the window's place was written down while the setting was off");
}



void TestMainWindow::a_plus_typed_with_shift_still_zooms_in()
{
    // On most keyboards a plus is Shift and the equals key, and the machine
    // reports a plus **with Shift held**. The character already says Shift
    // was down, so the plus of chapter 11 must answer either way — or it
    // would work on one keyboard and not on another (7.3.1).
    const QString large = aPictureWorthZooming();
    QVERIFY(!large.isEmpty());

    Settings settings;
    MainWindow window(settings);
    window.resize(400, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openThisPicture(large);
    QTRY_VERIFY(!window.view()->pictureSize().isEmpty());

    const ImageView *view = window.view();
    QTest::keyClick(&window, Qt::Key_1, Qt::ControlModifier);
    QTRY_COMPARE(view->zoomAsAPercentage(), 100);

    QTest::keyClick(&window, Qt::Key_Plus, Qt::ShiftModifier);
    QTRY_COMPARE(view->zoomAsAPercentage(), 150);

    QTest::keyClick(&window, Qt::Key_Minus, Qt::ShiftModifier);
    QTRY_COMPARE(view->zoomAsAPercentage(), 100);

    // And the equals key, which is the same physical key, does it too.
    QTest::keyClick(&window, Qt::Key_Equal);
    QTRY_COMPARE(view->zoomAsAPercentage(), 150);
}

void TestMainWindow::a_message_survives_the_status_bar_being_turned_off_in_the_settings()
{
    // **A message must not be lost because the place it stood in has gone**
    // (10.3.1). Turning the status bar off in the settings moves everything
    // that is being said to the line over the picture, exactly as Ctrl+I
    // does.
    Settings settings;
    settings.setShowTheStatusBar(true);

    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    const QString words = QStringLiteral("Something worth reading");
    window.say(words);
    QCOMPARE(window.messageNow(), words);

    settings.setShowTheStatusBar(false);
    window.applyTheSettingsAgain();

    QVERIFY2(!window.statusBar()->isVisible(), "the status bar did not go");
    QCOMPARE(window.theLineOverThePicture()->wordsNow(), words);
    QCOMPARE(window.messageNow(), words);

    // And back the other way.
    settings.setShowTheStatusBar(true);
    window.applyTheSettingsAgain();
    QVERIFY(window.statusBar()->isVisible());
    QCOMPARE(window.messageNow(), words);
    QVERIFY2(window.theLineOverThePicture()->wordsNow().isEmpty(),
             "the words were left standing in both places at once");
}

void TestMainWindow::a_newer_version_is_offered_in_its_own_box_and_never_in_a_line()
{
    // **A newer version found by the automatic check is offered in the
    // Update available window** (16.8.5), once the main window is on the
    // screen, without taking the keyboard (16.8.5.2). Neither the status bar
    // nor the line over the picture says a word about it any more.
    Settings settings;
    settings.setShowTheStatusBar(false);
    MainWindow window(settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QString saidBefore = window.messageNow();

    Updater &updater = window.updater();
    updater.setInstallKindForTests(InstallKind::Rpm);
    updater.answerForTests(aNewerRelease(), false);
    QCOMPARE(updater.state(), Updater::State::Available);

    UpdateAvailableDialog *offer = window.updateDialog();
    QVERIFY(offer != nullptr);
    QTRY_VERIFY(offer->isVisible());
    QCOMPARE(window.messageNow(), saidBefore);
    QVERIFY(!window.theLineOverThePicture()->wordsNow().contains(QStringLiteral("99.0.0")));

    settings.setShowTheStatusBar(true);
    window.applyTheSettingsAgain();
    QVERIFY(!window.messageNow().contains(QStringLiteral("99.0.0")));

    offer->reject();
    QCOMPARE(updater.state(), Updater::State::Idle);
}

QTEST_MAIN(TestMainWindow)

#include "test_main_window.moc"
