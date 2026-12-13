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

#include "settings.h"
#include "appearance.h"

#include "shortcuts.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryFile>
#include <QTemporaryDir>
#include <QFont>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_settings.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: appearance/ keys moved once, every setting put back, the factory reset, Recent cut when written
// v1.2.68: The skipped version of the update; the first start and the newest version told about are gone
// v1.0.20: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.19: The slideshow's background color and its four fit modes
// v1.0.18: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
// v1.0.17: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
// v1.0.16: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
// v1.0.15: The strip under the picture (9.10)
// v1.0.14: The folder view's shape and columns, and the Thumbnails page
// v1.0.13: English written before is read as US English
// v1.0.12: Every radio button has its own command line, Custom and the associated player included
// v1.0.11: Every line written travels with the player wanted
// v1.0.10: --reset, and the kind of video last played gone
// v1.0.9: The settings are a file and never the registry
// v1.0.8: The settings version 1.1.17 added
// v1.0.7: Every setting of the settings window: the scale, the update check, the player and the keys
// v1.0.6: The reason word for word, a file that will not open, the folder taken away
// v1.0.5: What a Retry really writes, a key of a newer version, a damaged file
// v1.0.4: A write that cannot be done, and why (14.7)
// v1.0.3: The theme, the status bar, and the last ten pictures of File > Recent
// v1.0.2: What a picture opens at, and whether the wheel zooms
// v1.0.1: What the folder is sorted on, and whether the edges step
// v1.0.0: Initial release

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

class TestSettings : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void with_nothing_written_the_window_is_not_remembered();
    void english_written_before_is_read_as_us_english();
    void the_appearance_of_before_is_moved_once();
    void every_setting_is_put_back_and_nothing_else();
    void the_factory_reset_deletes_the_file();
    void the_window_state_is_written_and_read_back();
    void a_state_that_was_never_maximised_comes_back_that_way();
    void a_damaged_file_falls_back_to_the_defaults();
    void a_value_of_the_wrong_kind_falls_back_to_the_defaults();
    void the_folder_starts_sorted_by_name_upwards();
    void what_the_folder_is_sorted_on_is_written_and_read_back();
    void the_edges_of_the_picture_step_to_begin_with();
    void whether_the_edges_step_is_written_and_read_back();
    void a_nonsense_order_or_edge_setting_falls_back();
    void a_picture_opens_at_a_fit_that_never_enlarges_to_begin_with();
    void what_a_picture_opens_at_is_written_and_read_back();
    void a_percentage_outside_the_limits_falls_back_inside_them();
    void the_wheel_zooms_to_begin_with_and_can_be_turned_round();
    void the_theme_follows_the_system_to_begin_with();
    void the_theme_is_written_and_read_back();
    void a_nonsense_theme_falls_back_to_following_the_system();
    void the_status_bar_shows_to_begin_with_and_can_be_turned_off();
    void a_yes_or_no_written_by_hand_is_understood();
    void the_recent_pictures_come_back_as_they_were_put_in();
    void the_recent_list_is_never_longer_than_ten();
    void keeping_the_recent_pictures_starts_on_and_can_be_turned_off();

    // A write that cannot be done is known to have failed, and says why in
    // the system's own words (14.7, 14.4).
    void a_write_that_worked_says_so_and_has_nothing_to_explain();
    void a_write_that_cannot_be_done_says_so_and_says_why();
    void a_write_that_failed_works_again_the_moment_it_can();
    void two_failures_in_a_row_and_then_it_works();
    void a_key_a_newer_version_wrote_survives_a_failed_write();
    void a_damaged_file_is_written_over_rather_than_asked_about_for_ever();
    void a_settings_file_deleted_under_the_program_is_written_again();
    void a_settings_file_that_cannot_be_opened_says_why_in_the_files_own_words();
    void the_whole_settings_folder_taken_away_under_the_program();

    // Everything the settings window keeps (chapter 13).
    void the_program_draws_itself_at_a_hundred_percent_to_begin_with();
    void a_scale_outside_the_limits_falls_back_inside_them();
    void the_window_is_remembered_to_begin_with_and_can_be_turned_off();
    void the_update_check_is_daily_to_begin_with();
    void the_time_of_the_last_answered_check_comes_back_as_it_went_in();
    void a_time_that_is_no_time_at_all_counts_as_never_having_checked();
    void the_skipped_version_of_the_update_is_remembered();
    void the_player_is_the_associated_one_to_begin_with();
    void a_player_chosen_without_a_line_is_given_no_line();
    void which_player_was_chosen_is_written_and_read_back();
    void a_chosen_player_with_no_name_is_read_as_the_associated_one();
    void each_player_keeps_its_own_line_of_words();
    void every_radio_button_has_its_own_line();
    void a_line_written_empty_is_not_a_line_that_was_never_written();
    void a_reset_start_skips_the_file_and_leaves_it();
    void a_reset_run_that_writes_a_line_does_not_bring_the_old_ones_back();
    void a_reset_run_reads_back_what_it_wrote();
    void the_keys_the_person_set_are_written_and_read_back();
    void the_keys_of_chapter_eleven_are_not_written_down();
    void an_action_emptied_of_every_key_is_written_down_as_empty();
    void a_key_of_an_action_this_version_has_not_got_is_left_alone();

    // --- What the owner asked for on 17 November 2026 ---
    void how_many_recent_are_kept_is_the_persons_own_number();
    void a_number_of_recent_outside_what_the_page_offers_falls_back_to_ten();
    void turning_the_number_down_cuts_the_list_when_it_is_written();
    void loop_images_is_off_to_begin_with();
    void the_thumbnails_page_starts_as_13_4_says_and_is_remembered();
    void the_strip_starts_not_showing_and_is_remembered();
    void the_slideshow_page_starts_as_13_4_1_says_and_is_remembered();
    void a_slideshow_setting_no_page_offers_falls_back();
    void include_sub_folders_is_off_to_begin_with();
    void the_last_folder_picked_is_remembered();
    void the_folder_a_player_was_taken_from_is_remembered_on_its_own();
    void every_window_keeps_its_own_place_under_its_own_name();
    void the_settings_are_a_file_and_never_the_registry();

private:
    QString settingsFile() const;

    // A folder of its own that a test makes unwritable, and puts back
    // afterwards so that nothing is left behind (OR-11).
    QString lockTheFolder();
    void unlockTheFolder();

    QTemporaryDir m_folder;
    int m_number = 0;
    QString m_locked;
};

QString TestSettings::settingsFile() const
{
    // A file of its own for each test. Qt keeps what it has read of a
    // settings file against its path, inside one program, so two tests
    // sharing a path can read what the other left rather than what is on
    // the disk — and a test must never depend on what ran before it
    // (OR-11).
    return m_folder.filePath(QStringLiteral("chrono-viewer-%1.ini").arg(m_number));
}

void TestSettings::init()
{
    QVERIFY(m_folder.isValid());
    ++m_number;
    // A test is given a settings file of its own (13.2.1), so it never
    // touches the settings of the person running it.
    qputenv(Settings::settingsFileVariable(), settingsFile().toUtf8());
}

void TestSettings::cleanup()
{
    // Whatever a test locked is unlocked here as well as in the test
    // itself, so that a test which failed half way still leaves the folder
    // as it found it (OR-11).
    unlockTheFolder();
    qunsetenv(Settings::settingsFileVariable());
    QFile::remove(settingsFile());
}

QString TestSettings::lockTheFolder()
{
    const QString folder = m_folder.filePath(QStringLiteral("locked-%1").arg(m_number));
    if (!QDir().mkpath(folder))
        return QString();
    m_locked = folder;
    return folder;
}

void TestSettings::unlockTheFolder()
{
    if (m_locked.isEmpty())
        return;
    QFile::setPermissions(m_locked,
                          QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    const QString file = m_locked + QLatin1String("/chrono-viewer.ini");
    if (QFile::exists(file))
        QFile::setPermissions(file, QFile::ReadOwner | QFile::WriteOwner);
    m_locked.clear();
}

// **A file of before 1.1.38 wrote plain English**, which is now US English,
// the program's own (2.12) — whatever the machine's own language is.
void TestSettings::english_written_before_is_read_as_us_english()
{
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("general/language"), QStringLiteral("en"));
        written.sync();
    }
    QCOMPARE(Settings().language(), QStringLiteral("en_US"));
}

// **The theme, the scale and the language of before 2.0.74 are moved to the
// group appearance once** (application-requirements.md 13.2), so nobody
// loses a choice, and the old keys go.
void TestSettings::the_appearance_of_before_is_moved_once()
{
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("view/theme"), QStringLiteral("follow_the_system"));
        written.setValue(QStringLiteral("view/how_large_the_program_draws_itself"), 150);
        written.setValue(QStringLiteral("general/language"), QStringLiteral("nl"));
        written.sync();
    }
    {
        Settings settings;
        QCOMPARE(settings.theme(), chrono_viewer::Theme::System);
        QCOMPARE(settings.programScale(), 150);
        QCOMPARE(settings.language(), QStringLiteral("nl"));
    }
    QSettings file(settingsFile(), QSettings::IniFormat);
    QCOMPARE(file.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("system"));
    QCOMPARE(file.value(QStringLiteral("appearance/scale")).toInt(), 150);
    QCOMPARE(file.value(QStringLiteral("appearance/language")).toString(), QStringLiteral("nl"));
    QVERIFY(!file.contains(QStringLiteral("view/theme")));
    QVERIFY(!file.contains(QStringLiteral("view/how_large_the_program_draws_itself")));
    QVERIFY(!file.contains(QStringLiteral("general/language")));
}

// **What Cancel puts back** (application-requirements.md 5.3): every
// setting, and nothing that is no setting.
void TestSettings::every_setting_is_put_back_and_nothing_else()
{
    Settings settings;
    settings.setLoopImages(true);
    settings.setTheGeometryOf(QStringLiteral("about"), QByteArray("here"));
    const QHash<QString, QVariant> saved = settings.everySetting();
    QVERIFY(!saved.contains(QStringLiteral("windows/about")));

    settings.setLoopImages(false);
    settings.setTheWheelZooms(false);
    settings.setTheGeometryOf(QStringLiteral("about"), QByteArray("there"));
    QVERIFY(settings.everySetting() != saved);
    settings.putTheseBack(saved);
    QCOMPARE(settings.everySetting(), saved);
    QVERIFY(settings.loopImages());
    QVERIFY(settings.theWheelZooms());
    QCOMPARE(settings.theGeometryOf(QStringLiteral("about")), QByteArray("there"));
}

// **The factory reset deletes the settings file** (application-requirements.md 12.2).
void TestSettings::the_factory_reset_deletes_the_file()
{
    Settings settings;
    settings.setLoopImages(true);
    QVERIFY(settings.writeOutNow());
    QVERIFY(QFile::exists(settingsFile()));
    settings.deleteTheFile();
    QVERIFY(!QFile::exists(settingsFile()));
}

void TestSettings::with_nothing_written_the_window_is_not_remembered()
{
    const Settings settings;

    QVERIFY(settings.couldBeRead());
    QVERIFY(!settings.windowState().remembered);
}

void TestSettings::the_window_state_is_written_and_read_back()
{
    WindowState written;
    written.remembered = true;
    written.maximised = true;
    written.normalGeometry = QRect(120, 60, 1024, 768);
    written.screenName = QStringLiteral("second");

    {
        Settings settings;
        settings.setWindowState(written);
    }

    const Settings settings;
    const WindowState read = settings.windowState();

    QVERIFY(read.remembered);
    QCOMPARE(read.maximised, true);
    QCOMPARE(read.normalGeometry, written.normalGeometry);
    QCOMPARE(read.screenName, written.screenName);
}

void TestSettings::a_state_that_was_never_maximised_comes_back_that_way()
{
    WindowState written;
    written.remembered = true;
    written.maximised = false;
    written.normalGeometry = QRect(0, 0, 1200, 800);
    written.screenName = QStringLiteral("main");

    {
        Settings settings;
        settings.setWindowState(written);
    }

    const Settings settings;
    QCOMPARE(settings.windowState().maximised, false);
}

void TestSettings::a_damaged_file_falls_back_to_the_defaults()
{
    QFile file(settingsFile());
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[window\nnormal_geometry\n\x01\x02\x03 = = =\n");
    file.close();

    const Settings settings;

    // Whether Qt calls this file damaged or merely empty, the one thing
    // that matters holds: the defaults come back and the program starts.
    QVERIFY(!settings.windowState().remembered);
}

void TestSettings::a_value_of_the_wrong_kind_falls_back_to_the_defaults()
{
    QFile file(settingsFile());
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[window]\nnormal_geometry=not a rectangle at all\nmaximised=perhaps\n");
    file.close();

    const Settings settings;

    QVERIFY(!settings.windowState().remembered);
}

void TestSettings::the_folder_starts_sorted_by_name_upwards()
{
    // By name, upwards, is what a machine that has never run this program
    // starts with (8.2.0).
    const Settings settings;

    QCOMPARE(settings.folderSort(), FolderSort::Name);
    QCOMPARE(settings.folderSortDirection(), SortDirection::Ascending);
}

void TestSettings::what_the_folder_is_sorted_on_is_written_and_read_back()
{
    // Remembered, though it stands in no page of the settings dialog: it is
    // what the person last did (13.9).
    {
        Settings settings;
        settings.setFolderOrder(FolderSort::DateModified, SortDirection::Descending);
    }

    const Settings settings;
    QCOMPARE(settings.folderSort(), FolderSort::DateModified);
    QCOMPARE(settings.folderSortDirection(), SortDirection::Descending);
}

void TestSettings::the_edges_of_the_picture_step_to_begin_with()
{
    // Step through the folder by clicking the edges of the picture: on
    // (13.3).
    const Settings settings;
    QVERIFY(settings.stepByClickingTheEdges());
}

void TestSettings::whether_the_edges_step_is_written_and_read_back()
{
    {
        Settings settings;
        settings.setStepByClickingTheEdges(false);
    }
    {
        const Settings settings;
        QVERIFY(!settings.stepByClickingTheEdges());
    }
    {
        Settings settings;
        settings.setStepByClickingTheEdges(true);
    }
    const Settings settings;
    QVERIFY(settings.stepByClickingTheEdges());
}

void TestSettings::a_nonsense_order_or_edge_setting_falls_back()
{
    // A damaged file, or one from a newer version, is used as far as it can
    // be read and the rest falls back to the defaults (13.8).
    QFile file(settingsFile());
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[folder]\nsorted_on=by moonlight\nsorted_which_way=sideways\n"
               "[view]\nstep_by_clicking_the_edges=perhaps\n");
    file.close();

    const Settings settings;
    QCOMPARE(settings.folderSort(), FolderSort::Name);
    QCOMPARE(settings.folderSortDirection(), SortDirection::Ascending);
    QVERIFY(settings.stepByClickingTheEdges());
}

void TestSettings::a_picture_opens_at_a_fit_that_never_enlarges_to_begin_with()
{
    // Fit to window, never enlarging, is what a machine that has never run
    // this program starts with (7.1.0.1, 13.3, 19.2).
    const Settings settings;
    QCOMPARE(settings.howPicturesOpen(), HowAPictureOpens::FitNeverEnlarging);
    QCOMPARE(settings.theirOwnPercentage(), 100);
}

void TestSettings::what_a_picture_opens_at_is_written_and_read_back()
{
    {
        Settings settings;
        settings.setHowPicturesOpen(HowAPictureOpens::APercentage, 275);
    }

    const Settings settings;
    QCOMPARE(settings.howPicturesOpen(), HowAPictureOpens::APercentage);
    QCOMPARE(settings.theirOwnPercentage(), 275);
}

void TestSettings::a_percentage_outside_the_limits_falls_back_inside_them()
{
    // Any whole number within the limits of 7.2 (7.1.0.4).
    QFile file(settingsFile());
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[view]\na_picture_opens_at=a_percentage\n"
               "a_picture_opens_at_percentage=99999\n");
    file.close();

    const Settings settings;
    QCOMPARE(settings.theirOwnPercentage(), 1600);
}

void TestSettings::the_wheel_zooms_to_begin_with_and_can_be_turned_round()
{
    // The wheel zooms, and Ctrl+wheel goes to the next picture: it is what
    // the owner's hands already know (13.3, 19.5).
    {
        const Settings settings;
        QVERIFY(settings.theWheelZooms());
    }
    {
        Settings settings;
        settings.setTheWheelZooms(false);
    }
    {
        const Settings settings;
        QVERIFY(!settings.theWheelZooms());
    }

    // And a value of the wrong kind falls back to the default (13.8).
    QFile file(settingsFile());
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("[view]\nthe_wheel_zooms=perhaps\na_picture_opens_at=by moonlight\n");
    file.close();

    const Settings settings;
    QVERIFY(settings.theWheelZooms());
    QCOMPARE(settings.howPicturesOpen(), HowAPictureOpens::FitNeverEnlarging);
}

void TestSettings::the_theme_follows_the_system_to_begin_with()
{
    // What a machine that has never run this program starts with (13.3).
    Settings settings;
    QCOMPARE(settings.theme(), chrono_viewer::Theme::System);
}

void TestSettings::the_theme_is_written_and_read_back()
{
    {
        Settings settings;
        settings.setTheme(chrono_viewer::Theme::Dark);
    }
    Settings again;
    QCOMPARE(again.theme(), chrono_viewer::Theme::Dark);

    again.setTheme(chrono_viewer::Theme::Light);
    QCOMPARE(again.theme(), chrono_viewer::Theme::Light);
}

void TestSettings::a_nonsense_theme_falls_back_to_following_the_system()
{
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("appearance/theme"), QStringLiteral("purple"));
        written.sync();
    }

    // A value nobody wrote on purpose is no fault: the default stands (13.8).
    Settings settings;
    QVERIFY(settings.couldBeRead());
    QCOMPARE(settings.theme(), chrono_viewer::Theme::System);
}

void TestSettings::the_status_bar_shows_to_begin_with_and_can_be_turned_off()
{
    {
        Settings settings;
        QVERIFY(settings.showTheStatusBar());
        settings.setShowTheStatusBar(false);
    }
    Settings again;
    QVERIFY(!again.showTheStatusBar());
}

void TestSettings::a_yes_or_no_written_by_hand_is_understood()
{
    // A file written by hand, or by an older version, may say it in words or
    // in a number; anything else falls back to the default and is not a
    // fault (13.8). It is one rule, so it is checked on every key that uses
    // it.
    const QList<QPair<QString, bool>> readAs{{QStringLiteral("false"), false},
                                             {QStringLiteral("0"), false},
                                             {QStringLiteral("true"), true},
                                             {QStringLiteral("1"), true},
                                             {QStringLiteral("  FALSE  "), false},
                                             {QStringLiteral("perhaps"), true},
                                             {QString(), true}};

    for (const auto &one : readAs) {
        {
            QSettings written(settingsFile(), QSettings::IniFormat);
            written.setValue(QStringLiteral("view/show_the_status_bar"), one.first);
            written.setValue(QStringLiteral("view/keep_the_recent_pictures"), one.first);
            written.setValue(QStringLiteral("view/the_wheel_zooms"), one.first);
            written.setValue(QStringLiteral("view/step_by_clicking_the_edges"), one.first);
            written.sync();
        }

        Settings settings;
        QVERIFY(settings.couldBeRead());
        const QString what = QStringLiteral("written as \"%1\"").arg(one.first);
        QVERIFY2(settings.showTheStatusBar() == one.second, qPrintable(what));
        QVERIFY2(settings.keepTheRecentPictures() == one.second, qPrintable(what));
        QVERIFY2(settings.theWheelZooms() == one.second, qPrintable(what));
        QVERIFY2(settings.stepByClickingTheEdges() == one.second, qPrintable(what));
    }
}

void TestSettings::the_recent_pictures_come_back_as_they_were_put_in()
{
    const QStringList paths{QStringLiteral("/one/a.png"), QStringLiteral("/two/b.jpg")};
    {
        Settings settings;
        settings.setRecentPictures(paths);
    }
    Settings again;
    QCOMPARE(again.recentPictures(), paths);
}

void TestSettings::the_recent_list_is_never_longer_than_ten()
{
    QStringList many;
    for (int which = 0; which < 25; ++which)
        many << QStringLiteral("/p/%1.png").arg(which);

    Settings settings;
    settings.setRecentPictures(many);

    // Ten, and the first ten, which are the newest (6.5.9.2).
    QCOMPARE(settings.recentPictures().size(), 10);
    QCOMPARE(settings.recentPictures(), many.mid(0, 10));
}

void TestSettings::keeping_the_recent_pictures_starts_on_and_can_be_turned_off()
{
    Settings settings;
    QVERIFY(settings.keepTheRecentPictures());
    settings.setKeepTheRecentPictures(false);
    QVERIFY(!settings.keepTheRecentPictures());
}

void TestSettings::a_write_that_worked_says_so_and_has_nothing_to_explain()
{
    Settings settings;
    settings.setShowTheStatusBar(false);

    QVERIFY(settings.writeOutNow());
    QVERIFY(settings.whyItCouldNotBeWritten().isEmpty());
}

void TestSettings::a_write_that_cannot_be_done_says_so_and_says_why()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // A full disk, a read-only home: the program must know that the writing
    // did not work, so that it can put it to the person rather than
    // pretending it worked (14.7). The folder is made unwritable and the
    // file unopenable, which is the nearest a test can get to it.
    const QString folder = lockTheFolder();
    QVERIFY(!folder.isEmpty());
    const QString file = folder + QLatin1String("/chrono-viewer.ini");
    qputenv(Settings::settingsFileVariable(), file.toUtf8());

    Settings settings;
    settings.setShowTheStatusBar(false);
    QVERIFY(settings.writeOutNow()); // while the folder is still ours to write in

    // **Only the folder is locked, and the file is left perfectly
    // writable**, because that is what a read-only home and a full disk
    // really look like: the settings file opens, and the file Qt writes
    // beside it before putting it in place cannot be made. A test that
    // locked the file itself would get its reason the easy way and would
    // say nothing about the case the person actually meets.
    QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));

    QFile probe(folder + QLatin1String("/probe"));
    if (probe.open(QIODevice::WriteOnly)) {
        // This account may write whatever it likes, so there is nothing to
        // show here. Said out loud rather than passed off as a green mark.
        probe.close();
        QVERIFY(probe.remove());
        unlockTheFolder();
        QSKIP("This account may write whatever the permissions say");
    }

    settings.setShowTheStatusBar(true);
    QVERIFY(!settings.writeOutNow());

    // And **the system's own words**, which only the folder can give here
    // (14.7.1, 14.4) — the same words the system gives this test when it
    // tries to make the kind of file Qt would make there.
    QTemporaryFile askingTheFolderOurselves(folder + QLatin1String("/chrono-viewer-XXXXXX"));
    QVERIFY(!askingTheFolderOurselves.open());
    QVERIFY(!askingTheFolderOurselves.errorString().isEmpty());
    QCOMPARE(settings.whyItCouldNotBeWritten(), askingTheFolderOurselves.errorString());

    unlockTheFolder();
#endif
}

void TestSettings::a_write_that_failed_works_again_the_moment_it_can()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // **This is what Retry rests on** (14.7.1): the person makes room on
    // the disk and presses Retry, and the write must really be tried again
    // and really work. A settings object that remembered the failure for
    // ever would leave them pressing Retry at a question that never goes.
    const QString folder = lockTheFolder();
    QVERIFY(!folder.isEmpty());
    const QString file = folder + QLatin1String("/chrono-viewer.ini");
    qputenv(Settings::settingsFileVariable(), file.toUtf8());

    Settings settings;
    settings.setShowTheStatusBar(false);
    QVERIFY(settings.writeOutNow());

    QVERIFY(QFile::setPermissions(file, QFile::ReadOwner));
    QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));
    QFile probe(folder + QLatin1String("/probe"));
    if (probe.open(QIODevice::WriteOnly)) {
        probe.close();
        QVERIFY(probe.remove());
        unlockTheFolder();
        QSKIP("This account may write whatever the permissions say");
    }

    settings.setShowTheStatusBar(true);
    QVERIFY(!settings.writeOutNow());

    unlockTheFolder();

    QVERIFY(settings.writeOutNow());
    QVERIFY(settings.whyItCouldNotBeWritten().isEmpty());

    // **And what it wrote is really in the file.** Returning true is not
    // the same thing as having written, and Retry is worth nothing unless
    // the value the person was about to lose is on the disk afterwards.
    QVERIFY(whatIsReallyInTheFile(file).contains("show_the_status_bar=true"));
#endif
}

void TestSettings::two_failures_in_a_row_and_then_it_works()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // Somebody presses Retry, it fails again because the disk is still
    // full, and then they make room. Every answer has to be the truth about
    // that attempt — not about the first one.
    const QString folder = lockTheFolder();
    QVERIFY(!folder.isEmpty());
    const QString file = folder + QLatin1String("/chrono-viewer.ini");
    qputenv(Settings::settingsFileVariable(), file.toUtf8());

    Settings settings;
    settings.setShowTheStatusBar(false);
    QVERIFY(settings.writeOutNow());

    QVERIFY(QFile::setPermissions(file, QFile::ReadOwner));
    QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));
    QFile probe(folder + QLatin1String("/probe"));
    if (probe.open(QIODevice::WriteOnly)) {
        probe.close();
        QVERIFY(probe.remove());
        unlockTheFolder();
        QSKIP("This account may write whatever the permissions say");
    }

    settings.setShowTheStatusBar(true);
    QVERIFY(!settings.writeOutNow());
    QVERIFY(!settings.writeOutNow());

    unlockTheFolder();

    QVERIFY(settings.writeOutNow());
    QVERIFY(whatIsReallyInTheFile(file).contains("show_the_status_bar=true"));
#endif
}

void TestSettings::a_key_a_newer_version_wrote_survives_a_failed_write()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // A settings file from a newer version is used as far as it can be read
    // (13.8), and nothing of it is thrown away by this version. A write
    // that failed and was then retried must not be the thing that loses it.
    //
    // Those two keys would also come back because the settings object built
    // after the failure reads the file again; what this test really holds is
    // that the whole file — the newer version's keys **and** the value this
    // program was trying to write — is right afterwards.
    const QString folder = lockTheFolder();
    QVERIFY(!folder.isEmpty());
    const QString file = folder + QLatin1String("/chrono-viewer.ini");
    {
        QSettings fromANewerVersion(file, QSettings::IniFormat);
        fromANewerVersion.setValue(QStringLiteral("something/from_later"), 7);
        fromANewerVersion.setValue(QStringLiteral("something/its_words"),
                                   QStringLiteral("kept as they were"));
        fromANewerVersion.sync();
    }
    qputenv(Settings::settingsFileVariable(), file.toUtf8());

    // Reading it now, while the file can still be read, is what the
    // program itself does at start-up.
    Settings settings;
    QVERIFY(settings.couldBeRead());

    QVERIFY(QFile::setPermissions(file, QFile::ReadOwner));
    QVERIFY(QFile::setPermissions(folder, QFile::ReadOwner | QFile::ExeOwner));
    QFile probe(folder + QLatin1String("/probe"));
    if (probe.open(QIODevice::WriteOnly)) {
        probe.close();
        QVERIFY(probe.remove());
        unlockTheFolder();
        QSKIP("This account may write whatever the permissions say");
    }

    // **Set after the locking**, because every setter writes at once: a
    // value set before it would already be on the disk and there would be
    // nothing left for the failing write to fail at.
    settings.setShowTheStatusBar(false);
    QVERIFY(!settings.writeOutNow());

    unlockTheFolder();
    QVERIFY(settings.writeOutNow());

    const QByteArray held = whatIsReallyInTheFile(file);
    QVERIFY(held.contains("from_later=7"));
    QVERIFY(held.contains("kept as they were"));
    QVERIFY(held.contains("show_the_status_bar=false"));
#endif
}

void TestSettings::a_damaged_file_is_written_over_rather_than_asked_about_for_ever()
{
    // A damaged file is used as far as it can be read (13.8) and the
    // program still starts. It must also still be **writable**: measured
    // with Qt 6.10.2, a settings object that has read a damaged file says
    // its write failed although the file really was written over. The
    // person would otherwise be asked "The settings could not be written"
    // at every sort, every Ctrl+I and every close, for ever (14.7).
    const QString file = settingsFile();
    {
        QFile damaged(file);
        QVERIFY(damaged.open(QIODevice::WriteOnly));
        damaged.write("\x01 this is not a settings file [[[ \n= = =\n");
        damaged.close();
    }

    Settings settings;
    settings.setShowTheStatusBar(false);

    QVERIFY(settings.writeOutNow());

    const QByteArray held = whatIsReallyInTheFile(file);
    QVERIFY(held.contains("show_the_status_bar=false"));
    QVERIFY(!held.contains("this is not a settings file"));
}

void TestSettings::a_settings_file_deleted_under_the_program_is_written_again()
{
    // Somebody clears out their configuration folder while the program is
    // running. The next thing the program keeps has to be written, not
    // reported as a failure: the folder is there and ours to write in.
    Settings settings;
    settings.setShowTheStatusBar(false);
    QVERIFY(settings.writeOutNow());
    QVERIFY(QFile::exists(settingsFile()));

    QVERIFY(QFile::remove(settingsFile()));

    settings.setFolderOrder(FolderSort::DateModified, SortDirection::Descending);
    QVERIFY(settings.writeOutNow());
    QVERIFY(settings.whyItCouldNotBeWritten().isEmpty());

    const QByteArray held = whatIsReallyInTheFile(settingsFile());
    QVERIFY(held.contains("sorted_on=date"));
    QVERIFY(held.contains("sorted_which_way=descending"));
}

void TestSettings::a_settings_file_that_cannot_be_opened_says_why_in_the_files_own_words()
{
#ifdef Q_OS_WIN
    QSKIP("What may be written is another matter on this system");
#else
    // The folder is ours to write in, and the file itself will not have us.
    // Measured with Qt 6.10.2: such a file cannot be written either, so
    // saying the write failed is the truth — and the reason is the **file's**
    // own words, not the folder's, which has nothing to complain about.
    const QString folder = lockTheFolder();
    QVERIFY(!folder.isEmpty());
    const QString file = folder + QLatin1String("/chrono-viewer.ini");
    {
        QSettings earlier(file, QSettings::IniFormat);
        earlier.setValue(QStringLiteral("view/show_the_status_bar"), true);
        earlier.sync();
    }
    QVERIFY(QFile::setPermissions(file, QFile::Permissions()));
    qputenv(Settings::settingsFileVariable(), file.toUtf8());

    QFile shouldNotOpen(file);
    if (shouldNotOpen.open(QIODevice::ReadWrite)) {
        shouldNotOpen.close();
        unlockTheFolder();
        QSKIP("This account may open a file whatever its permissions say");
    }

    Settings settings;
    settings.setShowTheStatusBar(false);

    QVERIFY(!settings.writeOutNow());
    QVERIFY(!settings.whyItCouldNotBeWritten().isEmpty());

    unlockTheFolder();
#endif
}

void TestSettings::the_whole_settings_folder_taken_away_under_the_program()
{
    // Somebody clears out their configuration folder while the program is
    // running. Whatever happens next, the program does not fall over and the
    // answer it gives about the writing is the truth, which is all 14.7 asks
    // of it.
    const QString folder = m_folder.filePath(QStringLiteral("gone-%1").arg(m_number));
    QVERIFY(QDir().mkpath(folder));
    const QString file = folder + QLatin1String("/chrono-viewer.ini");
    qputenv(Settings::settingsFileVariable(), file.toUtf8());

    Settings settings;
    settings.setShowTheStatusBar(false);
    QVERIFY(settings.writeOutNow());

    QVERIFY(QDir(folder).removeRecursively());

    settings.setFolderOrder(FolderSort::Size, SortDirection::Ascending);

    // **Measured here, with Qt 6.10.2: the folder is made again and the
    // writing works**, so the person who cleared out their configuration
    // folder loses nothing and is asked nothing. This is pinned rather than
    // left open, because the day it stops being true they would meet the
    // question of 14.7 at every close and nobody would know why.
    QVERIFY(settings.writeOutNow());
    QVERIFY(settings.whyItCouldNotBeWritten().isEmpty());
    QVERIFY(whatIsReallyInTheFile(file).contains("sorted_on=size"));
}


// --- Everything the settings window keeps (chapter 13) ------------------

void TestSettings::the_program_draws_itself_at_a_hundred_percent_to_begin_with()
{
    // 100% is the size the desktop itself uses (6.9.1).
    Settings settings;
    QCOMPARE(settings.programScale(), 100);

    settings.setProgramScale(175);
    QCOMPARE(settings.programScale(), 175);
}

void TestSettings::a_scale_outside_the_limits_falls_back_inside_them()
{
    // A file written by hand may say anything at all (13.8).
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("appearance/scale"), 5000);
        written.sync();
    }
    Settings settings;
    QCOMPARE(settings.programScale(), 200);

    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("appearance/scale"), QStringLiteral("as large as a house"));
        written.sync();
    }
    Settings again;
    QCOMPARE(again.programScale(), 100);
}

void TestSettings::the_window_is_remembered_to_begin_with_and_can_be_turned_off()
{
    Settings settings;
    QCOMPARE(settings.rememberTheWindow(), true);
    settings.setRememberTheWindow(false);
    QCOMPARE(settings.rememberTheWindow(), false);
}

void TestSettings::the_update_check_is_daily_to_begin_with()
{
    // Daily, and the person can say Never (16.8.2).
    Settings settings;
    QCOMPARE(settings.howOftenToCheck(), HowOftenToCheck::Daily);
    settings.setHowOftenToCheck(HowOftenToCheck::Never);
    QCOMPARE(settings.howOftenToCheck(), HowOftenToCheck::Never);
}

void TestSettings::the_time_of_the_last_answered_check_comes_back_as_it_went_in()
{
    Settings settings;
    QVERIFY(!settings.whenTheLastCheckWasAnswered().isValid()); // never checked

    const QDateTime when = QDateTime::fromSecsSinceEpoch(1700000000);
    settings.setWhenTheLastCheckWasAnswered(when);
    QCOMPARE(settings.whenTheLastCheckWasAnswered(), when);
}

void TestSettings::a_time_that_is_no_time_at_all_counts_as_never_having_checked()
{
    // A file written by hand (16.8.2.1).
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("update/when_the_last_check_was_answered"),
                         QStringLiteral("last Tuesday"));
        written.sync();
    }
    Settings settings;
    QVERIFY(!settings.whenTheLastCheckWasAnswered().isValid());
}

void TestSettings::the_skipped_version_of_the_update_is_remembered()
{
    // So that the automatic check does not offer it again (16.8.5.1).
    Settings settings;
    QVERIFY(settings.theSkippedVersion().isEmpty());
    settings.setTheSkippedVersion(QStringLiteral("1.2.69"));
    QCOMPARE(settings.theSkippedVersion(), QStringLiteral("1.2.69"));
}

void TestSettings::a_player_chosen_without_a_line_is_given_no_line()
{
    // **Only what the person writes is remembered** (13.5.3.3): choosing a
    // player must not quietly make the line we know into a line of theirs.
    Settings settings;
    PlayerWanted chosen;
    chosen.theAssociatedOne = false;
    chosen.program = QStringLiteral("/usr/bin/a-player");
    settings.setThePlayerWanted(chosen);

    QVERIFY2(!settings.thereIsALineFor(QStringLiteral("/usr/bin/a-player")),
             "choosing a player wrote a line nobody had written");
    QVERIFY(!settings.thePlayerWanted().itHasALineOfItsOwn);
}

void TestSettings::the_player_is_the_associated_one_to_begin_with()
{
    // 13.5.1.1, which is the choice that always works.
    Settings settings;
    const PlayerWanted wanted = settings.thePlayerWanted();
    QVERIFY(wanted.theAssociatedOne);
    QVERIFY(wanted.program.isEmpty());
    QVERIFY(wanted.line.isEmpty());
    QVERIFY(!wanted.itHasALineOfItsOwn);
}

void TestSettings::which_player_was_chosen_is_written_and_read_back()
{
    Settings settings;
    PlayerWanted chosen;
    chosen.theAssociatedOne = false;
    chosen.program = QStringLiteral("/usr/bin/a-player");
    chosen.line = QStringLiteral("--at=%seconds% %video%");
    chosen.itHasALineOfItsOwn = true; // the person wrote this one (13.5.3.3)
    settings.setThePlayerWanted(chosen);

    const PlayerWanted read = settings.thePlayerWanted();
    QVERIFY(!read.theAssociatedOne);
    QCOMPARE(read.program, chosen.program);
    QCOMPARE(read.line, chosen.line);
    QVERIFY(read.itHasALineOfItsOwn);
}

void TestSettings::a_chosen_player_with_no_name_is_read_as_the_associated_one()
{
    // A file that says a player is chosen but names none (13.8).
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("videos/the_associated_player"), false);
        written.setValue(QStringLiteral("videos/the_player"), QString());
        written.sync();
    }
    Settings settings;
    QVERIFY(settings.thePlayerWanted().theAssociatedOne);
}

void TestSettings::each_player_keeps_its_own_line_of_words()
{
    // Two players, or two copies of one player in different places, keep
    // their own lines, by the program's whole path (12.7.3.5). A path holds
    // characters that cannot stand in the name of a setting, so none of it
    // ever becomes one.
    Settings settings;
    const QString oneHere = QStringLiteral("/opt/a player/with a space/vlc");
    const QString oneThere = QStringLiteral("/usr/local/bin/vlc");

    settings.setTheLineFor(oneHere, QStringLiteral("--one=%video%"));
    settings.setTheLineFor(oneThere, QStringLiteral("--other=%video%"));

    QCOMPARE(settings.theLineFor(oneHere), QStringLiteral("--one=%video%"));
    QCOMPARE(settings.theLineFor(oneThere), QStringLiteral("--other=%video%"));

    // Written again, the old one is replaced and not kept beside it.
    settings.setTheLineFor(oneHere, QStringLiteral("--mended=%video%"));
    QCOMPARE(settings.theLineFor(oneHere), QStringLiteral("--mended=%video%"));
    QCOMPARE(settings.theLineFor(oneThere), QStringLiteral("--other=%video%"));

    // And Restore defaults on that page forgets every one of them (13.7).
    settings.forgetEveryLine();
    QVERIFY(settings.theLineFor(oneHere).isEmpty());
    QVERIFY(settings.theLineFor(oneThere).isEmpty());
}

void TestSettings::every_radio_button_has_its_own_line()
{
    // **Every radio button of the Videos page has its own line** (12.7.3.5),
    // the owner's word of 17 November 2026: the associated player, each
    // player found by name, and Custom — one line for Custom, whatever
    // program it points at.
    Settings settings;
    const QString vlc = QStringLiteral("/usr/bin/vlc");

    settings.setTheLineFor(kTheLineOfTheAssociatedPlayer, QStringLiteral("--associated %video%"));
    settings.setTheLineFor(vlc, QStringLiteral("--by-name %video%"));
    settings.setTheLineFor(kTheLineOfCustom, QStringLiteral("--custom %video%"));

    // The associated player, which is what this starts as.
    PlayerWanted wanted = settings.thePlayerWanted();
    QVERIFY(wanted.theAssociatedOne);
    QVERIFY(wanted.itHasALineOfItsOwn);
    QCOMPARE(wanted.line, QStringLiteral("--associated %video%"));

    // VLC by its own button.
    PlayerWanted byName;
    byName.theAssociatedOne = false;
    byName.program = vlc;
    settings.setThePlayerWanted(byName);
    wanted = settings.thePlayerWanted();
    QVERIFY(!wanted.itIsCustom);
    QCOMPARE(wanted.line, QStringLiteral("--by-name %video%"));

    // **The same program reached by Custom is the Custom button**, and has
    // the Custom line and not VLC's.
    PlayerWanted custom;
    custom.theAssociatedOne = false;
    custom.itIsCustom = true;
    custom.program = vlc;
    settings.setThePlayerWanted(custom);
    wanted = settings.thePlayerWanted();
    QVERIFY2(wanted.itIsCustom, "Custom came back as a player chosen by name");
    QCOMPARE(wanted.program, vlc);
    QCOMPARE(wanted.line, QStringLiteral("--custom %video%"));

    // Pointed at another program, Custom keeps its one line.
    custom.program = QStringLiteral("/opt/a-new-player/play");
    settings.setThePlayerWanted(custom);
    QCOMPARE(settings.thePlayerWanted().line, QStringLiteral("--custom %video%"));

    // And Restore defaults on that page takes every one of them away (13.7).
    settings.forgetEveryLine();
    QVERIFY(!settings.thereIsALineFor(kTheLineOfTheAssociatedPlayer));
    QVERIFY(!settings.thereIsALineFor(kTheLineOfCustom));
    QVERIFY(!settings.thereIsALineFor(vlc));
}

void TestSettings::a_line_written_empty_is_not_a_line_that_was_never_written()
{
    // An empty line the person wrote on purpose starts the player with the
    // video alone (13.5.3.4); one nobody ever wrote means the line we know
    // is used (12.7.3.3).
    Settings settings;
    const QString player = QStringLiteral("/usr/bin/a-player");
    QVERIFY(!settings.thereIsALineFor(player));

    settings.setTheLineFor(player, QString());
    QVERIFY(settings.thereIsALineFor(player));
    QVERIFY(settings.theLineFor(player).isEmpty());
}

void TestSettings::a_reset_start_skips_the_file_and_leaves_it()
{
    // 5.9: the run is on the defaults, and the file is left exactly as it
    // was — nothing of it is deleted.
    {
        Settings settings;
        settings.setShowTheStatusBar(false);
        settings.setProgramScale(200);
        QVERIFY(settings.writeOutNow());
    }

    QFile onTheDisk(settingsFile());
    QVERIFY(onTheDisk.open(QIODevice::ReadOnly));
    const QByteArray before = onTheDisk.readAll();
    onTheDisk.close();
    QVERIFY(!before.isEmpty());

    {
        Settings reset(Settings::Reading::SkipTheFileAtStartup);

        // Every value is its default, although the file says otherwise.
        QCOMPARE(reset.showTheStatusBar(), true);
        QCOMPARE(reset.programScale(), 100);

        // And the file itself is sound: `--reset` is not a damaged file
        // (13.8), it is a run that did not read a good one.
        QVERIFY(reset.couldBeRead());
    }

    QVERIFY(onTheDisk.open(QIODevice::ReadOnly));
    QCOMPARE(onTheDisk.readAll(), before);
    onTheDisk.close();

    // And an ordinary run after it still finds what was there.
    Settings again;
    QCOMPARE(again.showTheStatusBar(), false);
    QCOMPARE(again.programScale(), 200);
}

void TestSettings::a_reset_run_that_writes_a_line_does_not_bring_the_old_ones_back()
{
    // A `--reset` run shows none of the old lines (5.9), so writing one must
    // not carry the rest of them back into the file behind the person.
    const QString one = QStringLiteral("/usr/bin/one");
    const QString two = QStringLiteral("/usr/bin/two");
    const QString three = QStringLiteral("/usr/bin/three");
    {
        Settings settings;
        settings.setTheLineFor(one, QStringLiteral("--one %video%"));
        settings.setTheLineFor(two, QStringLiteral("--two %video%"));
        QVERIFY(settings.writeOutNow());
    }
    {
        Settings reset(Settings::Reading::SkipTheFileAtStartup);
        QVERIFY(reset.theLineFor(one).isEmpty());
        reset.setTheLineFor(three, QStringLiteral("--three %video%"));
    }

    Settings again;
    QCOMPARE(again.theLineFor(three), QStringLiteral("--three %video%"));
    QVERIFY(again.theLineFor(one).isEmpty());
    QVERIFY(again.theLineFor(two).isEmpty());
}

void TestSettings::a_reset_run_reads_back_what_it_wrote()
{
    // 5.9: `--reset` causes Chrono Viewer to skip reading the settings file
    // at startup — nothing more. What the run itself writes is read back as
    // in any run: a picker resized in a `--reset` run opens at that size the
    // next time, and what the file held at startup stays unread.
    {
        Settings settings;
        settings.setTheGeometryOf(QStringLiteral("open_folder"), QByteArrayLiteral("old"));
        settings.setShowTheStatusBar(false);
        settings.setProgramScale(200);
        settings.setTheLineFor(QStringLiteral("/usr/bin/one"), QStringLiteral("--one %video%"));
        QVERIFY(settings.writeOutNow());
    }

    Settings reset(Settings::Reading::SkipTheFileAtStartup);
    QVERIFY(reset.theGeometryOf(QStringLiteral("open_folder")).isEmpty());
    QCOMPARE(reset.showTheStatusBar(), true);

    reset.setTheGeometryOf(QStringLiteral("open_folder"), QByteArrayLiteral("new"));
    reset.setShowTheStatusBar(false);
    reset.setTheLineFor(QStringLiteral("/usr/bin/two"), QStringLiteral("--two %video%"));
    reset.setTheLineFor(QStringLiteral("/usr/bin/three"), QStringLiteral("--three %video%"));

    QCOMPARE(reset.theGeometryOf(QStringLiteral("open_folder")), QByteArrayLiteral("new"));
    QCOMPARE(reset.showTheStatusBar(), false);
    QCOMPARE(reset.theLineFor(QStringLiteral("/usr/bin/two")), QStringLiteral("--two %video%"));
    QCOMPARE(reset.theLineFor(QStringLiteral("/usr/bin/three")), QStringLiteral("--three %video%"));

    // What this run never wrote is still the file's at startup, unread.
    QCOMPARE(reset.programScale(), 100);
    QVERIFY(reset.theGeometryOf(QStringLiteral("settings")).isEmpty());
}

void TestSettings::the_keys_the_person_set_are_written_and_read_back()
{
    Settings settings;
    QVERIFY(settings.theKeysTheyHaveSet().isEmpty()); // nothing set: chapter 11 stands (13.9)

    TheKeysNow theirs;
    theirs.append({kActionFullScreen, {QKeySequence(Qt::Key_F5), QKeySequence(Qt::Key_F6)}});
    settings.setTheKeysTheyHaveSet(theirs);

    const TheKeysNow read = settings.theKeysTheyHaveSet();
    QCOMPARE(read.size(), 1);
    QCOMPARE(read.first().action, QString(kActionFullScreen));
    QCOMPARE(read.first().keys,
             QList<QKeySequence>({QKeySequence(Qt::Key_F5), QKeySequence(Qt::Key_F6)}));
}

void TestSettings::the_keys_of_chapter_eleven_are_not_written_down()
{
    // Only what the person really changed, so that a key this program
    // changes in a later version reaches everybody who never changed it.
    Settings settings;
    TheKeysNow asTheChapterHasThem = theDefaultsOfChapterEleven();
    settings.setTheKeysTheyHaveSet(asTheChapterHasThem);
    QVERIFY(settings.theKeysTheyHaveSet().isEmpty());

    // The same keys in another order are the same keys.
    TheKeysNow turnedRound;
    turnedRound.append({kActionPreviousPicture, {QKeySequence(Qt::Key_Backspace), QKeySequence(Qt::Key_Left)}});
    settings.setTheKeysTheyHaveSet(turnedRound);
    QVERIFY(settings.theKeysTheyHaveSet().isEmpty());
}

void TestSettings::an_action_emptied_of_every_key_is_written_down_as_empty()
{
    // An action with no keys at all is allowed, and is how a person
    // switches a key off deliberately (11.1.3).
    Settings settings;
    TheKeysNow theirs;
    theirs.append({kActionQuit, {}});
    settings.setTheKeysTheyHaveSet(theirs);

    const TheKeysNow read = settings.theKeysTheyHaveSet();
    QCOMPARE(read.size(), 1);
    QCOMPARE(read.first().action, QString(kActionQuit));
    QVERIFY(read.first().keys.isEmpty());

    // And Restore defaults on that page forgets it (13.5.5.3).
    settings.forgetEveryKeyTheySet();
    QVERIFY(settings.theKeysTheyHaveSet().isEmpty());
}

void TestSettings::a_key_of_an_action_this_version_has_not_got_is_left_alone()
{
    // A name from a newer version, or one written by hand (13.8).
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("keys/make_the_tea"), QStringLiteral("Ctrl+T"));
        written.sync();
    }
    Settings settings;
    QVERIFY(settings.theKeysTheyHaveSet().isEmpty());
}

void TestSettings::how_many_recent_are_kept_is_the_persons_own_number()
{
    Settings settings;

    // Ten is what a machine that has never run this program starts with.
    QCOMPARE(settings.howManyRecentAreKept(), Settings::kRecentKeptToBeginWith);

    settings.setHowManyRecentAreKept(25);
    QCOMPARE(settings.howManyRecentAreKept(), 25);

    // **None at all is a real answer**, and not the same as turning the
    // list off: the list is kept, and holds nothing.
    settings.setHowManyRecentAreKept(0);
    QCOMPARE(settings.howManyRecentAreKept(), 0);

    Settings again;
    QCOMPARE(again.howManyRecentAreKept(), 0);
}

void TestSettings::a_number_of_recent_outside_what_the_page_offers_falls_back_to_ten()
{
    // A file written by hand, or by a version that offered more (13.8).
    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("view/how_many_recent_are_kept"), 5000);
        written.sync();
    }
    Settings tooMany;
    QCOMPARE(tooMany.howManyRecentAreKept(), Settings::kRecentKeptToBeginWith);

    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("view/how_many_recent_are_kept"), QStringLiteral("ten"));
        written.sync();
    }
    Settings notANumber;
    QCOMPARE(notANumber.howManyRecentAreKept(), Settings::kRecentKeptToBeginWith);

    {
        QSettings written(settingsFile(), QSettings::IniFormat);
        written.setValue(QStringLiteral("view/how_many_recent_are_kept"), -3);
        written.sync();
    }
    Settings belowNone;
    QCOMPARE(belowNone.howManyRecentAreKept(), Settings::kRecentKeptToBeginWith);
}

void TestSettings::turning_the_number_down_cuts_the_list_when_it_is_written()
{
    Settings settings;
    QStringList ten;
    for (int i = 0; i < 10; ++i)
        ten << QStringLiteral("/pictures/%1.png").arg(i);
    settings.setRecentPictures(ten);
    QCOMPARE(settings.recentPictures().size(), 10);

    // **The list is kept whole while the number is tried** in Settings, so a
    // number cancelled loses nothing (application-requirements.md 5.2); it
    // is cut when it is written, at the close.
    settings.setHowManyRecentAreKept(3);
    QCOMPARE(settings.recentPictures().size(), 10);
    settings.setRecentPictures(ten);
    QCOMPARE(settings.recentPictures().size(), 3);
    QCOMPARE(settings.recentPictures().first(), ten.first());
}

void TestSettings::loop_images_is_off_to_begin_with()
{
    Settings settings;
    QVERIFY(!settings.loopImages());

    settings.setLoopImages(true);
    QVERIFY(settings.loopImages());

    Settings again;
    QVERIFY(again.loopImages());
}

void TestSettings::the_strip_starts_not_showing_and_is_remembered()
{
    // **Not showing to begin with, and remembered** (9.10.2, 13.9).
    Settings settings;
    QVERIFY(!settings.showTheStrip());
    settings.setShowTheStrip(true);
    Settings again;
    QVERIFY(again.showTheStrip());
    again.setShowTheStrip(false);
    Settings third;
    QVERIFY(!third.showTheStrip());
}

void TestSettings::the_slideshow_page_starts_as_13_4_1_says_and_is_remembered()
{
    // **What the Slideshow page starts as** (13.4.1): five seconds, Loop on,
    // Fade for half a second, full screen, the screen kept awake, and the
    // three texts off in their own corners.
    Settings settings;
    const SlideshowSettings first = settings.slideshow();
    QCOMPARE(first.seconds, 5);
    QVERIFY(first.loop);
    QCOMPARE(first.transition, Transition::Fade);
    QCOMPARE(first.transitionMilliseconds, 500);
    QVERIFY(first.startInFullScreen);
    QVERIFY(first.keepTheScreenAwake);
    QVERIFY(!first.countdown.shown && !first.fileName.shown && !first.details.shown);
    QCOMPARE(first.countdown.corner, Corner::TopRight);
    QCOMPARE(first.fileName.corner, Corner::BottomLeft);
    QCOMPARE(first.details.corner, Corner::BottomRight);
    QCOMPARE(first.fileName.colour, QColor(Qt::white));
    QCOMPARE(first.fileName.pointSize, 16);
    QVERIFY(first.fileName.shadow && !first.fileName.outline);
    QCOMPARE(first.fit.mode, FitMode::Contain);
    QCOMPARE(first.fit.background, QColor(Qt::black));
    QCOMPARE(first.fit.maxZoom, 40);
    QCOMPARE(first.fit.maxStretch, 20);
    QCOMPARE(first.fit.maxGap, 0);
    QCOMPARE(first.fit.anchor, 33);
    QCOMPARE(first.countdown.opacity, 100);
    QCOMPARE(first.fileName.opacity, 100);
    QCOMPARE(first.details.opacity, 100);
    QCOMPARE(first.pauseMarkOpacity, 100);

    SlideshowSettings chosen;
    chosen.seconds = 42;
    chosen.loop = false;
    chosen.transition = Transition::Blinds;
    chosen.transitionMilliseconds = 1700;
    chosen.startInFullScreen = false;
    chosen.keepTheScreenAwake = false;
    chosen.details.shown = true;
    chosen.details.corner = Corner::TopCenter;
    chosen.details.typeface = QStringLiteral("Some Typeface");
    chosen.details.colour = QColor(0x12, 0x34, 0x56);
    chosen.details.pointSize = 30;
    chosen.details.weight = QFont::Bold;
    chosen.details.shadow = false;
    chosen.details.outline = true;
    chosen.fit.mode = FitMode::Intelligent;
    chosen.fit.maxZoom = 75;
    chosen.fit.maxStretch = 5;
    chosen.fit.maxGap = 12;
    chosen.fit.anchor = 50;
    chosen.fit.background = QColor(0x20, 0x30, 0x40);
    chosen.details.opacity = 35;
    chosen.pauseMarkOpacity = 0;
    settings.setSlideshow(chosen);
    Settings again;
    QVERIFY(again.slideshow() == chosen);
}

void TestSettings::a_slideshow_setting_no_page_offers_falls_back()
{
    // **A value of the wrong kind, or outside what the page offers, is what
    // it starts as** (13.8).
    {
        QSettings file(settingsFile(), QSettings::IniFormat);
        file.setValue(QStringLiteral("slideshow/seconds"), 0);
        file.setValue(QStringLiteral("slideshow/transition"), QStringLiteral("explode"));
        file.setValue(QStringLiteral("slideshow/transition_milliseconds"), 99999);
        file.setValue(QStringLiteral("slideshow/countdown/corner"), QStringLiteral("middle"));
        file.setValue(QStringLiteral("slideshow/countdown/colour"), QStringLiteral("not a colour"));
        file.setValue(QStringLiteral("slideshow/countdown/size"), 500);
        file.setValue(QStringLiteral("slideshow/countdown/weight"), 123);
        file.setValue(QStringLiteral("slideshow/loop"), QStringLiteral("perhaps"));
        file.setValue(QStringLiteral("slideshow/fit_mode"), QStringLiteral("stretchy"));
        file.setValue(QStringLiteral("slideshow/max_zoom"), 500);
        file.setValue(QStringLiteral("slideshow/max_gap"), 51);
        file.setValue(QStringLiteral("slideshow/anchor"), -1);
        file.setValue(QStringLiteral("slideshow/background"), QStringLiteral("nope"));
        file.setValue(QStringLiteral("slideshow/countdown/opacity"), 150);
        file.setValue(QStringLiteral("slideshow/pause_mark_opacity"), QStringLiteral("half"));
    }
    Settings settings;
    const SlideshowSettings read = settings.slideshow();
    const SlideshowSettings toBeginWith;
    QVERIFY(read == toBeginWith);
}

void TestSettings::the_thumbnails_page_starts_as_13_4_says_and_is_remembered()
{
    // Large icons, the Dimensions column off, names on, 512 MB (13.4).
    Settings settings;
    QCOMPARE(settings.folderShape(), FolderShape::LargeIcons);
    QVERIFY(!settings.showTheDimensions());
    QVERIFY(settings.namesUnderTheThumbnails());
    QCOMPARE(settings.thumbnailCacheMegabytes(), 512);
    QVERIFY(settings.theColumnsOfDetails().isEmpty());

    settings.setFolderShape(FolderShape::Details);
    settings.setShowTheDimensions(true);
    settings.setNamesUnderTheThumbnails(false);
    settings.setThumbnailCacheMegabytes(1024);
    settings.setTheColumnsOfDetails(QByteArray("columns"));

    Settings again;
    QCOMPARE(again.folderShape(), FolderShape::Details);
    QVERIFY(again.showTheDimensions());
    QVERIFY(!again.namesUnderTheThumbnails());
    QCOMPARE(again.thumbnailCacheMegabytes(), 1024);
    QCOMPARE(again.theColumnsOfDetails(), QByteArray("columns"));

    // **Held to what the page offers**: 128 MB to 2 GB (13.4).
    again.setThumbnailCacheMegabytes(5);
    QCOMPARE(again.thumbnailCacheMegabytes(), 128);
    again.setThumbnailCacheMegabytes(99999);
    QCOMPARE(again.thumbnailCacheMegabytes(), 2048);
}

void TestSettings::include_sub_folders_is_off_to_begin_with()
{
    Settings settings;
    QVERIFY(!settings.includeSubFolders());

    settings.setIncludeSubFolders(true);
    QVERIFY(settings.includeSubFolders());

    Settings again;
    QVERIFY(again.includeSubFolders());
}

void TestSettings::the_last_folder_picked_is_remembered()
{
    Settings settings;
    QVERIFY(settings.theLastFolderPicked().isEmpty());

    settings.setTheLastFolderPicked(QStringLiteral("/pictures/holiday"));

    // It outlives the run: started from the menu with no picture open,
    // the picker has nothing else to go on.
    Settings again;
    QCOMPARE(again.theLastFolderPicked(), QStringLiteral("/pictures/holiday"));
}

void TestSettings::every_window_keeps_its_own_place_under_its_own_name()
{
    Settings settings;
    QVERIFY(settings.theGeometryOf(QStringLiteral("settings")).isEmpty());

    const QByteArray oneWindow("the settings window as it was left");
    const QByteArray another("the picker as it was left");
    settings.setTheGeometryOf(QStringLiteral("settings"), oneWindow);
    settings.setTheGeometryOf(QStringLiteral("open_folder"), another);

    // **One window never reads another's place**, which is the whole point
    // of the name.
    Settings again;
    QCOMPARE(again.theGeometryOf(QStringLiteral("settings")), oneWindow);
    QCOMPARE(again.theGeometryOf(QStringLiteral("open_folder")), another);
    QVERIFY(again.theGeometryOf(QStringLiteral("about")).isEmpty());

    // A window with no name of its own is not remembered, rather than
    // every such window sharing one place.
    settings.setTheGeometryOf(QString(), oneWindow);
    QVERIFY(settings.theGeometryOf(QString()).isEmpty());
}

void TestSettings::the_folder_a_player_was_taken_from_is_remembered_on_its_own()
{
    Settings settings;
    QVERIFY(settings.theLastProgramFolder().isEmpty());

    settings.setTheLastProgramFolder(QStringLiteral("/opt/a-player"));

    // **Its own place, not the picture folder's.** Browse on the Videos
    // page opens where this person keeps their players, which has nothing
    // to do with where their pictures are.
    settings.setTheLastFolderPicked(QStringLiteral("/pictures/holiday"));

    Settings again;
    QCOMPARE(again.theLastProgramFolder(), QStringLiteral("/opt/a-player"));
    QCOMPARE(again.theLastFolderPicked(), QStringLiteral("/pictures/holiday"));
}

void TestSettings::the_settings_are_a_file_and_never_the_registry()
{
    // **A file on both systems** (13.2), by the owner's word of
    // 17 November 2026: on Windows the machine's own place would be the
    // registry, where nobody can see them, copy them, carry them to the
    // other machine or delete them without a registry tool.
    //
    // The program says so in `main.cpp` before anything opens them; this
    // asks what that answer gives, with the environment's own file out of
    // the way so that the real place is the one being asked about.
    qunsetenv(Settings::settingsFileVariable());

    const QSettings::Format wasTheDefault = QSettings::defaultFormat();
    QSettings::setDefaultFormat(QSettings::IniFormat);

    QSettings asTheProgramOpensThem;
    QCOMPARE(asTheProgramOpensThem.format(), QSettings::IniFormat);

    const QString where = asTheProgramOpensThem.fileName();
    QVERIFY2(!where.isEmpty(), "the settings have no file at all");
    QVERIFY2(where.endsWith(QStringLiteral(".ini")), qPrintable(where));
    QVERIFY2(!where.startsWith(QStringLiteral("\\HKEY")), qPrintable(where));

    QSettings::setDefaultFormat(wasTheDefault);
    qputenv(Settings::settingsFileVariable(), settingsFile().toUtf8());
}

QTEST_GUILESS_MAIN(TestSettings)

#include "test_settings.moc"
