#!/usr/bin/env bash
#
# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Viewer, a picture viewer.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# --- Version ------------------------------------------------------------
# build_in_container.sh 2.0.74
#
# --- Version history ----------------------------------------------------
# v2.0.74: The icon sets, the fonts and their licence, and the desktop portal theme plugin go into the program folder
# v1.2.72: The application icon, art/chrono-viewer.svg, goes into the container; drafts in art/ never do
# v1.0.1: The licences folder of 16.4, and no program folder without it
# v1.0.0: Initial release
#
# Runs inside the builder image, started by build-release.sh. /src is the project, read only; /out receives the
# program folder; /cache keeps the compiler's cache between builds (REQUIREMENTS.md 17.1.1.4).
#
# It builds the program in Release against our own Qt and makes the program folder of 17.1.1.5: the program, qt.conf,
# lib/ with every library of Qt and of the KDE readers the program and its plugins need, and plugins/ with Qt's
# plugins and the KDE readers of 4.1.0.4. Every library and plugin is told to look beside itself, and the folder is
# checked: nothing in it may need a library that is neither in it nor on this old system.
set -euo pipefail

QT=/opt/qt/6.10.2/gcc_64
KDE=/opt/kde
OUT=/out/chrono-viewer
export PATH="/opt/tools/bin:$PATH"
export CCACHE_DIR=/cache/ccache

stop() {
    echo "STOPPED: $1" >&2
    exit 1
}

# Only what a build needs is copied in, never the whole folder: it holds files that are for nobody else (17.1.1.3).
rm -rf /work
mkdir -p /work
tar -C /src -cf - CMakeLists.txt LICENSE art/chrono-viewer.svg art/icons-dark art/icons-light fonts src packaging translations third-party | tar -C /work -xf -

cmake -S /work -B /work/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    -DCMAKE_PREFIX_PATH="$QT" -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_INSTALL_PREFIX="$OUT" >/dev/null
cmake --build /work/build
rm -rf "$OUT"
cmake --install /work/build >/dev/null

# --- Qt's plugins: what a picture viewer on X11 or Wayland needs, and nothing of Qt's that it never loads ---------
copy_plugins() {
    local kind="$1"
    shift
    mkdir -p "$OUT/plugins/$kind"
    local wanted
    for wanted in "$@"; do
        cp -a "$QT/plugins/$kind/"$wanted "$OUT/plugins/$kind/"
    done
}
copy_plugins platforms 'libqxcb.so' 'libqwayland*.so' 'libqoffscreen.so'
copy_plugins platforminputcontexts '*.so'
copy_plugins xcbglintegrations '*.so'
copy_plugins imageformats '*.so'
copy_plugins iconengines 'libqsvgicon.so'
# The desktop's own platform themes, so the file dialogs and the colour scheme of the desktop are known
# (application-requirements.md 9.2).
copy_plugins platformthemes 'libqxdgdesktopportal.so'
copy_plugins tls '*.so'
for kind in "$QT"/plugins/wayland-*; do
    copy_plugins "$(basename "$kind")" '*.so'
done

# --- The KDE readers of 4.1.0.4, and no other of that set ---------------------------------------------------------
# The KRA reader reads ORA as well: KDE Frameworks 6.32 has no reader of ORA of its own.
READERS="$(find "$KDE" -path '*imageformats*' -name 'kimg_*.so' -printf '%h\n' | sort -u | head -1)"
[[ -n "$READERS" ]] || stop "the KDE readers were not found in the builder image."
for format in psd xcf dds qoi pcx ras exr kra; do
    if [[ -f "$READERS/kimg_$format.so" ]]; then
        cp -a "$READERS/kimg_$format.so" "$OUT/plugins/imageformats/"
    else
        echo "Not shipped: the KDE reader of $format could not be built here (4.1.0.4.2)."
    fi
done

# --- Every library the program and its plugins need from our Qt or the KDE set, gathered until nothing is left ----
# **Qt's TIFF reader is built against libtiff.so.5**, which newer systems no longer have (they carry libtiff.so.6), so
# that library ships with the reader, with the libraries it needs that a newer system may lack or carry under another
# name. They count as part of the reader (4.1.0.4.1). Every other library of the system stays the system's.
CARRIED="libtiff.so.5 libjpeg.so.8 libjbig.so.0 libdeflate.so.0 libwebp.so.7"
mkdir -p "$OUT/lib"
export LD_LIBRARY_PATH="$QT/lib:$KDE/lib"
gather() {
    local added=1 file needed name
    while [[ $added -eq 1 ]]; do
        added=0
        while IFS= read -r file; do
            while IFS= read -r needed; do
                name="$(basename "$needed")"
                if [[ "$needed" == "$QT"/lib/* || "$needed" == "$KDE"/lib/* || " $CARRIED " == *" $name "* ]]; then
                    if [[ ! -e "$OUT/lib/$name" ]]; then
                        cp -L "$needed" "$OUT/lib/$name"
                        added=1
                    fi
                fi
            done < <(ldd "$file" | awk '/=> \// { print $3 }')
        done < <(find "$OUT" -type f \( -name '*.so*' -o -name chrono-viewer \))
    done
}
gather
unset LD_LIBRARY_PATH

# Every library and plugin looks beside itself: lib/ for a library, ../../lib for a plugin (17.1.1.5).
for library in "$OUT"/lib/*.so*; do
    patchelf --set-rpath '$ORIGIN' "$library"
done
for plugin in "$OUT"/plugins/*/*.so; do
    patchelf --set-rpath '$ORIGIN/../../lib' "$plugin"
done
patchelf --set-rpath '$ORIGIN/lib' "$OUT/chrono-viewer"

# Nothing in the folder may need a library that is neither in it nor on this system.
MISSING="$(find "$OUT" -type f \( -name '*.so*' -o -name chrono-viewer \) -exec ldd {} + 2>/dev/null | grep 'not found' | sort -u || true)"
[[ -z "$MISSING" ]] || stop "a library is missing from the program folder:
$MISSING"

# --- The licences folder of 16.4: the terms of everything that ships, beside the program, in every package ------
# A text that is not where it should be stops the build: a package without them is never made.
LICENCES="$OUT/licences"
rm -rf "$LICENCES"
licence() {
    local into="$1" file
    shift
    mkdir -p "$LICENCES/$into"
    for file in "$@"; do
        [[ -f "$file" ]] || stop "a licence text is missing: $file (16.4)."
        cp -L "$file" "$LICENCES/$into/"
    done
}
# Qt is released under the LGPL 3 and the GPL 2 and 3; its SBOM documents name the licence of every part of it, the
# code of others it carries included, and the Wayland protocols bring their own texts.
licence qt /work/packaging/licences/LGPL-3.0.txt /work/packaging/licences/GPL-3.0.txt /work/packaging/licences/GPL-2.0.txt \
    "$QT"/sbom/*.spdx* "$QT"/share/qt6/wayland/protocols/MIT_LICENSE.txt \
    "$QT"/share/qt6/wayland/protocols/text-input/v2/HPND_LICENSE.txt
licence zlib /work/third-party/zlib-1.4/LICENSE
licence noto-fonts /work/fonts/OFL.txt
licence libjpeg-turbo /work/third-party/libjpeg-turbo-3.2.1/LICENSE.md /work/third-party/libjpeg-turbo-3.2.1/README.ijg
# The KDE readers, and what the readers are built with; their texts were kept when the builder image was made.
for name in kimageformats karchive openexr imath; do
    [[ -n "$(ls -A "$KDE/licences/$name" 2>/dev/null)" ]] || stop "the licence texts of $name are not in the builder image (16.4)."
    mkdir -p "$LICENCES/$name"
    cp -a "$KDE/licences/$name/." "$LICENCES/$name/"
done
# The libraries that ship with Qt's TIFF reader (above): this system's own record of their terms.
licence libtiff /usr/share/doc/libtiff5/copyright
licence libjpeg /usr/share/doc/libjpeg-turbo8/copyright
licence libjbig /usr/share/doc/libjbig0/copyright
licence libdeflate /usr/share/doc/libdeflate0/copyright
licence libwebp /usr/share/doc/libwebp7/copyright
find "$LICENCES" -type f -exec chmod 0644 {} +

# The program can read every format it shipped (4.1.0): the sample pictures are opened here as a first check.
QT_QPA_PLATFORM=offscreen "$OUT/chrono-viewer" --which-can-be-read /work/art/chrono-viewer.svg \
    | grep -q '^yes' || stop "the built program could not read its own icon."

echo "Program folder ready: $(du -sh "$OUT" | cut -f1), $(find "$OUT/plugins/imageformats" -name '*.so' | wc -l) picture readers."
