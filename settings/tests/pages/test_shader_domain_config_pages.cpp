// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_shader_domain_config_pages.cpp
 * @brief The pages of the shader domains: Overlays > Layouts and the Sets
 *        and Shaders pages of the Animations, Decorations and Overlays
 *        libraries.
 *
 * Each of these pages is a ConfigPage that gets its domain controller, its
 * set store or the overlay presets as a part. These cases pin that Overlays >
 * Layouts owns the same key as before it became data, and that each page
 * QML reads its parts from `controller` and no longer from
 * settingsController. SettingsController keeps the dirty mark, Reset and
 * Discard of these pages (ConfigPage::isDirty is always false).
 */

#include "common/engineruntimenamespace.h"

#include <QFile>
#include <QSet>
#include <QTest>

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include "pages/pagedata.h"

using namespace PlasmaZones;

namespace {

QString readQml(const QString& path)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/settings/qml/") + path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

} // namespace

class TestShaderDomainConfigPages : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// Overlays > Layouts owns the shader tree of the overlay and nothing
    /// else, as its hand-written manifest did, and no row shows the key.
    void assignments_ownTheShaderTree()
    {
        const QList<PhosphorControl::ConfigEntry>& entries = overlaysAssignmentsPageEntries();
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().group, ConfigDefaults::overlaysGroup());
        QCOMPARE(entries.first().key, ConfigDefaults::overlayShaderTreeKey());
        QVERIFY(entries.first().section.isEmpty());
    }

    /// Each page QML takes its ConfigPage as `controller` and reads the
    /// part that SettingsController gives it, with no settingsController.
    void pages_readTheirParts_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<QString>("read");
        QTest::newRow("animations-motionsets")
            << QStringLiteral("pages/shaders/ShaderSetsPage.qml") << QStringLiteral("controller.parts.sets");
        QTest::newRow("animations-shaders") << QStringLiteral("pages/animations/AnimationsShadersPage.qml")
                                            << QStringLiteral("controller.parts.shaders");
        QTest::newRow("decorations-shaders") << QStringLiteral("pages/decoration/DecorationShadersPage.qml")
                                             << QStringLiteral("controller.parts.shaders");
        QTest::newRow("overlays-sets") << QStringLiteral("pages/overlays/OverlaySetsPage.qml")
                                       << QStringLiteral("controller.parts.overlays");
        QTest::newRow("overlays-assignments") << QStringLiteral("pages/overlays/OverlaysAssignmentsPage.qml")
                                              << QStringLiteral("controller.parts.overlays");
        QTest::newRow("overlays-assignments card") << QStringLiteral("pages/overlays/OverlayShaderAssignmentCard.qml")
                                                   << QStringLiteral("controller.parts.presets");
    }
    void pages_readTheirParts()
    {
        QFETCH(QString, path);
        QFETCH(QString, read);
        const QString text = readQml(path);
        QVERIFY2(!text.isEmpty(), qPrintable(path));
        QVERIFY2(text.contains(read), qPrintable(path));
        // A Sets page declares `controller` in ShaderSetsPage, its root type.
        const QString declaring = text.contains(QStringLiteral("ShaderSetsPage {"))
            ? readQml(QStringLiteral("pages/shaders/ShaderSetsPage.qml"))
            : text;
        QVERIFY2(declaring.contains(QStringLiteral("required property QtObject controller")), qPrintable(path));
        QVERIFY2(!text.contains(QStringLiteral("settingsController.overlaysPage"))
                     && !text.contains(QStringLiteral("settingsController.animationsPage"))
                     && !text.contains(QStringLiteral("settingsController.decorationPage"))
                     && !text.contains(QStringLiteral("settingsController.overlayPresets")),
                 qPrintable(path));
    }

    /// The three Sets pages are ShaderSetsPage, which reads the set store
    /// from the `sets` part, so they no longer bind a bridge of their own.
    void setsPages_bindNoBridge()
    {
        for (const QString& path : {QStringLiteral("pages/overlays/OverlaySetsPage.qml"),
                                    QStringLiteral("pages/decoration/DecorationSetsPage.qml"),
                                    QStringLiteral("pages/animations/AnimationsMotionSetsPage.qml")}) {
            const QString text = readQml(path);
            QVERIFY2(text.contains(QStringLiteral("ShaderSetsPage {")), qPrintable(path));
            QVERIFY2(!text.contains(QStringLiteral("bridge:")), qPrintable(path));
        }
    }
};

QTEST_MAIN(TestShaderDomainConfigPages)
#include "test_shader_domain_config_pages.moc"
