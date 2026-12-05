// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The pure half of the desktop legs (transitions/desktoplegkind.h):
// - peekLegResumes: which new peek leg resumes the live leg of an output. A
//   resumed leg continues the visible motion, so it takes the progress and the
//   iLegSeed of the leg that it displaces. Every other leg restarts.
// - SwitchSeedMemo: the outputs of one desktop switch share one iLegSeed.

#include <QTest>

#include "transitions/desktoplegkind.h"

using PlasmaZones::DesktopLegKind;
using PlasmaZones::peekLegResumes;
using PlasmaZones::SwitchSeedMemo;

class TestDesktopLegKind : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void onlyTheOppositePeekLegResumes_data()
    {
        QTest::addColumn<int>("live");
        QTest::addColumn<int>("desired");
        QTest::addColumn<bool>("resumes");
        QTest::newRow("hide then show") << int(DesktopLegKind::PeekHide) << int(DesktopLegKind::PeekShow) << true;
        QTest::newRow("show then hide") << int(DesktopLegKind::PeekShow) << int(DesktopLegKind::PeekHide) << true;
        QTest::newRow("hide then hide") << int(DesktopLegKind::PeekHide) << int(DesktopLegKind::PeekHide) << false;
        QTest::newRow("show then show") << int(DesktopLegKind::PeekShow) << int(DesktopLegKind::PeekShow) << false;
        QTest::newRow("switch then hide") << int(DesktopLegKind::Switch) << int(DesktopLegKind::PeekHide) << false;
        QTest::newRow("switch then show") << int(DesktopLegKind::Switch) << int(DesktopLegKind::PeekShow) << false;
        QTest::newRow("hide then switch") << int(DesktopLegKind::PeekHide) << int(DesktopLegKind::Switch) << false;
    }

    void onlyTheOppositePeekLegResumes()
    {
        QFETCH(int, live);
        QFETCH(int, desired);
        QFETCH(bool, resumes);
        QCOMPARE(peekLegResumes(DesktopLegKind(live), DesktopLegKind(desired)), resumes);
    }

    // KWin reports one global switch as one begin() per output in one turn.
    // Every output of it takes the first output's seed.
    void switchSeedMemoSharesOneSeedPerSwitch()
    {
        int d1 = 0;
        int d2 = 0;
        int d3 = 0;
        SwitchSeedMemo memo;
        QCOMPARE(memo.seedFor(&d1, &d2, 0.25f), 0.25f);
        QCOMPARE(memo.seedFor(&d1, &d2, 0.75f), 0.25f);
        QCOMPARE(memo.seedFor(&d1, &d2, 0.5f), 0.25f);
        // Another switch in the same turn is another leg.
        QCOMPARE(memo.seedFor(&d2, &d3, 0.5f), 0.5f);
        QCOMPARE(memo.seedFor(&d2, &d3, 0.125f), 0.5f);
    }

    // The end of the turn ends the switch: the next switch draws a new seed,
    // also with the same endpoints.
    void switchSeedMemoClearsAtTheEndOfTheTurn()
    {
        int d1 = 0;
        int d2 = 0;
        SwitchSeedMemo memo;
        QCOMPARE(memo.seedFor(&d1, &d2, 0.25f), 0.25f);
        memo.clear();
        QCOMPARE(memo.seedFor(&d1, &d2, 0.75f), 0.75f);
    }
};

QTEST_GUILESS_MAIN(TestDesktopLegKind)
#include "test_desktop_leg_kind.moc"
