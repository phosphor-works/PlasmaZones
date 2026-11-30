# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The test code that more than one test folder uses: the fixtures and helpers
# in helpers/ (included as "helpers/X.h"), the app directory name that every
# test sets before main, and cmake/PlasmaZonesTestSupport.cmake, which each tests
# CMakeLists.txt includes. Added only with BUILD_TESTING.

# The include root of the shared helpers. Header-only: a test that needs a
# helper's metaobject lists the header in its own sources.
add_library(plasmazones_test_support INTERFACE)
target_include_directories(plasmazones_test_support INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(plasmazones_test_support INTERFACE plasmazones_core)

# Every test sets PlasmaZones' app directory name before main, as the programs
# do at the top of theirs (core/platform/appdirectoryname.h): the config and
# data paths have no default and abort when read unset.
# plasmazones_finish_test_directory() links it into every test executable.
add_library(pz_test_app_directory_name OBJECT helpers/appdirectoryname_init.cpp)
target_link_libraries(pz_test_app_directory_name PUBLIC plasmazones_core)
