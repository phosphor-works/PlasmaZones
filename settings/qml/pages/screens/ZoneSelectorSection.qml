// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/**
 * @brief Zone selector popup settings section with per-monitor overrides
 *
 * Composition host for the SNAPPING selector variant: info message, enable
 * toggle, and the three per-monitor cards. The Position and Preview Size
 * cards are the shared components (ZoneSelectorPositionCard /
 * ZoneSelectorPreviewSizeCard) also used by ScrollingZoneSelectorSection;
 * the Layout Arrangement card is snapping-only (the strip popup is a single
 * horizontal card row by construction) and stays inline. Per-monitor
 * overrides are scoped by each card's header scope chip (shared app-wide
 * scope, resting on "All Monitors").
 */
ColumnLayout {
    id: root

    // The ConfigPage of Snapping > Zone Selector, with the data
    // snappingZoneSelectorPageEntries() in pagedata.cpp. Its `scope` and
    // `overrides` parts give the per-monitor scope and the per-screen
    // overrides of the zone selector.
    required property QtObject controller
    // Screen aspect ratio for preview calculations (with safety check)
    property real screenAspectRatio: 16 / 9
    readonly property int effectiveLayoutMode: psHelper.value("arrangement", "LayoutMode")

    spacing: Kirigami.Units.largeSpacing

    PerScreenOverrideHelper {
        id: psHelper

        controller: root.controller
        // Shared app-wide scope — a monitor picked anywhere stays picked here.
        scope: root.controller.parts.scope
        overrides: root.controller.parts.overrides
    }

    // Info message
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Information
        text: i18n("The zone selector popup appears when dragging windows to screen edges, allowing quick layout selection.")
        visible: true
    }

    // Enable toggle. Intentionally app-wide (not per-monitor): it is the global
    // gate for the feature. Only the three cards below (Position & Trigger,
    // Layout, Preview Size) carry the header scope chip and store per-monitor
    // overrides.
    SettingsRow {
        title: i18n("Zone selector popup")
        searchAnchor: "zoneSelectorEnabled"
        description: i18n("Show a layout picker when dragging windows to screen edges")

        ConfigSwitch {
            controller: root.controller
            anchor: "zoneSelectorEnabled"
            accessibleName: i18n("Enable zone selector popup")
        }
    }

    ZoneSelectorPositionCard {
        controller: root.controller
        scopeHelper: psHelper
        featureEnabled: root.controller.values.zoneSelectorEnabled
    }

    // Layout Arrangement card — snapping-only (grid/vertical arrangements
    // have no meaning for the strip popup's single card row).
    Item {
        Layout.fillWidth: true
        implicitHeight: layoutCard.implicitHeight

        SettingsCard {
            id: layoutCard

            anchors.fill: parent
            enabled: root.controller.values.zoneSelectorEnabled
            headerText: i18n("Layout arrangement")
            searchAnchor: "layoutArrangement"
            collapsible: true
            scopeEnabled: true
            scope: root.controller.parts.scope
            scopeOverrides: root.controller.parts.overrides
            scopeSection: "arrangement"

            contentItem: ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                SettingsRow {
                    title: i18n("Arrangement")
                    searchAnchor: "arrangement"
                    description: i18n("How layout previews are arranged in the popup")

                    ConfigComboBox {
                        Accessible.name: i18n("Arrangement")
                        controller: root.controller
                        anchor: "arrangement"
                        scopeHelper: psHelper
                        overrideKey: "LayoutMode"
                    }
                }

                SettingsSeparator {
                    visible: root.effectiveLayoutMode === 0
                }

                SettingsRow {
                    visible: root.effectiveLayoutMode === 0
                    title: i18n("Grid columns")
                    searchAnchor: "gridColumns"
                    description: i18n("Number of layout previews per row")

                    ConfigSpinBox {
                        accessibleName: i18n("Grid columns")
                        controller: root.controller
                        anchor: "gridColumns"
                        scopeHelper: psHelper
                        overrideKey: "GridColumns"
                        unitText: ""
                    }
                }

                SettingsSeparator {
                    visible: root.effectiveLayoutMode === 0
                }

                SettingsRow {
                    visible: root.effectiveLayoutMode === 0
                    title: i18n("Max visible rows")
                    searchAnchor: "maxVisibleRows"
                    description: i18n("Scrolling enabled when more rows exist")

                    ConfigSpinBox {
                        accessibleName: i18n("Max visible rows")
                        controller: root.controller
                        anchor: "maxVisibleRows"
                        scopeHelper: psHelper
                        overrideKey: "MaxRows"
                        unitText: ""
                    }
                }
            }
        }
    }

    ZoneSelectorPreviewSizeCard {
        controller: root.controller
        scopeHelper: psHelper
        featureEnabled: root.controller.values.zoneSelectorEnabled
        screenAspectRatio: root.screenAspectRatio
    }
}
