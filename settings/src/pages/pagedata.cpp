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

const QList<PhosphorControl::ConfigEntry>& scrollingTabsPageEntries()
{
    using CD = ConfigDefaults;
    static const QList<PhosphorControl::ConfigEntry> entries = [] {
        const QString group = CD::scrollingTabIndicatorGroup();
        const QString indicator = QStringLiteral("tabIndicator");
        const QString sizing = QStringLiteral("tabIndicatorSizing");
        const QString colors = QStringLiteral("tabIndicatorColors");
        return QList<PhosphorControl::ConfigEntry>{
            {QStringLiteral("tabIndicatorEnabled"), group, CD::enabledKey(), indicator},
            {QStringLiteral("tabIndicatorStyle"), group, CD::styleKey(), indicator},
            {QStringLiteral("tabIndicatorPosition"), group, CD::positionKey(), indicator},
            {QStringLiteral("tabIndicatorHideWhenSingleTab"), group, CD::hideWhenSingleTabKey(), indicator},
            {QStringLiteral("tabIndicatorPlaceWithinColumn"), group, CD::placeWithinColumnKey(), sizing},
            {QStringLiteral("tabIndicatorGap"), group, CD::gapKey(), sizing},
            {QStringLiteral("tabIndicatorWidth"), group, CD::widthKey(), sizing},
            {QStringLiteral("tabIndicatorLength"), group, CD::lengthProportionKey(), sizing},
            {QStringLiteral("tabIndicatorGapsBetweenTabs"), group, CD::gapsBetweenTabsKey(), sizing},
            // The "Fully rounded tabs" switch and the "Corner radius" spin box
            // both write this key. The floor of its range is the pill.
            {QStringLiteral("tabIndicatorCornerRadius"), group, CD::cornerRadiusKey(), sizing},
            // The five keys of the Font row (anchor "tabIndicatorFont").
            {QStringLiteral("tabIndicatorFontFamily"), group, CD::fontFamilyKey(), indicator},
            {QStringLiteral("tabIndicatorFontWeight"), group, CD::fontWeightKey(), indicator},
            {QStringLiteral("tabIndicatorFontItalic"), group, CD::fontItalicKey(), indicator},
            {QStringLiteral("tabIndicatorFontUnderline"), group, CD::fontUnderlineKey(), indicator},
            {QStringLiteral("tabIndicatorFontStrikeout"), group, CD::fontStrikeoutKey(), indicator},
            {QStringLiteral("tabIndicatorActiveColor"), group, CD::activeColorKey(), colors},
            {QStringLiteral("tabIndicatorInactiveColor"), group, CD::inactiveColorKey(), colors},
            {QStringLiteral("tabIndicatorUrgentColor"), group, CD::urgentColorKey(), colors},
        };
    }();
    return entries;
}

} // namespace PlasmaZones
