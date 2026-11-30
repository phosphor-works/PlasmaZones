// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pagedata.h"
#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>

namespace PlasmaZones {

const QList<PhosphorControl::ConfigEntry>& editorPageEntries()
{
    using CD = ConfigDefaults;
    static const QList<PhosphorControl::ConfigEntry> entries = [] {
        const QString shortcuts = QStringLiteral("editorShortcuts");
        const QString snapping = QStringLiteral("editorSnapping");
        const QString fillOnDrop = QStringLiteral("editorFillOnDrop");
        const QString appearance = QStringLiteral("editorAppearance");
        return QList<PhosphorControl::ConfigEntry>{
            {QStringLiteral("editorDuplicateShortcut"), CD::editorShortcutsGroup(), CD::duplicateKey(), shortcuts},
            {QStringLiteral("editorSplitHorizontalShortcut"), CD::editorShortcutsGroup(), CD::splitHorizontalKey(),
             shortcuts},
            {QStringLiteral("editorSplitVerticalShortcut"), CD::editorShortcutsGroup(), CD::splitVerticalKey(),
             shortcuts},
            {QStringLiteral("editorFillShortcut"), CD::editorShortcutsGroup(), CD::fillKey(), shortcuts},
            {QStringLiteral("editorGridSnapping"), CD::editorSnappingGroup(), CD::gridEnabledKey(), snapping},
            {QStringLiteral("editorEdgeSnapping"), CD::editorSnappingGroup(), CD::edgeEnabledKey(), snapping},
            {QStringLiteral("editorSnapIntervalX"), CD::editorSnappingGroup(), CD::intervalXKey(), snapping},
            {QStringLiteral("editorSnapIntervalY"), CD::editorSnappingGroup(), CD::intervalYKey(), snapping},
            {QStringLiteral("editorSnapOverrideModifier"), CD::editorSnappingGroup(), CD::overrideModifierKey(),
             snapping},
            // The toggle of the Fill on Drop card is this setting, so its anchor
            // is the anchor of the card.
            {fillOnDrop, CD::editorFillOnDropGroup(), CD::enabledKey(), fillOnDrop},
            {QStringLiteral("editorFillOnDropModifier"), CD::editorFillOnDropGroup(), CD::modifierKey(), fillOnDrop},
            {QStringLiteral("editorBackgroundOpacity"), CD::editorBackgroundGroup(), CD::opacityKey(), appearance},
        };
    }();
    return entries;
}

} // namespace PlasmaZones
