// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/**
 * @brief The snapping Window Handling card, shared between the advanced
 * Snapping → Window page and the simple-mode Snapping page. The hosting
 * page passes its ConfigPage in, and each row binds its setting by anchor.
 */
SettingsCard {
    id: card

    /// The ConfigPage of the hosting page.
    required property QtObject controller

    headerText: i18n("Window handling")
    searchAnchor: "windowHandling"
    collapsible: true

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        SettingsRow {
            title: i18n("Re-snap on resolution change")
            searchAnchor: "reSnapOnResolutionChange"
            description: i18n("Move windows back to their zones after the screen resolution changes")

            ConfigSwitch {
                accessibleName: i18n("Re-snap on resolution change")
                controller: card.controller
                anchor: "reSnapOnResolutionChange"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Open new windows in the last-used zone")
            searchAnchor: "openNewWindowsInLastUsedZone"
            description: i18n("Snap every newly opened window into whichever zone you most recently snapped a window into")

            ConfigSwitch {
                accessibleName: i18n("Open new windows in the last-used zone")
                controller: card.controller
                anchor: "openNewWindowsInLastUsedZone"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Auto-assign new windows for all layouts")
            searchAnchor: "autoAssignNewWindowsAllLayouts"
            description: i18n("Fill the first empty zone when a new window opens. When on, this overrides each layout's individual auto-assign toggle and applies to every layout.")

            ConfigSwitch {
                accessibleName: i18n("Auto-assign new windows for all layouts")
                controller: card.controller
                anchor: "autoAssignNewWindowsAllLayouts"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Restore size on unsnap")
            searchAnchor: "restoreSizeOnUnsnap"
            description: i18n("Return a window to its original size when dragged out of a zone")

            ConfigSwitch {
                accessibleName: i18n("Restore original size on unsnap")
                controller: card.controller
                anchor: "restoreSizeOnUnsnap"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Restore windows to their previous zone")
            searchAnchor: "restoreWindowsToPreviousZone"
            description: i18n("When an app reopens, during the session or after a logout, return it to the zone it was last snapped in")

            ConfigSwitch {
                accessibleName: i18n("Restore windows to their previous zone")
                controller: card.controller
                anchor: "restoreWindowsToPreviousZone"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Restore unsnapped windows to their previous position and size")
            searchAnchor: "restoreUnsnappedWindowsPosition"
            description: i18n("When an unsnapped window reopens, during the session or after a logout, it returns to the position, size and monitor it was last on instead of wherever the compositor would place it and whatever size the app asked for. A rule can override this either way, opting individual windows in or out.")

            ConfigSwitch {
                accessibleName: i18n("Restore unsnapped windows to their previous position and size")
                controller: card.controller
                anchor: "restoreUnsnappedWindowsPosition"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Keep floating windows above")
            searchAnchor: "keepFloatingAbove"
            description: i18n("Keep the windows you float stacked above the windows snapped into zones. A rule that sets a window layer takes precedence for the windows it matches.")

            ConfigSwitch {
                accessibleName: i18n("Keep floating windows above")
                controller: card.controller
                anchor: "keepFloatingAbove"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Unfloat to a zone when there is no previous zone")
            searchAnchor: "unfloatToZoneFallback"
            description: i18n("When you unfloat a window with no zone to return to on its monitor and desktop, snap it to a fallback zone (last used, then first empty, then the first zone) instead of leaving it floating.")

            ConfigSwitch {
                accessibleName: i18n("Unfloat to a zone when there is no previous zone")
                controller: card.controller
                anchor: "unfloatToZoneFallback"
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Sticky windows")
            searchAnchor: "stickyWindows"
            description: i18n("How to handle windows that appear on all desktops")

            ConfigComboBox {
                Accessible.name: i18n("Sticky windows")
                controller: card.controller
                anchor: "stickyWindows"
            }
        }
    }
}
