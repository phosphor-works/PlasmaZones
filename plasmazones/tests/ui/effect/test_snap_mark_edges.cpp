// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// SnapMarkEdges: what a write of snapping's tiled mark runs. The mark is the
// snapping half of the Tiled appearance scope. Before this table a write
// rebuilt only the border, so the hidden title bar of the default appearance
// waited for the daemon's float notice. That notice is a separate D-Bus
// message from the zone apply that writes the mark, and its re-resolve could
// run first: a window that the float shortcut put back in its zone kept its
// title bar (issue #1435).

#include "handlers/snapmarkedges.h"
#include <QtTest>

using namespace PlasmaZones::SnapMarkEdges;

class TestSnapMarkEdges : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// A mark that flips the window into the Tiled scope re-resolves its
    /// title bar, so the re-resolve runs after the mark whatever order the
    /// daemon's messages arrive in.
    void markIntoScopeReresolves()
    {
        QVERIFY(actionsFor(Write::Mark, /*wasMarked=*/false).reresolveRules);
    }

    /// A clear that takes the window out of the Tiled scope shows its title
    /// bar again, also on the paths that send no float notice.
    void clearOutOfScopeReresolves()
    {
        QVERIFY(actionsFor(Write::Clear, /*wasMarked=*/true).reresolveRules);
    }

    /// A write that leaves the mark as it was changes no scope, so it queues
    /// no re-resolve (a zone change inside snapping, a repeated clear).
    void writeWithoutFlipDoesNotReresolve()
    {
        QVERIFY(!actionsFor(Write::Mark, /*wasMarked=*/true).reresolveRules);
        QVERIFY(!actionsFor(Write::Clear, /*wasMarked=*/false).reresolveRules);
    }

    /// The border reads the zone, not only the scope, so every write rebuilds
    /// it, as before the table.
    void everyWriteRebuildsTheDecoration_data()
    {
        QTest::addColumn<Write>("write");
        QTest::addColumn<bool>("wasMarked");
        QTest::newRow("mark, new") << Write::Mark << false;
        QTest::newRow("mark, again") << Write::Mark << true;
        QTest::newRow("clear, marked") << Write::Clear << true;
        QTest::newRow("clear, unmarked") << Write::Clear << false;
    }
    void everyWriteRebuildsTheDecoration()
    {
        QFETCH(Write, write);
        QFETCH(bool, wasMarked);
        QVERIFY(actionsFor(write, wasMarked).rebuildDecoration);
    }
};

QTEST_MAIN(TestSnapMarkEdges)
#include "test_snap_mark_edges.moc"
