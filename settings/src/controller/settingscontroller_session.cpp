// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// Session-state methods for SettingsController:
//   * Stage-assignment setters, plus the screen-state / staged-assignment
//     queries the assignments page reads back.
//   * The pruning of disabled desktops and activities after the daemon
//     reports a change, and the daemon's screen-layout broadcast.
//   * The live scrolling-strip preview the Monitors page renders as a
//     layout thumbnail.
//
// The desktops and the activities are SettingsCatalog's, the running windows
// are RunningWindows', and the quick layout slots are read and staged by the
// QuickLayoutSlots parts (pages/). Config export and import is
// SettingsTransfer (appstate/), and the layouts and the KZones import are
// LayoutStore (services/). The staged orders
// are the PlacementOrder parts (pages/placementorder.cpp). The per-screen
// overrides are the PerScreenOverrides parts, and the strip axis of a screen
// is stripVerticalForScreen() in pages/screenassignments.cpp.
//
// All methods here are members of PlasmaZones::SettingsController and use its
// private state. Same class as settingscontroller.cpp, separate translation
// unit, no API change.

#include "settingscontroller.h"
#include "common/engineruntimenamespace.h"

#include "settingscontroller_pagekeys.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Logging.h>
#include <PhosphorEngineRuntime/SettingsInterfaces.h>
#include "pages/namedworkspaces.h"
#include "utils/dbusutils.h"
#include <PhosphorLayoutApi/LayoutId.h>
#include <PhosphorProtocol/ClientHelpers.h>
#include <PhosphorProtocol/ServiceConstants.h>
#include <PhosphorZones/AssignmentEntry.h>
#include <PhosphorZones/ZoneJsonKeys.h>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QJsonArray>
#include <QJsonObject>

namespace PlasmaZones {

// ═══════════════════════════════════════════════════════════════════════════════
// Assignment staging — the QML-callable atomic mode+layout staging entry point
// forwards to StagingService and flips the dirty flag; all state + flush logic
// lives in the service.
// ═══════════════════════════════════════════════════════════════════════════════

void SettingsController::stageAssignmentEntry(const QString& screenName, int virtualDesktop, const QString& activityId,
                                              int mode, const QString& snappingLayoutId,
                                              const QString& tilingAlgorithmId)
{
    // QML hands both of these across as bare ints and they reach the wire
    // unchanged, so validate here. A malformed mode is REFUSED, never clamped.
    if (mode < static_cast<int>(PhosphorZones::AssignmentEntry::Snapping)
        || mode > static_cast<int>(PhosphorZones::AssignmentEntry::Scrolling)) {
        qCWarning(lcCore) << "stageAssignmentEntry: refusing unknown mode" << mode << "for screen" << screenName;
        return;
    }
    // A negative desktop is malformed on any reading, so it is refused
    // unconditionally.
    if (virtualDesktop < 0) {
        qCWarning(lcCore) << "stageAssignmentEntry: refusing negative virtual desktop" << virtualDesktop << "for screen"
                          << screenName;
        return;
    }
    // The UPPER bound is only enforced against a count the daemon actually
    // answered with. The catalog's count falls back to 1 when the read fails,
    // and that fallback is a DISPLAY value — the same contract the
    // disabled-desktop pruner honours by gating on SettingsCatalog::refreshDesktops()'s
    // return. Enforcing the bound against it would refuse every legitimate
    // stage onto desktop 2 and up for as long as the daemon was unreachable,
    // and the refusal is silent (void, no QML feedback), so the user would see
    // their pick simply not take.
    if (m_catalog->virtualDesktopCountFromDaemon() && virtualDesktop > m_catalog->virtualDesktopCount()) {
        qCWarning(lcCore) << "stageAssignmentEntry: refusing virtual desktop" << virtualDesktop << "outside 0.."
                          << m_catalog->virtualDesktopCount() << "for screen" << screenName;
        return;
    }
    m_staging.stageAssignmentEntry(screenName, virtualDesktop, activityId, mode, snappingLayoutId, tilingAlgorithmId);
    setNeedsSave(true);
}

void SettingsController::stageScrollingTemplate(const QString& screenName, int virtualDesktop,
                                                const QString& activityId, const QString& templateId)
{
    // Same desktop validation as stageAssignmentEntry, for the same reason:
    // QML hands the number across as a bare int and it reaches the wire
    // unchanged. There is no mode argument to validate here — the flush
    // decides whether to issue this slot's call from the STAGED mode, so a
    // template staged against a context that ends up non-scrolling is simply
    // never written.
    if (virtualDesktop < 0) {
        qCWarning(lcCore) << "stageScrollingTemplate: refusing negative virtual desktop" << virtualDesktop
                          << "for screen" << screenName;
        return;
    }
    if (m_catalog->virtualDesktopCountFromDaemon() && virtualDesktop > m_catalog->virtualDesktopCount()) {
        qCWarning(lcCore) << "stageScrollingTemplate: refusing virtual desktop" << virtualDesktop << "outside 0.."
                          << m_catalog->virtualDesktopCount() << "for screen" << screenName;
        return;
    }
    m_staging.stageScrollingTemplate(screenName, virtualDesktop, activityId, templateId);
    setNeedsSave(true);
}

// ═══════════════════════════════════════════════════════════════════════════════
// Pruning the disabled desktops and activities after a daemon change
// ═══════════════════════════════════════════════════════════════════════════════

void SettingsController::pruneDisabledDesktops(bool desktopsRefreshed)
{
    // Prune both per-mode disabled-desktop lists. This is driven by a
    // KDE virtual-desktop count change (external system event), not by
    // the user clicking on the active page — target the "overview" page
    // (where MonitorStatePage.qml owns the per-mode disabled lists) so
    // dirty state attaches to the right tab regardless of where the user
    // is currently looking. Pattern mirrors the rules handler in
    // settingscontroller.cpp.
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
        ExternalEditScope scope(*this, QStringLiteral("overview"));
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
        const int desktopCount = m_catalog->virtualDesktopCount();
        if (desktopsRefreshed && desktopCount >= 1 && !(m_workspaces->available() && m_settings.workspacesEnabled())) {
            for (const auto mode : PhosphorZones::allModes()) {
                QStringList disabled = m_settings.disabledDesktops(mode);
                if (pruneDisabledDesktopEntries(disabled, desktopCount)) {
                    m_settings.setDisabledDesktops(mode, disabled);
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

void SettingsController::pruneDisabledActivities()
{
    // Prune disabled-activity entries that reference removed activities.
    // External event (KDE activity change) — see pruneDisabledDesktops
    // above for the same wrap-the-setters rationale (the synchronous
    // NOTIFY emit re-routes dirty bookkeeping through the meta-object
    // loop, which needs m_externalEditStack already top-of-stack set to
    // "overview").
    bool prunedAny = false;
    {
        ExternalEditScope scope(*this, QStringLiteral("overview"));
        QSet<QString> validIds;
        const QVariantList activities = m_catalog->activities();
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
            QStringList disabledActs = m_settings.disabledActivities(mode);
            if (pruneDisabledActivityEntries(disabledActs, validIds)) {
                m_settings.setDisabledActivities(mode, disabledActs);
                prunedAny = true;
            }
        }
        if (prunedAny) {
            setNeedsSave(true);
        }
    }
    // The catalog emits activitiesChanged after this returns.
}

void SettingsController::onScreenLayoutChanged(const QString& screenId, const QString& layoutId, int virtualDesktop)
{
    Q_UNUSED(screenId)
    Q_UNUSED(layoutId)
    Q_UNUSED(virtualDesktop)
    // External assignment change (hotkey, script, toggle) — refresh overview.
    // The daemon-side broadcast carries (screenId, layoutId, virtualDesktop)
    // but every current QML consumer reacts by re-querying full state, so
    // the no-arg signal is sufficient and keeps the public Q_SIGNAL surface
    // small. If a future consumer needs per-screen targeting, widen the
    // signal in lockstep with the QML side (single-signal source of truth).
    Q_EMIT screenLayoutChanged();
    scheduleScreenStatesRefresh();
}

namespace {

// The most tabs a strip preview will draw pills for. The daemon is a
// same-user peer rather than a hostile one, so this is version-skew and
// daemon-bug insurance, not a security boundary — but it is the only bound on
// the path: the count is forwarded into a Repeater `model`, so it is a live
// QQuickItem instantiation count on the GUI thread, once per tile, on every
// strip read. A column holding more windows than this is already past the
// point where individual pills are distinguishable in a thumbnail.
//
// Only this producer caps. The daemon's in-process twin (stripzones.h) takes
// the same field straight off the engine's own value type rather than off a
// wire it has to distrust, so there is nothing there for a cap to defend
// against. The two therefore disagree above this count by design.
constexpr int MaxPreviewTabs = 64;

} // namespace

// ═══════════════════════════════════════════════════════════════════════════════
// Screen state query
// ═══════════════════════════════════════════════════════════════════════════════

namespace {

/// The getScreenStates reply as one map per screen. Shared by the blocking
/// query and the cached asynchronous one so both read the reply the same way.
QVariantList screenStatesFromReply(const QDBusMessage& reply)
{
    const QJsonArray arr = DaemonDBus::replyJsonArray(reply, QLatin1String("getScreenStates"));
    QVariantList result;
    result.reserve(arr.size());
    for (const QJsonValue& value : arr) {
        if (value.isObject())
            result.append(value.toObject().toVariantMap());
    }
    return result;
}

} // namespace

QVariantList SettingsController::getScreenStates() const
{
    return screenStatesFromReply(DaemonDBus::callDaemon(QString(PhosphorProtocol::Service::Interface::LayoutRegistry),
                                                        QStringLiteral("getScreenStates")));
}

void SettingsController::scheduleScreenStatesRefresh()
{
    m_screenStatesCache.schedule();
}

void SettingsController::refreshScreenStates()
{
    // A focus change or the Rules page coming into view is no reason to
    // start a stopped daemon, so the call is not made while it is down. The
    // runningChanged handler schedules a re-read once the daemon is up.
    // Checked here rather than per trigger so a burst folded by the cache
    // costs one check. No unit test drives this gate because constructing
    // a SettingsController needs a session bus.
    if (!m_daemonController.isRunning()) {
        return;
    }
    // The daemon can still leave the bus between that check and delivery, so
    // the message itself also refuses to start it. ClientHelpers::asyncCall
    // leaves D-Bus's auto-start flag set, hence the message is built here.
    QDBusMessage message = QDBusMessage::createMethodCall(
        QString(PhosphorProtocol::Service::Name), QString(PhosphorProtocol::Service::ObjectPath),
        QString(PhosphorProtocol::Service::Interface::LayoutRegistry), QStringLiteral("getScreenStates"));
    message.setAutoStartService(false);
    // Numbered before the call so a reply to an older request, still in
    // flight, is dropped rather than overwriting a newer answer.
    const quint64 request = m_screenStatesCache.beginRequest();
    auto* watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, request](QDBusPendingCallWatcher* w) {
        w->deleteLater();
        const QDBusMessage reply = w->reply();
        const bool ok = reply.type() == QDBusMessage::ReplyMessage;
        m_screenStatesCache.finishRequest(request, ok, ok ? screenStatesFromReply(reply) : QVariantList());
    });
}

QVariantMap SettingsController::getScrollingBlueprintProgress(const QString& screenId) const
{
    if (screenId.isEmpty()) {
        return {};
    }
    QDBusMessage reply = DaemonDBus::callDaemon(QString(PhosphorProtocol::Service::Interface::Scrolling),
                                                QStringLiteral("blueprintProgressJson"), {screenId});
    const QJsonObject obj = DaemonDBus::replyJsonObject(reply, QLatin1String("getScrollingBlueprintProgress"));
    // A screen the daemon gated out answers "{}", which parses to an empty
    // object and reaches QML as an empty map. Passed through as-is rather
    // than defaulted to zeroes: the caller distinguishes "no blueprint to
    // describe" from "a blueprint with nothing spent", and zeroes would
    // collapse the two.
    if (obj.isEmpty()) {
        return {};
    }
    return obj.toVariantMap();
}

QVariantList SettingsController::getScrollingStripPreview(const QString& screenId) const
{
    if (screenId.isEmpty()) {
        return {};
    }
    QDBusMessage reply = DaemonDBus::callDaemon(QString(PhosphorProtocol::Service::Interface::Scrolling),
                                                QStringLiteral("visibleStripJson"), {screenId});
    const QJsonArray arr = DaemonDBus::replyJsonArray(reply, QLatin1String("getScrollingStripPreview"));
    // Shape the rects into the zone maps LayoutThumbnail/LayoutCard render,
    // mirroring the daemon's OSD strip preview (numbers ascending in strip
    // order; no custom colors).
    QVariantList zones;
    zones.reserve(arr.size());
    // Counts the tiles actually EMITTED, which is what the fallback numbering
    // and the synthetic ids below are keyed on. The raw array index leaves a
    // hole wherever an element is skipped: a four-element payload whose second
    // element is malformed numbered its three tiles 1, 3, 4, so the thumbnail
    // labelled slots the Snap-to-Zone digits do not address.
    int emitted = 0;
    for (int i = 0; i < arr.size(); ++i) {
        if (!arr.at(i).isObject()) {
            // A non-object element reads back as an all-default rect and renders
            // as a zero-size zone at the origin. Skip the phantom tile.
            continue;
        }
        ++emitted;
        const QJsonObject rect = arr.at(i).toObject();
        QVariantMap relGeo;
        relGeo[PhosphorZones::ZoneJsonKeys::X] = rect.value(PhosphorZones::ZoneJsonKeys::X).toDouble();
        relGeo[PhosphorZones::ZoneJsonKeys::Y] = rect.value(PhosphorZones::ZoneJsonKeys::Y).toDouble();
        relGeo[PhosphorZones::ZoneJsonKeys::Width] = rect.value(PhosphorZones::ZoneJsonKeys::Width).toDouble();
        relGeo[PhosphorZones::ZoneJsonKeys::Height] = rect.value(PhosphorZones::ZoneJsonKeys::Height).toDouble();
        QVariantMap zone;
        // The wire's zoneNumber is the tile's 1-based visible slot in strip
        // order — the same sequential space the Snap-to-Zone digits target,
        // so the thumbnail labels exactly what the digits do. The fallback is
        // for a payload from an older daemon that carries no zoneNumber, and it
        // counts EMITTED tiles so a skipped malformed element does not leave a
        // hole in the numbering.
        const int zoneNumber = rect.value(PhosphorZones::ZoneJsonKeys::ZoneNumber).toInt(emitted);
        zone[PhosphorZones::ZoneJsonKeys::ZoneNumber] = zoneNumber;
        zone[PhosphorZones::ZoneJsonKeys::RelativeGeometry] = relGeo;
        // Namespaced, never a bare index. These are render-only synthetic
        // zones with no persisted identity, and nothing on THIS side resolves
        // them (ZonePreview does match ids against highlightedZoneIds, which
        // the daemon's OSD populates) — but a bare "0"/"1"/"2" is
        // indistinguishable from a real zone id, and any consumer that starts
        // keying on zone.id (a delegate reuse key, selection state) would
        // collide across screens. CLAUDE.md: zone IDs everywhere, never
        // indices.
        //
        // Keyed on the SAME number the zone carries, not on the emit counter:
        // the daemon's in-process twin (StripZones::zoneMapsForTiles) builds
        // its ids from the tile's zoneNumber, and the two id spaces only match
        // entry-for-entry while both read the same field. The trade is that
        // uniqueness now depends on the walk numbering densely rather than on
        // a local counter that could not repeat; the engine stamps it densely
        // over one walk, and matching the twin is what the ids are for.
        zone[PhosphorZones::ZoneJsonKeys::Id] = QStringLiteral("strip:%1:%2").arg(screenId).arg(zoneNumber);
        // Nothing reads these two. They keep a synthetic strip zone the same
        // shape as a real one, so the thumbnail delegate takes one path.
        zone[PhosphorZones::ZoneJsonKeys::Name] = QString();
        zone[PhosphorZones::ZoneJsonKeys::UseCustomColors] = false;
        // The tab indicator the tile's column draws, carried through to the
        // thumbnail so a tabbed column reads as tabbed rather than as a plain
        // window. Copied only when the daemon sent a count: an absent key and
        // a zero both mean "this column draws no indicator" (a daemon from
        // before this payload sends neither), and forwarding the absence keeps
        // the renderer's one gate rather than inventing a zeroed triple here.
        const int rawTabCount = rect.value(PhosphorProtocol::Service::StripPreviewKey::TabCount).toInt();
        // Capped, and loudly. Every other boundary read in this file refuses a
        // value it does not believe and says so; this one is the same wire and
        // deserves the same treatment, because the count is the one field the
        // renderer cannot bound for itself.
        const int tabCount = qMin(rawTabCount, MaxPreviewTabs);
        if (rawTabCount > MaxPreviewTabs) {
            qCWarning(lcCore) << "getScrollingStripPreview: capping tab count" << rawTabCount << "at" << MaxPreviewTabs
                              << "for screen" << screenId;
        }
        if (tabCount > 0) {
            zone[PhosphorProtocol::Service::StripPreviewKey::TabCount] = tabCount;
            // Clamped into the pill row rather than merely defaulted: the count
            // says an indicator is drawn, so some tab of it is this tile's, and
            // an index outside the row would leave the band with nothing lit —
            // which reads as "no tab is current" on a column that always has
            // one. toInt's default only catches an absent or non-numeric value.
            const int rawActiveTab = rect.value(PhosphorProtocol::Service::StripPreviewKey::ActiveTab).toInt(0);
            const int activeTab = qBound(0, rawActiveTab, tabCount - 1);
            if (rawActiveTab != activeTab) {
                qCWarning(lcCore) << "getScrollingStripPreview: active tab" << rawActiveTab << "outside 0.."
                                  << (tabCount - 1) << "for screen" << screenId;
            }
            zone[PhosphorProtocol::Service::StripPreviewKey::ActiveTab] = activeTab;
            // Clamped to the four TabIndicatorPosition values. An unknown one
            // would fall through the renderer's edge test and draw on the
            // bottom edge, which is a wrong answer that looks like a right one.
            const int rawTabPosition = rect.value(PhosphorProtocol::Service::StripPreviewKey::TabPosition).toInt(0);
            const int tabPosition = qBound(0, rawTabPosition, 3);
            if (rawTabPosition != tabPosition) {
                qCWarning(lcCore) << "getScrollingStripPreview: tab position" << rawTabPosition
                                  << "outside 0..3 for screen" << screenId;
            }
            zone[PhosphorProtocol::Service::StripPreviewKey::TabPosition] = tabPosition;
            // Full length is the safe read for a missing or malformed value:
            // the renderer clamps it into 0..1, and an indicator drawn too
            // long still says "this column is tabbed", where a zero would
            // silently drop it for a column that draws one.
            zone[PhosphorProtocol::Service::StripPreviewKey::TabLength] =
                rect.value(PhosphorProtocol::Service::StripPreviewKey::TabLength).toDouble(1.0);
        }
        zones.append(zone);
    }
    return zones;
}

QVariantMap SettingsController::getStagedAssignment(const QString& screenName, int virtualDesktop,
                                                    const QString& activityId) const
{
    auto* s = m_staging.stagedAssignmentFor(screenName, virtualDesktop, activityId);
    if (!s)
        return {};
    QVariantMap map;
    if (s->snappingLayoutId.has_value())
        map[QStringLiteral("layoutId")] = *s->snappingLayoutId;
    if (s->tilingAlgorithmId.has_value()) {
        const QString& val = *s->tilingAlgorithmId;
        map[QStringLiteral("algorithmId")] =
            PhosphorLayout::LayoutId::isAutotile(val) ? PhosphorLayout::LayoutId::extractAlgorithmId(val) : val;
    }
    // Key PRESENCE is the staged/not-staged answer here, as it is for the two
    // slots above: the staged value is legitimately an empty string when the
    // user picked "inherit the default", so a value test would read that back
    // as untouched and the dropdown would snap away from the user's pick on
    // the next page visit.
    if (s->scrollingTemplateId.has_value())
        map[QStringLiteral("scrollingTemplateId")] = *s->scrollingTemplateId;
    // Only two writers reach the staging map and they decide this between
    // them: stageAssignmentEntry always sets the mode, and stageScrollingTemplate
    // touches nothing but the template slot. So an entry with no staged mode
    // is a template-only stage, and the map it produces deliberately carries
    // no "mode" key — there is nothing to report, and inventing one would
    // claim an engine switch the user never made.
    //
    // A mode-inference fallback used to stand here for the per-field stagers
    // (stageSnapping / stageTiling / stageTilingClear). Those were retired
    // with the per-family assignment pages, which left the branch unreachable:
    // with no staged mode, both the snapping and tiling slots are necessarily
    // unset, so every arm of the inference tested false anyway.
    if (s->stagedMode.has_value()) {
        map[QStringLiteral("mode")] = *s->stagedMode;
    }
    return map;
}

} // namespace PlasmaZones
