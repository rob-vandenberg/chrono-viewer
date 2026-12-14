# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Viewer, a picture viewer.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU Affero General Public License version 3 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
# General Public License for more details.
#
# You should have received a copy of the GNU Affero General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.

# --- Version ------------------------------------------------------------
# tests/unit/CMakeLists.txt 2.0.81

# --- Version history ----------------------------------------------------
# v2.0.81: The shared CAboutBox in place of the own About box; test_license_path
# v2.0.77: test_qt_arguments
# v2.0.74: The shared look in every test, the restart test, a screen of 1920 x 1080 for every test
# v1.2.70: The parts of the About box built into the tests that use it
# v1.2.68: The update of Chrono IP Scanner, its box, and the About box of Chrono Vault with the licence built in
# v1.0.20: The slideshow's background color and its four fit modes
# v1.0.19: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
# v1.0.18: The grid of the three icon views, rows of their own height
# v1.0.17: The strip under the picture (9.10)
# v1.0.16: The folder view, the thumbnail cache and maker, and the sizes in pixels
# v1.0.15: Saving a turn, and the JPEG library
# v1.0.14: The languages, and their test
# v1.0.13: The test that every string is translatable
# v1.0.12: The test of --which-can-be-read
# v1.0.11: The places a picker shows
# v1.0.10: Qt's D-Bus, for the desktop's own Open with dialog
# v1.0.9: The video mark, and the sheet the tests share
# v1.0.8: The pickers, the folders below, every player on the machine, and the windows that remember
# v1.0.7: The settings window, the scale, the keys, the line of words and the update check
# v1.0.6: The double-click that starts the video: the sheet lookup and the video start
# v1.0.5: The line of text over the picture
# v1.0.4: The two classes carried over, and zlib for the sheet reader
# v1.0.3: The tests are given the version, as the program is
# v1.0.2: The theme
# v1.0.1: The folder, its order, the store and the edges of the picture
# v1.0.0: Initial release

find_package(Qt6 6.8 REQUIRED COMPONENTS Test Concurrent)
if(NOT WIN32)
    find_package(Qt6 6.8 REQUIRED COMPONENTS DBus)
endif()

# **The folder view and what it stands on** (chapter 9), which every test
# of a window that holds it compiles in.
# The look of every Chrono program: its scale, theme, icons, language switch
# and message box (application-requirements.md 9.3, 10.3).
set(CHRONO_VIEWER_LOOK_SOURCES
    ${CMAKE_SOURCE_DIR}/src/c_message_box.cpp
    ${CMAKE_SOURCE_DIR}/src/exact_font.cpp
    ${CMAKE_SOURCE_DIR}/src/indented_menu_style.cpp
    ${CMAKE_SOURCE_DIR}/src/language_switch.cpp
    ${CMAKE_SOURCE_DIR}/src/program_scale.cpp
    ${CMAKE_SOURCE_DIR}/src/scaled_sizes.cpp
    ${CMAKE_SOURCE_DIR}/src/scaled_style.cpp
    ${CMAKE_SOURCE_DIR}/src/theme.cpp
    ${CMAKE_SOURCE_DIR}/src/theme_painter.cpp
    ${CMAKE_SOURCE_DIR}/src/toolbar_icon.cpp
    ${CMAKE_SOURCE_DIR}/src/settings_page.cpp
)

set(CHRONO_VIEWER_FOLDER_VIEW_SOURCES
    ${CMAKE_SOURCE_DIR}/src/folder_model.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_view.cpp
    ${CMAKE_SOURCE_DIR}/src/thumbnail_rows.cpp
    ${CMAKE_SOURCE_DIR}/src/pixel_sizes.cpp
    ${CMAKE_SOURCE_DIR}/src/thumbnail_cache.cpp
    ${CMAKE_SOURCE_DIR}/src/thumbnail_maker.cpp
    ${CMAKE_SOURCE_DIR}/src/thumbnail_strip.cpp
    ${CMAKE_SOURCE_DIR}/src/data_size.cpp
)

# No test takes longer than twenty seconds, and none of them needs a screen
# (OR-11).
function(chrono_viewer_test name)
    add_executable(${name} ${name}.cpp ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_link_libraries(${name} PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Network
        Qt6::Concurrent
        Qt6::Test
        $<$<NOT:$<BOOL:${WIN32}>>:Qt6::DBus>
    )
    # The version, as the program itself is given it (CPP-2), so that a test
    # can expect the same title the person sees.
    target_compile_definitions(${name} PRIVATE
        CHRONO_VIEWER_VERSION="${PROJECT_VERSION}"
    )

    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        TIMEOUT 20
        # A screen of 1920 x 1080, so that no window is held back by a
        # small screen (application-requirements.md 10.8).
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_CURRENT_SOURCE_DIR}/screen-1920x1080.json;CHRONO_VIEWER_CONNECTION_NAME=chrono-viewer-test"
    )
endfunction()

chrono_viewer_test(test_settings
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

# How large the program draws itself (6.9).
chrono_viewer_test(test_program_scale
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

# The keys of chapter 11, which the person can change (11.1).
chrono_viewer_test(test_shortcuts ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp)

# Qt is given -nograb, and the program's own arguments are read without it (C++ rule L-9).
chrono_viewer_test(test_qt_arguments ${CMAKE_SOURCE_DIR}/src/qt_arguments.cpp)

# The line of words a player is given (12.7.3).
chrono_viewer_test(test_player_line
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
)

# **The update** (16.8): what is found on GitHub, the updater, and its box.
# Nothing of them reaches the network, downloads or installs (OR-11).
set(CHRONO_VIEWER_UPDATE_SOURCES
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CMAKE_SOURCE_DIR}/src/updater.cpp
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)
chrono_viewer_test(test_update_check ${CHRONO_VIEWER_UPDATE_SOURCES})
chrono_viewer_test(test_update_available_dialog
    ${CHRONO_VIEWER_UPDATE_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/update_available_dialog.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

chrono_viewer_test(test_theme
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

# The one restart, its helper and the factory reset (application-requirements.md 11.5, 12.2).
chrono_viewer_test(test_program_restart
    ${CMAKE_SOURCE_DIR}/src/program_restart.cpp
    ${CMAKE_SOURCE_DIR}/src/thumbnail_cache.cpp
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

chrono_viewer_test(test_window_geometry ${CMAKE_SOURCE_DIR}/src/window_geometry.cpp)

chrono_viewer_test(test_single_instance
    ${CMAKE_SOURCE_DIR}/src/single_instance.cpp
    ${CMAKE_SOURCE_DIR}/src/start_request.cpp
)

chrono_viewer_test(test_start_request ${CMAKE_SOURCE_DIR}/src/start_request.cpp)

chrono_viewer_test(test_image_limits ${CMAKE_SOURCE_DIR}/src/image_limits.cpp)

chrono_viewer_test(test_image_loader
    ${CMAKE_SOURCE_DIR}/src/image_loader.cpp
    ${CMAKE_SOURCE_DIR}/src/image_limits.cpp
    ${CMAKE_SOURCE_DIR}/src/decode_budget.cpp
    ${CMAKE_SOURCE_DIR}/src/picture_store.cpp
)

chrono_viewer_test(test_display_text ${CMAKE_SOURCE_DIR}/src/display_text.cpp)

chrono_viewer_test(test_folder_order ${CMAKE_SOURCE_DIR}/src/folder_order.cpp)

# The folder view of chapter 9: the cache on disk, the threads that make the
# thumbnails, the sizes in pixels, and the view itself.
chrono_viewer_test(test_thumbnail_cache ${CMAKE_SOURCE_DIR}/src/thumbnail_cache.cpp)
chrono_viewer_test(test_thumbnail_maker
    ${CMAKE_SOURCE_DIR}/src/thumbnail_maker.cpp
    ${CMAKE_SOURCE_DIR}/src/thumbnail_cache.cpp
    ${CMAKE_SOURCE_DIR}/src/image_limits.cpp
    ${CMAKE_SOURCE_DIR}/src/decode_budget.cpp
)
chrono_viewer_test(test_pixel_sizes
    ${CMAKE_SOURCE_DIR}/src/pixel_sizes.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
)
chrono_viewer_test(test_folder_view
    ${CHRONO_VIEWER_FOLDER_VIEW_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/display_text.cpp
    ${CMAKE_SOURCE_DIR}/src/image_limits.cpp
    ${CMAKE_SOURCE_DIR}/src/decode_budget.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

# The grid of the three icon views, rows of their own height (9.2.1).
chrono_viewer_test(test_thumbnail_rows ${CMAKE_SOURCE_DIR}/src/thumbnail_rows.cpp)

# The strip under the picture (9.10).
chrono_viewer_test(test_thumbnail_strip
    ${CHRONO_VIEWER_FOLDER_VIEW_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/display_text.cpp
    ${CMAKE_SOURCE_DIR}/src/image_limits.cpp
    ${CMAKE_SOURCE_DIR}/src/decode_budget.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

chrono_viewer_test(test_folder
    ${CMAKE_SOURCE_DIR}/src/folder.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
)

chrono_viewer_test(test_folder_lister
    ${CMAKE_SOURCE_DIR}/src/folder_lister.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
)

chrono_viewer_test(test_view_scale ${CMAKE_SOURCE_DIR}/src/view_scale.cpp)

chrono_viewer_test(test_edge_bands ${CMAKE_SOURCE_DIR}/src/edge_bands.cpp)

chrono_viewer_test(test_image_view
    ${CMAKE_SOURCE_DIR}/src/image_view.cpp
    ${CMAKE_SOURCE_DIR}/src/slide_fit.cpp
    ${CMAKE_SOURCE_DIR}/src/edge_bands.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
)

chrono_viewer_test(test_picture_store
    ${CMAKE_SOURCE_DIR}/src/picture_store.cpp
    ${CMAKE_SOURCE_DIR}/src/decode_budget.cpp
)

# The two classes carried over (12.5), with their own tests ported to Qt Test
# (18.2.1). The sheet reader needs zlib, because the block behind a sheet is
# packed (3.2.1).
chrono_viewer_test(test_sheet_block ${CMAKE_SOURCE_DIR}/src/sheet_block.cpp)
target_link_libraries(test_sheet_block PRIVATE ZLIB::ZLIB)

chrono_viewer_test(test_video_player ${CMAKE_SOURCE_DIR}/src/video_player.cpp)

# The double-click of chapter 12: the reading of the block away from the
# window, and the looking for the video and the starting of the player.
chrono_viewer_test(test_sheet_lookup
    ${CMAKE_SOURCE_DIR}/src/sheet_lookup.cpp
    ${CMAKE_SOURCE_DIR}/src/sheet_block.cpp
)
target_link_libraries(test_sheet_lookup PRIVATE ZLIB::ZLIB)

chrono_viewer_test(test_video_start
    ${CMAKE_SOURCE_DIR}/src/video_start.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
)

# The settings window and the Keyboard shortcuts page (chapter 13).
chrono_viewer_test(test_settings_window
    ${CMAKE_SOURCE_DIR}/src/settings_window.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_page.cpp
    ${CMAKE_SOURCE_DIR}/src/thumbnail_cache.cpp
    ${CMAKE_SOURCE_DIR}/src/players_here.cpp
    ${CMAKE_SOURCE_DIR}/src/file_pickers.cpp
    ${CMAKE_SOURCE_DIR}/src/places_here.cpp
    ${CMAKE_SOURCE_DIR}/src/remembered_window.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts_page.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/file_types.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_lister.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/program_restart.cpp
    ${CMAKE_SOURCE_DIR}/src/updater.cpp
    ${CMAKE_SOURCE_DIR}/src/data_size.cpp
)

chrono_viewer_test(test_places_here
    ${CMAKE_SOURCE_DIR}/src/places_here.cpp
    ${CMAKE_SOURCE_DIR}/src/this_pc.cpp
)

chrono_viewer_test(test_message_line
    ${CMAKE_SOURCE_DIR}/src/message_line.cpp
    ${CMAKE_SOURCE_DIR}/src/display_text.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)

chrono_viewer_test(test_main_window
    ${CMAKE_SOURCE_DIR}/src/main_window.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_layers.cpp
    ${CMAKE_SOURCE_DIR}/src/picture_details.cpp
    ${CHRONO_VIEWER_FOLDER_VIEW_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/video_mark.cpp
    ${CMAKE_SOURCE_DIR}/src/players_here.cpp
    ${CMAKE_SOURCE_DIR}/src/file_pickers.cpp
    ${CMAKE_SOURCE_DIR}/src/places_here.cpp
    ${CMAKE_SOURCE_DIR}/src/remembered_window.cpp
    ${CMAKE_SOURCE_DIR}/src/save_turn.cpp
    ${CMAKE_SOURCE_DIR}/src/jpeg_turn.cpp
    ${CMAKE_SOURCE_DIR}/src/settings_window.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_page.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts_page.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/file_types.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CMAKE_SOURCE_DIR}/src/updater.cpp
    ${CMAKE_SOURCE_DIR}/src/update_available_dialog.cpp
    ${CMAKE_SOURCE_DIR}/src/c_about_box.cpp
    ${CMAKE_SOURCE_DIR}/src/license_path.cpp
    ${CMAKE_SOURCE_DIR}/src/main_window_updates.cpp
    ${CMAKE_SOURCE_DIR}/src/message_line.cpp
    ${CMAKE_SOURCE_DIR}/src/sheet_lookup.cpp
    ${CMAKE_SOURCE_DIR}/src/sheet_block.cpp
    ${CMAKE_SOURCE_DIR}/src/video_start.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/decode_budget.cpp
    ${CMAKE_SOURCE_DIR}/src/edge_bands.cpp
    ${CMAKE_SOURCE_DIR}/src/folder.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_lister.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/picture_store.cpp
    ${CMAKE_SOURCE_DIR}/src/image_view.cpp
    ${CMAKE_SOURCE_DIR}/src/slide_fit.cpp
    ${CMAKE_SOURCE_DIR}/src/image_loader.cpp
    ${CMAKE_SOURCE_DIR}/src/image_limits.cpp
    ${CMAKE_SOURCE_DIR}/src/display_text.cpp
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/start_request.cpp
    ${CMAKE_SOURCE_DIR}/src/window_geometry.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/program_restart.cpp
    ${CMAKE_SOURCE_DIR}/src/data_size.cpp
)
# The window now reads the block behind a sheet, which is packed (3.2.1).
target_link_libraries(test_main_window PRIVATE ZLIB::ZLIB)
# The program's icon and the licence, built in as the program has them (16.5).
qt_add_resources(CHRONO_VIEWER_TEST_RESOURCES ${CMAKE_SOURCE_DIR}/packaging/chrono-viewer.qrc)
target_sources(test_main_window PRIVATE ${CHRONO_VIEWER_TEST_RESOURCES})

# Every program on this machine that opens a video (13.5.1.2).
chrono_viewer_test(test_players_here
    ${CMAKE_SOURCE_DIR}/src/players_here.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
)

# Every window of the program comes back where it was left (6.6.1.1), and
# the pickers that are Qt's own and not the desktop's.
chrono_viewer_test(test_license_path
    ${CMAKE_SOURCE_DIR}/src/license_path.cpp
)

chrono_viewer_test(test_remembered_window
    ${CMAKE_SOURCE_DIR}/src/remembered_window.cpp
    ${CMAKE_SOURCE_DIR}/src/file_pickers.cpp
    ${CMAKE_SOURCE_DIR}/src/places_here.cpp
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)
chrono_viewer_test(test_which_can_be_read ${CMAKE_SOURCE_DIR}/src/which_can_be_read.cpp)

# Every string the person can see goes through the translation call (16.7, 18.10).
chrono_viewer_test(test_every_string_translatable
    ${CMAKE_SOURCE_DIR}/src/main_window.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_layers.cpp
    ${CMAKE_SOURCE_DIR}/src/picture_details.cpp
    ${CHRONO_VIEWER_FOLDER_VIEW_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/video_mark.cpp
    ${CMAKE_SOURCE_DIR}/src/players_here.cpp
    ${CMAKE_SOURCE_DIR}/src/file_pickers.cpp
    ${CMAKE_SOURCE_DIR}/src/places_here.cpp
    ${CMAKE_SOURCE_DIR}/src/remembered_window.cpp
    ${CMAKE_SOURCE_DIR}/src/save_turn.cpp
    ${CMAKE_SOURCE_DIR}/src/jpeg_turn.cpp
    ${CMAKE_SOURCE_DIR}/src/settings_window.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_page.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts_page.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/file_types.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CMAKE_SOURCE_DIR}/src/updater.cpp
    ${CMAKE_SOURCE_DIR}/src/update_available_dialog.cpp
    ${CMAKE_SOURCE_DIR}/src/c_about_box.cpp
    ${CMAKE_SOURCE_DIR}/src/license_path.cpp
    ${CMAKE_SOURCE_DIR}/src/main_window_updates.cpp
    ${CMAKE_SOURCE_DIR}/src/message_line.cpp
    ${CMAKE_SOURCE_DIR}/src/sheet_lookup.cpp
    ${CMAKE_SOURCE_DIR}/src/sheet_block.cpp
    ${CMAKE_SOURCE_DIR}/src/video_start.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/decode_budget.cpp
    ${CMAKE_SOURCE_DIR}/src/edge_bands.cpp
    ${CMAKE_SOURCE_DIR}/src/folder.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_lister.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/picture_store.cpp
    ${CMAKE_SOURCE_DIR}/src/image_view.cpp
    ${CMAKE_SOURCE_DIR}/src/slide_fit.cpp
    ${CMAKE_SOURCE_DIR}/src/image_loader.cpp
    ${CMAKE_SOURCE_DIR}/src/image_limits.cpp
    ${CMAKE_SOURCE_DIR}/src/display_text.cpp
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/start_request.cpp
    ${CMAKE_SOURCE_DIR}/src/window_geometry.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
    ${CMAKE_SOURCE_DIR}/src/program_restart.cpp
    ${CMAKE_SOURCE_DIR}/src/data_size.cpp
)
target_link_libraries(test_every_string_translatable PRIVATE ZLIB::ZLIB)
# The words gathered for the translator, which the test holds the pickers to.
target_compile_definitions(test_every_string_translatable PRIVATE
    CHRONO_VIEWER_GATHERED_WORDS="${CMAKE_SOURCE_DIR}/translations/chrono-viewer.ts")

# The languages that ship and the one a person starts with (13.3).
chrono_viewer_test(test_languages
    ${CMAKE_SOURCE_DIR}/src/settings.cpp
    ${CMAKE_SOURCE_DIR}/src/appearance.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
    ${CMAKE_SOURCE_DIR}/src/folder_order.cpp
    ${CMAKE_SOURCE_DIR}/src/view_scale.cpp
    ${CMAKE_SOURCE_DIR}/src/player_line.cpp
    ${CMAKE_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_SOURCE_DIR}/src/shortcuts.cpp
    ${CMAKE_SOURCE_DIR}/src/update_check.cpp
    ${CHRONO_VIEWER_LOOK_SOURCES}
)
# With the languages inside it, as the program has them (2.12).
chrono_viewer_add_the_languages(test_languages)
chrono_viewer_add_the_languages(test_settings_window)
chrono_viewer_add_the_languages(test_main_window)

# Saving a turn into the picture, and the JPEG turned without loss (7.12, 18.4.3).
chrono_viewer_test(test_jpeg_turn ${CMAKE_SOURCE_DIR}/src/jpeg_turn.cpp)
chrono_viewer_test(test_save_turn
    ${CMAKE_SOURCE_DIR}/src/save_turn.cpp
    ${CMAKE_SOURCE_DIR}/src/jpeg_turn.cpp
    ${CMAKE_SOURCE_DIR}/src/sheet_block.cpp
)
target_link_libraries(test_save_turn PRIVATE ZLIB::ZLIB)

# Every test that compiles the JPEG turn links the JPEG library, and waits for
# it where it is built from its own source.
foreach(chrono_viewer_with_jpeg IN ITEMS test_jpeg_turn test_save_turn test_main_window
        test_every_string_translatable)
    target_link_libraries(${chrono_viewer_with_jpeg} PRIVATE JPEG::JPEG)
    if(TARGET chrono_viewer_jpeg_build)
        add_dependencies(${chrono_viewer_with_jpeg} chrono_viewer_jpeg_build)
    endif()
endforeach()

chrono_viewer_test(test_picture_details ${CMAKE_SOURCE_DIR}/src/picture_details.cpp)

chrono_viewer_test(test_slideshow
    ${CMAKE_SOURCE_DIR}/src/slideshow.cpp
    ${CMAKE_SOURCE_DIR}/src/slide_fit.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_layers.cpp
    ${CMAKE_SOURCE_DIR}/src/slideshow_settings.cpp
)
