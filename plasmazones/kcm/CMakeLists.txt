# PlasmaZones KCM (KDE Control Module)
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Minimal KCM — version info + launcher for plasmazones-settings app.
# All settings configuration is handled by the standalone plasmazones-settings app.

add_subdirectory(about)

# Install category desktop file for System Settings subcategory
install(FILES
    ${PROJECT_SOURCE_DIR}/plasmazones/data/settings-windowmanagement-plasmazones.desktop
    DESTINATION ${KDE_INSTALL_DATADIR}/systemsettings/categories
)
