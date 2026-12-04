// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

#include <functional>

namespace PlasmaZones {

/// What a chord recorder (ShortcutCaptureField) needs: the canonical
/// spelling of a chord, the conflict check against the other global
/// PlasmaZones shortcuts, and the session-wide block of global shortcuts
/// while it records. It is the `shortcuts` part of each page that records a
/// chord.
///
/// It takes its reads and actions as functions, so it does not depend on
/// SettingsController and a test can give fakes.
class ShortcutRecorder : public QObject
{
    Q_OBJECT

public:
    struct Access
    {
        std::function<QString(const QString&)> canonical;
        std::function<QVariantMap(const QString&, const QString&)> conflict;
        std::function<bool()> canBlock;
        std::function<bool(bool)> setBlocked;
    };

    explicit ShortcutRecorder(Access access, QObject* parent = nullptr);

    /// @p chord in the canonical PortableText spelling. Empty for an empty or
    /// unparseable chord.
    Q_INVOKABLE QString canonical(const QString& chord) const;
    /// `{conflict: false}`, or `{conflict: true, owner, label}` when another
    /// global shortcut than @p selfKey already has @p chord.
    Q_INVOKABLE QVariantMap conflict(const QString& chord, const QString& selfKey) const;
    /// Whether this session can suspend the global shortcuts.
    Q_INVOKABLE bool canBlock() const;
    /// Takes (@p blocked true) or gives back (false) one hold of the block.
    /// Returns whether the call took effect.
    Q_INVOKABLE bool setBlocked(bool blocked);

private:
    Access m_access;
};

} // namespace PlasmaZones
