// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/// What a write of snapping's tiled mark (SnapHandler::markWindowSnapped and
/// clearWindowSnapped) runs, header-only so the table is unit-testable without
/// a compositor (same pattern as plasmazoneseffect/windowflagedges.h).
///
/// The mark is the snapping half of the Tiled appearance scope
/// (PlasmaZonesEffect::windowMatchesAppearanceScope), so the border, the hidden
/// title bar and the opacity tint of the default appearance all read it. The
/// border is rebuilt at once on every write. The title bar and the stacking
/// layer are reconciled only by the rule re-resolve, so a write that flips the
/// mark queues that re-resolve itself. It cannot wait for the daemon's
/// windowFloatingChanged or windowStateChanged: those are separate D-Bus
/// messages from the zone apply that writes the mark, and the coalesced
/// re-resolve they queue can run before the apply arrives. It then read the
/// window as not snapped, and nothing ran it again, so a window put back in its
/// zone kept its title bar (issue #1435). TilingHandler::markWindowTiled and
/// clearWindowTiledAllScreens do the same for the autotile half of the scope.
namespace PlasmaZones::SnapMarkEdges {

enum class Write {
    Mark, ///< markWindowSnapped: the window occupies a zone on a snapping screen
    Clear, ///< clearWindowSnapped: the window occupies no zone
};

struct Actions
{
    bool rebuildDecoration = false; ///< re-resolve the border overlay now
    bool reresolveRules = false; ///< queue the rule re-resolve (title bar, layer, rule verdicts)
};

/// The actions for @p write on a window whose mark was @p wasMarked before it.
constexpr Actions actionsFor(Write write, bool wasMarked)
{
    switch (write) {
    case Write::Mark:
        return {true, !wasMarked};
    case Write::Clear:
        return {true, wasMarked};
    }
    return {};
}

} // namespace PlasmaZones::SnapMarkEdges
