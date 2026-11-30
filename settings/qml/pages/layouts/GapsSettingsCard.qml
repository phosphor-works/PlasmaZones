// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// The Gaps card: the shared inner and outer gaps. It binds each gap by the
// anchor of its page data (windowAppearancePageEntries() in pagedata.cpp)
// through the ConfigPage of the host page as `controller`. The gaps are
// per-monitor: `scopeHelper` is the PerScreenOverrideHelper of the host, and
// each gap reads and writes the override of the screen in scope before the
// global value. The host gives the card the scope chip of the "gap" section.
SettingsCard {
    id: root

    required property QtObject controller
    required property QtObject scopeHelper
    // Defaults; a host may override the label and description.
    property string primaryGapLabel: i18n("Inner gap")
    property string primaryGapDescription: i18n("Space between tiled windows")
    property string outerGapLabel: i18n("Outer gap")
    property string outerGapDescription: i18n("Space from screen edges to tiled windows")

    // A spin box bound to one gap: its range comes from the schema of the key
    // at `anchor`, and `overrideKey` is the key of the per-screen override.
    component GapSpinBox: SpinBox {
        id: gapSpinBox

        required property string anchor
        required property string overrideKey
        readonly property var meta: root.controller.meta(gapSpinBox.anchor)

        from: gapSpinBox.meta.minimum
        to: gapSpinBox.meta.maximum
        onValueModified: root.scopeHelper.write(gapSpinBox.anchor, gapSpinBox.overrideKey, gapSpinBox.value)

        // A guarded Binding, not a plain `value:` binding: the control echoes
        // each edit into its own value, which would destroy a plain binding.
        Binding on value {
            value: root.scopeHelper.value(gapSpinBox.anchor, gapSpinBox.overrideKey)
            when: !gapSpinBox.activeFocus
            restoreMode: Binding.RestoreNone
        }
    }

    headerText: i18n("Gaps")
    collapsible: true

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        SettingsRow {
            title: root.primaryGapLabel
            searchAnchor: "primaryGap"
            description: root.primaryGapDescription

            GapSpinBox {
                anchor: "primaryGap"
                overrideKey: "InnerGap"
                Accessible.name: root.primaryGapLabel
            }
        }

        SettingsRow {
            visible: !tilePerSideSwitch.checked
            title: root.outerGapLabel
            searchAnchor: "outerGap"
            description: root.outerGapDescription

            GapSpinBox {
                anchor: "outerGap"
                overrideKey: "OuterGap"
                Accessible.name: root.outerGapLabel
            }
        }

        SettingsSeparator {}

        SettingsRow {
            title: i18n("Per-side outer gaps")
            searchAnchor: "perSideOuterGaps"
            description: tilePerSideSwitch.checked ? i18n("Set different gap sizes for each screen edge") : i18n("Use a single outer gap value for all edges")

            SettingsSwitch {
                id: tilePerSideSwitch

                checked: root.scopeHelper.value("perSideOuterGaps", "UsePerSideOuterGap")
                accessibleName: i18n("Set gaps per side")
                onToggled: function (newValue) {
                    root.scopeHelper.write("perSideOuterGaps", "UsePerSideOuterGap", newValue);
                }
            }
        }

        // Per-side gap grid (only when per-side is enabled)
        GridLayout {
            visible: tilePerSideSwitch.checked
            Layout.alignment: Qt.AlignRight
            Layout.rightMargin: Kirigami.Units.largeSpacing
            columns: 4
            columnSpacing: Kirigami.Units.largeSpacing
            rowSpacing: Kirigami.Units.smallSpacing

            Label {
                text: i18n("Top")
            }

            GapSpinBox {
                anchor: "outerGapTop"
                overrideKey: "OuterGapTop"
                Accessible.name: i18nc("@label", "Top gap")
            }

            Label {
                text: i18n("Bottom")
            }

            GapSpinBox {
                anchor: "outerGapBottom"
                overrideKey: "OuterGapBottom"
                Accessible.name: i18nc("@label", "Bottom gap")
            }

            Label {
                text: i18n("Left")
            }

            GapSpinBox {
                anchor: "outerGapLeft"
                overrideKey: "OuterGapLeft"
                Accessible.name: i18nc("@label", "Left gap")
            }

            Label {
                text: i18n("Right")
            }

            GapSpinBox {
                anchor: "outerGapRight"
                overrideKey: "OuterGapRight"
                Accessible.name: i18nc("@label", "Right gap")
            }
        }
    }
}
