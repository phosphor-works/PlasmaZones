// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// A ModifierComboBox bound to one modifier setting of a ConfigPageController,
// by its anchor.
ModifierComboBox {
    id: root

    required property QtObject controller
    required property string anchor

    modifierValue: root.controller.values[root.anchor]
    onModifierSelected: value => {
        root.controller.values[root.anchor] = value;
    }
}
