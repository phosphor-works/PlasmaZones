// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>

#include "common/engineruntimenamespace.h"

namespace PhosphorEngineRuntime {
class Settings;
}

namespace PlasmaZones {

/// Export and import of all settings to and from a file: the `transfer`
/// slice of AppState.
///
/// Export writes the in-memory store to the file, so it carries what the
/// user sees without a Save. Import replaces config.json (and, for an old
/// file, rules.json) after the schema and rule-store checks, keeps this
/// machine's own machine-scoped keys, tells the daemon to reload, and emits
/// imported() so that the session adopts the imported state.
class SettingsTransfer : public QObject
{
    Q_OBJECT

public:
    explicit SettingsTransfer(Settings& settings, QObject* parent = nullptr);

    /// Writes all settings to @p filePath. False and failed() when it cannot.
    Q_INVOKABLE bool exportAll(const QString& filePath);
    /// Reads all settings from @p filePath. False and failed() when it cannot,
    /// or when the daemon did not reload the imported files.
    Q_INVOKABLE bool importAll(const QString& filePath);

Q_SIGNALS:
    /// The export or import gave up, or landed only in part. @p reason is
    /// the message for the user.
    void failed(const QString& reason);
    /// The imported files are on disk. Emitted before importAll() returns,
    /// also when the daemon did not reload them.
    void imported();

private:
    Settings& m_settings;
};

} // namespace PlasmaZones
