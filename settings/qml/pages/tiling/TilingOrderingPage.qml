// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

OrderingPage {
    headerText: i18n("Tiling algorithm priority")
    infoText: i18n("Set the priority order for algorithms when cycling with keyboard shortcuts and in the zone selector popup. Drag rows or use the arrow buttons to reorder.")
    emptyText: i18n("No algorithms available")
    emptyExplanation: i18n("Algorithms are registered by the daemon.")
    resetAccessibleName: i18n("Reset algorithm order to default")
    previewZonesKey: "previewZones"
    zoneCountKey: "defaultMaxWindows"
    nameKey: "name"
    hideZeroBadge: true
}
