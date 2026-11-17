#!/usr/bin/env bash
#
# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Viewer, a picture viewer.
# Copyright (C) 2026 Rob Vandenberg
#
# --- Version ------------------------------------------------------------
# builder_setup.sh 1.0.1
#
# --- Version history ----------------------------------------------------
# v1.0.1: The licence texts of the KDE readers and what they are built with are kept (16.4)
# v1.0.0: Initial release
#
# Runs once, while the builder image is made (packaging/builder/Containerfile). It puts into Ubuntu 22.04 what a
# release build needs and the system does not have (REQUIREMENTS.md 17.1.1.2):
#   1. a g++ new enough for C++20, Ninja, patchelf and ccache, from Ubuntu itself;
#   2. a Python virtual environment holding aqtinstall and a CMake new enough for the KDE readers (3.30 or newer);
#   3. Qt, installed by aqtinstall, with its extra image formats; the system's own Qt is never used;
#   4. the JPEG library and its standard turning tool (3.2.1.1, 18.4.3), and the TIFF library Qt's TIFF reader is
#      built against, which the program folder carries (build_in_container.sh);
#   5. the KDE set of image readers, built here from its own source against our Qt (3.2.0, 4.1.0.4), with what it
#      needs: its build helpers, the archive library behind KRA and ORA, and OpenEXR behind EXR.
# Every source archive is checked against the SHA-256 written below, the one measured when it was first downloaded
# for this recipe on 17 November 2026.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive

QT_VERSION=6.10.2
KDE_VERSION=6.32.0

# 1 and 4: from Ubuntu itself, with the system libraries Qt needs to run here (the sample pictures are made here).
apt-get update
apt-get install -y --no-install-recommends \
    ca-certificates curl xz-utils file \
    g++-12 make ninja-build patchelf ccache pkg-config python3 python3-venv \
    zlib1g-dev libgl-dev libegl-dev libopengl-dev libxkbcommon-dev \
    libfontconfig1 libfreetype6 libdbus-1-3 libglib2.0-0 libssl3 \
    libx11-6 libx11-xcb1 libxkbcommon-x11-0 libxcb1 libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 \
    libxcb-randr0 libxcb-render0 libxcb-render-util0 libxcb-shape0 libxcb-shm0 libxcb-sync1 libxcb-xfixes0 \
    libxcb-xinput0 libxcb-xkb1 libxcb-util1 libwayland-client0 libwayland-cursor0 libwayland-egl1 \
    libjpeg-turbo8-dev libjpeg-turbo-progs libtiff5
update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-12 100
update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-12 100
update-alternatives --install /usr/bin/cc cc /usr/bin/gcc-12 100
update-alternatives --install /usr/bin/c++ c++ /usr/bin/g++-12 100
rm -rf /var/lib/apt/lists/*

# 2. The tools, in a virtual environment of their own, at fixed versions.
python3 -m venv /opt/tools
/opt/tools/bin/pip install --quiet --no-cache-dir aqtinstall==3.3.0 cmake==3.31.6
export PATH="/opt/tools/bin:$PATH"

# 3. Qt, with its extra image formats (TIFF, WebP, TGA, ICNS, WBMP; 4.1.0.2). SVG and Wayland come with Qt itself.
aqt install-qt linux desktop "$QT_VERSION" linux_gcc_64 -m qtimageformats --outputdir /opt/qt
QT="/opt/qt/$QT_VERSION/gcc_64"
test -f "$QT/lib/libQt6Core.so.6"

# 5. The KDE readers and what they need, from their own sources.
mkdir -p /setup/sources
cd /setup/sources
fetch() {
    local url="$1" name="$2" sum="$3"
    curl -sSfL --retry 3 -o "$name.archive" "$url"
    echo "$sum  $name.archive" | sha256sum --check --quiet
    mkdir -p "$name"
    tar -xf "$name.archive" -C "$name" --strip-components=1
}
fetch "https://download.kde.org/stable/frameworks/6.32/extra-cmake-modules-$KDE_VERSION.tar.xz" ecm \
    305f4e2b82eb073be6ac3e50ace85578b3c0c409be262ccc51d445449e3d9312
fetch "https://download.kde.org/stable/frameworks/6.32/karchive-$KDE_VERSION.tar.xz" karchive \
    30687d9be0aea05a4ef887212abd91d7c4337cb9f166610f98eac2b01407fb1f
fetch "https://download.kde.org/stable/frameworks/6.32/kimageformats-$KDE_VERSION.tar.xz" kimageformats \
    298069eab84d34b909fc271d818b0762c6c63cc8490f2d8b0fe48dc0d8804b5c
fetch "https://github.com/AcademySoftwareFoundation/Imath/archive/refs/tags/v3.1.12.tar.gz" imath \
    8a1bc258f3149b5729c2f4f8ffd337c0e57f09096e4ba9784329f40c4a9035da
fetch "https://github.com/AcademySoftwareFoundation/openexr/archive/refs/tags/v3.1.13.tar.gz" openexr \
    26d265d8cf8df4dad115b066ba209118ca8832cda076ec704ce1a57f827c75c6

KDE=/opt/kde
COMMON=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$KDE" -DCMAKE_INSTALL_LIBDIR=lib
        -DCMAKE_PREFIX_PATH="$QT;$KDE" -DBUILD_TESTING=OFF -DCMAKE_POSITION_INDEPENDENT_CODE=ON)
build() {
    local folder="$1"
    shift
    cmake -S "$folder" -B "$folder/build" "${COMMON[@]}" "$@"
    cmake --build "$folder/build"
    cmake --install "$folder/build"
}
build ecm -DBUILD_DOC=OFF
# OpenEXR and its maths library are built into the EXR reader itself, so nothing of them ships on its own.
build imath -DBUILD_SHARED_LIBS=OFF -DPYTHON=OFF
build openexr -DBUILD_SHARED_LIBS=OFF -DOPENEXR_BUILD_TOOLS=OFF -DOPENEXR_INSTALL_EXAMPLES=OFF \
    -DOPENEXR_INSTALL_TOOLS=OFF
# The archive library reads the zip files KRA and ORA are; nothing else of it is wanted.
build karchive -DWITH_BZIP2=OFF -DWITH_LIBLZMA=OFF -DWITH_OPENSSL=OFF -DWITH_LIBZSTD=OFF -DBUILD_QCH=OFF
# Only the readers of 4.1.0.4 are kept from what this builds; build_in_container.sh picks them.
build kimageformats -DKIMAGEFORMATS_JXL=OFF -DKIMAGEFORMATS_JP2=OFF -DKIMAGEFORMATS_HEIF=OFF \
    -DCMAKE_DISABLE_FIND_PACKAGE_libavif=ON -DCMAKE_DISABLE_FIND_PACKAGE_LibRaw=ON -DBUILD_QCH=OFF

# 6. Their licence texts, kept before the sources go: they ship in the licences folder of every package (16.4).
keep_licences() {
    local name="$1" found=0 file
    mkdir -p "$KDE/licences/$name"
    if [[ -d "$name/LICENSES" ]]; then
        cp -a "$name/LICENSES/." "$KDE/licences/$name/"
        found=1
    fi
    for file in "$name"/LICENSE* "$name"/COPYING*; do
        if [[ -f "$file" ]]; then
            cp -a "$file" "$KDE/licences/$name/"
            found=1
        fi
    done
    [[ $found -eq 1 ]] || { echo "No licence text found in the sources of $name." >&2; exit 1; }
}
for name in kimageformats karchive openexr imath; do
    keep_licences "$name"
done

cd /
rm -rf /setup/sources
echo "Builder image ready: Qt $QT_VERSION in $QT, the KDE readers in $KDE."
