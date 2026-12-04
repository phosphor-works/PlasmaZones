// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

#include "common/engineruntimenamespace.h"

namespace PhosphorEngineRuntime {
class Settings;
}

namespace PlasmaZones {

/// Whether the scrolling strip of @p screenName runs vertically, from the
/// settings: the per-screen override, then the global value, then the Auto
/// rule, which compares the sides of the screen. A virtual screen with no
/// override of its own takes the override of its physical screen. The axis
/// rule of a window rule is not read, so a rule that flips the axis shows the
/// answer of the settings.
bool stripVerticalForScreen(const Settings& settings, const QString& screenName);

/// The state and the staged assignment of each monitor, for the Overview
/// page: what the daemon runs on each screen (mode, layout, the live
/// scrolling strip) and the mode and layout edits that are staged until
/// Apply. It is the `assignments` part of the page.
///
/// It takes its reads and writes as functions, so it does not depend on
/// SettingsController and a test can give fakes. The owner emits the change
/// signals.
class ScreenAssignments : public QObject
{
    Q_OBJECT

    /// True while the daemon runs.
    Q_PROPERTY(bool daemonRunning READ daemonRunning NOTIFY daemonRunningChanged)
    /// The last screen states that the daemon sent, without a blocking call.
    Q_PROPERTY(QVariantList screenStates READ screenStates NOTIFY screenStatesChanged)

public:
    struct Access
    {
        std::function<bool()> daemonRunning;
        /// The cached screen states.
        std::function<QVariantList()> screenStates;
        /// Asks the daemon for the screen states (a blocking call).
        std::function<QVariantList()> readScreenStates;
        std::function<QVariantList(const QString&)> stripPreview;
        std::function<QVariantMap(const QString&)> blueprintProgress;
        std::function<bool(const QString&)> stripVertical;
        std::function<QVariantMap(const QString&, int, const QString&)> stagedAssignment;
        std::function<void(const QString&, int, const QString&, int, const QString&, const QString&)> stageEntry;
        std::function<void(const QString&, int, const QString&, const QString&)> stageTemplate;
        /// Asks the daemon for the screen states soon, without blocking.
        /// screenStatesChanged() follows when they change.
        std::function<void()> scheduleRefresh;
    };

    explicit ScreenAssignments(Access access, QObject* parent = nullptr);

    bool daemonRunning() const;
    QVariantList screenStates() const;

    /// Asks the daemon for the state of each screen. A blocking call.
    Q_INVOKABLE QVariantList readScreenStates() const;
    /// Asks the daemon for the screen states soon, without blocking. A burst
    /// of calls makes one request.
    Q_INVOKABLE void scheduleRefresh();
    /// The live scrolling strip of @p screenId, as zone maps. Empty when the
    /// screen has no strip or the daemon does not run.
    Q_INVOKABLE QVariantList stripPreview(const QString& screenId) const;
    /// How far @p screenId is through the seed blueprint of its scrolling
    /// template, as {"total", "used"}. Empty when there is nothing to show.
    Q_INVOKABLE QVariantMap blueprintProgress(const QString& screenId) const;
    /// True when the scrolling strip of @p screenName runs vertically.
    Q_INVOKABLE bool stripVertical(const QString& screenName) const;
    /// The staged assignment of a context, with only the staged fields. See
    /// SettingsController::getStagedAssignment for what an absent key means.
    Q_INVOKABLE QVariantMap stagedAssignment(const QString& screenName, int virtualDesktop,
                                             const QString& activityId) const;
    /// Stages the mode and the layout slots of a context until Apply.
    Q_INVOKABLE void stageEntry(const QString& screenName, int virtualDesktop, const QString& activityId, int mode,
                                const QString& snappingLayoutId, const QString& tilingAlgorithmId);
    /// Stages the scrolling template slot of a context until Apply.
    Q_INVOKABLE void stageTemplate(const QString& screenName, int virtualDesktop, const QString& activityId,
                                   const QString& templateId);

Q_SIGNALS:
    void daemonRunningChanged();
    void screenStatesChanged();
    /// The daemon changed the layout of a screen.
    void screenLayoutChanged();
    /// The live strip of @p screenId moved.
    void scrollingStripChanged(const QString& screenId);
    /// A per-monitor override changed, which can change the strip axis.
    void stripAxisChanged();
    /// The staged state can have changed: an edit, an Apply, a Discard or a
    /// Reset. The page reads its state again.
    void stagingChanged();

private:
    Access m_access;
};

} // namespace PlasmaZones
