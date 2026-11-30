# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# plasmazones_mesh_sim: the wobble-lattice spring integrator, a port of KWin's
# wobblywindows. The KWin effect runs it on real windows, and the animation
# preview of the settings app runs it on the preview window, so that both move
# with the same solver. Plain Qt Core, static, position-independent for the
# effect plugin.

add_library(plasmazones_mesh_sim STATIC
    src/mesh_sim.cpp
    src/mesh_sim.h
)
target_link_libraries(plasmazones_mesh_sim PUBLIC Qt6::Core)
target_include_directories(plasmazones_mesh_sim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(plasmazones_mesh_sim PROPERTIES POSITION_INDEPENDENT_CODE ON)
