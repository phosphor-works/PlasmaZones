// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later
//
// peekLegResumes (transitions/desktoplegkind.h): which new peek leg resumes the
// live leg of an output. A resumed leg continues the visible motion, so it
// takes the progress and the iLegSeed of the leg that it displaces. Every
// other leg restarts and keeps the seed that its prototype drew.

#include <QTest>

#include "transitions/desktoplegkind.h"

using PlasmaZones::DesktopLegKind;
using PlasmaZones::peekLegResumes;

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
};

QTEST_GUILESS_MAIN(TestDesktopLegKind)
#include "test_desktop_leg_kind.moc"
