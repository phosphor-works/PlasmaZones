// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// PlacementRecord and PlacementEdges: the one record of which mode holds each
// window, and what a write of it runs. The record is the Tiled appearance scope
// (border, hidden title bar, opacity tint) for every mode. Before it, snapping
// and the tile engines each kept a set of their own, and a snapping write
// rebuilt only the border, so the hidden title bar waited for the daemon's
// float notice. That notice is a separate D-Bus message from the apply that
// writes the record, and its re-resolve could run first: a window that the
// float shortcut put back in its zone kept its title bar (issue #1435). The
// edge table now gives every mode the same re-resolve.

#include "plasmazoneseffect/placementrecord.h"
#include <QtTest>

#include <optional>

using namespace PlasmaZones;
using PlacementEdges::Actions;
using PlacementEdges::Decoration;
using PlacementEdges::Write;

using Before = std::optional<PlasmaZones::PlacementMode>;
Q_DECLARE_METATYPE(PlasmaZones::PlacementMode)
Q_DECLARE_METATYPE(Before)

namespace {

const QString Win = QStringLiteral("app|00000000-0000-0000-0000-000000000001");
const QString Snapping = QStringLiteral("DP-1"); ///< a snapping screen
const QString Stack = QStringLiteral("DP-2"); ///< an autotile screen
const QString Strip = QStringLiteral("DP-3"); ///< a scrolling screen

/// One mode as the effect sees it: the mode that writes the record, and a
/// screen whose engine is that mode. Autotile and scrolling both write Tiled.
/// The screen's engine says which of the two holds the window.
struct ModeCase
{
    const char* name;
    PlacementMode mode;
    QString screen;
};

void addModeRows()
{
    QTest::addColumn<PlacementMode>("mode");
    QTest::addColumn<QString>("screen");
    const ModeCase modes[] = {
        {"snapping", PlacementMode::Snapped, Snapping},
        {"autotile", PlacementMode::Tiled, Stack},
        {"scrolling", PlacementMode::Tiled, Strip},
    };
    for (const ModeCase& m : modes) {
        QTest::newRow(m.name) << m.mode << m.screen;
    }
}

} // namespace

class TestPlacementRecord : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // ── The edge table, over every mode ──

    /// A write that changes the mode re-resolves the rules, in every mode, so
    /// the title bar follows the record whatever order the daemon's messages
    /// arrive in (#1435).
    void modeChangeReresolves_data()
    {
        QTest::addColumn<PlacementMode>("writer");
        QTest::addColumn<int>("write");
        QTest::addColumn<Before>("before");
        QTest::addColumn<Before>("after");
        const Before none;
        const Before snapped = PlacementMode::Snapped;
        const Before tiled = PlacementMode::Tiled;
        QTest::newRow("snap mark, unplaced") << PlacementMode::Snapped << int(Write::Mark) << none << snapped;
        QTest::newRow("snap mark, from tiled") << PlacementMode::Snapped << int(Write::Mark) << tiled << snapped;
        QTest::newRow("snap clear") << PlacementMode::Snapped << int(Write::Clear) << snapped << none;
        QTest::newRow("tile mark, unplaced") << PlacementMode::Tiled << int(Write::Mark) << none << tiled;
        QTest::newRow("tile mark, from snapped") << PlacementMode::Tiled << int(Write::Mark) << snapped << tiled;
        QTest::newRow("tile clear") << PlacementMode::Tiled << int(Write::Clear) << tiled << none;
        QTest::newRow("tile clear on screen") << PlacementMode::Tiled << int(Write::ClearOnScreen) << tiled << none;
    }
    void modeChangeReresolves()
    {
        QFETCH(PlacementMode, writer);
        QFETCH(int, write);
        QFETCH(Before, before);
        QFETCH(Before, after);
        QVERIFY(PlacementEdges::actionsFor(writer, Write(write), before, after).reresolveRules);
    }

    /// A write that leaves the mode as it was changes no scope, so it queues
    /// no re-resolve (a zone change inside snapping, a tile that moves to
    /// another screen, a repeated clear, a clear by a mode that does not hold
    /// the window).
    void writeWithoutModeChangeDoesNotReresolve_data()
    {
        QTest::addColumn<PlacementMode>("writer");
        QTest::addColumn<int>("write");
        QTest::addColumn<Before>("same");
        const Before none;
        const Before snapped = PlacementMode::Snapped;
        const Before tiled = PlacementMode::Tiled;
        QTest::newRow("snap mark again") << PlacementMode::Snapped << int(Write::Mark) << snapped;
        QTest::newRow("snap clear, unplaced") << PlacementMode::Snapped << int(Write::Clear) << none;
        QTest::newRow("snap clear, tiled") << PlacementMode::Snapped << int(Write::Clear) << tiled;
        QTest::newRow("tile mark again") << PlacementMode::Tiled << int(Write::Mark) << tiled;
        QTest::newRow("tile clear, unplaced") << PlacementMode::Tiled << int(Write::Clear) << none;
        QTest::newRow("tile clear, snapped") << PlacementMode::Tiled << int(Write::Clear) << snapped;
    }
    void writeWithoutModeChangeDoesNotReresolve()
    {
        QFETCH(PlacementMode, writer);
        QFETCH(int, write);
        QFETCH(Before, same);
        QVERIFY(!PlacementEdges::actionsFor(writer, Write(write), same, same).reresolveRules);
    }

    /// Snapping rebuilds the border on every write, as before the table: the
    /// border reads the zone, and no snapping writer sweeps the decorations
    /// after it. A mark refreshes it, and a clear reconciles it (removes it
    /// off the current desktop), as the old funnels did.
    void snappingRebuildsTheBorderOnEveryWrite()
    {
        const Before none;
        const Before snapped = PlacementMode::Snapped;
        const Before tiled = PlacementMode::Tiled;
        for (const Before& before : {none, snapped, tiled}) {
            QCOMPARE(PlacementEdges::actionsFor(PlacementMode::Snapped, Write::Mark, before, snapped).decoration,
                     Decoration::Refresh);
            const Before after = before == snapped ? none : before;
            QCOMPARE(PlacementEdges::actionsFor(PlacementMode::Snapped, Write::Clear, before, after).decoration,
                     Decoration::Reconcile);
        }
    }

    /// The tile engines re-decorate in their own sweep (the batch apply, the
    /// exits' reconcile), so their writes leave the border alone, except a
    /// mark that takes the window from snapping, which reconciles it as the
    /// snapping clear did.
    void tilingKeepsTheBorderUnlessItTakesASnappedWindow()
    {
        const Before none;
        const Before snapped = PlacementMode::Snapped;
        const Before tiled = PlacementMode::Tiled;
        QCOMPARE(PlacementEdges::actionsFor(PlacementMode::Tiled, Write::Mark, none, tiled).decoration,
                 Decoration::Keep);
        QCOMPARE(PlacementEdges::actionsFor(PlacementMode::Tiled, Write::Mark, tiled, tiled).decoration,
                 Decoration::Keep);
        QCOMPARE(PlacementEdges::actionsFor(PlacementMode::Tiled, Write::Clear, tiled, none).decoration,
                 Decoration::Keep);
        QCOMPARE(PlacementEdges::actionsFor(PlacementMode::Tiled, Write::ClearOnScreen, tiled, none).decoration,
                 Decoration::Keep);
        QCOMPARE(PlacementEdges::actionsFor(PlacementMode::Tiled, Write::Mark, snapped, tiled).decoration,
                 Decoration::Reconcile);
    }

    // ── Each mode's mark and clear, through the one write ──

    /// A mark by each mode puts the window in the record under that mode and
    /// screen, and re-resolves its rules. This is the #1435 fix in every mode:
    /// the write itself queues the re-resolve.
    void markPlacesTheWindow_data()
    {
        addModeRows();
    }
    void markPlacesTheWindow()
    {
        QFETCH(PlacementMode, mode);
        QFETCH(QString, screen);
        PlacementRecord record;
        const Actions actions = record.write({Win, mode, Write::Mark, screen});
        QVERIFY(actions.reresolveRules);
        QVERIFY(record.isPlaced(Win));
        QVERIFY(record.holds(Win, mode));
        QVERIFY(record.holdsOn(Win, mode, screen));
        QCOMPARE(record.screenFor(Win, mode), screen);
        QCOMPARE(record.windowsOn(mode, screen), QSet<QString>{Win});
        QCOMPARE(record.windowsIn(mode), QSet<QString>{Win});

        // Marked again on the same screen: nothing flips.
        QVERIFY(!record.write({Win, mode, Write::Mark, screen}).reresolveRules);
    }

    /// A clear by each mode takes the window out of the record and
    /// re-resolves its rules, and a second clear does nothing.
    void clearUnplacesTheWindow_data()
    {
        addModeRows();
    }
    void clearUnplacesTheWindow()
    {
        QFETCH(PlacementMode, mode);
        QFETCH(QString, screen);
        PlacementRecord record;
        record.write({Win, mode, Write::Mark, screen});
        QVERIFY(record.write({Win, mode, Write::Clear, QString()}).reresolveRules);
        QVERIFY(!record.isPlaced(Win));
        QVERIFY(record.screenFor(Win, mode).isEmpty());
        QVERIFY(!record.write({Win, mode, Write::Clear, QString()}).reresolveRules);
    }

    /// A mark moves the window off any other screen of the same mode, and
    /// the move changes no rule (the mode stays).
    void markOnAnotherScreenMovesTheWindow_data()
    {
        addModeRows();
    }
    void markOnAnotherScreenMovesTheWindow()
    {
        QFETCH(PlacementMode, mode);
        QFETCH(QString, screen);
        const QString other = QStringLiteral("HDMI-1");
        PlacementRecord record;
        record.write({Win, mode, Write::Mark, other});
        QVERIFY(!record.write({Win, mode, Write::Mark, screen}).reresolveRules);
        QCOMPARE(record.screenFor(Win, mode), screen);
        QVERIFY(record.windowsOn(mode, other).isEmpty());
    }

    /// A window is in one mode at a time. A mark takes it from the other
    /// mode, and a clear by a mode that does not hold it leaves it alone.
    void aWindowIsInOneMode()
    {
        PlacementRecord record;
        record.write({Win, PlacementMode::Tiled, Write::Mark, Stack});
        QVERIFY(record.write({Win, PlacementMode::Snapped, Write::Mark, Snapping}).reresolveRules);
        QVERIFY(record.holds(Win, PlacementMode::Snapped));
        QVERIFY(!record.holds(Win, PlacementMode::Tiled));
        QVERIFY(record.windowsOn(PlacementMode::Tiled, Stack).isEmpty());

        QVERIFY(!record.write({Win, PlacementMode::Tiled, Write::Clear, QString()}).reresolveRules);
        QVERIFY(record.holds(Win, PlacementMode::Snapped));
        record.write({Win, PlacementMode::Tiled, Write::ClearOnScreen, Snapping});
        QVERIFY(record.holds(Win, PlacementMode::Snapped));

        // The snapping clear reconciles the border even when it finds no
        // snapped window, as the old funnel did.
        record.write({Win, PlacementMode::Tiled, Write::Mark, Strip});
        const Actions snapClear = record.write({Win, PlacementMode::Snapped, Write::Clear, QString()});
        QVERIFY(!snapClear.reresolveRules);
        QCOMPARE(snapClear.decoration, Decoration::Reconcile);
        QVERIFY(record.holds(Win, PlacementMode::Tiled));
    }

    /// The untile diff clears a window on the screen whose batch no longer
    /// carries it, and only there: a window that a tile engine now holds on
    /// another screen stays.
    void clearOnScreenClearsOnlyThatScreen()
    {
        PlacementRecord record;
        record.write({Win, PlacementMode::Tiled, Write::Mark, Strip});
        QVERIFY(!record.write({Win, PlacementMode::Tiled, Write::ClearOnScreen, Stack}).reresolveRules);
        QVERIFY(record.holdsOn(Win, PlacementMode::Tiled, Strip));
        QVERIFY(record.write({Win, PlacementMode::Tiled, Write::ClearOnScreen, Strip}).reresolveRules);
        QVERIFY(!record.isPlaced(Win));
    }

    /// The bookkeeping forgets (a closed window, a teardown) touch only the
    /// mode named and run nothing.
    void forgetTouchesOnlyItsMode()
    {
        const QString other = QStringLiteral("app|00000000-0000-0000-0000-000000000002");
        PlacementRecord record;
        record.write({Win, PlacementMode::Snapped, Write::Mark, Snapping});
        record.write({other, PlacementMode::Tiled, Write::Mark, Stack});
        QVERIFY(!record.forget(Win, PlacementMode::Tiled));
        QVERIFY(record.holds(Win, PlacementMode::Snapped));
        QVERIFY(record.forget(Win, PlacementMode::Snapped));
        QVERIFY(!record.isPlaced(Win));

        record.write({Win, PlacementMode::Snapped, Write::Mark, Snapping});
        record.forgetAll(PlacementMode::Tiled);
        QVERIFY(!record.isPlaced(other));
        QVERIFY(record.holds(Win, PlacementMode::Snapped));
        record.forgetAll(PlacementMode::Snapped);
        QVERIFY(!record.isPlaced(Win));
    }
};

QTEST_GUILESS_MAIN(TestPlacementRecord)
#include "test_placement_record.moc"
