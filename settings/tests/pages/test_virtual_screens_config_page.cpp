// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_virtual_screens_config_page.cpp
 * @brief The Virtual Screens page: a ConfigPage with no settings and the
 *        parts `scope` and `virtualScreens`.
 *
 * VirtualScreenStaging forwards each read and write to the functions that
 * SettingsController gives it. These cases drive it with fakes, and check that
 * the page QML reads its parts and no longer reads settingsController.
 */

#include <QFile>
#include <QHash>
#include <QMetaMethod>
#include <QSignalSpy>
#include <QTest>

#include "pages/virtualscreenstaging.h"

using namespace PlasmaZones;

namespace {

QString readQml()
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/settings/qml/pages/screens/VirtualScreensPage.qml"));
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

QVariantList twoColumns()
{
    return {QVariantMap{{QStringLiteral("x"), 0.0}, {QStringLiteral("width"), 0.5}},
            QVariantMap{{QStringLiteral("x"), 0.5}, {QStringLiteral("width"), 0.5}}};
}

/// A fake of the daemon and the staging service, keyed by physical screen id.
struct FakeStore
{
    QHash<QString, QVariantList> saved;
    QHash<QString, QVariantList> staged;

    VirtualScreenStaging::Access access()
    {
        return {[this](const QString& id) {
                    return saved.value(id);
                },
                [this](const QString& id) {
                    return staged.value(id);
                },
                [this](const QString& id) {
                    return staged.contains(id);
                },
                [this](const QString& id, const QVariantList& screens) {
                    staged.insert(id, screens);
                },
                [this](const QString& id) {
                    staged.insert(id, {});
                }};
    }
};

} // namespace

class TestVirtualScreensConfigPage : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// A read gives the configuration of the screen that it names.
    void reads_forwardPerScreen()
    {
        FakeStore store;
        store.saved.insert(QStringLiteral("DP-1"), twoColumns());
        VirtualScreenStaging part(store.access());

        QCOMPARE(part.savedConfig(QStringLiteral("DP-1")), twoColumns());
        QVERIFY(part.savedConfig(QStringLiteral("HDMI-A-1")).isEmpty());
        QVERIFY(!part.hasStagedConfig(QStringLiteral("DP-1")));
    }

    /// A staged edit and a staged removal reach the staging, for that screen
    /// only.
    void writes_stageForTheScreen()
    {
        FakeStore store;
        VirtualScreenStaging part(store.access());

        part.stage(QStringLiteral("DP-1"), twoColumns());
        QVERIFY(part.hasStagedConfig(QStringLiteral("DP-1")));
        QCOMPARE(part.stagedConfig(QStringLiteral("DP-1")), twoColumns());
        QVERIFY(!part.hasStagedConfig(QStringLiteral("HDMI-A-1")));

        part.stageRemoval(QStringLiteral("HDMI-A-1"));
        QVERIFY(part.hasStagedConfig(QStringLiteral("HDMI-A-1")));
        QVERIFY(part.stagedConfig(QStringLiteral("HDMI-A-1")).isEmpty());
    }

    /// With no functions, the part reads nothing and writes nothing.
    void emptyAccess_isSafe()
    {
        VirtualScreenStaging part({});
        part.stage(QStringLiteral("DP-1"), twoColumns());
        part.stageRemoval(QStringLiteral("DP-1"));
        QVERIFY(part.savedConfig(QStringLiteral("DP-1")).isEmpty());
        QVERIFY(part.stagedConfig(QStringLiteral("DP-1")).isEmpty());
        QVERIFY(!part.hasStagedConfig(QStringLiteral("DP-1")));
    }

    /// The page reads its parts from `controller`, follows stagingChanged,
    /// and no longer reads settingsController.
    void page_readsItsParts()
    {
        const QString text = readQml();
        QVERIFY(!text.isEmpty());
        QVERIFY(text.contains(QStringLiteral("required property QtObject controller")));
        QVERIFY(text.contains(QStringLiteral("required property ApplicationController settingsApp")));
        QVERIFY(text.contains(QStringLiteral("root.controller.parts.scope")));
        QVERIFY(text.contains(QStringLiteral("root.controller.parts.virtualScreens")));
        QVERIFY(text.contains(QStringLiteral("function onStagingChanged()")));
        QVERIFY(!text.contains(QStringLiteral("settingsController")));
        // Each invokable that the page calls on the part exists.
        const QMetaObject& meta = VirtualScreenStaging::staticMetaObject;
        for (const char* name : {"savedConfig", "stagedConfig", "hasStagedConfig", "stage", "stageRemoval"}) {
            QVERIFY2(text.contains(QStringLiteral("root.virtualScreens.") + QLatin1String(name) + QLatin1Char('(')),
                     name);
            bool found = false;
            for (int i = meta.methodOffset(); i < meta.methodCount() && !found; ++i) {
                found = meta.method(i).name() == name;
            }
            QVERIFY2(found, name);
        }
    }
};

QTEST_MAIN(TestVirtualScreensConfigPage)
#include "test_virtual_screens_config_page.moc"
