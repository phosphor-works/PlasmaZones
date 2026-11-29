# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# PlasmaZones: the daemon, layout editor, settings app, KCM, KWin effect,
# developer tools, bundled data assets and the unit tests. Builds on the
# phosphor-libs tree.

# The shader packs, fetched in the root CMakeLists ahead of the libraries:
# PHOSPHOR_<FAMILY>_PACKS_DIR are the pack trees the tests and the validator
# gates read, and every target here gets the surface install subdir as
# PHOSPHOR_SURFACE_PACKS_DATA_SUBDIR, which each process hands to
# PhosphorSurfaceShaders::setSurfacePackDataSubdir() at startup and uses to
# build its own pack search list.
add_compile_definitions(PHOSPHOR_SURFACE_PACKS_DATA_SUBDIR="${PHOSPHOR_SURFACE_PACKS_DATA_SUBDIR}")

# Source directories
add_subdirectory(src)

# Developer tools - opt-in via -DPLASMAZONES_BUILD_TOOLS=ON.  Each tool is a
# subdirectory that tools/CMakeLists.txt adds.  Skipped by default so
# packagers don't pick up CLI tools they didn't ask for.
if(PLASMAZONES_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

option(PLASMAZONES_BUILD_KWIN_EFFECT "Build KWin C++ effect plugin (needs KWin 6.7+; 6.7 and 6.8 both supported)" ON)
if(USE_KDE_FRAMEWORKS)
    if(PLASMAZONES_BUILD_KWIN_EFFECT)
        add_subdirectory(kwin-effect)  # KWin C++ Effect (KDE-only)
    endif()
    add_subdirectory(kcm)          # KDE System Settings modules (KDE-only)
endif()

# Tests - enable with -DBUILD_TESTING=ON. The option is declared in the ROOT
# CMakeLists before KDECMakeSettings, which is what makes the OFF default
# win; declaring it here would be a no-op, because include(CTest) has
# already locked BUILD_TESTING into the cache by the time this file runs.
# This block just gates the test subdirectory.
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# Install D-Bus interface XMLs (one per interface). Keep in sync with
# dbus/*.xml on disk, third-party clients (and qdbus-qt6 introspection)
# resolve interfaces against these files post-install.
install(FILES
    dbus/org.phosphor_works.Placement.Autotile.xml
    dbus/org.phosphor_works.Placement.CompositorBridge.xml
    dbus/org.phosphor_works.Placement.Control.xml
    dbus/org.phosphor_works.PlasmaZones.Editor.xml
    dbus/org.phosphor_works.Placement.LayoutRegistry.xml
    dbus/org.phosphor_works.Placement.Overlay.xml
    dbus/org.phosphor_works.Placement.Rules.xml
    dbus/org.phosphor_works.Placement.Screen.xml
    dbus/org.phosphor_works.Placement.Scrolling.xml
    dbus/org.phosphor_works.Placement.Settings.xml
    dbus/org.phosphor_works.Facet.xml
    dbus/org.phosphor_works.Placement.Shader.xml
    dbus/org.phosphor_works.Placement.Snap.xml
    dbus/org.phosphor_works.Placement.Tiling.xml
    dbus/org.phosphor_works.Placement.WindowDrag.xml
    dbus/org.phosphor_works.Placement.WindowTracking.xml
    dbus/org.phosphor_works.Placement.ZoneDetection.xml
    DESTINATION ${KDE_INSTALL_DBUSINTERFACEDIR}
)

# The default layouts, the Luau tiling algorithms and the scrolling templates
# are phosphor-engine-libs' data (its data/ tree). That tree installs them to
# the same suite folders when it is added as a subproject, so this package
# still ships them.

# PlasmaZones' host descriptor for the placement settings API. It declares
# that on KDE the placement settings live in PlasmaZones' config file, for a
# settings module that looks the host up through PhosphorConfig::HostDirectory,
# which reads this directory whether or not plasmazonesd is running. Installed
# as a directory with the *.json filter, like the data rules around it, so the
# descriptors at its top level that ship are the ones
# scripts/validate-json-schemas.py checks and HostDirectory reads.
install(DIRECTORY data/placement-hosts/
    DESTINATION ${KDE_INSTALL_DATADIR}/${PHOSPHOR_SUITE_DIRECTORY_NAME}/placement-hosts
    FILES_MATCHING PATTERN "*.json"
)

# Settings embeds whatsnew.json as a Qt resource at build time, so nothing in
# this repo reads the installed copy. It ships anyway as a packaging
# convenience: the release notes a distro or a downstream tool wants to quote
# are here in one file, rather than inside the settings binary's resource
# bundle.
install(FILES data/whatsnew.json
    DESTINATION ${KDE_INSTALL_DATADIR}/${PHOSPHOR_SUITE_DIRECTORY_NAME}/${PLASMAZONES_APP_DIRECTORY_NAME}
)

# The shader packs (surface, animation, overlay and pointer) and the animation
# curves, from the pinned phosphor-shader-packs tree, each family in its
# subdirectory of ${KDE_INSTALL_DATADIR}/phosphor-works. Every app of the suite
# looks for them there under ${XDG_DATA_DIRS}, and a user's own packs and
# curves in ~/.local/share/phosphor-works win. A distribution packages
# phosphor-shader-packs once for every app and turns the install off here, so
# that two app packages never hold the same files.
option(PLASMAZONES_INSTALL_SHADER_PACKS
       "Install the shader packs and curves (off when the distribution packages phosphor-shader-packs on its own)" ON)
if(PLASMAZONES_INSTALL_SHADER_PACKS)
    phosphor_install_shader_packs()
endif()

# Install support report script
install(PROGRAMS scripts/plasmazones-report.sh
    DESTINATION ${KDE_INSTALL_BINDIR}
    RENAME plasmazones-report
)

# Icons come from the pinned branding release (cmake/PlasmaZonesDependencies.cmake):
# scalable and 16 to 512 px, in hicolor for dark themes and hicolor-light for
# light ones. Each installs under its app's ID, which is also its .desktop and
# AppStream id.
plasmazones_fetch_dependency(branding)
include(${branding_SOURCE_DIR}/cmake/PhosphorBranding.cmake)
phosphor_install_brand_icons(
    org.phosphor_works.PlasmaZones plasmazones
    org.phosphor_works.PlasmaZones.Editor plasmazones-editor
    org.phosphor_works.Facet plasmazones-settings
)

