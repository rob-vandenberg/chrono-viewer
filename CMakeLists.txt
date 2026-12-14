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

cmake_minimum_required(VERSION 3.21)

project(chrono-viewer VERSION 2.0.81 LANGUAGES CXX)

# --- Version ------------------------------------------------------------
# CMakeLists.txt 2.0.81

# --- Version history ----------------------------------------------------
# v2.0.81: Version 2.0.81: the About window is the shared CAboutBox; scroll bars without arrows
# v2.0.80: Version 2.0.80: scroll bars as the application requirements style them
# v2.0.79: Version 2.0.79: the Check Now answer measured at its real width
# v2.0.78: Version 2.0.78: a check for updates is no pending change; Page Up and Page Down in Settings
# v2.0.77: Version 2.0.77: qt_arguments.cpp, -nograb for Qt
# v2.0.76: Version 2.0.76: the Keyboard shortcuts list in one whole frame, the Check Now answer per opening
# v2.0.75: Version 2.0.75: Discard alone on the left of Unsaved changes, Apply only on a real difference
# v2.0.74: Version 2.0.74: the shared look of Chrono IP Scanner, its sources, the fonts and icon sets, the translations under /i18n, update_translations
# v1.2.73: Version 1.2.73; the icon set follows the program's theme
# v1.2.72: Version 1.2.72, by the owner's word; the application icon is art/chrono-viewer.svg, the Windows icon
#          made from it at every build
# v1.2.71: A copy not installed from a package has no Check for update in the About box
# v1.2.70: The About box of the application requirements 6, with its parts in about_box_parts.cpp
# v1.2.69: The About box measured by what shows, and only the licence file in it
# v1.2.68: The updater of chrono-ip-scanner and the About box of chrono-vault
# v1.2.67: Version 1.2, by the owner's word
# v1.1.59: Escape on the first line, greyed, in the owner's words
# v1.1.58: Full screen toggle, Thumbnails, Thumbnail strip, Slideshow start/pause, Slideshow stop, in that order
# v1.1.57: Escape is fixed and backs out; Full screen toggle, Slideshow start/pause and Slideshow stop
# v1.1.56: Several keys of one action stand one under the other
# v1.1.55: The picture holds the keyboard focus, so the menu bar never keeps Escape
# v1.1.54: Opacity for the three texts and the pause mark; the fit fields inside a border
# v1.1.53: An Intelligent slide with bars above and below stands in the middle
# v1.1.52: The slideshow's background color and its four fit modes
# v1.1.51: The largest font size is 144 points
# v1.1.50: Paused, a pause mark stands over the picture, and no words are said
# v1.1.49: Space in Thumbnails with nothing selected starts at the first picture
# v1.1.48: The slideshow: Space starts, pauses and resumes it, its page, transitions, texts and details
# v1.1.47: Open folder and Open picture never open in the program's folder; Pictures on Windows when no folder is known
# v1.1.46: Thumbnails: rows as tall as their pictures, on black or white blocks, the shapes read first
# v1.1.45: The Windows setup brings Microsoft's C++ runtime and installs it where the machine's is missing or older
# v1.1.44: Plus and Minus step through the four views in Thumbnails
# v1.1.43: Large icons first again; the pickers open in Details, then as left; the settings row says Thumbnails
# v1.1.42: Play video on Ctrl+Enter, Enter opens in Thumbnails, Thumbnails in the menu, Details first
# v1.1.41: The strip under the picture: T, its own room in a window, over the picture in full screen
# v1.1.40: The folder view: four shapes, Details, Dimensions, the thumbnail cache and the Thumbnails page
# v1.1.39: Network paths in a sheet opened, backslashes for the player on Windows, three seconds; no icon entries
# v1.1.38: A language switches at once; US English primary, UK English a translation; Open with shows the icon
# v1.1.37: Dutch inside the program, Qt's own Dutch words with it
# v1.1.36: Every text of the program gathered for the translator, and the Dutch translation
# v1.1.35: Sub-folders only for the folder chosen in Open folder; always in Open with on Windows
# v1.1.34: The Windows program file carries its own icon
# v1.1.33: Video players found through avi, mp4, mpg and mkv; the installer puts the program in Open with
# v1.1.32: The busy mark and the busy pointer while a video player starts
# v1.1.31: Open picture and Open folder: 880 by 640, their own list width and columns, each remembered on its own
# v1.1.30: The list of places in every picker opens as wide as its widest entry
# v1.1.29: --reset skips reading the settings file at startup, and nothing more
# v1.1.28: This PC and the drives in the pickers on Windows, / on Linux, and this_pc.cpp
# v1.1.27: The licences folder in every package, and no pushed file names the assistant's files
# v1.1.26: A folder opened with its sub-folders stays whole, and the play button is as tall as the status bar
# v1.1.25: Save the rotation, the JPEG library, the languages, and Preferences
# v1.1.24: What a Linux release installs, and --which-can-be-read
# v1.1.23: The settings window first opens at 730 by 760
# v1.1.22: Every radio button on the Videos page has its own command line
# v1.1.21: The command line live for every player, and the pickers showing the desktop's own places
# v1.1.20: The Videos page put right, the desktop's own Open with, --reset, and Qt's D-Bus on Linux
# v1.1.19: A fade measured by the clock, a mark you can see, and the settings in a file
# v1.1.18: Play video on Enter, the mark that says a picture carries one, and the file types in four columns
# v1.1.17: What the owner found in 1.0.16: Qt's own pickers, sub-folders, Loop images, every player, F1, and video for film
# v1.0.16: The settings window, the program's own size, the chosen player and the update check
# v1.0.15: A thumbnail's edge is where it looks, and a dead line out of the brief
# v1.0.14: The double-click that starts the video at a thumbnail's moment (chapter 12)
# v1.0.13: Full screen, the line over the picture, and the title and status bar of 6.2 and 6.3
# v1.0.12: zlib built from its own source on Windows, where a machine has none
# v1.0.11: The sheet reader and the video player, carried over, and zlib with them
# v1.0.10: The tests of the work of 16 November, and the three faults they found
# v1.0.9: The title bar says which version is running
# v1.0.8: Escape quits as well as Ctrl+Q
# v1.0.7: The program's own icon is built into it
# v1.0.6: The program goes with the flow: no odd situations handled
# v1.0.5: The window: the menus, the status bar, Recent and the theme
# v1.0.4: The view: what a picture opens at, zoom, pan and turning
# v1.0.3: The folder, going through it, opening, dropping and reading ahead
# v1.0.2: Words a person can understand, and a folder told apart from the rest
# v1.0.1: The program's words are gathered for Poedit
# v1.0.0: Initial release

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Network Concurrent)

# **The desktop's own Open with dialog** is asked for over D-Bus on Linux
# (12.8.2). D-Bus is a module of Qt itself, so this adds no dependency of its
# own (3.2); on Windows the same dialog is Explorer's and needs nothing.
if(NOT WIN32)
    find_package(Qt6 6.8 REQUIRED COMPONENTS DBus)
endif()

# --- zlib ---------------------------------------------------------------
#
# The data a thumbnail sheet carries behind its picture is packed, and the
# carried-over reader unpacks it (3.2.1).
#
# **On Linux it is the machine's own**, because zlib is on every machine of
# every age and the packages simply say they need it (17.1.2.0).
#
# **On Windows there is no such thing**, so it is built from its own source,
# which is kept in this project with its version and its checksum written
# down (3.2.2, 3.2.2.1). A Windows build therefore downloads nothing and can
# be made again years later from what is here. `third-party/README.md` says
# which version went in and where it came from.
#
# Either way the program includes <zlib.h> and links ZLIB::ZLIB, and nothing
# in it knows which of the two it got.
set(CHRONO_VIEWER_ZLIB third-party/zlib-1.4)

if(WIN32)
    # zlib is C, and this project is C++ alone (3.1), so C is asked for only
    # here, on the one machine that needs it.
    enable_language(C)

    # Everything zlib needs to pack and unpack, and **not its gzip-file
    # layer**: that part reads and writes files itself and wants to be told
    # what the system offers, which is no business of ours. The reader
    # unpacks bytes we already hold (3.2.1), so it never touches it.
    set(CHRONO_VIEWER_ZLIB_SOURCES
        adler32.c compress.c crc32.c deflate.c infback.c inffast.c inflate.c
        inftrees.c trees.c uncompr.c zutil.c
    )
    list(TRANSFORM CHRONO_VIEWER_ZLIB_SOURCES PREPEND "${CHRONO_VIEWER_ZLIB}/")

    add_library(chrono_viewer_zlib STATIC ${CHRONO_VIEWER_ZLIB_SOURCES})
    target_include_directories(chrono_viewer_zlib PUBLIC "${CHRONO_VIEWER_ZLIB}")

    # Not our code, so our warnings are not its business: it is built as its
    # own authors wrote it (16.3).
    if(MSVC)
        target_compile_options(chrono_viewer_zlib PRIVATE /W0 /wd4996)
    else()
        target_compile_options(chrono_viewer_zlib PRIVATE -w)
    endif()

    add_library(ZLIB::ZLIB ALIAS chrono_viewer_zlib)
else()
    find_package(ZLIB REQUIRED)
endif()

# --- The JPEG library ----------------------------------------------------
#
# **There for one thing: turning a JPEG without loss** (3.2.1.1, 7.12.6).
# On Linux it is the machine's own, from the builder image (17.1.1.2). On
# Windows it is built from its own source, kept in this project with its
# version and checksum (third-party/README.md), so a Windows build downloads
# nothing (3.2.2.0). Its authors refuse to be built inside another project's
# build and ask for ExternalProject instead, which builds it apart and hands
# back the finished library. CHRONO_VIEWER_JPEG_FROM_SOURCE tries the
# Windows way on Linux too.
option(CHRONO_VIEWER_JPEG_FROM_SOURCE "Build the JPEG library from third-party/" ${WIN32})
if(CHRONO_VIEWER_JPEG_FROM_SOURCE)
    include(ExternalProject)
    set(CHRONO_VIEWER_JPEG_HOME ${CMAKE_BINARY_DIR}/libjpeg-turbo)
    if(MSVC)
        set(CHRONO_VIEWER_JPEG_FILE ${CHRONO_VIEWER_JPEG_HOME}/lib/jpeg-static.lib)
    else()
        set(CHRONO_VIEWER_JPEG_FILE ${CHRONO_VIEWER_JPEG_HOME}/lib/libjpeg.a)
    endif()
    ExternalProject_Add(chrono_viewer_jpeg_build
        SOURCE_DIR ${CMAKE_SOURCE_DIR}/third-party/libjpeg-turbo-3.2.1
        INSTALL_DIR ${CHRONO_VIEWER_JPEG_HOME}
        CMAKE_ARGS
            -DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>
            -DCMAKE_INSTALL_LIBDIR=lib
            -DCMAKE_BUILD_TYPE=Release
            -DCMAKE_POSITION_INDEPENDENT_CODE=ON
            -DENABLE_SHARED=OFF
            -DENABLE_STATIC=ON
            -DWITH_SIMD=OFF
            -DWITH_TURBOJPEG=OFF
            -DWITH_TOOLS=OFF
            -DWITH_TESTS=OFF
        BUILD_BYPRODUCTS ${CHRONO_VIEWER_JPEG_FILE}
    )
    file(MAKE_DIRECTORY ${CHRONO_VIEWER_JPEG_HOME}/include)
    add_library(JPEG::JPEG STATIC IMPORTED GLOBAL)
    set_target_properties(JPEG::JPEG PROPERTIES
        IMPORTED_LOCATION ${CHRONO_VIEWER_JPEG_FILE}
        INTERFACE_INCLUDE_DIRECTORIES ${CHRONO_VIEWER_JPEG_HOME}/include
    )
else()
    find_package(JPEG REQUIRED)
endif()

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# The whole program is one executable: no library of its own (3.5). The tests
# compile the sources they need straight into themselves, for the same reason.
set(CHRONO_VIEWER_SOURCES
    src/appearance.cpp
    src/c_message_box.cpp
    src/data_size.cpp
    src/qt_arguments.cpp
    src/exact_font.cpp
    src/indented_menu_style.cpp
    src/language_switch.cpp
    src/program_restart.cpp
    src/scaled_sizes.cpp
    src/theme_painter.cpp
    src/toolbar_icon.cpp
    src/c_about_box.cpp
    src/license_path.cpp
    src/decode_budget.cpp
    src/display_text.cpp
    src/edge_bands.cpp
    src/file_pickers.cpp
    src/file_types.cpp
    src/video_player.cpp
    src/video_start.cpp
    src/folder.cpp
    src/folder_lister.cpp
    src/folder_order.cpp
    src/folder_model.cpp
    src/folder_view.cpp
    src/picture_store.cpp
    src/pixel_sizes.cpp
    src/places_here.cpp
    src/this_pc.cpp
    src/remembered_window.cpp
    src/save_turn.cpp
    src/player_line.cpp
    src/players_here.cpp
    src/program_scale.cpp
    src/image_limits.cpp
    src/image_loader.cpp
    src/image_view.cpp
    src/slide_fit.cpp
    src/jpeg_turn.cpp
    src/main_window.cpp
    src/main_window_updates.cpp
    src/message_line.cpp
    src/settings.cpp
    src/settings_page.cpp
    src/settings_window.cpp
    src/shortcuts.cpp
    src/shortcuts_page.cpp
    src/slideshow.cpp
    src/slideshow_layers.cpp
    src/slideshow_page.cpp
    src/slideshow_settings.cpp
    src/picture_details.cpp
    src/sheet_block.cpp
    src/sheet_lookup.cpp
    src/single_instance.cpp
    src/start_request.cpp
    src/theme.cpp
    src/scaled_style.cpp
    src/thumbnail_cache.cpp
    src/thumbnail_maker.cpp
    src/thumbnail_rows.cpp
    src/thumbnail_strip.cpp
    src/update_available_dialog.cpp
    src/update_check.cpp
    src/updater.cpp
    src/video_mark.cpp
    src/view_scale.cpp
    src/which_can_be_read.cpp
    src/window_geometry.cpp
)

# The program's own icon, built in, so that it is there however the program
# was started (17.0). The same file is installed for the menu by the
# packaging.
qt_add_resources(CHRONO_VIEWER_RESOURCES packaging/chrono-viewer.qrc)

# WIN32: a picture viewer started from the file manager must not open a
# console window beside itself. It means nothing on Linux.
add_executable(chrono-viewer WIN32
    src/main.cpp
    ${CHRONO_VIEWER_SOURCES}
    ${CHRONO_VIEWER_RESOURCES}
)

# **The languages are inside the program** (2.12, 16.7): each translation
# the owner made is turned from the file Poedit edits into the one Qt reads,
# and put among the program's own resources under /translations, with Qt's own
# words in that language beside it, so that Qt's windows and buttons speak it
# too. Nothing ships beside the program for this, so it is there however the
# program was started. The tool comes with Qt and is looked up, never named by
# a path (17.5).
find_package(Qt6 6.8 REQUIRED COMPONENTS LinguistTools)
# US English is the program's own and needs no file; UK English is a
# translation of it, and Qt's own words are English already (2.12).
set(CHRONO_VIEWER_LANGUAGES en_GB nl)
set(CHRONO_VIEWER_LANGUAGE_FOLDER ${CMAKE_BINARY_DIR}/translations)
set(CHRONO_VIEWER_LANGUAGE_FILES)
foreach(code IN LISTS CHRONO_VIEWER_LANGUAGES)
    set(ours ${CHRONO_VIEWER_LANGUAGE_FOLDER}/chrono-viewer_${code}.qm)
    add_custom_command(OUTPUT ${ours}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CHRONO_VIEWER_LANGUAGE_FOLDER}
        COMMAND Qt6::lconvert -i ${CMAKE_CURRENT_SOURCE_DIR}/translations/chrono-viewer_${code}.po -o ${ours}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/translations/chrono-viewer_${code}.po
        COMMENT "Building the ${code} translation into the program"
        VERBATIM
    )
    list(APPEND CHRONO_VIEWER_LANGUAGE_FILES ${ours})
    if(NOT code MATCHES "^en")
        set(qts ${QT6_INSTALL_PREFIX}/${QT6_INSTALL_TRANSLATIONS}/qtbase_${code}.qm)
        if(NOT EXISTS ${qts})
            message(FATAL_ERROR "Qt's own words in '${code}' are missing: ${qts}")
        endif()
        configure_file(${qts} ${CHRONO_VIEWER_LANGUAGE_FOLDER}/qtbase_${code}.qm COPYONLY)
        list(APPEND CHRONO_VIEWER_LANGUAGE_FILES ${CHRONO_VIEWER_LANGUAGE_FOLDER}/qtbase_${code}.qm)
    endif()
endforeach()
add_custom_target(chrono_viewer_languages DEPENDS ${CHRONO_VIEWER_LANGUAGE_FILES})

# The program and the tests that need the languages take them the same way.
function(chrono_viewer_add_the_languages target)
    add_dependencies(${target} chrono_viewer_languages)
    set_source_files_properties(${CHRONO_VIEWER_LANGUAGE_FILES} PROPERTIES GENERATED TRUE)
    qt_add_resources(${target} "chrono_viewer_languages"
        PREFIX "/i18n"
        BASE ${CHRONO_VIEWER_LANGUAGE_FOLDER}
        FILES ${CHRONO_VIEWER_LANGUAGE_FILES})
endfunction()
chrono_viewer_add_the_languages(chrono-viewer)

# **On Windows the program file carries its own icon** (17.0), which is what
# Open with, Explorer and the taskbar show.
# **The application icon is art/chrono-viewer.svg, and only that** (the
# owner's rule: the builders use art/<project>.svg). The Windows icon is made
# from it at every build, so packaging/chrono-viewer.rc and the setup find
# packaging/icons/chrono-viewer.ico, which is never kept in git.
find_package(Qt6 6.8 REQUIRED COMPONENTS Svg)
add_executable(chrono-viewer-icon-maker src/tools/icon_maker.cpp)
target_link_libraries(chrono-viewer-icon-maker PRIVATE Qt6::Gui Qt6::Svg)
if(WIN32)
    set(THE_WINDOWS_ICON ${CMAKE_SOURCE_DIR}/packaging/icons/chrono-viewer.ico)
    string(REPLACE ";" "$<SEMICOLON>" THE_PATH "$ENV{PATH}")
    add_custom_command(OUTPUT ${THE_WINDOWS_ICON}
        COMMAND ${CMAKE_COMMAND} -E env "PATH=$<TARGET_FILE_DIR:Qt6::Core>$<SEMICOLON>${THE_PATH}"
                $<TARGET_FILE:chrono-viewer-icon-maker> ${CMAKE_SOURCE_DIR}/art/chrono-viewer.svg ${THE_WINDOWS_ICON}
        DEPENDS chrono-viewer-icon-maker ${CMAKE_SOURCE_DIR}/art/chrono-viewer.svg
        VERBATIM)
    add_custom_target(the-windows-icon DEPENDS ${THE_WINDOWS_ICON})
    add_dependencies(chrono-viewer the-windows-icon)
endif()

if(WIN32)
    target_sources(chrono-viewer PRIVATE packaging/chrono-viewer.rc)
endif()

target_compile_definitions(chrono-viewer PRIVATE
    CHRONO_VIEWER_VERSION="${PROJECT_VERSION}"
)
target_include_directories(chrono-viewer PRIVATE src)
target_link_libraries(chrono-viewer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
    ZLIB::ZLIB
    JPEG::JPEG
)
if(TARGET chrono_viewer_jpeg_build)
    add_dependencies(chrono-viewer chrono_viewer_jpeg_build)
endif()
if(NOT WIN32)
    target_link_libraries(chrono-viewer PRIVATE Qt6::DBus)
endif()

# --- What a Linux release installs (17.1.1.5, 17.1.1.6) -----------------
#
# The program folder is installed whole into /opt/chrono-viewer, with Qt's
# libraries in lib/ and its plugins in plugins/ beside the program. **The
# program is told to look beside itself for its libraries**, and qt.conf
# beside it tells Qt where its plugins are, so that neither depends on
# anything the machine happens to have. build-release.sh fills lib/ and
# plugins/ inside the builder image; this installs the program and qt.conf.
if(NOT WIN32)
    set_target_properties(chrono-viewer PROPERTIES INSTALL_RPATH "\$ORIGIN/lib")
    install(TARGETS chrono-viewer RUNTIME DESTINATION .)
    install(FILES packaging/qt.conf DESTINATION .)
endif()

# --- The program's words, for the day they are translated ---------------
#
# The program ships in English alone and has no language setting (2.12), but
# every string a person can see goes through Qt's translation call so that
# translating it later needs no change to the code (16.7). This gathers
# those strings into a Qt translation file and turns that into the file
# Poedit opens (16.7.5).
#
# It is run by hand and is no part of an ordinary build:
#     cmake --build build --target update_translations
#
# The tools come with Qt and are looked up, never named by a path (17.5),
# and the places they write into the files are relative, so that no file
# here ever holds a folder of anybody's (G-1). Nothing of this ships.
find_package(Qt6 QUIET COMPONENTS LinguistTools)
if(TARGET Qt6::lupdate AND TARGET Qt6::lconvert)
    set(CHRONO_VIEWER_WORDS_QT ${CMAKE_CURRENT_SOURCE_DIR}/translations/chrono-viewer.ts)
    set(CHRONO_VIEWER_WORDS_POEDIT ${CMAKE_CURRENT_SOURCE_DIR}/translations/chrono-viewer.pot)

    add_custom_target(update_translations
        COMMAND Qt6::lupdate
                -locations relative
                -no-obsolete
                ${CMAKE_CURRENT_SOURCE_DIR}/src
                -ts ${CHRONO_VIEWER_WORDS_QT}
        COMMAND Qt6::lconvert
                -of pot
                -o ${CHRONO_VIEWER_WORDS_POEDIT}
                ${CHRONO_VIEWER_WORDS_QT}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/translations
        COMMENT "Gathering the program's words into translations/"
        VERBATIM
    )
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests/unit)
endif()
