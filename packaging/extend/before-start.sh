# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Viewer, a picture viewer.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# --- Version ------------------------------------------------------------
# before-start.sh 1.0.0
#
# --- Version history ----------------------------------------------------
# v1.0.0: Initial: the start settings of build-release.sh, for the workflow's build.sh
#
# This project's preparation of the start test. build.sh sources it in every bare test container, as an ordinary
# person in their home folder, right before it starts the installed program for 8 seconds. The program gets a
# settings file with the update check at Never, so building a release never reaches the network (REQUIREMENTS.md
# 17.1.3.2.2). The export also reaches this project's package-check.sh.
printf "[update]\nhow_often_to_check=never\n" > "$HOME/settings.ini"
export CHRONO_VIEWER_SETTINGS="$HOME/settings.ini"
