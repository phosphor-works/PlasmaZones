// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami

/**
 * The KWin consent warning of the workspace behavior page: dynamic
 * workspaces are on, but KWin's per-output virtual desktops setting is off
 * and no consent to turn it on is pending. It writes a HostSettings key and
 * asks about kwinrc, so it is part of the plasmazones module, and its
 * strings are in the catalog of that module. WorkspacesBehaviorPage.qml says
 * when it shows and how the consent works.
 */
Kirigami.InlineMessage {
    /// Whether dynamic workspaces are on.
    required property bool featureEnabled
    /// Whether dynamic workspaces can run (the `active` of the workspaces part).
    required property bool featureActive

    type: Kirigami.MessageType.Warning
    text: i18n("Dynamic workspaces need KWin to switch virtual desktops independently on each monitor. PlasmaZones can turn on KWin's per-output virtual desktops setting when you save. It never turns the setting back off.")
    visible: featureEnabled && !featureActive

    actions: [
        Kirigami.Action {
            text: i18n("Turn On KWin Setting")
            icon.name: "dialog-ok-apply"
            onTriggered: hostSettings.workspacesManageKWinPerOutput = true
        }
    ]
}
