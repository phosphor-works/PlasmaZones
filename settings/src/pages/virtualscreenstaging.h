// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

#include <functional>

namespace PlasmaZones {

/// The virtual screens of each physical monitor, for the Virtual Screens
/// page: the configuration that the daemon has, and the edit that is staged
/// until Apply. It is the `virtualScreens` part of the page.
///
/// It takes its reads and writes as functions, so it does not depend on
/// SettingsController and a test can give fakes.
class VirtualScreenStaging : public QObject
{
    Q_OBJECT

public:
    struct Access
    {
        /// The configuration of the daemon for a physical screen id.
        std::function<QVariantList(const QString&)> saved;
        /// The staged configuration for a physical screen id.
        std::function<QVariantList(const QString&)> staged;
        /// True when an edit or a removal is staged for a physical screen id.
        std::function<bool(const QString&)> hasStaged;
        /// Stages a configuration for a physical screen id.
        std::function<void(const QString&, const QVariantList&)> stage;
        /// Stages the removal of the virtual screens of a physical screen id.
        std::function<void(const QString&)> stageRemoval;
    };

    explicit VirtualScreenStaging(Access access, QObject* parent = nullptr);

    /// The configuration of the daemon for @p physicalScreenId.
    Q_INVOKABLE QVariantList savedConfig(const QString& physicalScreenId) const;
    /// The staged configuration for @p physicalScreenId.
    Q_INVOKABLE QVariantList stagedConfig(const QString& physicalScreenId) const;
    /// True when an edit or a removal is staged for @p physicalScreenId.
    Q_INVOKABLE bool hasStagedConfig(const QString& physicalScreenId) const;
    /// Stages @p screens for @p physicalScreenId until Apply.
    Q_INVOKABLE void stage(const QString& physicalScreenId, const QVariantList& screens);
    /// Stages the removal of the virtual screens of @p physicalScreenId.
    Q_INVOKABLE void stageRemoval(const QString& physicalScreenId);

Q_SIGNALS:
    /// The staged state can have changed: an edit, an Apply, a Discard or a
    /// Reset. The page reads its configuration again.
    void stagingChanged();

private:
    Access m_access;
};

} // namespace PlasmaZones
