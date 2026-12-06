// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// The decoration resolution of the daemon and the settings app, against the
// fixed table that phosphor-surface held before each host registered its own
// surfaces. initPlasmaZonesHost(), which every test that links
// plasmazones_core runs before main, registers the table of this process.

#include "decoration_resolution_golden.h"

#include <PhosphorEngineRuntime/DecorationSurfaces.h>
#include <PhosphorSurface/DecorationProfileTree.h>
#include <PhosphorSurface/DecorationSurfaceRegistry.h>

#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest/QtTest>

#include <algorithm>

using namespace PhosphorSurfaceShaders;

class TestDecorationResolutionGolden : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        m_golden = QJsonDocument::fromJson(QByteArray(kDecorationResolutionGolden)).object();
        QVERIFY(!m_golden.isEmpty());
    }

    /// The host registers the table of the engine. The plasmashell leaves of
    /// the effect, and the shell's own leaves, are in its open `shell` family.
    void the_host_registers_the_engine_table()
    {
        // A registered row can carry more flags than the engine's (the
        // library's `shell` row is isolated), never fewer.
        const QList<DecorationSurface> registered = registeredDecorationSurfaces();
        for (const DecorationSurface& row : PhosphorEngineRuntime::decorationSurfaces()) {
            const auto it = std::find_if(registered.cbegin(), registered.cend(), [&](const DecorationSurface& r) {
                return r.path == row.path;
            });
            QVERIFY2(it != registered.cend(), qPrintable(row.path));
            QVERIFY2(it->baselineIsolated || !row.baselineIsolated, qPrintable(row.path));
            QVERIFY2(it->openSubtree || !row.openSubtree, qPrintable(row.path));
        }
    }

    void every_old_path_is_still_supported()
    {
        const QJsonObject resolved = m_golden.value(QLatin1String("resolved")).toObject();
        QCOMPARE(resolved.size(), 21);
        for (const QString& path : resolved.keys())
            QVERIFY2(decorationSurfaceSupported(path), qPrintable(path));
    }

    /// The parse keeps the overrides that it kept before and drops the one at
    /// the unknown path, so a stored tree loses nothing to the change.
    void the_parse_keeps_what_it_kept()
    {
        const DecorationProfileTree tree =
            DecorationProfileTree::fromJson(m_golden.value(QLatin1String("tree")).toObject());
        QStringList kept;
        for (const QJsonValue& v : m_golden.value(QLatin1String("kept")).toArray())
            kept.append(v.toString());
        QCOMPARE(tree.overriddenPaths(), kept);
    }

    void every_old_path_resolves_the_same()
    {
        const DecorationProfileTree tree =
            DecorationProfileTree::fromJson(m_golden.value(QLatin1String("tree")).toObject());
        const QJsonObject resolved = m_golden.value(QLatin1String("resolved")).toObject();
        for (auto it = resolved.constBegin(); it != resolved.constEnd(); ++it)
            QCOMPARE(tree.resolve(it.key()).toJson(), it.value().toObject());
    }

private:
    QJsonObject m_golden;
};

QTEST_GUILESS_MAIN(TestDecorationResolutionGolden)
#include "test_decoration_resolution_golden.moc"
