// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

namespace PlasmaZones {

class HostSettings;

/// The Rendering section of the General page, the `rendering` part. It is a
/// `plasmazones` extension (workspace#58 step 1): its two keys are
/// HostSettings and choose how plasmazonesd renders, and the compositor
/// renders in its own process.
///
/// It owns the startup snapshots of the rendering backend and the GPU
/// device, which keep the "restart required" message visible across page
/// navigation, and the rows of the GPU picker. The backend picker's options
/// come from the page data and the schema, through ConfigPage::options.
class HostRendering : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString startupRenderingBackend READ startupRenderingBackend NOTIFY startupSnapshotsChanged)
    Q_PROPERTY(QString startupGpuDevice READ startupGpuDevice NOTIFY startupSnapshotsChanged)
    // {text, value} rows for the GPU picker: "auto" first, then the
    // machine's GPUs from DRM render-node enumeration (GpuDeviceList,
    // enumerated once per process: a GPU hot-plugged mid-session appears
    // after the settings app restarts). A stored value that no longer
    // matches any present GPU (card removed, config copied from another
    // machine) is appended as a synthetic "Unavailable device" row so the
    // combo can still display the persisted selection. The rows are rebuilt
    // on every gpuDeviceChanged, so external writes stay displayable and the
    // synthetic row disappears once a present device is selected.
    Q_PROPERTY(QVariantList availableGpus READ availableGpus NOTIFY availableGpusChanged)

public:
    /// @p settings must outlive this object. The snapshots are taken here.
    explicit HostRendering(HostSettings& settings, QObject* parent = nullptr);

    /// Re-snapshot the startup backend and GPU values from the live
    /// settings. The composition root calls this on the daemon's running
    /// rising edge: a freshly started daemon has just read the current
    /// config, so the "restart required" message must stop comparing against
    /// the values the settings app started with.
    void rebaselineStartupSnapshots();

    QString startupRenderingBackend() const
    {
        return m_startupRenderingBackend;
    }
    QString startupGpuDevice() const
    {
        return m_startupGpuDevice;
    }
    QVariantList availableGpus() const
    {
        return m_availableGpus;
    }

Q_SIGNALS:
    /// Both startup snapshots were re-baselined (daemon restart observed).
    void startupSnapshotsChanged();
    /// The GPU picker rows changed (an external gpuDevice write added or
    /// removed the synthetic "Unavailable device" row).
    void availableGpusChanged();

private Q_SLOTS:
    /// Rebuild the picker rows from the cached enumeration and the current
    /// stored value. Connected to HostSettings::gpuDeviceChanged.
    void rebuildAvailableGpus();

private:
    HostSettings& m_settings;
    /// Backend and GPU values at construction (re-baselined on daemon
    /// restart). They survive page recreation so the "restart required"
    /// message stays visible after navigating away and back.
    QString m_startupRenderingBackend;
    QString m_startupGpuDevice;
    /// Raw GpuDeviceList::enumerate() result, cached once per process.
    QVariantList m_enumeratedGpus;
    QVariantList m_availableGpus;
};

} // namespace PlasmaZones
