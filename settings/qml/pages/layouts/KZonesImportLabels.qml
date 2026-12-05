// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

/**
 * The labels of the KZones import of the snapping layout library. KZones is
 * a KWin script whose config is in kwinrc, so the import is part of the
 * plasmazones module, and its strings are in the catalog of that module. The
 * layout pages of the placement module show these labels.
 */
QtObject {
    readonly property string importFromKZones: i18n("Import from KZones")
    readonly property string importKZonesFile: i18n("Import KZones File…")
    readonly property string fileDialogTitle: i18n("Import KZones Layout File")
}
