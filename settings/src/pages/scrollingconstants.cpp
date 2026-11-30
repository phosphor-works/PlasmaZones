// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "scrollingconstants.h"
#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>

namespace PlasmaZones {

// The scrolling kind vocabularies and value bounds, read straight from
// ConfigDefaults — the C++ side is the single home for these numbers. The
// scrolling pages bind this map instead of re-spelling the literals in QML,
// which would otherwise duplicate the kind ints, the slider and spin ranges,
// and the preset ceiling across the C++/QML boundary.
//
// Template-authoring caps are NOT here: template editing lives in the
// editor process, whose EditorTemplateModel::scrollingConstants() carries
// its own copy of the ceilings the store enforces.
//
// The map covers both dimensions, not just widths: width kinds and their
// value bounds, the height kinds and their fixed-pixel range, the editing
// steps for each, the preset-index ceiling, the shortcut adjust-step percent
// bounds, and the tab indicator's numeric ranges and its fully-rounded
// corner-radius sentinel. Only the height kinds the QML actually keys rows off
// are exported. Auto and ClientDecides have no rows of their own (they are the
// fall-through when neither Fixed nor Preset matches), so exporting them would
// be unread entries.
QVariantMap scrollingConstants()
{
    return {
        {QStringLiteral("kindProportion"), ConfigDefaults::scrollingWidthKindProportion()},
        {QStringLiteral("kindFixed"), ConfigDefaults::scrollingWidthKindFixed()},
        {QStringLiteral("kindClientDecides"), ConfigDefaults::scrollingWidthKindClientDecides()},
        {QStringLiteral("proportionMin"), ConfigDefaults::scrollingDefaultColumnWidthProportionMin()},
        {QStringLiteral("proportionMax"), ConfigDefaults::scrollingDefaultColumnWidthProportionMax()},
        {QStringLiteral("fixedMin"), ConfigDefaults::scrollingDefaultColumnWidthFixedMin()},
        {QStringLiteral("fixedMax"), ConfigDefaults::scrollingDefaultColumnWidthFixedMax()},
        {QStringLiteral("proportionStep"), ConfigDefaults::scrollingDefaultColumnWidthProportionStep()},
        {QStringLiteral("fixedStep"), ConfigDefaults::scrollingDefaultColumnWidthFixedStep()},
        // Bounds for the shortcut adjust-step percent rows (Window Handling
        // card) — a different thing from the editor-granularity steps above,
        // see ConfigDefaults.
        {QStringLiteral("stepPercentMin"), ConfigDefaults::scrollingStepPercentMin()},
        {QStringLiteral("stepPercentMax"), ConfigDefaults::scrollingStepPercentMax()},
        {QStringLiteral("ffmMaxScrollMin"), ConfigDefaults::scrollingFocusFollowsMouseMaxScrollMin()},
        {QStringLiteral("ffmMaxScrollMax"), ConfigDefaults::scrollingFocusFollowsMouseMaxScrollMax()},
        // Preset kind + the schema's stored-index ceiling. The QML spins take
        // the smaller of this and the live list length, so a shrunk list can
        // never leave the spin offering an index the schema would clamp.
        {QStringLiteral("kindPreset"), ConfigDefaults::scrollingWidthKindPreset()},
        {QStringLiteral("presetIndexMax"), ConfigDefaults::scrollingPresetIndexMax()},
        {QStringLiteral("heightKindFixed"), ConfigDefaults::scrollingHeightKindFixed()},
        {QStringLiteral("heightKindPreset"), ConfigDefaults::scrollingHeightKindPreset()},
        {QStringLiteral("heightFixedMin"), ConfigDefaults::scrollingDefaultWindowHeightMin()},
        {QStringLiteral("heightFixedMax"), ConfigDefaults::scrollingDefaultWindowHeightMax()},
        {QStringLiteral("heightFixedStep"), ConfigDefaults::scrollingDefaultWindowHeightStep()},
        // Tab indicator (Scrolling.TabIndicator). Bounds and steps only — the
        // style and position VOCABULARIES are deliberately absent: both combos
        // build their model from valueOptions("Scrolling.TabIndicator", ...)
        // with valueRole "value", so they never read a wire value from here.
        // Exporting them would be the unread entry this function's own policy
        // note above forbids.
        //
        // The gap floor is NEGATIVE on purpose (it draws the indicator over
        // the window) and the corner-radius floor IS the "fully rounded"
        // sentinel — the page spells that one as a toggle, not as -1 in a spin
        // box, so it needs the sentinel value as well as the range.
        {QStringLiteral("tabGapMin"), ConfigDefaults::scrollingTabIndicatorGapMin()},
        {QStringLiteral("tabGapMax"), ConfigDefaults::scrollingTabIndicatorGapMax()},
        {QStringLiteral("tabWidthMin"), ConfigDefaults::scrollingTabIndicatorWidthMin()},
        {QStringLiteral("tabWidthMax"), ConfigDefaults::scrollingTabIndicatorWidthMax()},
        {QStringLiteral("tabLengthMin"), ConfigDefaults::scrollingTabIndicatorLengthProportionMin()},
        {QStringLiteral("tabLengthMax"), ConfigDefaults::scrollingTabIndicatorLengthProportionMax()},
        {QStringLiteral("tabLengthStep"), ConfigDefaults::scrollingTabIndicatorLengthProportionStep()},
        {QStringLiteral("tabGapsBetweenMin"), ConfigDefaults::scrollingTabIndicatorGapsBetweenTabsMin()},
        {QStringLiteral("tabGapsBetweenMax"), ConfigDefaults::scrollingTabIndicatorGapsBetweenTabsMax()},
        {QStringLiteral("tabCornerRadiusPill"), ConfigDefaults::scrollingTabIndicatorCornerRadiusPill()},
        {QStringLiteral("tabCornerRadiusMax"), ConfigDefaults::scrollingTabIndicatorCornerRadiusMax()},
        // Drop indicator (Scrolling.DropIndicator). Bounds only, same policy
        // as the tab block above. The border bounds mirror the snapping zone
        // overlay's so the two highlights cannot drift apart visually.
        {QStringLiteral("dropOpacityMin"), ConfigDefaults::scrollingDropIndicatorOpacityMin()},
        {QStringLiteral("dropOpacityMax"), ConfigDefaults::scrollingDropIndicatorOpacityMax()},
        {QStringLiteral("dropBorderWidthMin"), ConfigDefaults::scrollingDropIndicatorBorderWidthMin()},
        {QStringLiteral("dropBorderWidthMax"), ConfigDefaults::scrollingDropIndicatorBorderWidthMax()},
        {QStringLiteral("dropBorderRadiusMin"), ConfigDefaults::scrollingDropIndicatorBorderRadiusMin()},
        {QStringLiteral("dropBorderRadiusMax"), ConfigDefaults::scrollingDropIndicatorBorderRadiusMax()},
        // Edge auto-scroll (Scrolling.Behavior.DragScroll). Bounds only,
        // same policy as the two indicator blocks above.
        {QStringLiteral("dragScrollTriggerWidthMin"), ConfigDefaults::scrollingDragScrollTriggerWidthMin()},
        {QStringLiteral("dragScrollTriggerWidthMax"), ConfigDefaults::scrollingDragScrollTriggerWidthMax()},
        {QStringLiteral("dragScrollDelayMsMin"), ConfigDefaults::scrollingDragScrollDelayMsMin()},
        {QStringLiteral("dragScrollDelayMsMax"), ConfigDefaults::scrollingDragScrollDelayMsMax()},
        {QStringLiteral("dragScrollMaxSpeedMin"), ConfigDefaults::scrollingDragScrollMaxSpeedMin()},
        {QStringLiteral("dragScrollMaxSpeedMax"), ConfigDefaults::scrollingDragScrollMaxSpeedMax()},
    };
}

} // namespace PlasmaZones
