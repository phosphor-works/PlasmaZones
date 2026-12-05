// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_raise_decisions.cpp
 * @brief The covered-raise rule (plasmazoneseffect/raisedecisions.h): a
 *        restack counts as bringing a window to the front over a cover only
 *        when a window that was above it, and is still there, is now below it
 *        and overlaps it by more than a pixel on both axes. A window new to
 *        the stack, one that was already in front, and one that only touches
 *        its neighbor do not count. FocusRaiseTracker plays the Focused
 *        animation on the window that gets the focus, when its focus change
 *        pairs with such a raise in either order.
 */

#include "plasmazoneseffect/raisedecisions.h"
#include <QTest>

using namespace PlasmaZones::RaiseDecisions;

namespace {
// Two windows side by side with no gap, as two neighboring zones are.
const QRectF LeftHalf(0, 0, 960, 1080);
const QRectF RightHalf(960, 0, 960, 1080);
// A window floating over the middle of the screen, covering both halves.
const QRectF Middle(480, 270, 960, 540);
} // namespace

class TestRaiseDecisions : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void covers_needsMoreThanAPixelOnBothAxes()
    {
        QVERIFY(covers(LeftHalf, Middle));
        QVERIFY(!covers(LeftHalf, RightHalf));
        // A one-pixel sliver, which rounding at a fractional scale can leave
        // between neighbors.
        QVERIFY(!covers(LeftHalf, QRectF(959, 0, 960, 1080)));
        QVERIFY(covers(LeftHalf, QRectF(958, 0, 960, 1080)));
        // Wide but only a pixel tall still hides nothing.
        QVERIFY(!covers(LeftHalf, QRectF(0, 1079, 960, 100)));
        QVERIFY(!covers(LeftHalf, QRectF(2000, 0, 100, 100)));
    }

    // Clicking the left window while the floating one sits over it.
    void raisedOverAFloatingWindow_counts()
    {
        QVERIFY(wasRaisedOverCover(1, {1, 2}, {{2, Middle}, {1, LeftHalf}}));
    }

    // Swapping focus between two snapped windows that do not overlap.
    void raisedOverANeighbor_doesNotCount()
    {
        QVERIFY(!wasRaisedOverCover(1, {1, 2}, {{2, RightHalf}, {1, LeftHalf}}));
    }

    // Only the windows that were ABOVE the raised one can have covered it. The
    // floating window was below the left one already, so raising the left one
    // over its right-hand neighbor uncovered nothing.
    void onlyWindowsThatWereAboveCount()
    {
        QVERIFY(!wasRaisedOverCover(1, {3, 1, 2}, {{3, Middle}, {2, RightHalf}, {1, LeftHalf}}));
        QVERIFY(wasRaisedOverCover(1, {1, 2, 3}, {{2, RightHalf}, {3, Middle}, {1, LeftHalf}}));
    }

    // A window already on top was not raised, whatever lies below it.
    void alreadyOnTop_doesNotCount()
    {
        QVERIFY(!wasRaisedOverCover(1, {2, 1}, {{2, Middle}, {1, LeftHalf}}));
    }

    // A window that just opened or was just unminimized is new to the stack.
    // Its own animation accounts for it.
    void newToTheStack_doesNotCount()
    {
        QVERIFY(!wasRaisedOverCover(1, {2}, {{2, Middle}, {1, LeftHalf}}));
        QVERIFY(!wasRaisedOverCover(1, {}, {{2, Middle}, {1, LeftHalf}}));
    }

    // A window that covered it but has since left the stack (closed,
    // minimized or moved to another desktop) no longer covers anything.
    void coverThatLeftTheStack_doesNotCount()
    {
        QVERIFY(!wasRaisedOverCover(1, {1, 2}, {{1, LeftHalf}}));
    }

    void emptyStack_doesNotCount()
    {
        QVERIFY(!wasRaisedOverCover(1, {1, 2}, {}));
    }

    // The setting's tokens. An unknown token, such as one from a newer daemon,
    // plays as Always, the setting's default.
    void parseFocusedMode_knowsTheTokens()
    {
        QCOMPARE(parseFocusedMode(u"always"), FocusedMode::Always);
        QCOMPARE(parseFocusedMode(u"covered"), FocusedMode::Covered);
        QCOMPARE(parseFocusedMode(u"revealed"), FocusedMode::Revealed);
        QCOMPARE(parseFocusedMode(u"sometimes"), FocusedMode::Always);
        QCOMPARE(parseFocusedMode(u""), FocusedMode::Always);
        QVERIFY(!playsOnRaise(FocusedMode::Always));
        QVERIFY(playsOnRaise(FocusedMode::Covered));
        QVERIFY(playsOnRaise(FocusedMode::Revealed));
    }

    // The Revealed mask gets the whole frame of each window the raised one
    // came up through, largest overlap first, and nothing for a neighbor, a
    // window that was below, or one that left the stack.
    void coverFramesOfRaise_takesTheCoversLargestFirst()
    {
        const QRectF corner(800, 900, 400, 400); // overlaps LeftHalf by 160 x 180
        // Above window 1 before: its neighbor 2, the corner window 3, the
        // floating window 4, and window 5, which has left the stack since.
        const QList<QRectF> frames =
            coverFramesOfRaise(1, {1, 2, 3, 4, 5}, {{2, RightHalf}, {4, Middle}, {3, corner}, {1, LeftHalf}});
        QCOMPARE(frames.size(), qsizetype(2));
        QCOMPARE(frames.at(0), Middle);
        QCOMPARE(frames.at(1), corner);
    }

    void coverFramesOfRaise_isEmptyWhenNotRaisedOverACover()
    {
        QVERIFY(coverFramesOfRaise(1, {1, 2}, {{2, RightHalf}, {1, LeftHalf}}).isEmpty());
        QVERIFY(coverFramesOfRaise(1, {2, 1}, {{2, Middle}, {1, LeftHalf}}).isEmpty());
        QVERIFY(coverFramesOfRaise(1, {2}, {{2, Middle}, {1, LeftHalf}}).isEmpty());
        QVERIFY(coverFramesOfRaise(1, {1, 2}, {}).isEmpty());
    }

    // A covered parent comes up under its own transient dialog, which KWin
    // keeps above it. The parent counts although it is not the top window.
    void raisedUnderItsOwnDialog_counts()
    {
        const QRectF dialog(200, 200, 300, 200);
        // 1 the parent, 2 its dialog, 3 the floating window over both.
        QVERIFY(wasRaisedOverCover(1, {1, 2, 3}, {{3, Middle}, {1, LeftHalf}, {2, dialog}}));
        QVERIFY(wasRaisedOverCover(2, {1, 2, 3}, {{3, Middle}, {1, LeftHalf}, {2, dialog}}));
    }

    // A window does not have to move itself: a cover lowered below it counts.
    void coverLoweredBelowIt_counts()
    {
        QVERIFY(wasRaisedOverCover(1, {1, 2}, {{2, Middle}, {1, LeftHalf}}));
        // The cover only moved further up, so nothing changed sides.
        QVERIFY(!wasRaisedOverCover(1, {1, 3, 2}, {{1, LeftHalf}, {3, RightHalf}, {2, Middle}}));
    }

    // A click: KWin raises the window, then focuses it.
    void tracker_raiseThenFocus_plays()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1000));
        t.focusMoved(1);
        const std::optional<FocusRaise> raise = t.focused(1, 1000);
        QVERIFY(raise);
        QCOMPARE(raise->key, WindowKey(1));
        QCOMPARE(raise->covers, QList<QRectF>{Middle});
    }

    // Raise on release, or focus follows mouse with auto raise: the focus
    // comes first, and the raise can come much later.
    void tracker_focusThenRaise_plays()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        const std::optional<FocusRaise> raise = t.restacked({{2, Middle}, {1, LeftHalf}}, 1750);
        QVERIFY(raise);
        QCOMPARE(raise->key, WindowKey(1));
        QCOMPARE(raise->covers, QList<QRectF>{Middle});
    }

    // Clicking a covered parent with a dialog plays on the parent, which gets
    // the focus, and not on the dialog on top.
    void tracker_coveredParentWithDialog_playsOnTheParent()
    {
        const QRectF dialog(200, 200, 300, 200);
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, dialog}, {3, Middle}});
        QVERIFY(!t.restacked({{3, Middle}, {1, LeftHalf}, {2, dialog}}, 1000));
        t.focusMoved(1);
        const std::optional<FocusRaise> raise = t.focused(1, 1000);
        QVERIFY(raise);
        QCOMPARE(raise->key, WindowKey(1));
    }

    // A window that comes to the front because the window over it was
    // lowered, while the focus stays on another window, plays nothing.
    void tracker_uncoveredWithoutFocus_playsNothing()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}, {3, RightHalf}});
        t.focusMoved(3);
        QVERIFY(!t.focused(3, 1000));
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}, {3, RightHalf}}, 2000));
    }

    // The same, but KWin gives it the focus (slotWindowLower lowers the
    // active window and then activates the top one): it plays.
    void tracker_uncoveredWithFocus_plays()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(2);
        QVERIFY(!t.focused(2, 1000));
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 2000));
        t.focusMoved(1);
        const std::optional<FocusRaise> raise = t.focused(1, 2000);
        QVERIFY(raise);
        QCOMPARE(raise->key, WindowKey(1));
    }

    // A window raised without the focus, and focused later while it is
    // already in front, was not uncovered by the focus change.
    void tracker_raiseLongBeforeFocus_playsNothing()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1000));
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000 + RaiseThenFocusMs + 1));
    }

    // The raise right at the limit still pairs.
    void tracker_raiseAtTheLimit_plays()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1000));
        t.focusMoved(1);
        QVERIFY(t.focused(1, 1000 + RaiseThenFocusMs));
    }

    // A window that loses the focus before its raise stops waiting.
    void tracker_focusLostBeforeRaise_playsNothing()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        t.focusMoved(0);
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1100));
    }

    // Several restacks for one click compare with the stack from before the
    // first one.
    void tracker_burstOfRestacks_comparesWithTheStackBeforeIt()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1000));
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1010));
        t.focusMoved(1);
        QVERIFY(t.focused(1, 1020));
    }

    // One raise plays once, whichever event comes last.
    void tracker_playsOncePerRaise()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(t.restacked({{2, Middle}, {1, LeftHalf}}, 1010));
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1020));
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1030));
    }

    // A desktop switch starts again, so a raise from before it does not pair
    // with a focus change after it.
    void tracker_resetForgetsThePendingRaise()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1000));
        t.reset({{2, Middle}, {1, LeftHalf}});
        QVERIFY(!t.focused(1, 1010));
    }

    // KWin focuses the window of the new desktop before it announces the
    // switch. That window keeps waiting through the reset, compared with the
    // new desktop's stack, so a click on its visible part plays.
    void tracker_resetKeepsTheWaitingWindow()
    {
        const QRectF other(1200, 100, 400, 300);
        FocusRaiseTracker t;
        t.reset({{3, other}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(t.waitsFor(1));
        const std::optional<FocusRaise> raise = t.restacked({{2, Middle}, {1, LeftHalf}}, 5000);
        QVERIFY(raise);
        QCOMPARE(raise->key, WindowKey(1));
        QCOMPARE(raise->covers, QList<QRectF>{Middle});
    }

    // A waiting window that is not in the new stack stops waiting.
    void tracker_resetDropsAWaitingWindowNotInTheStack()
    {
        const QRectF other(1200, 100, 400, 300);
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        t.reset({{3, other}});
        QVERIFY(!t.waitsFor(1));
        t.reset({});
        QVERIFY(!t.waitsFor(1));
    }

    // A closed window leaves no trace, so a new window at its address does not
    // read as one that was covered.
    void tracker_forgetDropsTheWindow()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 1000));
        t.forget(1);
        QVERIFY(!t.focused(1, 1010));
        QCOMPARE(t.stack().size(), qsizetype(1));
    }

    // The window that waits for its raise is the focused one, and only while
    // it keeps the focus. The effect asks this to choose whether a focus edge
    // to the same window starts the wait again.
    void tracker_waitsForTheFocusedWindowOnly()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        QVERIFY(!t.waitsFor(1));
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(t.waitsFor(1));
        QVERIFY(!t.waitsFor(2));
        QVERIFY(!t.waitsFor(0));
        t.focusMoved(0);
        QVERIFY(!t.waitsFor(1));
    }

    // Focus follows mouse with auto raise: the pointer crosses the desktop,
    // which takes the focus, and comes back before the raise. The window gets
    // the focus again and waits again, so the raise plays.
    void tracker_focusBackBeforeRaise_waitsAgain()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        t.focusMoved(0);
        t.focusMoved(1);
        QVERIFY(!t.waitsFor(1));
        QVERIFY(!t.focused(1, 1200));
        const std::optional<FocusRaise> raise = t.restacked({{2, Middle}, {1, LeftHalf}}, 1900);
        QVERIFY(raise);
        QCOMPARE(raise->key, WindowKey(1));
    }

    // Auto raise brings the focused window up past a window that does not
    // overlap it, so nothing plays. A drag then puts it over that window,
    // which hides nothing because it is below. A later restack that does not
    // move the focus must not count that window as a cover.
    void tracker_orderChangeWithoutCover_isNotACoverLater()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, RightHalf}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(!t.restacked({{2, RightHalf}, {1, LeftHalf}}, 1500));
        QVERIFY(t.waitsFor(1));
        const QRectF draggedOver(480, 0, 960, 1080);
        QVERIFY(!t.restacked({{2, RightHalf}, {1, draggedOver}}, 3000));
    }

    // A window raised over the waiting one without the focus, and then
    // lowered below it again, was never a cover at the focus change. The
    // waiting window plays nothing, as with the old order.
    void tracker_windowThatCameAboveLater_isNotACover()
    {
        FocusRaiseTracker t;
        t.reset({{2, Middle}, {1, LeftHalf}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(!t.restacked({{1, LeftHalf}, {2, Middle}}, 5000));
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 9000));
        QVERIFY(t.waitsFor(1));
    }

    // A cascade retile raises its overlapping group bottom to top, one window
    // at a time, and the focused window is on top already. It ends with the
    // order it started with, so it plays nothing.
    void tracker_groupRaisedOneByOne_playsNothing()
    {
        const QRectF a(100, 100, 800, 600);
        const QRectF b(150, 150, 800, 600);
        const QRectF c(200, 200, 800, 600);
        FocusRaiseTracker t;
        t.reset({{1, a}, {2, b}, {3, c}});
        t.focusMoved(3);
        QVERIFY(!t.focused(3, 1000));
        QVERIFY(!t.restacked({{2, b}, {3, c}, {1, a}}, 5000));
        QVERIFY(!t.restacked({{3, c}, {1, a}, {2, b}}, 5001));
        QVERIFY(!t.restacked({{1, a}, {2, b}, {3, c}}, 5002));
    }

    // A cover that is minimized while the window waits misses a restack, so
    // it drops out. Restored below the waiting window, it is not a cover when
    // a later restack comes.
    void tracker_coverMinimizedWhileWaiting_isNotACoverLater()
    {
        const QRectF other(1500, 800, 300, 200);
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        t.resync({{1, LeftHalf}});
        QVERIFY(!t.restacked({{1, LeftHalf}, {3, other}}, 2000));
        t.resync({{2, Middle}, {1, LeftHalf}, {3, other}});
        QVERIFY(!t.restacked({{2, Middle}, {3, other}, {1, LeftHalf}}, 5000));
    }

    // The waiting window leaves the stack for one restack (kept above, for
    // example) and comes back on top. It was not raised over a cover, so it
    // plays nothing, and it still waits.
    void tracker_waitingWindowLeavesTheStack_playsNothing()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(!t.restacked({{2, Middle}}, 2000));
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 3000));
        QVERIFY(t.waitsFor(1));
    }

    // The window that waits still plays on a raise over a cover that comes
    // after a restack that did not play. This guards against a baseline
    // update that drops the cover or stops the wait too early. Window 3 does
    // not overlap.
    void tracker_raiseAfterAnUnrelatedRestack_plays()
    {
        const QRectF other(1500, 800, 300, 200);
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(!t.restacked({{1, LeftHalf}, {2, Middle}, {3, other}}, 1200));
        const std::optional<FocusRaise> raise = t.restacked({{2, Middle}, {3, other}, {1, LeftHalf}}, 1900);
        QVERIFY(raise);
        QCOMPARE(raise->key, WindowKey(1));
        QCOMPARE(raise->covers, QList<QRectF>{Middle});
    }

    // A minimize or restore of another window resyncs the stack, and the
    // window that waits still plays when its raise comes.
    void tracker_resyncKeepsThePendingFocus()
    {
        const QRectF other(1200, 100, 400, 300);
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        t.resync({{1, LeftHalf}, {2, Middle}, {3, other}});
        QVERIFY(t.waitsFor(1));
        QVERIFY(t.restacked({{2, Middle}, {3, other}, {1, LeftHalf}}, 1500));
    }

    // ── The rule is the same on every placement mode ────────────────────

    // Which windows take part: the same facts decide on a snapping, a tiling
    // and a scrolling screen.
    void canCover_onlyNormalWindowsAndDialogsInView()
    {
        CoverCandidate w;
        w.inView = true;
        w.normalOrDialog = true;
        QVERIFY(canCover(w));
        CoverCandidate c = w;
        c.deleted = true;
        QVERIFY(!canCover(c));
        c = w;
        c.minimized = true;
        QVERIFY(!canCover(c));
        c = w;
        c.keepAbove = true;
        QVERIFY(!canCover(c));
        c = w;
        c.inView = false;
        QVERIFY(!canCover(c));
        c = w;
        c.normalOrDialog = false;
        QVERIFY(!canCover(c));
    }

    // A window on one output is clipped to that output only.
    void visibleFrame_isThePartTheOutputsShow()
    {
        const QList<QRectF> one{QRectF(0, 0, 1920, 1080)};
        QCOMPARE(visibleFrame(Middle, one), Middle);
        QCOMPARE(visibleFrame(QRectF(1800, 1000, 400, 400), one), QRectF(1800, 1000, 120, 80));
        QVERIFY(visibleFrame(QRectF(2000, 0, 100, 100), one).isEmpty());
        QVERIFY(visibleFrame(Middle, {}).isEmpty());
    }

    // A scrolling strip parks the tiles that are out of view below every
    // output, flush with the same edge, so their whole frames overlap. Seen
    // through the outputs they are empty, and they neither cover a window nor
    // get covered: focusing among the columns plays nothing.
    void visibleFrame_parkedTilesCoverNothing()
    {
        const QList<QRectF> outputs{QRectF(0, 0, 1920, 1080), QRectF(1920, 0, 1920, 1080)};
        const QRectF parkedA(0, 1090, 900, 1040);
        const QRectF parkedB(0, 1090, 900, 1040);
        QVERIFY(covers(parkedA, parkedB));
        QVERIFY(visibleFrame(parkedA, outputs).isEmpty());
        const QRectF inView(10, 20, 900, 1040);
        // Column 1 in view, columns 2 and 3 parked: focusing column 2, which
        // the strip slides into view, comes up over nothing.
        const QList<StackedWindow> after{{1, visibleFrame(inView, outputs)},
                                         {3, visibleFrame(parkedB, outputs)},
                                         {2, visibleFrame(parkedA, outputs)}};
        QVERIFY(!wasRaisedOverCover(2, {1, 2, 3}, after));
        // The same restack with the whole frames would count.
        QVERIFY(wasRaisedOverCover(2, {1, 2, 3}, {{1, inView}, {3, parkedB}, {2, parkedA}}));
    }

    // Two outputs of different heights: the corner under the short one is in
    // the bounding rectangle of the outputs but on no output, so an overlap
    // there hides nothing.
    void visibleFrame_ignoresTheCornerNoOutputShows()
    {
        const QList<QRectF> outputs{QRectF(0, 0, 1920, 1080), QRectF(1920, 0, 2560, 1440)};
        const QRectF low(1000, 1100, 800, 300); // under the short output
        QVERIFY(visibleFrame(low, outputs).isEmpty());
        const QRectF straddle(1800, 900, 400, 400);
        QCOMPARE(visibleFrame(straddle, outputs), QRectF(1800, 900, 400, 400));
        QVERIFY(!covers(visibleFrame(QRectF(1000, 1100, 800, 300), outputs),
                        visibleFrame(QRectF(1200, 1150, 400, 200), outputs)));
    }

    // Autotiling with a monocle stack: every window fills the same rect, so
    // focusing the one under the other brings it up over a cover.
    void monocleStack_focusPlays()
    {
        const QRectF full(0, 0, 1920, 1080);
        FocusRaiseTracker t;
        t.reset({{1, full}, {2, full}});
        t.focusMoved(2);
        QVERIFY(!t.restacked({{2, full}, {1, full}}, 1000));
        t.focusMoved(1);
        const std::optional<FocusRaise> raise = t.focused(1, 1000);
        QVERIFY(raise);
        QCOMPARE(raise->covers, QList<QRectF>{full});
    }

    // A window restored from minimized under a cover is marked, one that is
    // in front or only touches a neighbor is not.
    void isUnderCover_onlyWhenAWindowAboveCoversIt()
    {
        QVERIFY(isUnderCover(1, {{1, LeftHalf}, {2, Middle}}));
        QVERIFY(!isUnderCover(1, {{2, Middle}, {1, LeftHalf}}));
        QVERIFY(!isUnderCover(1, {{1, LeftHalf}, {2, RightHalf}}));
        QVERIFY(!isUnderCover(3, {{1, LeftHalf}, {2, Middle}}));
        QVERIFY(!isUnderCover(1, {}));
    }

    // ── The bring-up fallback ───────────────────────────────────────────

    // When the effect starts while no window has the focus, the bring-up
    // reports the top window in its place. That window does not have the
    // focus, so it starts no wait and a later uncover of it plays nothing.
    void tracker_reportOfAWindowWithoutFocus_doesNotWait()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(0);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(!t.waitsFor(1));
        QVERIFY(!t.restacked({{2, Middle}, {1, LeftHalf}}, 2000));
        // Another window has the focus: the same.
        t.focusMoved(2);
        QVERIFY(!t.focused(1, 3000));
        QVERIFY(!t.waitsFor(1));
    }

    // When the effect starts while a window has the focus, it waits for its
    // raise, and a second report of it (the bring-up reports twice) does not
    // start the wait again.
    void tracker_secondReportKeepsTheWait()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        QVERIFY(!t.focused(1, 1000));
        QVERIFY(t.waitsFor(1));
        // A window opens over it after the first report.
        t.resync({{1, LeftHalf}, {2, Middle}, {3, Middle}});
        QVERIFY(!t.focused(1, 1500));
        // Lowering the window that opened later is not an uncover, because it
        // was not above it when the wait started.
        QVERIFY(!t.restacked({{3, Middle}, {1, LeftHalf}, {2, Middle}}, 2000));
        QVERIFY(t.restacked({{3, Middle}, {2, Middle}, {1, LeftHalf}}, 2500));
    }

    // The tracker forgets a dead window that had the focus.
    void tracker_forgetDropsTheActiveWindow()
    {
        FocusRaiseTracker t;
        t.reset({{1, LeftHalf}, {2, Middle}});
        t.focusMoved(1);
        t.forget(1);
        QCOMPARE(t.active(), WindowKey(0));
    }

    // ── The reveal mask ─────────────────────────────────────────────────

    void revealVerdict_masksOnlyAFreshRevealedLegWithCovers()
    {
        QCOMPARE(revealVerdict(FocusedMode::Revealed, true, false, 1), RevealVerdict::Mask);
        QCOMPARE(revealVerdict(FocusedMode::Revealed, true, true, 1), RevealVerdict::SurfaceExtent);
        QCOMPARE(revealVerdict(FocusedMode::Revealed, false, false, 1), RevealVerdict::WholeWindow);
        QCOMPARE(revealVerdict(FocusedMode::Revealed, true, false, 0), RevealVerdict::WholeWindow);
        QCOMPARE(revealVerdict(FocusedMode::Covered, true, false, 1), RevealVerdict::WholeWindow);
        QCOMPARE(revealVerdict(FocusedMode::Always, true, false, 1), RevealVerdict::WholeWindow);
    }

    // The covers are kept relative to the raised window, at most
    // MaxRevealCovers of them, largest first as coverFramesOfRaise gives them.
    void revealRects_areRelativeToTheWindow()
    {
        const QRectF frame(100, 200, 800, 600);
        const QList<QRectF> covers{QRectF(500, 300, 400, 400), QRectF(0, 0, 200, 300), QRectF(1, 1, 2, 2),
                                   QRectF(3, 3, 2, 2), QRectF(5, 5, 2, 2)};
        const QList<QRectF> rects = revealRects(frame, covers);
        QCOMPARE(rects.size(), qsizetype(MaxRevealCovers));
        QCOMPARE(rects.at(0), QRectF(400, 100, 400, 400));
        QCOMPARE(rects.at(1), QRectF(-100, -200, 200, 300));
    }

    // The mask stays on the part of the window that was hidden when the
    // window moves during its leg: a strip that slides a column into view, a
    // retile, a snap. Without this, a mask latched in global coordinates
    // lands on another part of the window after the move.
    void revealRectInTexture_followsTheWindow()
    {
        const QRectF frameAtRaise(100, 200, 800, 600);
        const QRectF cover(500, 300, 400, 400);
        const QRectF local = revealRects(frameAtRaise, {cover}).first();
        // The texture is the frame with 20 px of shadow on each side.
        const QRectF texture = frameAtRaise.adjusted(-20, -20, 20, 20);
        QCOMPARE(revealRectInTexture(local, frameAtRaise, texture), QRectF(420, 120, 400, 400));
        // The strip slid the window 700 px to the left.
        const QRectF moved = frameAtRaise.translated(-700, 0);
        QCOMPARE(revealRectInTexture(local, moved, moved.adjusted(-20, -20, 20, 20)), QRectF(420, 120, 400, 400));
    }

    // A raise within RaiseThenFocusMs of the restore that left the window
    // under a cover ends that restore. A later raise is the user's.
    void endsRestore_onlyJustAfterTheRestore()
    {
        QVERIFY(endsRestore(1000, 1000));
        QVERIFY(endsRestore(1000, 1000 + RaiseThenFocusMs));
        QVERIFY(!endsRestore(1000, 1001 + RaiseThenFocusMs));
        QVERIFY(!endsRestore(1000, 1000 + 3600 * 1000));
    }
};

QTEST_MAIN(TestRaiseDecisions)
#include "test_raise_decisions.moc"
