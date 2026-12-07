// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmazones.settings

/**
 * The Rendering section of the General page: the GPU that plasmazonesd
 * renders with. The daemon always renders through Vulkan. It is a section of the plasmazones module
 * on a page of the placement module (settings/modules/plasmazones.json,
 * extension "rendering"), so its strings are in the catalog of that module.
 */
SettingsCard {
    id: root

    /// The ConfigPage of the General page.
    required property QtObject controller
    /// The `rendering` part (HostRendering): the startup snapshots and the GPU list.
    required property QtObject rendering
    /// The daemon slice: whether plasmazonesd runs.
    required property QtObject daemon

    headerText: i18n("Rendering")
    collapsible: true
    searchAnchor: "rendering"

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        SettingsRow {
            title: i18n("Rendering device")
            description: i18n("GPU that draws the zone overlays and on-screen displays. Automatic lets the graphics driver decide. KWin composites window contents, so those are unaffected.")
            searchAnchor: "gpuDevice"

            WideComboBox {
                enabled: !root.daemon.running
                // Device names are unbounded machine data and the
                // SettingsRow control slot is a plain Row positioner
                // (no Layout.* sizing, no clipping), so cap the
                // collapsed field width; the popup still sizes to the
                // widest item.
                width: Kirigami.Units.gridUnit * 14
                Accessible.name: i18n("Rendering device")
                textRole: "text"
                valueRole: "value"
                // Machine-dependent, so enumerated by the page
                // controller instead of declared in the schema.
                model: root.rendering.availableGpus
                storedValue: hostSettings.gpuDevice
                // Guard the write: `enabled` does not reach an
                // already-open popup (it re-parents to the Overlay),
                // so a daemon that starts while the popup is up could
                // otherwise still commit a rendering change. The
                // refusal branch must revert the display — the combo
                // committed currentIndex before activated() fired.
                onActivated: {
                    if (root.daemon.running) {
                        revertToStoredValue();
                        return;
                    }
                    hostSettings.gpuDevice = currentValue;
                }
            }
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            // Match SettingsRow's horizontal inset so the banner lines
            // up with the rows above it instead of running edge-to-edge
            // to the card border.
            Layout.leftMargin: Kirigami.Units.largeSpacing
            Layout.rightMargin: Kirigami.Units.largeSpacing
            type: Kirigami.MessageType.Information
            text: root.daemon.running ? i18n("Stop the daemon to change rendering settings.") : i18n("Rendering changes take effect the next time the daemon starts.")
            visible: root.daemon.running || hostSettings.gpuDevice !== root.rendering.startupGpuDevice
        }
    }
}
