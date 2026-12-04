# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.16)
project(pz_untiledclient LANGUAGES C)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
set(XDG_SHELL_XML "${WAYLAND_PROTOCOLS_DIR}/stable/xdg-shell/xdg-shell.xml")
add_custom_command(
    OUTPUT xdg-shell-client-protocol.h xdg-shell-protocol.c
    COMMAND ${WAYLAND_SCANNER} client-header ${XDG_SHELL_XML} xdg-shell-client-protocol.h
    COMMAND ${WAYLAND_SCANNER} private-code ${XDG_SHELL_XML} xdg-shell-protocol.c
    DEPENDS ${XDG_SHELL_XML})
add_executable(untiledclient main.c ${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-protocol.c)
target_include_directories(untiledclient PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(untiledclient PRIVATE PkgConfig::WAYLAND_CLIENT)
