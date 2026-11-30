# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The developer tools that build with CMake. The root CMakeLists.txt declares
# PLASMAZONES_BUILD_TOOLS (off by default) and adds this directory only when it
# is on, so this file declares no option and has no guard. The Python checks,
# the nested KWin harness and plasmazones-report.sh beside them do not build.

add_subdirectory(shader-render)
add_subdirectory(settings-schema-dump)
