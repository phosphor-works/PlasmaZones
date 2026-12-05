// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QRectF>
#include <QStringView>
#include <QtGlobal>

#include <algorithm>
#include <optional>
#include <utility>

/// Whether the window that gets the focus came to the front over a window that
/// covered part of it, header-only so the rule is unit-testable without a
/// compositor (same pattern as gestureenddecisions.h). The effect feeds
/// FocusRaiseTracker from windowActivated and stackingOrderChanged in
/// window_lifecycle.cpp to play the focus animation only for that raise, as
/// the Animations.FocusedMode setting asks.
///
/// Each stack holds only the windows that can cover another one: normal
/// windows and dialogs on the desktop their own output shows and on the
/// current activity that are not minimized, deleted or kept above. Each is
/// ordered bottom to top, as KWin's stackingOrder() is. A window that is
/// missing from the earlier stack was not there to be covered, so a window
/// that just opened never counts as raised: its open animation already
/// accounts for it. A minimize or restore resyncs the stack without a
/// comparison, and the effect skips the raise that ends a restore
/// (endsRestore).
namespace PlasmaZones::RaiseDecisions {

/// Identifies a window in a stack. The effect uses the EffectWindow address and
/// only compares it.
using WindowKey = quintptr;

/// The key of a window: its address, only compared.
inline WindowKey keyOf(const void* window)
{
    return reinterpret_cast<WindowKey>(window);
}

/// When the Focused animation plays, and on which part of the window: the
/// Animations.FocusedMode host setting (HostSettings::focusedModeOptions has
/// the tokens).
enum class FocusedMode {
    /// On every focus change, over the whole window. The default, and the
    /// behavior from before the setting existed.
    Always,
    /// Only when the window that gets the focus comes to the front over a
    /// window that covered part of it, over the whole window.
    Covered,
    /// As Covered, but the animation runs only on the part that was covered and
    /// fades out over RevealFeatherPx past the covering windows' edges.
    Revealed,
};

/// The mode for a setting token. Anything the effect does not know, such as a
/// newer daemon's token, plays as Always, the setting's default. The daemon
/// normalizes case and whitespace before it stores a token, so this compares
/// exactly.
inline FocusedMode parseFocusedMode(QStringView token)
{
    if (token == u"covered") {
        return FocusedMode::Covered;
    }
    if (token == u"revealed") {
        return FocusedMode::Revealed;
    }
    return FocusedMode::Always;
}

/// The focus leg plays when FocusRaiseTracker pairs a focus change with a
/// raise over a cover, instead of on every activation.
inline bool playsOnRaise(FocusedMode mode)
{
    return mode != FocusedMode::Always;
}

/// How far, in logical pixels, the Revealed mode's animation runs on past the
/// edge of a covering window before it has faded out. Wide enough that the
/// pack's distortion dies out in a visible gradient instead of stopping on a
/// hard line at the covering window's edge.
inline constexpr qreal RevealFeatherPx = 120.0;

struct StackedWindow
{
    WindowKey key = 0;
    /// The window's frame. The effect clips it to the bounding rectangle of
    /// the outputs (PlasmaZonesEffect::raiseStackOf).
    QRectF frame;
};

/// Overlap a covering window must exceed on BOTH axes, in logical pixels.
/// Rounding at a fractional scale can leave two windows that only touch, such
/// as neighboring zones with no gap, sharing a sliver one pixel wide. That
/// sliver hides nothing, so it does not count as covering.
inline constexpr qreal MinCoverPx = 1.0;

/// @p a and @p b overlap by more than MinCoverPx on each axis.
inline bool covers(const QRectF& a, const QRectF& b)
{
    const QRectF overlap = a.intersected(b);
    return overlap.width() > MinCoverPx && overlap.height() > MinCoverPx;
}

/// The frames of the windows that @p key came up through: each window that
/// was above it in @p before, is below it in @p after and covers it. Whole
/// frames, not their overlaps with the raised window, because the Revealed
/// mask measures the distance to their edges, and an edge beyond the raised
/// window's border must not read as one inside it. Ordered by overlap area,
/// largest first, so a mask that takes only a few keeps the ones that hid the
/// most. Empty when nothing that covers @p key changed sides.
inline QList<QRectF> coverFramesOfRaise(WindowKey key, const QList<WindowKey>& before,
                                        const QList<StackedWindow>& after)
{
    QList<QRectF> frames;
    const qsizetype was = before.indexOf(key);
    if (was < 0) {
        return frames;
    }
    qsizetype is = -1;
    for (qsizetype i = 0; i < after.size(); ++i) {
        if (after.at(i).key == key) {
            is = i;
            break;
        }
    }
    if (is < 0) {
        return frames;
    }
    const QRectF& frame = after.at(is).frame;
    QList<std::pair<qreal, QRectF>> overlaps;
    for (qsizetype i = was + 1; i < before.size(); ++i) {
        const WindowKey above = before.at(i);
        for (qsizetype j = 0; j < is; ++j) {
            if (after.at(j).key == above && covers(frame, after.at(j).frame)) {
                const QRectF overlap = frame.intersected(after.at(j).frame);
                overlaps.append({overlap.width() * overlap.height(), after.at(j).frame});
            }
        }
    }
    std::stable_sort(overlaps.begin(), overlaps.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });
    frames.reserve(overlaps.size());
    for (const auto& entry : std::as_const(overlaps)) {
        frames.append(entry.second);
    }
    return frames;
}

/// True when @p key is in both stacks and a window that was above it in
/// @p before is below it in @p after and covers it. @p before holds the keys of
/// the earlier stack, @p after the later stack with each window's frame. The
/// raised window does not have to be the top one: a covered parent that comes
/// up under its own transient dialog counts. Neither does it have to move
/// itself: a cover that was lowered below it counts too. False when @p key is
/// missing from either stack, and when nothing that covers it changed sides.
inline bool wasRaisedOverCover(WindowKey key, const QList<WindowKey>& before, const QList<StackedWindow>& after)
{
    return !coverFramesOfRaise(key, before, after).isEmpty();
}

/// How long, in milliseconds, a restack stays paired with a focus change that
/// comes after it. A click raises the window and then focuses it
/// (Workspace::activateWindow and the default click action). On Wayland the
/// two are one call, and on X11 the focus waits for one round trip to the
/// client. A raise that comes before the focus by more than this was not the
/// same act, so a window that was raised without the focus, and focused
/// later while already in front, plays nothing.
inline constexpr qint64 RaiseThenFocusMs = 300;

/// Whether a covered raise at @p nowMs ends the restore that left the window
/// under a cover at @p restoredAtMs, so that the un-minimize animation already
/// shows it. Only a raise within RaiseThenFocusMs of the restore is part of
/// the same act (a script or applet that restores and then raises). A later
/// raise is one the user made, and plays.
inline bool endsRestore(qint64 restoredAtMs, qint64 nowMs)
{
    return nowMs - restoredAtMs <= RaiseThenFocusMs;
}

/// A decision to play the Focused animation: the window that got the focus,
/// and the frames of the windows it came up through (coverFramesOfRaise).
struct FocusRaise
{
    WindowKey key = 0;
    QList<QRectF> covers;
};

/// Pairs each focus change with the restack that brings the focused window to
/// the front, in either order, and decides when the Focused animation plays.
///
/// - Raise, then focus (a click, Workspace::activateWindow): the restack is
///   compared with the stack from before the first restack of the last
///   RaiseThenFocusMs.
/// - Focus, then raise (raise on release, focus follows mouse with auto
///   raise). The focused window waits for a restack that brings it up over
///   a cover, for as long as it keeps the focus. A window counts as a cover
///   only while it stays above the focused window, from the focus change
///   through every restack after it. So a window that went below it with no
///   overlap does not count after a drag. Neither does one that came above
///   it later and went below again.
///
/// Each focus change plays at most once. A window that is uncovered while it
/// does not have the focus plays nothing, because a Focused animation is about
/// the window that gets the focus. Times are in milliseconds from any steady
/// clock.
class FocusRaiseTracker
{
public:
    /// The current stack, bottom to top.
    const QList<StackedWindow>& stack() const
    {
        return m_stack;
    }

    /// Start again from @p stack: after a desktop or activity switch, or a
    /// change of the setting. Forgets the pending raise. A window that waits
    /// for its raise and is in @p stack keeps waiting, compared with @p stack.
    /// It must, because KWin focuses the window of the new desktop before it
    /// announces the switch. A window that is not in @p stack stops waiting.
    void reset(QList<StackedWindow> stack)
    {
        m_stack = std::move(stack);
        m_recentBefore.clear();
        m_recentAt.reset();
        m_focusedBefore.clear();
        if (m_focused != 0) {
            m_focusedBefore = keysOf(m_stack);
            if (!m_focusedBefore.contains(m_focused)) {
                m_focused = 0;
                m_focusedBefore.clear();
            }
        }
    }

    /// Take @p stack as the current one with no restack to compare: a minimize
    /// or restore changes which windows can cover another without always
    /// restacking. Keeps the pending raise and focus.
    void resync(QList<StackedWindow> stack)
    {
        m_stack = std::move(stack);
    }

    /// Drop every trace of @p key, so a recycled address cannot read as a
    /// window that was there before.
    void forget(WindowKey key)
    {
        const auto sameKey = [key](const StackedWindow& w) {
            return w.key == key;
        };
        m_stack.removeIf(sameKey);
        m_recentBefore.removeAll(key);
        m_focusedBefore.removeAll(key);
        if (m_focused == key) {
            m_focused = 0;
            m_focusedBefore.clear();
        }
    }

    /// True while @p key, which has the focus, waits for its raise.
    bool waitsFor(WindowKey key) const
    {
        return key != 0 && m_focused == key;
    }

    /// The focus moved to @p key, or to no window for 0. Call it for every
    /// activation, also for the ones the animation ignores: the focus-then-
    /// raise pairing lasts only while its window keeps the focus.
    void focusMoved(WindowKey key)
    {
        if (key != m_focused) {
            m_focused = 0;
            m_focusedBefore.clear();
        }
    }

    /// @p key got the focus at @p nowMs, and is a window the animation may
    /// play on. Returns the raise when a restack of the last RaiseThenFocusMs
    /// brought it up over a cover. Otherwise it waits for one (restacked).
    std::optional<FocusRaise> focused(WindowKey key, qint64 nowMs)
    {
        m_focused = 0;
        m_focusedBefore.clear();
        if (m_recentAt && nowMs - *m_recentAt <= RaiseThenFocusMs) {
            QList<QRectF> frames = coverFramesOfRaise(key, m_recentBefore, m_stack);
            if (!frames.isEmpty()) {
                m_recentBefore.clear();
                m_recentAt.reset();
                return FocusRaise{key, std::move(frames)};
            }
        }
        m_focused = key;
        m_focusedBefore = keysOf(m_stack);
        return std::nullopt;
    }

    /// The stack changed to @p stack at @p nowMs. Returns the raise when it
    /// brought the window that is waiting since its focus change up over a
    /// cover.
    std::optional<FocusRaise> restacked(QList<StackedWindow> stack, qint64 nowMs)
    {
        if (!m_recentAt || nowMs - *m_recentAt > RaiseThenFocusMs) {
            m_recentBefore = keysOf(m_stack);
            m_recentAt = nowMs;
        }
        m_stack = std::move(stack);
        if (m_focused == 0) {
            return std::nullopt;
        }
        QList<QRectF> frames = coverFramesOfRaise(m_focused, m_focusedBefore, m_stack);
        if (frames.isEmpty()) {
            // Keep only the windows that are still above the waiting one. A
            // window that went below it here, or that was not above it
            // before, cannot count as a cover when a drag makes it overlap. The window keeps waiting even when none is
            // left.
            m_focusedBefore = stillAbove(m_focused, m_focusedBefore, m_stack);
            return std::nullopt;
        }
        const WindowKey key = std::exchange(m_focused, 0);
        m_focusedBefore.clear();
        // This raise is spent, so a focus change that follows it cannot play it
        // a second time.
        m_recentBefore.clear();
        m_recentAt.reset();
        return FocusRaise{key, std::move(frames)};
    }

private:
    /// @p key, then each window above it in @p after that was also above it
    /// in @p before. Empty when @p key is missing from either stack.
    static QList<WindowKey> stillAbove(WindowKey key, const QList<WindowKey>& before, const QList<StackedWindow>& after)
    {
        const qsizetype was = before.indexOf(key);
        qsizetype is = -1;
        for (qsizetype i = 0; i < after.size(); ++i) {
            if (after.at(i).key == key) {
                is = i;
                break;
            }
        }
        if (was < 0 || is < 0) {
            return {};
        }
        QList<WindowKey> keys{key};
        for (qsizetype i = is + 1; i < after.size(); ++i) {
            if (before.indexOf(after.at(i).key) > was) {
                keys.append(after.at(i).key);
            }
        }
        return keys;
    }

    static QList<WindowKey> keysOf(const QList<StackedWindow>& stack)
    {
        QList<WindowKey> keys;
        keys.reserve(stack.size());
        for (const StackedWindow& w : stack) {
            keys.append(w.key);
        }
        return keys;
    }

    QList<StackedWindow> m_stack;
    // The stack before the first restack of the last RaiseThenFocusMs, for a
    // focus change that comes after its raise.
    QList<WindowKey> m_recentBefore;
    std::optional<qint64> m_recentAt;
    // The focused window that waits for its raise, and the stack when it got
    // the focus. Each restack that does not play keeps only the windows still
    // above it. 0 when none waits.
    WindowKey m_focused = 0;
    QList<WindowKey> m_focusedBefore;
};

} // namespace PlasmaZones::RaiseDecisions
