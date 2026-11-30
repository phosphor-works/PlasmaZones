// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The single-window shape on a tiling screen (issue #1196): a lone window the
// host lays out takes at most 16:9 or 21:9 at the full height of a wider
// screen, centered. Runs the real retile pipeline with real screen geometry and
// the bundled Luau algorithms.

#include <QTest>

#include <PhosphorScreens/Manager.h>
#include <PhosphorTileEngine/AutotileConfig.h>
#include <PhosphorTileEngine/AutotileEngine.h>
#include <PhosphorTiles/SingleWindowAspect.h>
#include <PhosphorTiles/TilingState.h>

#include "FakePhysicalScreenSource.h"

#include "helpers/AutotileTestHelpers.h"
#include "helpers/ScriptedAlgoTestSetup.h"

using PhosphorTileEngine::AutotileEngine;
using PhosphorTiles::AutotileSingleWindowAspect;

namespace {
const QString Screen = QStringLiteral("DP-1");
// A 32:9 screen.
const QRect ScreenRect(0, 0, 5120, 1440);
} // namespace

class TestAutotileSingleWindow : public QObject
{
    Q_OBJECT

    PlasmaZones::TestHelpers::ScriptedAlgoTestSetup m_scriptSetup;

    struct World
    {
        PhosphorScreens::FakePhysicalScreenSource provider;
        std::unique_ptr<PhosphorScreens::ScreenManager> manager;
        std::unique_ptr<AutotileEngine> engine;
    };

    static std::unique_ptr<World> makeWorld(const QString& algorithm, AutotileSingleWindowAspect aspect,
                                            const QRect& rect = ScreenRect)
    {
        auto world = std::make_unique<World>();
        world->provider.addScreen(Screen, rect);
        world->manager = std::make_unique<PhosphorScreens::ScreenManager>(
            PhosphorScreens::ScreenManagerConfig{.physicalScreenSource = &world->provider,
                                                 .useGeometrySensors = false});
        world->manager->start();
        world->engine = std::make_unique<AutotileEngine>(nullptr, nullptr, world->manager.get(),
                                                         PlasmaZones::TestHelpers::testRegistry());
        world->engine->config()->singleWindowAspect = aspect;
        world->engine->setAutotileScreens({Screen});
        world->engine->setAlgorithm(algorithm);
        return world;
    }

    static QRect loneZone(World& world)
    {
        world.engine->windowOpened(QStringLiteral("a"), Screen);
        world.engine->retile(Screen);
        PhosphorTiles::TilingState* state = world.engine->tilingStateForScreen(Screen);
        if (!state || state->calculatedZones().size() != 1) {
            return {};
        }
        return state->calculatedZones().constFirst();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_scriptSetup.init());
    }

    void fitSingleWindow_data()
    {
        QTest::addColumn<QRect>("area");
        QTest::addColumn<int>("aspect");
        QTest::addColumn<QRect>("expected");
        QTest::newRow("fill") << ScreenRect << int(AutotileSingleWindowAspect::Fill) << ScreenRect;
        QTest::newRow("16:9 on 32:9") << ScreenRect << int(AutotileSingleWindowAspect::Widescreen)
                                      << QRect(1280, 0, 2560, 1440);
        QTest::newRow("21:9 on 32:9") << ScreenRect << int(AutotileSingleWindowAspect::Ultrawide)
                                      << QRect(880, 0, 3360, 1440);
        // An area no wider than the shape keeps its rect.
        QTest::newRow("16:9 on 16:10") << QRect(10, 20, 1920, 1200) << int(AutotileSingleWindowAspect::Widescreen)
                                       << QRect(10, 20, 1920, 1200);
        QTest::newRow("21:9 on 21:9") << QRect(0, 0, 3360, 1440) << int(AutotileSingleWindowAspect::Ultrawide)
                                      << QRect(0, 0, 3360, 1440);
        // A 3440 x 1440 monitor sold as 21:9 is 43:18, a little wider, so it
        // is held to 21:9 too.
        QTest::newRow("21:9 on 3440") << QRect(0, 0, 3440, 1440) << int(AutotileSingleWindowAspect::Ultrawide)
                                      << QRect(40, 0, 3360, 1440);
        QTest::newRow("empty") << QRect() << int(AutotileSingleWindowAspect::Widescreen) << QRect();
    }

    void fitSingleWindow()
    {
        QFETCH(QRect, area);
        QFETCH(int, aspect);
        QFETCH(QRect, expected);
        QCOMPARE(PhosphorTiles::fitSingleWindow(area, static_cast<AutotileSingleWindowAspect>(aspect)), expected);
    }

    // The default is unchanged: a lone window fills the screen.
    void fillKeepsTheWholeScreen()
    {
        auto world = makeWorld(QStringLiteral("master-stack"), AutotileSingleWindowAspect::Fill);
        QCOMPARE(loneZone(*world), ScreenRect);
    }

    void widescreenCentersALoneWindow()
    {
        auto world = makeWorld(QStringLiteral("bsp"), AutotileSingleWindowAspect::Widescreen);
        QCOMPARE(loneZone(*world), QRect(1280, 0, 2560, 1440));
    }

    // A per-screen override beats the global setting.
    void perScreenOverrideWins()
    {
        auto world = makeWorld(QStringLiteral("master-stack"), AutotileSingleWindowAspect::Fill);
        world->engine->applyPerScreenConfig(
            Screen, {{QStringLiteral("SingleWindowAspect"), int(AutotileSingleWindowAspect::Ultrawide)}});
        QCOMPARE(loneZone(*world), QRect(880, 0, 3360, 1440));
    }

    // An algorithm that lays out its own lone window keeps its rect.
    void algorithmWithItsOwnSingleWindowLayoutIsLeftAlone()
    {
        auto plain = makeWorld(QStringLiteral("theater"), AutotileSingleWindowAspect::Fill);
        auto limited = makeWorld(QStringLiteral("theater"), AutotileSingleWindowAspect::Widescreen);
        const QRect own = loneZone(*plain);
        QVERIFY(own.isValid());
        QCOMPARE(loneZone(*limited), own);
    }

    // Two windows are not a lone window.
    void twoWindowsAreUnaffected()
    {
        auto world = makeWorld(QStringLiteral("bsp"), AutotileSingleWindowAspect::Widescreen);
        world->engine->windowOpened(QStringLiteral("a"), Screen);
        world->engine->windowOpened(QStringLiteral("b"), Screen);
        world->engine->retile(Screen);
        PhosphorTiles::TilingState* state = world->engine->tilingStateForScreen(Screen);
        QVERIFY(state);
        QCOMPARE(state->calculatedZones().size(), 2);
        const QRect a = state->calculatedZones().at(0);
        const QRect b = state->calculatedZones().at(1);
        QCOMPARE(a.height(), b.height());
        QVERIFY(a.width() > 2000 && b.width() > 2000);
    }
};

QTEST_MAIN(TestAutotileSingleWindow)
#include "test_autotile_single_window.moc"
