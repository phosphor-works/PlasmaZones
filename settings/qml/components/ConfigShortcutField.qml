// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// A ShortcutCaptureField bound to one shortcut setting of a
// ConfigPageController, by its anchor. The placeholder is the default of the
// key, so the field cannot show a default that a reset does not apply.
ShortcutCaptureField {
    id: root

    required property QtObject controller
    required property string anchor

    shortcuts: root.controller.parts.shortcuts

    keySequence: root.controller.values[root.anchor]
    placeholderText: root.controller.meta(root.anchor).defaultValue
    onKeySequenceModified: seq => {
        root.controller.values[root.anchor] = seq;
    }
}
