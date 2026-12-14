#!/usr/bin/env bash
#
# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Viewer, a picture viewer.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# --- Version ------------------------------------------------------------
# package-check.sh 2.0.81
#
# --- Version history ----------------------------------------------------
# v2.0.81: The LICENSE the About window reads
# v2.0.74: The fonts' licence and the platform themes are checked
# v1.0.0: Initial: the sample check of build-release.sh, for the workflow's build.sh
#
# This project's own check of an installed package. build.sh runs it in every bare test container, as an ordinary
# person, after its standard checks (the licence, the libraries, the start); the project is at /project, read only.
# The installed program must read one sample picture of every format a release ships (tests/formats, made by
# make_samples.py; REQUIREMENTS.md 17.1.3.2.3), so no picture reader is left out of a package. Exit 0 is a pass.
set -u

ANSWERS="$(QT_QPA_PLATFORM=offscreen chrono-viewer --which-can-be-read /project/tests/formats/sample.*)" \
    || { echo "THE PROGRAM STOPPED WHILE READING THE SAMPLES"; exit 1; }
WANTED="$(ls /project/tests/formats/sample.* 2>/dev/null | wc -l)"
READ="$(printf "%s\n" "$ANSWERS" | grep -c "^yes")"
[ "$WANTED" -gt 0 ] && [ "$READ" = "$WANTED" ] \
    || { echo "READ $READ OF $WANTED SAMPLES:"; printf "%s\n" "$ANSWERS" | grep -v "^yes"; exit 1; }

# The fonts' licence and the desktop's platform themes ship with the program (application-requirements.md 9.2, 10.1).
[ -f /opt/chrono-viewer/licences/noto-fonts/OFL.txt ] || { echo "THE FONTS' LICENCE IS MISSING"; exit 1; }
ls /opt/chrono-viewer/plugins/platformthemes/*.so >/dev/null 2>&1 || { echo "THE PLATFORM THEMES ARE MISSING"; exit 1; }

# The LICENSE the About window reads, in the package's documentation folder (application-requirements.md 16.5, 18.2).
[ -f /usr/share/doc/chrono-viewer/LICENSE ] || { echo "THE LICENSE FOR THE ABOUT WINDOW IS MISSING"; exit 1; }
