// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_migration_v9_to_v10.cpp
 * @brief Unit tests for the v9 → v10 schema migration (config → config).
 *
 * v10 retires Rendering.Backend, because plasmazonesd renders through Vulkan
 * only. The migration must:
 *   - remove the key whatever it held ("auto", "vulkan", "opengl", or
 *     anything else);
 *   - keep Rendering.Gpu and every other key;
 *   - remove the Rendering group when the key was all it held;
 *   - stamp the literal 10, and do nothing to a root already at v10;
 *   - leave a full chain from a v1 INI that chose OpenGL with no backend key.
 */

#include <QDir>
#include "common/engineruntimenamespace.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <QTextStream>

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include "config/configmigration.h"
#include "helpers/IsolatedConfigGuard.h"

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

namespace {
const QString kVersion = QStringLiteral("_version");
const QString kRendering = QStringLiteral("Rendering");
const QString kBackend = QStringLiteral("Backend");
const QString kGpu = QStringLiteral("Gpu");
} // namespace

class TestMigrationV9ToV10 : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testBackendIsRemoved_data()
    {
        QTest::addColumn<QString>("backend");
        QTest::newRow("auto") << QStringLiteral("auto");
        QTest::newRow("vulkan") << QStringLiteral("vulkan");
        QTest::newRow("opengl") << QStringLiteral("opengl");
        QTest::newRow("unknown") << QStringLiteral("metal");
    }

    void testBackendIsRemoved()
    {
        QFETCH(QString, backend);
        QJsonObject root;
        root.insert(kVersion, 9);
        root.insert(kRendering, QJsonObject{{kBackend, backend}, {kGpu, QStringLiteral("1002:73bf")}});
        root.insert(QStringLiteral("Animations"), QJsonObject{{QStringLiteral("Enabled"), true}});

        ConfigMigration::migrateV9ToV10(root);

        const QJsonObject rendering = root.value(kRendering).toObject();
        QVERIFY2(!rendering.contains(kBackend), "Rendering.Backend must be removed");
        QCOMPARE(rendering.value(kGpu).toString(), QStringLiteral("1002:73bf"));
        QVERIFY(root.value(QStringLiteral("Animations")).toObject().value(QStringLiteral("Enabled")).toBool());
        QCOMPARE(root.value(kVersion).toInt(), 10);
    }

    void testGroupWithOnlyBackendIsRemoved()
    {
        QJsonObject root{{kVersion, 9}, {kRendering, QJsonObject{{kBackend, QStringLiteral("opengl")}}}};
        ConfigMigration::migrateV9ToV10(root);
        QCOMPARE(root, (QJsonObject{{kVersion, 10}}));
    }

    void testAbsentGroupCreatesNothing()
    {
        QJsonObject root{{kVersion, 9}};
        ConfigMigration::migrateV9ToV10(root);
        QCOMPARE(root, (QJsonObject{{kVersion, 10}}));
    }

    void testAlreadyAtV10IsLeftAlone()
    {
        // The step's own idempotency guard: a root already at v10 is not this
        // step's, even if a later build wrote a key of that name.
        const QJsonObject before{{kVersion, 10}, {kRendering, QJsonObject{{kBackend, QStringLiteral("vulkan")}}}};
        QJsonObject root = before;
        ConfigMigration::migrateV9ToV10(root);
        QCOMPARE(root, before);
    }

    /// A v1 INI that chose OpenGL: migrateV1ToV2 moves the key to
    /// Rendering.Backend, and the chain must end with no backend key.
    void testChainFromV1IniDropsOpenGlChoice()
    {
        IsolatedConfigGuard guard;
        const QString iniPath = ConfigMigration::legacyConfigFilePath();
        QDir().mkpath(QFileInfo(iniPath).absolutePath());
        {
            QFile f(iniPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            QTextStream out(&f);
            out << QStringLiteral("RenderingBackend=opengl\n");
        }

        QVERIFY(ConfigMigration::ensureJsonConfig());

        QFile f(ConfigDefaults::configFilePath());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        QCOMPARE(root.value(kVersion).toInt(), ConfigSchemaVersion);
        QVERIFY2(!root.value(kRendering).toObject().contains(kBackend),
                 "the chain must not leave a rendering backend in config.json");
    }
};

QTEST_MAIN(TestMigrationV9ToV10)
#include "test_migration_v9_to_v10.moc"
