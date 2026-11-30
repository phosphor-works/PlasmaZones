// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

OrderingPage {
    headerText: i18n("Scrolling template priority")
    infoText: i18n("Set the priority order for templates when cycling with keyboard shortcuts and in the layout picker. Drag rows or use the arrow buttons to reorder.")
    emptyText: i18n("No templates available")
    emptyExplanation: i18n("Create templates on the Scrolling → Templates page first.")
    resetAccessibleName: i18n("Reset template order to default")
    previewZonesKey: "zones"
    zoneCountKey: "zoneCount"
    countNoun: "width"
}
