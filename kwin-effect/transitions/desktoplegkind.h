// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/// The kinds of desktop transition leg and the pure decisions on them, with no
/// KWin or GL type, so the unit tests can include this header from the effect
/// tree.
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

} // namespace PlasmaZones
