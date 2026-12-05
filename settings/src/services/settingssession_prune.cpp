// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// The pruning of the disabled desktops and activities after the daemon
// reports a change. The prune edits settings, so it stays with the session.
//
// The desktops and the activities are SettingsCatalog's, the running windows
// are RunningWindows', the screen states, the strip preview and the staged
// assignments are ScreenAssignments', and the quick layout slots are read and
// staged by the QuickLayoutSlots parts (pages/). Config export and import is
// SettingsTransfer (appstate/), and the layouts and the KZones import are
// LayoutStore (services/). The staged orders are the PlacementOrder parts.
// The per-screen overrides are the PerScreenOverrides parts.

#include "settingssession.h"
#include "common/engineruntimenamespace.h"

#include "controller/settingscontroller_pagekeys.h"

#include <PhosphorEngineRuntime/SettingsInterfaces.h>
#include "pages/namedworkspaces.h"
#include "pages/settingscatalog.h"
#include "services/externaleditscope.h"
#include "services/pageregistry.h"
#include <PhosphorZones/AssignmentEntry.h>

#include <QSet>

namespace PlasmaZones {

// ═══════════════════════════════════════════════════════════════════════════════
// Pruning the disabled desktops and activities after a daemon change
// ═══════════════════════════════════════════════════════════════════════════════

void SettingsSession::pruneDisabledDesktops(bool desktopsRefreshed)
{
    // Prune both per-mode disabled-desktop lists. This is driven by a
    // KDE virtual-desktop count change (external system event), not by
    // the user clicking on the active page — target the "overview" page
    // (where MonitorStatePage.qml owns the per-mode disabled lists) so
    // dirty state attaches to the right tab regardless of where the user
    // is currently looking. Pattern mirrors the dirty attribution of
    // the rules page.
    //
    // Wrap the SETTER calls (not just the trailing setNeedsSave) so the
    // synchronous NOTIFY emit from setDisabledDesktops() — which routes
    // through onSettingsPropertyChanged → setNeedsSave — finds the
    // external-edit target set to "overview" instead of whatever leaf
    // the user is currently viewing. Without this wrap, the dirty bit
    // attaches to the active page and the explicit setNeedsSave below
    // becomes a no-op for the intended target.
    bool prunedAny = false;
    {
        ExternalEditScope scope(*m_s.pages, QStringLiteral("overview"));
        // Only prune against a count that actually came from the daemon. A
        // failed read leaves the member at its display fallback of 1, and
        // pruning against that deletes every disabled-desktop entry for desktop
        // 2 and up, persisted on the next Save.
        //
        // Iterate every mode the (Mode, Family) table knows about so a
        // future mode (e.g. Scrolling) is automatically pruned when the
        // user removes a virtual desktop it referenced. The hand-maintained
        // {Snapping, Autotile} list here used to silently skip Scrolling.
        //
        // Skipped while dynamic workspaces are enabled (in a build that
        // carries them; elsewhere the flag does nothing). The daemon then
        // creates and removes desktops on its own as windows come and go, so
        // the count dips below a disabled desktop's number in passing, and a
        // prune would drop the user's entry (and badge the Overview page with
        // an edit nobody made) on every such dip.
        const int desktopCount = m_s.catalog->virtualDesktopCount();
        if (desktopsRefreshed && desktopCount >= 1
            && !(m_s.workspaces->available() && m_s.settings->workspacesEnabled())) {
            for (const auto mode : PhosphorZones::allModes()) {
                QStringList disabled = m_s.settings->disabledDesktops(mode);
                if (pruneDisabledDesktopEntries(disabled, desktopCount)) {
                    m_s.settings->setDisabledDesktops(mode, disabled);
                    prunedAny = true;
                }
            }
        }
        if (prunedAny) {
            setNeedsSave(true);
        }
    }
    // The catalog emits virtualDesktopsChanged after this returns.
}

void SettingsSession::pruneDisabledActivities()
{
    // Prune disabled-activity entries that reference removed activities.
    // External event (KDE activity change) — see pruneDisabledDesktops
    // above for the same wrap-the-setters rationale (the synchronous
    // NOTIFY emit re-routes dirty bookkeeping through the meta-object
    // loop, which needs the external-edit stack already top-of-stack set to
    // "overview").
    bool prunedAny = false;
    {
        ExternalEditScope scope(*m_s.pages, QStringLiteral("overview"));
        QSet<QString> validIds;
        const QVariantList activities = m_s.catalog->activities();
        for (const QVariant& v : activities) {
            const QVariantMap map = v.toMap();
            const QString id = map.value(QStringLiteral("id")).toString();
            if (!id.isEmpty()) {
                validIds.insert(id);
            }
        }
        // A payload with no usable id leaves validIds empty, and the prune
        // removes nothing then (F423).
        //
        // Iterate every mode the (Mode, Family) table knows about so a
        // future mode (e.g. Scrolling) is automatically pruned when the
        // user removes a KDE activity it referenced. Symmetric with the
        // desktop-prune loop in pruneDisabledDesktops above.
        for (const auto mode : PhosphorZones::allModes()) {
            QStringList disabledActs = m_s.settings->disabledActivities(mode);
            if (pruneDisabledActivityEntries(disabledActs, validIds)) {
                m_s.settings->setDisabledActivities(mode, disabledActs);
                prunedAny = true;
            }
        }
        if (prunedAny) {
            setNeedsSave(true);
        }
    }
    // The catalog emits activitiesChanged after this returns.
}

} // namespace PlasmaZones
