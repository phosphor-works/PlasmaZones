// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// A WideComboBox bound to one setting with choices of a ConfigPage, by its
// anchor. The options come from controller.options(anchor), which reads the
// choices of the key from the schema and the words from the label table.
WideComboBox {
    id: root

    required property QtObject controller
    required property string anchor

    textRole: "text"
    valueRole: "value"
    model: root.controller.options(root.anchor)
    storedValue: root.controller.values[root.anchor]
    onActivated: root.controller.values[root.anchor] = root.currentValue
}
