// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// D-Bus subscription wiring for SettingsController.
//
// The daemon-broadcast subscriptions that SettingsController itself handles.
// The services and parts that own data subscribe to their own signals
// (LayoutStore, SettingsCatalog, RunningWindows, ScreenAssignments):
//   * Settings reload and the Editor.*-only reload (Settings interface)
//   * Quick-slot updates (LayoutRegistry interface).
//   * Window-rules `rulesChanged` broadcast — reloads the settings-side
//     mirror store (`m_localRuleStore`) so the in-process LayoutRegistry's
//     assignment cascade sees daemon-driven rule edits without a process
//     restart.
//
// The D-Bus wire-up is a natural seam away from `settingscontroller.cpp`. The
// helper lambda and subscriptions are cohesive, only call into D-Bus
// session-bus APIs and the controller's own slot table, and don't touch the
// page-controller construction graph. Same class, separate translation unit,
// no API change.

#include "settingscontroller.h"
#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/Logging.h>
#include "utils/dbusutils.h"

#include <PhosphorProtocol/ClientHelpers.h>
#include <PhosphorRules/RuleStore.h>

#include <QDBusConnection>
#include <QString>
#include <QStringList>

namespace PlasmaZones {

void SettingsController::wireDaemonSubscriptions(QStringList& failedSubscriptions)
{
    // Failed subscriptions are accumulated in @p failedSubscriptions so the
    // constructor can surface ALL missing routes in one post-loop warning
    // line rather than scattering per-call warnings across the boot log.
    // Helps diagnose the "daemon not up yet at construct time" case where
    // many signals miss together.
    const auto subscribeDaemonSignal = [this, &failedSubscriptions](const QString& interfaceName,
                                                                    const QString& signalName, const char* slot) {
        DaemonDBus::subscribe(interfaceName, signalName, this, slot, failedSubscriptions);
    };

    // Listen for external settings changes from the daemon.
    const QString settingsIface = QString(PhosphorProtocol::Service::Interface::Settings);
    subscribeDaemonSignal(settingsIface, QStringLiteral("settingsChanged"), SLOT(onExternalSettingsChanged()));
    // A reload that moved only Editor.* settings (typically the layout
    // editor's own write) is announced on its own signal, so the daemon's
    // other settingsChanged subscribers are spared it.
    subscribeDaemonSignal(settingsIface, QStringLiteral("editorSettingsChanged"),
                          SLOT(onExternalEditorSettingsChanged()));
    // Not runningChanged: the daemon takes its bus name before its config
    // migration runs, so a look at config.json then can still find the file
    // the migration is about to move aside. daemonReady comes after.
    subscribeDaemonSignal(QString(PhosphorProtocol::Service::Interface::LayoutRegistry), QStringLiteral("daemonReady"),
                          SLOT(onDaemonReady()));

    // The layout list's own signals (layout and template CRUD, screen
    // geometry) are LayoutStore's: see LayoutStore::subscribeToDaemon.
    const QString layoutIface = QString(PhosphorProtocol::Service::Interface::LayoutRegistry);
    // The screen state, screen layout and strip signals are
    // ScreenAssignments': see ScreenAssignments::subscribeToDaemon.
    // quickLayoutSlotsChanged fires when quick layout slots are modified externally
    subscribeDaemonSignal(layoutIface, QStringLiteral("quickLayoutSlotsChanged"), SIGNAL(quickLayoutSlotsChanged()));

    // Window-rules → settings-side mirror store. The daemon owns
    // rules.json; when it persists a change via setAllRules() the
    // adaptor emits `rulesChanged(persisted)`. Without this hook the
    // settings-app's `m_localRuleStore` (which backs the in-process
    // LayoutRegistry's assignment cascade) keeps serving the snapshot
    // it scanned at process start, so daemon-driven rule edits don't
    // affect the settings-side layout preview computation until the
    // next launch. RuleStore::load() is idempotent — a no-change
    // reload doesn't re-emit rulesChanged (per its documented contract).
    //
    // The RuleController also subscribes to this same broadcast
    // on its own connection to drive its model reload; the two
    // subscriptions are independent and the daemon delivers each
    // sessionBus().connect target separately.
    const QString rulesIface = QString(PhosphorProtocol::Service::Interface::Rules);
    const bool rulesOk = QDBusConnection::sessionBus().connect(
        QString(PhosphorProtocol::Service::Name), QString(PhosphorProtocol::Service::ObjectPath), rulesIface,
        QStringLiteral("rulesChanged"), this, SLOT(reloadLocalRuleStore(bool)));
    if (!rulesOk) {
        qCWarning(PlasmaZones::lcCore) << "SettingsController: failed to connect D-Bus signal rulesChanged on"
                                       << rulesIface;
        failedSubscriptions.append(rulesIface + QStringLiteral(".rulesChanged"));
    }
}

void SettingsController::reloadLocalRuleStore(bool persisted)
{
    Q_UNUSED(persisted)
    // Reload the on-disk rules.json mirror. Idempotent — the store's
    // load() compares hashes and only emits rulesChanged when the file
    // content actually differs from the in-memory set, so a same-process
    // round-trip (the unlikely case of our own apply triggering this) is
    // free of feedback amplification.
    if (m_localRuleStore) {
        m_localRuleStore->load();
    }
}

} // namespace PlasmaZones
