// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

OrderingPage {
    headerText: i18n("Snapping layout priority")
    infoText: i18n("Set the priority order for layouts when cycling with keyboard shortcuts and in the zone selector popup. Drag rows or use the arrow buttons to reorder.")
    emptyText: i18n("No layouts available")
    emptyExplanation: i18n("Create layouts on the Snapping → Layouts page first.")
    resetAccessibleName: i18n("Reset layout order to default")
    previewZonesKey: "zones"
    zoneCountKey: "zoneCount"
}
