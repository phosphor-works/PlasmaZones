// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

/**
 * The row of the workspace behavior page that replaces the KWin desktop
 * shortcuts. It is a HostSettings key about the shortcuts of KWin, so it is
 * part of the plasmazones module (settings/modules/plasmazones.json,
 * extension "workspacesRebindKWinShortcuts"), and its strings are in the
 * catalog of that module.
 *
 * The six actions are the daemon's kwinDesktopActions()
 * (daemon/workspaces.cpp). The text names them, because the user has to
 * find them in System Settings to check or undo the change.
 */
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
