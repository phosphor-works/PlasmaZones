// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// A SettingsSlider for a fraction setting of a ConfigPageController, shown in
// whole percent. The range comes from the schema of the key. Percent units,
// not the stored fraction: a step of 1/100 lands on values like
// 0.35000000000000003, which never compare equal to a saved 0.35.
SettingsSlider {
    id: root

    required property QtObject controller
    required property string anchor
    readonly property var meta: root.controller.meta(root.anchor)

    from: Math.round(root.meta.minimum * 100)
    to: Math.round(root.meta.maximum * 100)
    stepSize: 1
    tickMarkStepSize: 10
    value: Math.round(root.controller.values[root.anchor] * 100)
    formatValue: function (v) {
        return i18nc("a whole-number percentage", "%1%", Math.round(v));
    }
    onMoved: value => {
        root.controller.values[root.anchor] = Math.round(value) / 100;
    }
}
