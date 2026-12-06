// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "decoration_resolution_golden.h"
#include "plasmazoneseffect/decoration_surfaces.h"

#include <PhosphorSurface/DecorationProfileTree.h>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest/QtTest>

using namespace PhosphorSurfaceShaders;

class TestEffectDecorationSurfaces : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // As the effect's constructor does, on the table that KWin starts
        // with: the test support registers the engine's table before main, and
        // KWin does not, so start from the built-in rows.
        resetDecorationSurfaces();
        registerDecorationSurfaces(PlasmaZones::effectDecorationSurfaces());
        m_golden = QJsonDocument::fromJson(QByteArray(kDecorationResolutionGolden)).object();
    }

    void the_effect_registers_the_placement_states_and_the_plasmashell_leaves()
    {
        const QList<DecorationSurface> expected{
            {QStringLiteral("shell"), true, false}, {QStringLiteral("pointer"), true, false},
            {QStringLiteral("window.tiled")},       {QStringLiteral("window.snapped")},
            {QStringLiteral("window.floating")},    {QStringLiteral("shell.panel")},
            {QStringLiteral("shell.appletPopup")},
        };
        QCOMPARE(registeredDecorationSurfaces(), expected);
    }

    /// Each path that the effect resolves resolves as it did with the old
    /// fixed table. The effect's parse drops the overrides of the surfaces
    /// that the daemon draws, which no path here reads.
    void every_path_the_effect_resolves_resolves_the_same()
    {
        const DecorationProfileTree tree =
            DecorationProfileTree::fromJson(m_golden.value(QLatin1String("tree")).toObject());
        const QJsonObject resolved = m_golden.value(QLatin1String("resolved")).toObject();
        const QStringList paths{
            QStringLiteral("window"),
            QStringLiteral("window.tiled"),
            QStringLiteral("window.snapped"),
            QStringLiteral("window.floating"),
            QStringLiteral("shell"),
            QStringLiteral("shell.panel"),
            QStringLiteral("shell.appletPopup"),
            decorationPointerPath(),
        };
        for (const QString& path : paths) {
            QVERIFY2(decorationSurfaceSupported(path), qPrintable(path));
            QCOMPARE(tree.resolve(path).toJson(), resolved.value(path).toObject());
        }
    }

private:
    QJsonObject m_golden;
};

QTEST_GUILESS_MAIN(TestEffectDecorationSurfaces)
#include "test_effect_decoration_surfaces.moc"
