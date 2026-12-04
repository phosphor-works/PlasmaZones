// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QVariantList>

#include <functional>

namespace PlasmaZones {

/// The windows that run now, for the window picker of the rule editor. The
/// daemon answers a request with a signal, so the picker never blocks. It is
/// the `runningWindows` part of the Rules page.
///
/// It takes its reads and its action as functions, so it does not depend on
/// SettingsController and a test can give fakes. The owner emits the signals.
class RunningWindows : public QObject
{
    Q_OBJECT

public:
    struct Access
    {
        /// The last list that the daemon sent.
        std::function<QVariantList()> cached;
        /// Asks the daemon for the list. It answers with available() or, after
        /// a timeout, timedOut().
        std::function<void()> request;
    };

    explicit RunningWindows(Access access, QObject* parent = nullptr);

    Q_INVOKABLE QVariantList cached() const;
    Q_INVOKABLE void request();

Q_SIGNALS:
    /// The daemon sent @p windows, maps of the window class, title and
    /// desktop file.
    void available(const QVariantList& windows);
    /// No answer came in time.
    void timedOut();

private:
    Access m_access;
};

} // namespace PlasmaZones
