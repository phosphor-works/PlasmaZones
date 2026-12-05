// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/// The kinds of desktop transition leg and the pure decisions and data on
/// them, with no KWin or GL type, so the unit tests can include this header
/// from the effect tree.
namespace PlasmaZones {

/// What a desktop transition leg blends. A Switch blends two desktops. A peek
/// leg hides the windows to show the desktop (PeekHide) or shows them again
/// (PeekShow).
enum class DesktopLegKind {
    Switch,
    PeekHide,
    PeekShow,
};

/// True when a new peek leg of kind @p desired, started while a leg of kind
/// @p live runs on the same output, resumes that leg from what is on screen.
/// Only the opposite peek leg resumes. A Switch blends other endpoints, so its
/// progress means nothing to a peek, and a leg of the same kind is a restart.
/// A resumed leg continues the visible motion, so it also keeps the iLegSeed
/// of the leg it displaces.
constexpr bool peekLegResumes(DesktopLegKind live, DesktopLegKind desired)
{
    return live != DesktopLegKind::Switch && desired != DesktopLegKind::Switch && live != desired;
}

/// The iLegSeed of the desktop switch that the current event-loop turn
/// started. Under global virtual desktops KWin reports one switch as one
/// desktopChanged signal for each output, all in one turn, so the manager sees
/// one begin() per output. One switch is one leg, so every output of it shares
/// one seed. The manager clears the memo at the end of the turn, so the next
/// switch draws a new seed even when it has the same endpoints.
///
/// The endpoints are opaque pointers (the KWin desktops), so this stays pure
/// data that the unit tests can drive.
struct SwitchSeedMemo
{
    const void* from = nullptr;
    const void* to = nullptr;
    float seed = 0.0f;
    bool valid = false;

    /// The seed for a switch from @p fromDesktop to @p toDesktop: the memo's
    /// seed when this turn already started that switch, else @p drawn, which
    /// the memo then holds for the rest of the turn.
    float seedFor(const void* fromDesktop, const void* toDesktop, float drawn)
    {
        if (valid && from == fromDesktop && to == toDesktop) {
            return seed;
        }
        from = fromDesktop;
        to = toDesktop;
        seed = drawn;
        valid = true;
        return drawn;
    }

    /// End of the turn: the next switch is a new leg.
    void clear()
    {
        valid = false;
    }
};

} // namespace PlasmaZones
