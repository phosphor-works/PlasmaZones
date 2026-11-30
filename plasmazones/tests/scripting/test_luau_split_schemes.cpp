// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The shared split-scheme parameters on the bundled algorithms that build a
// layout from successive splits (issue #1196): BSP's splitScheme and
// splitOrder, dwindle's splitScheme and mirror, spiral's mirror, and the start
// axis that follows the screen's shape in dwindle, spiral and the grids. Loads
// the REAL bundled scripts from phosphor-engine-libs' data/algorithms/.

#include <QtTest>

#include <PhosphorTiles/LuauTileAlgorithm.h>
#include <PhosphorTiles/TilingParams.h>
#include <PhosphorTiles/TilingState.h>

#include <PhosphorScripting/LuauWatchdog.h>

#include <memory>

using namespace PhosphorTiles;

class TestLuauSplitSchemes : public QObject
{
    Q_OBJECT

private:
    std::shared_ptr<PhosphorScripting::LuauWatchdog> m_watchdog;

    static QString algoPath(const QString& id)
    {
        return QStringLiteral(P_ENGINE_DATA_DIR "/algorithms/") + id + QStringLiteral(".luau");
    }

    // count tiled windows on a gapless screen, with @p custom as the saved
    // custom parameters. The state carries the screen's orientation, as the
    // engine sets it before a retile.
    QVector<QRect> zones(const QString& id, const QRect& screen, int count, const QVariantMap& custom = {})
    {
        LuauTileAlgorithm algo(algoPath(id), m_watchdog);
        if (!algo.isValid()) {
            return {};
        }
        TilingState state(QStringLiteral("s"));
        for (int i = 0; i < count; ++i) {
            state.addWindow(QStringLiteral("w%1").arg(i));
        }
        state.setScreenPortrait(screen.height() > screen.width());
        TilingParams p;
        p.windowCount = count;
        p.screenGeometry = screen;
        p.state = &state;
        p.innerGap = 0;
        p.outerGaps = PhosphorLayout::EdgeGaps::uniform(0);
        p.customParams = custom;
        return algo.calculateZones(p);
    }

    static QStringList paramNames(const LuauTileAlgorithm& algo)
    {
        QStringList names;
        for (const QVariant& d : algo.customParamDefList()) {
            names.append(d.toMap().value(QStringLiteral("name")).toString());
        }
        return names;
    }

    static const QRect superUltrawide()
    {
        return QRect(0, 0, 5120, 1440);
    }

private Q_SLOTS:
    void initTestCase()
    {
        m_watchdog = std::make_shared<PhosphorScripting::LuauWatchdog>();
    }

    void parametersDeclared()
    {
        LuauTileAlgorithm bsp(algoPath(QStringLiteral("bsp")), m_watchdog);
        QVERIFY(bsp.isValid());
        QCOMPARE(paramNames(bsp), (QStringList{QStringLiteral("splitScheme"), QStringLiteral("splitOrder")}));
        const QVariantMap scheme = bsp.customParamDefList().constFirst().toMap();
        QCOMPARE(scheme.value(QStringLiteral("type")).toString(), QStringLiteral("enum"));
        QCOMPARE(scheme.value(QStringLiteral("defaultValue")).toString(), QStringLiteral("Longest side"));
        QCOMPARE(scheme.value(QStringLiteral("enumOptions")).toStringList(),
                 (QStringList{QStringLiteral("Longest side"), QStringLiteral("Alternate")}));

        LuauTileAlgorithm dwindle(algoPath(QStringLiteral("dwindle")), m_watchdog);
        QVERIFY(dwindle.isValid());
        QCOMPARE(paramNames(dwindle), (QStringList{QStringLiteral("splitScheme"), QStringLiteral("mirror")}));

        LuauTileAlgorithm spiral(algoPath(QStringLiteral("spiral")), m_watchdog);
        QVERIFY(spiral.isValid());
        QCOMPARE(paramNames(spiral), QStringList{QStringLiteral("mirror")});
    }

    // The issue's ultrawide case: by default BSP cuts every half across its
    // longer side again, so four windows on 32:9 are four columns.
    void bspLongestSideMakesColumnsOnUltrawide()
    {
        const QVector<QRect> z = zones(QStringLiteral("bsp"), superUltrawide(), 4);
        QCOMPARE(z.size(), 4);
        for (const QRect& r : z) {
            QCOMPARE(r.width(), 1280);
            QCOMPARE(r.height(), 1440);
        }
    }

    // Alternate turns at each level, so four windows make the 2 x 2 grid of
    // the issue's template.
    void bspAlternateMakesGridOnUltrawide()
    {
        const QVector<QRect> z = zones(QStringLiteral("bsp"), superUltrawide(), 4,
                                       {{QStringLiteral("splitScheme"), QStringLiteral("Alternate")}});
        QCOMPARE(z.size(), 4);
        for (const QRect& r : z) {
            QCOMPARE(r.width(), 2560);
            QCOMPARE(r.height(), 720);
        }
    }

    // Three windows: First splits the left half, Last splits the right half
    // (the issue's "strictly right").
    void bspSplitOrderPicksTheHalf()
    {
        const QVariantMap alt{{QStringLiteral("splitScheme"), QStringLiteral("Alternate")}};
        const QVector<QRect> first = zones(QStringLiteral("bsp"), superUltrawide(), 3, alt);
        QCOMPARE(first.size(), 3);
        QCOMPARE(first[0], QRect(0, 0, 2560, 720));
        QCOMPARE(first[1], QRect(0, 720, 2560, 720));
        QCOMPARE(first[2], QRect(2560, 0, 2560, 1440));

        QVariantMap last = alt;
        last.insert(QStringLiteral("splitOrder"), QStringLiteral("Last"));
        const QVector<QRect> right = zones(QStringLiteral("bsp"), superUltrawide(), 3, last);
        QCOMPARE(right.size(), 3);
        QCOMPARE(right[0], QRect(0, 0, 2560, 1440));
        QCOMPARE(right[1], QRect(2560, 0, 2560, 720));
        QCOMPARE(right[2], QRect(2560, 720, 2560, 720));
    }

    // An odd width floors the first half a pixel short. The halves still tie,
    // so First keeps the left one.
    void bspOddWidthStillTies()
    {
        const QVector<QRect> z = zones(QStringLiteral("bsp"), QRect(0, 0, 1921, 1080), 3);
        QCOMPARE(z.size(), 3);
        QCOMPARE(z[0].x(), 0);
        QCOMPARE(z[1].x(), 0);
        QVERIFY(z[0].height() < 1080);
        QCOMPARE(z[2].height(), 1080);
    }

    void dwindleMirrorPutsTheFirstWindowRight()
    {
        const QRect screen(0, 0, 1920, 1080);
        const QVector<QRect> plain = zones(QStringLiteral("dwindle"), screen, 3);
        const QVector<QRect> mirrored = zones(QStringLiteral("dwindle"), screen, 3, {{QStringLiteral("mirror"), true}});
        QCOMPARE(plain.size(), 3);
        QCOMPARE(mirrored.size(), 3);
        QCOMPARE(plain[0].x(), 0);
        for (int i = 0; i < 3; ++i) {
            QCOMPARE(mirrored[i].width(), plain[i].width());
            QCOMPARE(mirrored[i].x(), screen.width() - plain[i].x() - plain[i].width());
        }
    }

    void dwindleLongestSideOnUltrawide()
    {
        const QVector<QRect> z = zones(QStringLiteral("dwindle"), superUltrawide(), 3,
                                       {{QStringLiteral("splitScheme"), QStringLiteral("Longest side")}});
        QCOMPARE(z.size(), 3);
        QCOMPARE(z[0], QRect(0, 0, 2560, 1440));
        QCOMPARE(z[1], QRect(2560, 0, 1280, 1440));
        QCOMPARE(z[2], QRect(3840, 0, 1280, 1440));
    }

    // A portrait screen starts with the top/bottom split.
    void portraitStartsStacked()
    {
        const QRect tall(0, 0, 1440, 2560);
        for (const QString& id : {QStringLiteral("dwindle"), QStringLiteral("spiral"), QStringLiteral("grid"),
                                  QStringLiteral("aligned-grid")}) {
            const QVector<QRect> z = zones(id, tall, 2);
            QVERIFY2(z.size() == 2, qPrintable(id));
            QVERIFY2(z[0].width() == 1440 && z[1].width() == 1440, qPrintable(id));
            QVERIFY2(z[1].y() > z[0].y(), qPrintable(id));
        }
    }

    // A landscape screen is unchanged: side by side first.
    void landscapeStartsSideBySide()
    {
        const QRect screen(0, 0, 1920, 1080);
        for (const QString& id : {QStringLiteral("dwindle"), QStringLiteral("spiral"), QStringLiteral("grid"),
                                  QStringLiteral("aligned-grid"), QStringLiteral("bsp")}) {
            const QVector<QRect> z = zones(id, screen, 2);
            QVERIFY2(z.size() == 2, qPrintable(id));
            QVERIFY2(z[0].height() == 1080 && z[1].height() == 1080, qPrintable(id));
            QVERIFY2(z[1].x() > z[0].x(), qPrintable(id));
        }
    }
};

QTEST_MAIN(TestLuauSplitSchemes)
#include "test_luau_split_schemes.moc"
