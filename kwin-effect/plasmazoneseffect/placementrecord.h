// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QSet>
#include <QString>

#include <optional>

/// The one record of which windows a placement mode holds, and the one edge
/// table that says what a write of it runs. Header-only, so the record and the
/// table are unit-testable without a compositor (same pattern as
/// windowflagedges.h).
///
/// PlasmaZonesEffect owns the record (m_placement) and is its only writer:
/// PlasmaZonesEffect::writePlacement applies a write here and runs the actions
/// that the write returns. SnapHandler and TilingHandler write through it, and
/// every reader (the appearance scopes, the decoration path, the rule query,
/// the placement lock, the handlers' own bookkeeping) reads this record. The
/// data that only one mode needs (the zone cache of snapping, the announce and
/// strip state of the tile engines) stays in that mode's handler.
namespace PlasmaZones {

/// The mode that holds a window. A window is in one mode at a time.
enum class PlacementMode : quint8 {
    Snapped, ///< in a zone of a snapping screen (SnapHandler)
    /// held by the tile engine of its screen (TilingHandler). The screen's
    /// engine says which one: the scroll strip on a scrolling screen
    /// (TilingHandler::isScrollingScreen), the autotile stack on the others.
    Tiled,
};

/// What the record holds for one placed window.
struct PlacementEntry
{
    PlacementMode mode = PlacementMode::Snapped;
    QString screenId; ///< the screen whose snapping layout or tile engine holds it
};

namespace PlacementEdges {

enum class Write : quint8 {
    Mark, ///< the mode places the window on a screen
    Clear, ///< the mode lets the window go, on every screen
    ClearOnScreen, ///< the mode lets the window go on one screen only
};

/// What the border decoration does after a write.
enum class Decoration : quint8 {
    Keep, ///< nothing: the writer re-decorates in its own sweep
    Refresh, ///< rebuild it now when the window is on its output's current desktop
    Reconcile, ///< rebuild it now when on the current desktop, else remove it
};

struct Actions
{
    Decoration decoration = Decoration::Keep;
    bool reresolveRules = false; ///< queue the rule re-resolve (title bar, layer, rule verdicts)

    constexpr bool operator==(const Actions&) const = default;
};

/// The actions for a write of @p write by @p writer that changed the window's
/// mode from @p before to @p after (nullopt: not placed).
///
/// The rule re-resolve runs on every write that changes the mode. The mode is
/// read by the Tiled appearance scope (border, hidden title bar, opacity tint),
/// the decoration path and the IsTiled rule field. The title bar and the
/// stacking layer are reconciled only by the rule re-resolve. A write cannot
/// leave it to the daemon's windowFloatingChanged or windowStateChanged: those
/// are separate D-Bus messages from the apply that writes the record, and the
/// coalesced re-resolve that they queue can run before the apply arrives. It
/// then read the window as not placed, and nothing ran it again, so a window
/// put back in its zone kept its title bar (issue #1435).
///
/// The decoration differs by writer. A snapping write rebuilds the border at
/// once, because the border reads the zone and no snapping writer sweeps the
/// decorations after it. A tile write keeps it: the tile batch ends in a
/// decoration sweep, and each tile exit calls
/// reconcileDecorationOnPlacementFlip itself. A tile mark that takes a window
/// from snapping reconciles it, as the snapping clear did.
constexpr Actions actionsFor(PlacementMode writer, Write write, std::optional<PlacementMode> before,
                             std::optional<PlacementMode> after)
{
    Actions actions;
    actions.reresolveRules = before != after;
    switch (writer) {
    case PlacementMode::Snapped:
        actions.decoration = write == Write::Mark ? Decoration::Refresh : Decoration::Reconcile;
        break;
    case PlacementMode::Tiled:
        actions.decoration =
            (write == Write::Mark && before == PlacementMode::Snapped) ? Decoration::Reconcile : Decoration::Keep;
        break;
    }
    return actions;
}

} // namespace PlacementEdges

/// One write of the record: @p mode does @p write for @p windowId on
/// @p screenId (Mark and ClearOnScreen only).
struct PlacementWrite
{
    QString windowId;
    PlacementMode mode = PlacementMode::Snapped;
    PlacementEdges::Write write = PlacementEdges::Write::Mark;
    QString screenId;
};

/// window id -> mode and screen, for every placed window.
class PlacementRecord
{
public:
    /// Apply @p w and answer what it runs. A clear by one mode leaves a window
    /// that another mode holds alone. A mark takes the window from any other
    /// mode or screen, so a window is in one mode and on one screen at a time.
    PlacementEdges::Actions write(const PlacementWrite& w)
    {
        using PlacementEdges::Write;
        const std::optional<PlacementMode> before = modeOf(w.windowId);
        switch (w.write) {
        case Write::Mark:
            m_windows.insert(w.windowId, PlacementEntry{w.mode, w.screenId});
            break;
        case Write::Clear:
            if (before == w.mode) {
                m_windows.remove(w.windowId);
            }
            break;
        case Write::ClearOnScreen: {
            const auto it = m_windows.constFind(w.windowId);
            if (it != m_windows.constEnd() && it->mode == w.mode && it->screenId == w.screenId) {
                m_windows.erase(it);
            }
            break;
        }
        }
        return PlacementEdges::actionsFor(w.mode, w.write, before, modeOf(w.windowId));
    }

    /// Bookkeeping only, with no actions: a closed window, or a mode whose
    /// record the caller tears down. Answers whether the mode held the window.
    bool forget(const QString& windowId, PlacementMode mode)
    {
        const auto it = m_windows.constFind(windowId);
        if (it == m_windows.constEnd() || it->mode != mode) {
            return false;
        }
        m_windows.erase(it);
        return true;
    }
    /// Forget every window that @p mode holds, with no actions.
    void forgetAll(PlacementMode mode)
    {
        m_windows.removeIf([mode](const auto& it) {
            return it.value().mode == mode;
        });
    }

    std::optional<PlacementMode> modeOf(const QString& windowId) const
    {
        const auto it = m_windows.constFind(windowId);
        return it == m_windows.constEnd() ? std::nullopt : std::optional<PlacementMode>(it->mode);
    }
    bool holds(const QString& windowId, PlacementMode mode) const
    {
        return modeOf(windowId) == mode;
    }
    bool isPlaced(const QString& windowId) const
    {
        return m_windows.contains(windowId);
    }
    /// The screen on which @p mode holds @p windowId, or empty.
    QString screenFor(const QString& windowId, PlacementMode mode) const
    {
        const auto it = m_windows.constFind(windowId);
        return (it != m_windows.constEnd() && it->mode == mode) ? it->screenId : QString();
    }
    /// Whether @p mode holds @p windowId on @p screenId.
    bool holdsOn(const QString& windowId, PlacementMode mode, const QString& screenId) const
    {
        const auto it = m_windows.constFind(windowId);
        return it != m_windows.constEnd() && it->mode == mode && it->screenId == screenId;
    }
    /// The windows that @p mode holds on @p screenId.
    QSet<QString> windowsOn(PlacementMode mode, const QString& screenId) const
    {
        QSet<QString> out;
        for (auto it = m_windows.constBegin(); it != m_windows.constEnd(); ++it) {
            if (it->mode == mode && it->screenId == screenId) {
                out.insert(it.key());
            }
        }
        return out;
    }
    /// The windows that @p mode holds, on any screen.
    QSet<QString> windowsIn(PlacementMode mode) const
    {
        QSet<QString> out;
        for (auto it = m_windows.constBegin(); it != m_windows.constEnd(); ++it) {
            if (it->mode == mode) {
                out.insert(it.key());
            }
        }
        return out;
    }

private:
    QHash<QString, PlacementEntry> m_windows;
};

} // namespace PlasmaZones
