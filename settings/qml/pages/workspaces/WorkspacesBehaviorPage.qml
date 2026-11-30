// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.phosphor.control

/**
 * @brief Dynamic workspaces, Behavior leaf.
 *
 * Card order: the KWin consent warning first, then the cap warning, then the
 * Behavior card. The feature's master enable is the sidebar toggle on the
 * Workspaces parent row (the placement-mode pattern), so this page
 * deliberately carries no duplicate enable switch; like the mode pages, its
 * rows stay editable while the feature is off.
 *
 * The consent warning shows while the feature is on but cannot run because
 * KWin's per-output virtual desktops setting is off and no consent to turn it
 * on is pending, which is when the `active` of the workspaces part is false
 * with the feature enabled. That property follows the user's kwinrc while the
 * app runs, so the warning also returns when the KWin setting is turned off
 * later from System Settings.
 *
 * Consent is one-shot. "Turn On KWin Setting" sets the latch
 * (workspacesManageKWinPerOutput); like every other setting on this page it
 * reaches the daemon on Save, not on the click. The daemon then writes
 * kwinrc, reconfigures KWin and clears the latch again, so the latch is true
 * only while a write is still owed. A later switch-off in KWin is the user's
 * choice: the daemon goes dormant, never rewrites the setting on its own, and
 * this warning asks again. No restart is involved either way.
 *
 * The warning hides the moment the latch is set, which is BEFORE Save has
 * committed it. That is deliberate: a warning that stayed up would read as if
 * the consent had not registered.
 */
SettingsFlickable {
    id: root

    // PageHost sets both before the page's bindings run, because this page's
    // registry entry passes context. `controller` is this page's ConfigPage,
    // with the dynamic workspaces state (NamedWorkspaces) as the `workspaces`
    // part. settingsApp is declared even though this page does not read it:
    // PageHost passes it to every such page.
    required property QtObject controller
    required property ApplicationController settingsApp

    readonly property QtObject workspaces: root.controller.parts.workspaces

    contentHeight: content.implicitHeight
    clip: true

    ColumnLayout {
        id: content

        width: parent.width
        spacing: Kirigami.Units.largeSpacing

        // No page-level info banner: the mode pages carry their explanation
        // in row descriptions, and this page does the same. The two
        // InlineMessages below are true WARNINGS, hidden in the normal state.
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Warning
            text: i18n("Dynamic workspaces need KWin to switch virtual desktops independently on each monitor. PlasmaZones can turn on KWin's per-output virtual desktops setting when you save. It never turns the setting back off.")
            visible: root.controller.values.workspacesEnabled && !root.workspaces.active

            actions: [
                Kirigami.Action {
                    text: i18n("Turn On KWin Setting")
                    icon.name: "dialog-ok-apply"
                    onTriggered: hostSettings.workspacesManageKWinPerOutput = true
                }
            ]
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Warning
            text: i18n("Workspace limit reached. New workspaces cannot be added until one is removed.")
            visible: root.workspaces.active && root.workspaces.atCap
        }

        SettingsCard {
            Layout.fillWidth: true
            headerText: i18n("Behavior")
            searchAnchor: "workspacesBehavior"

            contentItem: ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                SettingsRow {
                    title: i18n("Workspace hint")
                    searchAnchor: "workspacesSnapBackOsdHint"
                    description: i18n("Show a hint when a switch lands on a workspace that belongs to another monitor and is sent back.")

                    ConfigSwitch {
                        accessibleName: i18n("Show workspace hint")
                        controller: root.controller
                        anchor: "workspacesSnapBackOsdHint"
                    }
                }

                SettingsSeparator {}

                SettingsRow {
                    title: i18n("Fullscreen windows get their own workspace")
                    searchAnchor: "workspacesFullscreenOwnWorkspace"
                    description: i18n("Move a window that goes fullscreen to a new workspace directly after the one it was on. When it leaves fullscreen, it goes back to its place and the monitor shows that workspace again. When it closes, the monitor shows that workspace again and the window you last used there gets the focus.")

                    ConfigSwitch {
                        accessibleName: i18n("Fullscreen windows get their own workspace")
                        controller: root.controller
                        anchor: "workspacesFullscreenOwnWorkspace"
                    }
                }

                SettingsSeparator {}

                SettingsRow {
                    title: i18n("Borderless windows get their own workspace")
                    searchAnchor: "workspacesBorderlessOwnWorkspace"
                    description: i18n("Treat a window with no title bar that covers its whole screen, such as a borderless game, like a fullscreen window: it moves to a new workspace directly after the one it was on, and goes back when it stops covering the screen.")

                    ConfigSwitch {
                        accessibleName: i18n("Borderless windows get their own workspace")
                        controller: root.controller
                        anchor: "workspacesBorderlessOwnWorkspace"
                    }
                }

                SettingsSeparator {}

                SettingsRow {
                    title: i18n("Maximized windows get their own workspace")
                    searchAnchor: "workspacesMaximizedOwnWorkspace"
                    description: i18n("Move a window that you maximize to a new workspace directly after the one it was on. It stays maximized there. When you restore it, it goes back to its place and the monitor shows that workspace again. When it closes, the monitor shows that workspace again and the window you last used there gets the focus.")

                    ConfigSwitch {
                        accessibleName: i18n("Maximized windows get their own workspace")
                        controller: root.controller
                        anchor: "workspacesMaximizedOwnWorkspace"
                    }
                }

                SettingsSeparator {}

                // The six actions are the daemon's kwinDesktopActions()
                // (daemon/workspaces.cpp); the text names them because the
                // user has to find them in System Settings to check or undo.
                SettingsRow {
                    title: i18n("Replace KWin desktop shortcuts")
                    searchAnchor: "workspacesRebindKWinShortcuts"
                    description: i18n("While dynamic workspaces are on, clear the shortcuts of six KWin actions that step through every monitor's desktops at once: Switch One Desktop Up, Switch One Desktop Down, Switch One Desktop to the Left, Switch One Desktop to the Right, Walk Through Desktops and Walk Through Desktops (Reverse). The workspace focus shortcuts use the Up and Down chords instead. KWin gets its shortcuts back when the feature is turned off.")

                    SettingsSwitch {
                        accessibleName: i18n("Replace KWin desktop shortcuts")
                        checked: hostSettings.workspacesRebindKWinShortcuts
                        onToggled: function (newValue) {
                            hostSettings.workspacesRebindKWinShortcuts = newValue;
                        }
                    }
                }
            }
        }
    }
}
