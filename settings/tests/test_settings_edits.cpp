// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_settings_edits.cpp
 * @brief connectSettingsEdits(): every edit of a setting reaches the dirty
 *        tracking of SettingsSession, a HostSettings key included.
 */

#include "common/engineruntimenamespace.h"

#include <QSignalSpy>
#include <QTest>

#include <PhosphorEngineRuntime/Settings.h>
#include "common/hostsettings.h"
#include "services/settingsedits.h"
#include "helpers/IsolatedConfigGuard.h"

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

/// Stands in for SettingsSession: its edited() signal is the sink.
class EditSink : public QObject
{
    Q_OBJECT

Q_SIGNALS:
    void edited();
};

class TestSettingsEdits : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// A write of a Settings Q_PROPERTY reaches the sink.
    void propertyEdit_reachesTheSink()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        EditSink sink;
        connectSettingsEdits(settings, &sink, QMetaMethod::fromSignal(&EditSink::edited));
        QSignalSpy spy(&sink, &EditSink::edited);

        settings.setWorkspacesMaximizedOwnWorkspace(!settings.workspacesMaximizedOwnWorkspace());

        QVERIFY(spy.count() >= 1);
    }

    /// A write of a HostSettings key reaches the sink. These keys have no
    /// Q_PROPERTY on Settings: before the fix, a change of the GPU, the
    /// rendering backend or a Workspaces host switch marked no page dirty.
    void hostEdit_reachesTheSink_data()
    {
        QTest::addColumn<QString>("which");
        QTest::newRow("rebind KWin shortcuts") << QStringLiteral("rebind");
        QTest::newRow("KWin consent") << QStringLiteral("consent");
        QTest::newRow("rendering backend") << QStringLiteral("backend");
        QTest::newRow("Focused animation mode") << QStringLiteral("focused");
    }
    void hostEdit_reachesTheSink()
    {
        QFETCH(QString, which);
        IsolatedConfigGuard guard;
        Settings settings;
        HostSettings host(&settings);
        EditSink sink;
        connectSettingsEdits(settings, &sink, QMetaMethod::fromSignal(&EditSink::edited));
        QSignalSpy spy(&sink, &EditSink::edited);

        if (which == QLatin1String("rebind")) {
            host.setWorkspacesRebindKWinShortcuts(!host.workspacesRebindKWinShortcuts());
        } else if (which == QLatin1String("consent")) {
            host.setWorkspacesManageKWinPerOutput(!host.workspacesManageKWinPerOutput());
        } else if (which == QLatin1String("focused")) {
            host.setAnimationFocusedMode(host.animationFocusedMode() == QLatin1String("always")
                                             ? QStringLiteral("revealed")
                                             : QStringLiteral("always"));
        } else {
            host.setRenderingBackend(host.renderingBackend() == QLatin1String("opengl") ? QStringLiteral("vulkan")
                                                                                        : QStringLiteral("opengl"));
        }

        QCOMPARE(spy.count(), 1);
    }

    /// A write that does not move the value reaches no sink.
    void hostNoOp_reachesNoSink()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        HostSettings host(&settings);
        EditSink sink;
        connectSettingsEdits(settings, &sink, QMetaMethod::fromSignal(&EditSink::edited));
        QSignalSpy spy(&sink, &EditSink::edited);

        host.setWorkspacesRebindKWinShortcuts(host.workspacesRebindKWinShortcuts());

        QCOMPARE(spy.count(), 0);
    }
};

QTEST_MAIN(TestSettingsEdits)
#include "test_settings_edits.moc"
