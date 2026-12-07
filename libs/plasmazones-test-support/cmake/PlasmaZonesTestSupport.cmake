# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The setup that every PlasmaZones tests folder shares. A tests CMakeLists.txt
# uses it in this order:
#
#   include(${PLASMAZONES_TEST_SUPPORT_DIR}/cmake/PlasmaZonesTestSupport.cmake)
#   plasmazones_test_directory()
#   ... every test of the folder ...
#   phosphor_apply_directory_test_isolation()
#   plasmazones_finish_test_directory()
#
# The isolation and the finish read the TESTS of the folder, so a test that is
# registered after them gets neither. plasmazones_check_test_isolation() in the
# root CMakeLists.txt stops the configure when that happens.

include(${PHOSPHOR_LIBS_CMAKE_DIR}/PhosphorTestIsolation.cmake)

# A simple test gets Qt6::Test, Qt6::Core and plasmazones_core. A test that uses
# other components names them with target_link_libraries: what plasmazones_core
# links is not a contract. A QTEST_MAIN test that needs QGuiApplication links
# Qt6::Gui itself, which selects the application type.
macro(p_add_test _name _src)
    add_executable(${_name} ${_src})
    target_link_libraries(${_name} PRIVATE Qt6::Test Qt6::Core plasmazones_core)
    add_test(NAME ${_name} COMMAND ${_name})
endmacro()

# The settings that every test of the calling folder gets. A macro, so that the
# directory properties apply to the calling folder.
macro(plasmazones_test_directory)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)
    # The shared helpers, included as "helpers/X.h" from any depth.
    include_directories(${PLASMAZONES_TEST_SUPPORT_DIR})
    # The shader packs are not in this tree: the tests that load them read the
    # pinned phosphor-shader-packs tree (the root CMakeLists.txt fetches it).
    add_compile_definitions(
        PHOSPHOR_SURFACE_PACKS_DIR="${PHOSPHOR_SURFACE_PACKS_DIR}"
        PHOSPHOR_ANIMATION_PACKS_DIR="${PHOSPHOR_ANIMATION_PACKS_DIR}"
        PHOSPHOR_OVERLAY_PACKS_DIR="${PHOSPHOR_OVERLAY_PACKS_DIR}"
        PHOSPHOR_POINTER_PACKS_DIR="${PHOSPHOR_POINTER_PACKS_DIR}")
    # The bundled layouts, Luau algorithms and scrolling templates are
    # phosphor-engine-libs' data. That tree names its data/ directory in
    # PHOSPHOR_ENGINE_LIBS_DATA_DIR, and the tests read it through
    # P_ENGINE_DATA_DIR.
    if(NOT PHOSPHOR_ENGINE_LIBS_DATA_DIR)
        message(FATAL_ERROR "PHOSPHOR_ENGINE_LIBS_DATA_DIR is not set: the phosphor-engine-libs tree this build adds "
                            "has no data/ tree. Move the pin in cmake/PlasmaZonesDependencies.cmake forward.")
    endif()
    add_compile_definitions("P_ENGINE_DATA_DIR=\"${PHOSPHOR_ENGINE_LIBS_DATA_DIR}\"")
endmacro()

# Gives each test that it names a HOME of its own, in the build tree.
# QStandardPaths::setTestModeEnabled(true) ignores XDG_*_HOME and writes to
# $HOME/.qttest, so without this every test that uses the test mode shares the
# user's real ~/.qttest. In a parallel ctest run, one test then deletes the files
# of another: the init() of test_adopt_previous_locations removes
# .qttest/share/phosphor-works while test_scrollingtemplate_store saves into it.
# The directory exists before the test starts, because QDir::homePath() does
# not create it. plasmazones_finish_test_directory() calls it for each test of
# its folder. A folder that applies the isolation by hand calls it itself.
function(plasmazones_give_tests_own_home)
    foreach(_pz_test IN LISTS ARGN)
        set(_pz_home "${CMAKE_BINARY_DIR}/test-home/${_pz_test}")
        file(MAKE_DIRECTORY "${_pz_home}")
        phosphor_append_test_environment(${_pz_test} "HOME=${_pz_home}")
    endforeach()
endfunction()

# Call after phosphor_apply_directory_test_isolation(), as the last line of a
# tests CMakeLists.txt.
function(plasmazones_finish_test_directory)
    get_property(_pz_tests DIRECTORY . PROPERTY TESTS)
    # The compositor bake tests run glslang out of process, as the
    # shader_validate_* gates do. Every test gets the pinned glslang on PATH
    # (cmake/PlasmaZonesDependencies.cmake), not a hand-kept list, so a new
    # shader test cannot fall back to the glslang of the host, or to none.
    if(_pz_tests)
        phosphor_put_glslang_on_test_path(${_pz_tests})
    endif()
    # The persistent shader cache keys on the stage and the expanded source
    # only, not on the baker configuration, so a warm cache in a build tree
    # that was not wiped can answer a bake assertion with an old bake. Every
    # test runs with the disk cache off.
    foreach(_pz_test IN LISTS _pz_tests)
        phosphor_append_test_environment(${_pz_test} "PHOSPHOR_DISABLE_SHADER_DISK_CACHE=1")
    endforeach()
    if(_pz_tests)
        plasmazones_give_tests_own_home(${_pz_tests})
    endif()
    # The app directory name, in every test executable of the folder, also in
    # a test that reaches plasmazones_core only through another library.
    get_property(_pz_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_pz_target IN LISTS _pz_targets)
        get_target_property(_pz_type ${_pz_target} TYPE)
        if(_pz_type STREQUAL "EXECUTABLE")
            target_link_libraries(${_pz_target} PRIVATE pz_test_app_directory_name)
        endif()
    endforeach()
    set_property(GLOBAL APPEND PROPERTY PLASMAZONES_TEST_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction()

# Stops the configure when a test of this tree runs without the isolation:
# every test target needs the private-bus launcher (when dbus-run-session and
# CMake 3.29 are present), and every test the per-test XDG sandbox and a HOME
# of its own (plasmazones_finish_test_directory). It walks
# every directory of this tree, so a tests folder that forgets the isolation
# fails here too. Call it last in the root CMakeLists.txt.
function(plasmazones_check_test_isolation)
    # Tests that are not Qt Test targets: ECM's AppStream check, the
    # shader_validate_* gates, which set their XDG sandbox by hand and never
    # touch D-Bus, and test_ts_update, a Python test that writes only to its
    # own temporary directory.
    set(_pz_no_launcher appstreamtest shader_validate_bundled shader_validate_animations
                        shader_validate_surface shader_validate_pointer test_ts_update)
    set(_pz_dirs "${PROJECT_SOURCE_DIR}")
    set(_pz_bad "")
    while(_pz_dirs)
        list(POP_FRONT _pz_dirs _pz_dir)
        get_property(_pz_subdirs DIRECTORY "${_pz_dir}" PROPERTY SUBDIRECTORIES)
        foreach(_pz_sub IN LISTS _pz_subdirs)
            # Only this repository: not the CPM trees of the libraries.
            string(FIND "${_pz_sub}" "${PROJECT_SOURCE_DIR}/.cache/" _pz_in_cache)
            cmake_path(IS_PREFIX PROJECT_SOURCE_DIR "${_pz_sub}" _pz_ours)
            if(_pz_ours AND _pz_in_cache EQUAL -1)
                list(APPEND _pz_dirs "${_pz_sub}")
            endif()
        endforeach()
        get_property(_pz_tests DIRECTORY "${_pz_dir}" PROPERTY TESTS)
        foreach(_pz_test IN LISTS _pz_tests)
            if(_pz_test IN_LIST _pz_no_launcher)
                continue()
            endif()
            get_property(_pz_env TEST ${_pz_test} DIRECTORY "${_pz_dir}" PROPERTY ENVIRONMENT)
            if(NOT _pz_env MATCHES "XDG_CONFIG_HOME=")
                list(APPEND _pz_bad "${_pz_test} (no XDG sandbox)")
                continue()
            endif()
            if(NOT _pz_env MATCHES "(^|;)HOME=")
                list(APPEND _pz_bad "${_pz_test} (no HOME of its own)")
                continue()
            endif()
            if(_phosphor_dbus_run_session AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
                if(NOT TARGET ${_pz_test})
                    list(APPEND _pz_bad "${_pz_test} (no target of that name)")
                    continue()
                endif()
                get_target_property(_pz_launcher ${_pz_test} TEST_LAUNCHER)
                if(NOT _pz_launcher)
                    list(APPEND _pz_bad "${_pz_test} (no TEST_LAUNCHER)")
                endif()
            endif()
        endforeach()
    endwhile()
    if(_pz_bad)
        list(JOIN _pz_bad "\n  " _pz_list)
        message(FATAL_ERROR "These tests run without the test isolation. Register each test above "
                            "phosphor_apply_directory_test_isolation() in its tests CMakeLists.txt:\n  ${_pz_list}")
    endif()
endfunction()
