// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_host_rendering.cpp
 * @brief The Rendering section of the General page: the GPU picker rows and
 *        the startup snapshots that keep the "restart required" message up.
 *
 * The section is the `plasmazones` part of the General page: it reads
 * HostSettings, which choose the GPU plasmazonesd renders on. The cases pin
 * the rows of the GPU picker, the row of a stored device that is not present,
 * and when the startup snapshot moves.
 */

#include "common/engineruntimenamespace.h"

#include <QSignalSpy>
#include <QTest>

#include <PhosphorEngineRuntime/Settings.h>

#include "common/hostsettings.h"
#include "helpers/IsolatedConfigGuard.h"
#include "pages/hostrendering.h"

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

namespace {

/// A PCI id in the stored form that no machine has.
const QString kAbsentDevice = QStringLiteral("dead:beef");

QString rowValue(const QVariant& row)
{
    return row.toMap().value(QStringLiteral("value")).toString();
}

QString rowText(const QVariant& row)
{
    return row.toMap().value(QStringLiteral("text")).toString();
}

} // namespace

class TestHostRendering : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// The first row is Automatic. A stored device that is present, or
    /// Automatic itself, adds no row of its own.
    void rows_startWithAutomatic()
    {
        IsolatedConfigGuard guard;
        Settings settings(nullptr, nullptr);
        HostSettings host(&settings);
        HostRendering rendering(host);
        const QVariantList rows = rendering.availableGpus();
        QVERIFY(!rows.isEmpty());
        QCOMPARE(rowValue(rows.first()), HostSettings::defaultGpuDevice());
        QCOMPARE(rowText(rows.first()), QStringLiteral("Automatic"));
        for (const QVariant& row : rows) {
            QVERIFY(!rowText(row).startsWith(QStringLiteral("Unavailable device")));
        }
    }

    /// A stored device that is not present gets a row of its own at the end,
    /// so the picker can still show it. The row goes when the stored value
    /// is Automatic again. Each change of the rows is announced once.
    void absentDevice_getsARowUntilItIsReplaced()
    {
        IsolatedConfigGuard guard;
        Settings settings(nullptr, nullptr);
        HostSettings host(&settings);
        HostRendering rendering(host);
        const int presentRows = rendering.availableGpus().size();
        QSignalSpy changed(&rendering, &HostRendering::availableGpusChanged);

        host.setGpuDevice(kAbsentDevice);
        QCOMPARE(host.gpuDevice(), kAbsentDevice);
        QCOMPARE(changed.count(), 1);
        const QVariantList rows = rendering.availableGpus();
        QCOMPARE(rows.size(), presentRows + 1);
        QCOMPARE(rowValue(rows.last()), kAbsentDevice);
        QCOMPARE(rowText(rows.last()), QStringLiteral("Unavailable device (dead:beef)"));

        host.setGpuDevice(HostSettings::defaultGpuDevice());
        QCOMPARE(changed.count(), 2);
        QCOMPARE(rendering.availableGpus().size(), presentRows);
    }

    /// The snapshot is the value at construction. An edit does not move it.
    /// A rebaseline takes the current value and announces it once, and a
    /// rebaseline with nothing changed announces nothing.
    void snapshots_moveOnlyOnARebaseline()
    {
        IsolatedConfigGuard guard;
        Settings settings(nullptr, nullptr);
        HostSettings host(&settings);
        const QString startGpu = host.gpuDevice();
        HostRendering rendering(host);
        QCOMPARE(rendering.startupGpuDevice(), startGpu);
        QSignalSpy rebased(&rendering, &HostRendering::startupSnapshotsChanged);

        host.setGpuDevice(kAbsentDevice);
        QCOMPARE(rendering.startupGpuDevice(), startGpu);
        QCOMPARE(rebased.count(), 0);

        rendering.rebaselineStartupSnapshots();
        QCOMPARE(rebased.count(), 1);
        QCOMPARE(rendering.startupGpuDevice(), kAbsentDevice);

        rendering.rebaselineStartupSnapshots();
        QCOMPARE(rebased.count(), 1);
    }
};

QTEST_MAIN(TestHostRendering)
#include "test_host_rendering.moc"
