// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// A SettingsSpinBox bound to one integer setting of a ConfigPageController,
// by its anchor. The range comes from the schema of the key.
SettingsSpinBox {
    id: root

    required property QtObject controller
    required property string anchor
    readonly property var meta: root.controller.meta(root.anchor)

    from: root.meta.minimum
    to: root.meta.maximum
    onValueModified: value => {
        root.controller.values[root.anchor] = value;
    }

    // A guarded Binding, not a plain `value:` binding: the control echoes
    // each edit back into its own value, which would destroy a plain binding
    // after the first edit and strand every later change from the config.
    Binding on value {
        value: root.controller.values[root.anchor]
        when: !root.editing
        restoreMode: Binding.RestoreNone
    }
}
