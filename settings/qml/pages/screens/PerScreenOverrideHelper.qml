// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

/**
 * @brief Reusable per-screen override logic for settings pages
 *
 * Reads and writes the settings of a per-monitor card: the override of the
 * screen in scope when there is one, else the global value.
 *
 * The helper has two forms while the per-monitor pages move to page data.
 * Use the first form for a page that is a ConfigPage:
 *
 *   PerScreenOverrideHelper {
 *       id: psHelper
 *       controller: root.controller
 *       scope: root.controller.parts.scope
 *       overrides: root.controller.parts.overrides
 *   }
 *
 * Then: psHelper.value(anchor, overrideKey)
 *       psHelper.write(anchor, overrideKey, value)
 *
 * `scope` is the shared MonitorScope, and `overrides` is the
 * PerScreenOverrides part of the domain of the page. The anchor is the anchor
 * of the global setting in the page data. The override key is the key of the
 * per-screen override, which can differ from the config key.
 *
 * The old form, for a page that is not a ConfigPage yet, takes
 * SettingsController as `appSettings` and the names of its getter and setter
 * of the domain:
 *
 *   PerScreenOverrideHelper {
 *       id: psHelper
 *       appSettings: settingsController
 *       selectedScreenName: settingsController.scopeScreenName
 *       getterMethod: "getPerScreenAutotileSettings"
 *       setterMethod: "setPerScreenAutotileSetting"
 *   }
 *
 * Then: psHelper.settingValue(key, globalValue)
 *       psHelper.writeSetting(key, value, globalSetter)
 *
 * Resetting a monitor's overrides is owned by the card's MonitorScopeChip,
 * not this helper — the helper reloads reactively when the overrides change
 * (see the two Connections below).
 */
QtObject {
    id: helper

    // The first form: the ConfigPage of the page and two of its parts.
    property QtObject controller: null
    property QtObject scope: null
    property QtObject overrides: null
    // The old form: SettingsController and the names of its methods.
    property var appSettings: null
    property string getterMethod: ""
    property string setterMethod: ""
    property string selectedScreenName: scope ? scope.scopeScreenName : ""
    readonly property bool isPerScreen: selectedScreenName !== ""
    readonly property bool hasOverrides: isPerScreen && Object.keys(perScreenOverrides).length > 0
    property var perScreenOverrides: ({})

    function reload() {
        // Gate on selectedScreenName directly, NOT the derived isPerScreen
        // property. reload() runs from onSelectedScreenNameChanged, and on the
        // ""→screen transition the isPerScreen binding has not necessarily
        // recomputed yet when this handler fires. Reading a stale isPerScreen
        // (false) would take the else branch and wipe the freshly-scoped
        // overrides to {}, leaving the control stuck on the global value when
        // switching from "All Monitors" to a specific monitor (discussion #661).
        if (selectedScreenName === "")
            perScreenOverrides = {};
        else if (overrides)
            perScreenOverrides = overrides.overrides(selectedScreenName);
        else
            perScreenOverrides = appSettings[getterMethod](selectedScreenName);
    }

    function settingValue(key, globalValue) {
        if (isPerScreen && perScreenOverrides.hasOwnProperty(key))
            return perScreenOverrides[key];

        return globalValue;
    }

    function writeSetting(key, value, globalSetter) {
        if (isPerScreen) {
            // The setter emits the change signal of the domain synchronously,
            // so reload() reinstalls the authoritative (validated, possibly
            // clamped) override map before this returns. Don't write an
            // optimistic local copy — it would clobber that with the raw input
            // and diverge from the backend on any clamped/rejected value.
            if (overrides)
                overrides.setOverride(selectedScreenName, key, value);
            else
                appSettings[setterMethod](selectedScreenName, key, value);
        } else {
            globalSetter(value);
        }
    }

    // The value of the setting at `anchor` for the screen in scope: its
    // override `key` when the screen has one, else the global value.
    function value(anchor, key) {
        return settingValue(key, controller.values[anchor]);
    }

    // Writes the setting at `anchor`: the override `key` of the screen in
    // scope, or the global value under "All Monitors". Give `setter` for a
    // key whose global setter is hand-written, because it clamps or writes
    // more than one key. Without it, the global write goes to the values of
    // the page.
    function write(anchor, key, newValue, setter) {
        writeSetting(key, newValue, setter ? setter : function (globalValue) {
            helper.controller.values[anchor] = globalValue;
        });
    }

    onSelectedScreenNameChanged: reload()

    // Reload when overrides change anywhere for this domain (e.g. a
    // MonitorScopeChip "Reset this monitor" clears the current monitor) so
    // bound card values refresh even though the selected screen didn't change.
    property Connections _overrideWatch: Connections {
        target: helper.overrides
        function onChanged() {
            helper.reload();
        }
    }
    property Connections _oldOverrideWatch: Connections {
        target: helper.overrides ? null : helper.appSettings
        function onPerScreenOverridesChanged() {
            helper.reload();
        }
    }
}
