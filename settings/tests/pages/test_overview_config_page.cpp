// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_overview_config_page.cpp
 * @brief The Overview page (MonitorStatePage): a ConfigPage with no settings
 *        and the parts `scope`, `catalog` and `assignments`.
 *
 * ScreenAssignments forwards each read and write to the functions that
 * SettingsController gives it. These cases drive it with fakes, and check that
 * the page QML reads its parts and no longer reads settingsController.
 */

#include <QFile>
#include <QList>
#include <QMetaMethod>
#include <QTest>

#include "common/engineruntimenamespace.h"
#include "pages/screenassignments.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Settings.h>
#include <PhosphorEngineRuntime/SettingsInterfaces.h>

#include <utility>

using namespace PlasmaZones;

namespace {

QString readSource(const char* relativePath)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/") + QLatin1String(relativePath));
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

bool hasMethod(const QMetaObject& meta, const QByteArray& name)
{
    for (int i = meta.methodOffset(); i < meta.methodCount(); ++i) {
        if (meta.method(i).name() == name) {
            return true;
        }
    }
    return false;
}

/// One staged entry of the fake staging service.
struct Entry
{
    QString screen;
    int desktop = 0;
    QString activity;
    int mode = 0;
    QString snapping;
    QString tiling;
    QString templateId;
};

/// A fake of the daemon and the staging service.
struct FakeStore
{
    bool running = true;
    QVariantList cached;
    QVariantList fresh;
    QList<Entry> staged;

    ScreenAssignments::Access access()
    {
        ScreenAssignments::Access a;
        a.daemonRunning = [this] {
            return running;
        };
        a.screenStates = [this] {
            return cached;
        };
        a.readScreenStates = [this] {
            return fresh;
        };
        a.stripPreview = [](const QString& id) {
            return id == QLatin1String("DP-1") ? QVariantList{QVariantMap{{QStringLiteral("zoneNumber"), 1}}}
                                               : QVariantList();
        };
        a.blueprintProgress = [](const QString& id) {
            return id == QLatin1String("DP-1") ? QVariantMap{{QStringLiteral("total"), 3}, {QStringLiteral("used"), 1}}
                                               : QVariantMap();
        };
        a.stripVertical = [](const QString& name) {
            return name == QLatin1String("HDMI-A-1");
        };
        a.stagedAssignment = [this](const QString& screen, int desktop, const QString& activity) {
            for (const Entry& e : std::as_const(staged)) {
                if (e.screen == screen && e.desktop == desktop && e.activity == activity) {
                    return QVariantMap{{QStringLiteral("mode"), e.mode}};
                }
            }
            return QVariantMap();
        };
        a.stageEntry = [this](const QString& screen, int desktop, const QString& activity, int mode,
                              const QString& snapping, const QString& tiling) {
            staged.append({screen, desktop, activity, mode, snapping, tiling, QString()});
        };
        a.stageTemplate = [this](const QString& screen, int desktop, const QString& activity,
                                 const QString& templateId) {
            staged.append({screen, desktop, activity, 2, QString(), QString(), templateId});
        };
        return a;
    }
};

} // namespace

class TestOverviewConfigPage : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// The strip axis of a screen: its own override, then the override of
    /// its physical screen for a virtual screen, then the global value. A
    /// screen that Qt does not know reads horizontal under Auto.
    void stripVertical_followsTheSettingsLadder()
    {
        Settings settings;
        const int vertical = ConfigDefaults::scrollingStripAxisVertical();
        const int horizontal = ConfigDefaults::scrollingStripAxisHorizontal();
        settings.setScrollingStripAxis(horizontal);
        QVERIFY(!stripVerticalForScreen(settings, QStringLiteral("DP-1")));
        settings.setScrollingStripAxis(vertical);
        QVERIFY(stripVerticalForScreen(settings, QStringLiteral("DP-1")));
        settings.setPerScreenScrollingSetting(QStringLiteral("DP-1"), QLatin1String(PerScreenScrollingKey::StripAxis),
                                              horizontal);
        QVERIFY(!stripVerticalForScreen(settings, QStringLiteral("DP-1")));
        QVERIFY(!stripVerticalForScreen(settings, QStringLiteral("DP-1/vs:0")));
        QVERIFY(stripVerticalForScreen(settings, QStringLiteral("HDMI-A-1")));
        settings.setScrollingStripAxis(ConfigDefaults::scrollingStripAxis());
        QVERIFY(!stripVerticalForScreen(settings, QStringLiteral("HDMI-A-1")));
    }

    /// The reads give what the functions give, for the screen that they name.
    void reads_forward()
    {
        FakeStore store;
        store.cached = {QVariantMap{{QStringLiteral("screenId"), QStringLiteral("DP-1")}}};
        store.fresh = {QVariantMap{{QStringLiteral("screenId"), QStringLiteral("HDMI-A-1")}}};
        ScreenAssignments part(store.access());

        QVERIFY(part.property("daemonRunning").toBool());
        QCOMPARE(part.property("screenStates").toList(), store.cached);
        QCOMPARE(part.readScreenStates(), store.fresh);
        QCOMPARE(part.stripPreview(QStringLiteral("DP-1")).size(), 1);
        QVERIFY(part.stripPreview(QStringLiteral("HDMI-A-1")).isEmpty());
        QCOMPARE(part.blueprintProgress(QStringLiteral("DP-1")).value(QStringLiteral("total")).toInt(), 3);
        QVERIFY(part.stripVertical(QStringLiteral("HDMI-A-1")));
        QVERIFY(!part.stripVertical(QStringLiteral("DP-1")));
    }

    /// A staged entry and a staged template reach the staging with every
    /// argument, and the staged read finds the entry of that context only.
    void writes_stageTheContext()
    {
        FakeStore store;
        ScreenAssignments part(store.access());

        part.stageEntry(QStringLiteral("DP-1"), 2, QStringLiteral("act"), 1, QStringLiteral("{layout}"),
                        QStringLiteral("autotile:bsp"));
        part.stageTemplate(QStringLiteral("HDMI-A-1"), 1, QString(), QStringLiteral("none"));

        QCOMPARE(store.staged.size(), 2);
        const Entry& entry = store.staged.at(0);
        QCOMPARE(entry.screen, QStringLiteral("DP-1"));
        QCOMPARE(entry.desktop, 2);
        QCOMPARE(entry.activity, QStringLiteral("act"));
        QCOMPARE(entry.mode, 1);
        QCOMPARE(entry.snapping, QStringLiteral("{layout}"));
        QCOMPARE(entry.tiling, QStringLiteral("autotile:bsp"));
        QCOMPARE(store.staged.at(1).templateId, QStringLiteral("none"));

        QCOMPARE(part.stagedAssignment(QStringLiteral("DP-1"), 2, QStringLiteral("act"))
                     .value(QStringLiteral("mode"))
                     .toInt(),
                 1);
        QVERIFY(part.stagedAssignment(QStringLiteral("DP-1"), 1, QStringLiteral("act")).isEmpty());
    }

    /// With no functions, the part reads nothing and writes nothing.
    void emptyAccess_isSafe()
    {
        ScreenAssignments part({});
        part.stageEntry(QStringLiteral("DP-1"), 1, QString(), 0, QString(), QString());
        part.stageTemplate(QStringLiteral("DP-1"), 1, QString(), QString());
        QVERIFY(!part.daemonRunning());
        QVERIFY(part.screenStates().isEmpty());
        QVERIFY(part.readScreenStates().isEmpty());
        QVERIFY(part.stripPreview(QStringLiteral("DP-1")).isEmpty());
        QVERIFY(part.blueprintProgress(QStringLiteral("DP-1")).isEmpty());
        QVERIFY(!part.stripVertical(QStringLiteral("DP-1")));
        QVERIFY(part.stagedAssignment(QStringLiteral("DP-1"), 1, QString()).isEmpty());
    }

    /// The page reads its parts from `controller`, follows the signals of
    /// each part, and no longer reads settingsController. Each invokable and
    /// signal that it uses exists on the part.
    void page_readsItsParts()
    {
        const QString text = readSource("settings/qml/pages/screens/MonitorStatePage.qml");
        QVERIFY(!text.isEmpty());
        QVERIFY(text.contains(QStringLiteral("required property QtObject controller")));
        QVERIFY(text.contains(QStringLiteral("required property ApplicationController settingsApp")));
        for (const char* part : {"scope", "catalog", "assignments"}) {
            QVERIFY2(text.contains(QStringLiteral("root.controller.parts.") + QLatin1String(part)), part);
            QVERIFY2(text.contains(QStringLiteral("target: root.") + QLatin1String(part)), part);
        }
        QVERIFY(text.contains(QStringLiteral("appSettings: root.scope")));
        QVERIFY(!text.contains(QStringLiteral("settingsController")));

        const QMetaObject& meta = ScreenAssignments::staticMetaObject;
        for (const char* name : {"readScreenStates", "stripPreview", "blueprintProgress", "stripVertical",
                                 "stagedAssignment", "stageEntry", "stageTemplate"}) {
            QVERIFY2(text.contains(QStringLiteral("root.assignments.") + QLatin1String(name) + QLatin1Char('(')), name);
            QVERIFY2(hasMethod(meta, name), name);
        }
        const QList<std::pair<const char*, const char*>> signalHandlers{
            {"screenLayoutChanged", "function onScreenLayoutChanged()"},
            {"screenStatesChanged", "function onScreenStatesChanged()"},
            {"stagingChanged", "function onStagingChanged()"},
            {"stripAxisChanged", "function onStripAxisChanged()"},
            {"daemonRunningChanged", "function onDaemonRunningChanged()"},
            {"scrollingStripChanged", "function onScrollingStripChanged(screenId)"},
        };
        for (const auto& [name, handler] : signalHandlers) {
            QVERIFY2(text.contains(QLatin1String(handler)), handler);
            QVERIFY2(hasMethod(meta, name), name);
        }
    }

    /// SettingsController builds the page with its three parts and registers
    /// it with passesContext.
    void controller_buildsAndRegistersThePage()
    {
        const QString ctor = readSource("settings/src/controller/settingscontroller.cpp");
        QVERIFY(ctor.contains(QStringLiteral("new ConfigPage(QStringLiteral(\"overview\")")));
        for (const char* part : {"scope", "catalog", "assignments"}) {
            QVERIFY2(
                ctor.contains(QStringLiteral("{QStringLiteral(\"") + QLatin1String(part) + QStringLiteral("\"), ")),
                part);
        }
        const QString reg = readSource("settings/src/controller/settingscontroller_pageregistration.cpp");
        QVERIFY(reg.contains(QStringLiteral("regPage(m_overviewPage, QString()")));
        QVERIFY(!reg.contains(QStringLiteral("regVirtual(QStringLiteral(\"overview\")")));
    }
};

QTEST_MAIN(TestOverviewConfigPage)
#include "test_overview_config_page.moc"
