// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// The SettingsController constructor and destructor — one long, ordered
// wiring/teardown pair whose declaration-order and disconnect-before-reset
// contracts reference each other in sequence (see the in-body banners).
// Everything separable has already moved to the settingscontroller_*.cpp
// siblings, the rule-label resolvers included (settingscontroller_rulelookups.cpp).

#include "settingscontroller.h"
#include "settingsedits.h"
#include <PhosphorEngineRuntime/ConfigLogging.h>
#include "common/engineruntimenamespace.h"

#include "stores/shaderpresetbridge.h"

#include <PhosphorShaders/ShaderPresetStore.h>

#include "pages/choiceoptions.h"
#include "pages/namedworkspaces.h"
#include "pages/pagedata.h"
#include "settingscontroller_pagekeys.h"
#include "pages/scrollingconstants.h"
#include "pages/animationconstants.h"
#include "pages/generalpagecontroller.h"
#include "utils/registryshaderpreviewbackend.h"
#include "shaderpreview/shaderpreviewcontroller.h"
#include "pages/snappingtriggers.h"
#include "pages/scrollingtriggers.h"
#include "pages/tilingtriggers.h"
#include "utils/virtualscreenutils.h"
#include <PhosphorEngineRuntime/ConfigBackends.h>
#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/SettingsSchema.h>
#include "config/settingsvaluelabels.h"
#include <PhosphorEngineRuntime/ConfigMigration.h>
#include <PhosphorEngineRuntime/LayoutPreviewSerialize.h>
#include <PhosphorEngineRuntime/ScreenIdResolver.h>
#include <PhosphorEngineRuntime/LayoutBundleBuilder.h>
#include <PhosphorEngineRuntime/Constants.h>
#include <PhosphorEngineRuntime/GeometryUtils.h>
#include <PhosphorZones/LayoutComputeService.h>
#include <PhosphorZones/ScrollingTemplate.h>
#include <PhosphorZones/ScrollingTemplateStore.h>
#include <PhosphorEngineRuntime/Logging.h>
#include <PhosphorEngineRuntime/Utils.h>
#include "phosphor_i18n.h"
#include "utils/dbusutils.h"
#include "pageadapter.h"
#include "services/settingsstagingdomain.h"
#include "version.h"

#include <PhosphorIdentity/VirtualScreenId.h>
#include <PhosphorProtocol/ClientHelpers.h>
// std::make_unique<RuleStore> in the ctor needs the complete
// type. The header forward-declares it to avoid pulling the
// dependency graph into every consumer of SettingsController.
#include <PhosphorRules/RuleStore.h>
#include <PhosphorRules/RuleStoreWatcher.h>

#include <PhosphorEngineRuntime/ShaderRegistry.h>
#include "pages/overlayspagecontroller.h"

#include <PhosphorAnimation/AnimationShaderRegistry.h>
#include <PhosphorFsLoader/SchemaValidator.h>
#include <PhosphorPointer/PointerShaderRegistry.h>
#include <PhosphorSurface/SurfaceShaderRegistry.h>
#include <PhosphorLayoutApi/LayoutId.h>
#include <PhosphorLayoutApi/LayoutPreview.h>
#include <PhosphorScreens/ScreenIdentity.h>
#include <PhosphorScreens/VirtualScreen.h>
#include <PhosphorTiles/AlgorithmRegistry.h>
#include <PhosphorTiles/ITileAlgorithmRegistry.h>
#include <PhosphorTiles/ScriptedAlgorithmLoader.h>
#include <PhosphorTiles/TilingAlgorithm.h>
#include <PhosphorTiles/TilingState.h>
#include <PhosphorZones/IZoneLayoutRegistry.h>
#include <PhosphorZones/Layout.h>
#include <PhosphorZones/ZonesLayoutSource.h>

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDate>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVersionNumber>
#include <QWindow>

#include <algorithm>
#include <memory>

namespace PlasmaZones {

QVariantMap SettingsController::scrollingConstants() const
{
    return PlasmaZones::scrollingConstants();
}

QVariantList SettingsController::valueOptions(const QString& group, const QString& key) const
{
    return choiceOptions(group, key, cachedSettingsSchema().choicesFor(group, key));
}

namespace {

// Materialise + register the XDG search dirs for a settings-side shader-pack
// registry (animation / surface): system dirs reversed to lowest-priority-first
// (the loaders reverse-iterate this list and take the first hit, so the LAST
// dir registered wins, yielding user > sys-high > ... > sys-low once the user
// dir is appended last), user dir created up-front so the watcher attaches a
// direct watch instead of a parent-watch proxy.
// @p subdir is the ConfigDefaults::user*Subdir() constant (leading '/'):
// stripped for locateAll's relative-path arg, kept for the writable-base join.
template<typename Registry>
void registerXdgPackDirs(Registry* registry, const QString& subdir)
{
    QStringList dirs =
        QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, subdir.mid(1), QStandardPaths::LocateDirectory);
    std::reverse(dirs.begin(), dirs.end());
    const QString userDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + subdir;
    if (!dirs.contains(userDir))
        dirs.append(userDir);
    QDir().mkpath(userDir);
    registry->setUserPath(userDir);
    registry->addSearchPaths(dirs);
}

} // namespace

// Member-function definition for the static sort helper declared in the
// header. Both settingscontroller.cpp and settingscontroller_layouts.cpp
// call it via the qualified `SettingsController::sortMergedLayoutList(...)`
// name, so the build is unity-batch-independent.
void SettingsController::sortMergedLayoutList(QVariantList& list)
{
    std::sort(list.begin(), list.end(), [](const QVariant& a, const QVariant& b) {
        const QVariantMap mapA = a.toMap();
        const QVariantMap mapB = b.toMap();
        const bool aIsAutotile = mapA.value(QStringLiteral("isAutotile")).toBool();
        const bool bIsAutotile = mapB.value(QStringLiteral("isAutotile")).toBool();
        if (aIsAutotile != bIsAutotile)
            return !aIsAutotile;
        return mapA.value(QStringLiteral("displayName")).toString().toLower()
            < mapB.value(QStringLiteral("displayName")).toString().toLower();
    });
}

SettingsController::~SettingsController()
{
    // m_profilesPage is a unique_ptr member for the ordering it needs (see its
    // declaration): its ProfileStore borrows m_rulesPage, and member resets run
    // before ~QObject reaches the raw children, so it is gone while the
    // RuleController it borrows is still alive.

    // Tear down the RuleController's label lookups while the state they
    // read (m_layouts, m_activities, m_screenHelper and the rest) is still
    // alive. Members destruct in reverse declaration order BEFORE ~QObject
    // tears down child QObjects — so by the time ~RuleController runs as
    // part of the QObject teardown, that state is already gone. Any
    // model-signal slot that reaches a lookup during teardown would deref
    // destroyed state. The label helpers (leafLabel in
    // rulemodel_matchlabels.cpp, actionLabel in rulemodel_labels.cpp) treat
    // empty lookups as identity, so clearing here is the safe contract.
    if (m_rulesPage) {
        m_rulesPage->setScreenLookup({});
        m_rulesPage->setActivityLookup({});
        m_rulesPage->setZoneLookup({});
        // The zone-name and zone-option providers capture `this` and walk
        // m_localLayoutManager; clear them for the same reason (the
        // controller keeps their last lists).
        m_rulesPage->setZoneNamesProvider({});
        m_rulesPage->setZoneMatchOptionsProvider({});
        m_rulesPage->setVirtualDesktopLookup({});
        m_rulesPage->setWorkspaceLookup({});
        m_rulesPage->setSnappingLayoutLookup({});
        m_rulesPage->setTilingAlgorithmLookup({});
        // The shader resolver captures `this` and reaches m_animationShaderRegistry;
        // clear it too so the cleared set covers every lookup THIS controller
        // installs (the curve resolver is QML-installed and captures only
        // RuleController-owned state, so it is deliberately left alone).
        m_rulesPage->setShaderEffectLookup({});
        // The event resolver reaches m_animationsPage (a QObject child); clear
        // it for the same reason.
        m_rulesPage->setAnimationEventLookup({});
        // The overlay-shader resolver reaches m_overlayShaderRegistry — clear it
        // too for the same symmetry.
        m_rulesPage->setOverlayShaderLookup({});
        // The decoration-pack resolver captures `this` and dereferences
        // m_surfaceShaderRegistry (a QObject child of this, destroyed during
        // ~QObject teardown); clear it too so a deferred dataChanged during
        // teardown can't run the lookup against the dangling registry.
        m_rulesPage->setDecorationPackLookup({});
        // The default-assignment provider reads m_settings and
        // m_localLayoutManager. The colour-scheme one captures nothing, and
        // is cleared too so the overview's inputs go together.
        m_rulesPage->setDefaultAssignmentProvider({});
        m_rulesPage->setColorSchemeProvider({});
        // Re-emit the label roles once against the now-empty (identity)
        // lookups, so anything that paints during teardown reads raw ids
        // consistently rather than a mix of resolved and raw labels.
        if (m_rulesPage->model())
            m_rulesPage->model()->refreshLabels();
    }

    // Drop the preset bridges, then the store. This is what makes the
    // `if (m_presetStore)` guard on the four seeding lambdas a real guard: they
    // are connected with `this` as context, so Qt severs them in ~QObject, which
    // runs AFTER these unique_ptr members are destroyed — without this the guard
    // could only ever have read an already-destroyed pointer, which is the
    // failure it was written to prevent. Bridges first, because each BORROWS the
    // store by reference (the same reason they are declared after it).
    m_animationPresets.reset();
    m_surfacePresets.reset();
    m_pointerPresets.reset();
    m_overlayPresets.reset();
    m_presetStore.reset();

    // Drop the registry's borrow of the template store, the same posture the
    // lookups above take: the injection is a raw pointer with no owner-side
    // notification, so anything reaching the registry during the remainder of
    // teardown must find it unwired rather than pointing at a store that is
    // about to go. The declaration order in the header already outlives the
    // registry; this makes the contract explicit at the one injection site.
    if (m_localLayoutManager)
        m_localLayoutManager->setScrollingTemplateStore(nullptr);
}

SettingsController::SettingsController(QObject* parent)
    : QObject(parent)
    // m_localRuleStore is constructed first (declared before m_settings) so the
    // single shared store exists before m_settings borrows it. Parent stays
    // null on m_settings — it is a value member, not a QObject child of `this`.
    , m_localRuleStore(std::make_unique<PhosphorRules::RuleStore>(ConfigDefaults::rulesFilePath()))
    , m_localRuleStoreWatcher(std::make_unique<PhosphorRules::RuleStoreWatcher>(*m_localRuleStore))
    // Comma-expression: install the library-level screen-id resolver, then store
    // `true`. Runs BEFORE m_settings (next) whose constructor load()s and
    // migrates per-screen override keys via idForName — so the very first load
    // canonicalises connector names to EDID instead of silently no-op'ing.
    // First call initialises the static; later constructions reuse it.
    , m_screenIdResolverReady((ensureScreenIdResolver(), true))
    , m_settings(m_localRuleStore.get(), nullptr)
    , m_hostSettings(&m_settings)
    , m_screenHelper(&m_settings, this)
    , m_localAlgorithmRegistry(std::make_unique<PhosphorTiles::AlgorithmRegistry>(nullptr))
    , m_localLayoutManager(
          std::make_unique<PhosphorZones::LayoutRegistry>(m_localRuleStore.get(), ConfigDefaults::layoutsSubdir()))
{
    // Settings loaded config.json in its constructor. Note the quarantine
    // copies now, before anything slower runs: a daemon starting alongside
    // could move the file aside in between, and its copy must not count as
    // one that was already there.
    m_configUnreadable = m_settings.configUnreadable();
    if (m_configUnreadable) {
        m_quarantineCopiesWhenUnreadable = quarantineCopyStamps(m_settings.configFilePath());
    }
    // The screen-id resolver is installed in the member-init list (see
    // m_screenIdResolverReady) so it is ready before m_settings load()s. It
    // lives in libs/plasmazones-core/src/common/screenidresolver.{h,cpp} so daemon/editor/settings
    // share one install-once helper.

    // Auto-discovery pattern: every linked provider library has
    // already registered a builder via static-init. The settings app just
    // publishes the registries it owns via the shared helper
    // (buildStandardLayoutSourceBundle) so the context-wiring is the
    // same across daemon/editor/settings. Adding a new engine library
    // doesn't require editing this file unless the engine demands a
    // service the settings app doesn't already publish.
    m_localTemplateStore =
        std::make_unique<PhosphorZones::ScrollingTemplateStore>(ConfigDefaults::scrollingTemplatesSubdir());
    m_localTemplateStore->loadTemplates();
    buildStandardLayoutSourceBundle(m_localSources, m_localLayoutManager.get(), m_localAlgorithmRegistry.get(),
                                    m_localTemplateStore.get());
    m_localLayoutManager->setScrollingTemplateStore(m_localTemplateStore.get());

    // Begin watching rules.json for external writes. Complements the
    // daemon's rulesChanged D-Bus signal (reloadLocalRuleStore) so the
    // in-process LayoutRegistry's assignment cascade stays fresh even with no
    // daemon running; the store's idempotent load() makes the overlap a no-op.
    m_localRuleStoreWatcher->start();

    // Wire the layoutsChanged handler BEFORE the initial loadLayouts() so the
    // load below is routed through it. ZonesLayoutSource self-wires to the
    // registry's unified ILayoutSourceRegistry::contentsChanged; future reads
    // through the local source reflect current geometry once recalcLocalLayouts
    // has run. On every registry reload, refresh m_layouts from the local
    // composite (manual + autotile) so QML rebinds even if the daemon isn't
    // broadcasting D-Bus signals (or is down). The
    // async refresh through scheduleLayoutLoad() / loadLayoutsAsync() also
    // fires from daemon-side D-Bus signals and replaces m_layouts with the
    // D-Bus-enriched view when the daemon is up — these two paths converge
    // at m_layouts.
    connect(m_localLayoutManager.get(), &PhosphorZones::LayoutRegistry::layoutsChanged, this, [this]() {
        recalcLocalLayouts();
        // The SnapToZone picker's zone-name list and the Zone condition's
        // zone options come from the registry's Zone objects, not from the
        // LayoutPreview projection below (which carries geometry and numbers
        // only), so a rename that changes no preview still has to reach them.
        // Refresh BEFORE the withhold / equality gates below: both key off the
        // preview list, and the controller compares each list itself so this
        // is a no-op emit-wise when nothing changed.
        if (m_rulesPage) {
            m_rulesPage->refreshZoneLists();
        }
        QVariantList localLayouts = localLayoutPreviews();
        // An empty disk view is published like any other: when the user deletes
        // every layout we want m_layouts to reflect the empty state. This path
        // once guarded on `!localLayouts.isEmpty()`, which left stale entries in
        // m_layouts after a wipe when the daemon was down.
        SettingsController::sortMergedLayoutList(localLayouts);
        // Withhold the local view while a D-Bus getLayoutList call is in
        // flight. It carries no daemon-side enrichment (hasSystemOrigin /
        // hiddenFromSelector / defaultOrder / allow-lists), so publishing it
        // now would drop that off every entry for the length of the round trip
        // and force a second full model rebuild when the reply lands. The last
        // reply adopts what is held here only if the daemon turns out to be
        // unreachable.
        if (m_pendingDaemonLayoutCalls > 0) {
            m_withheldLocalLayouts = std::move(localLayouts);
            return;
        }
        // Skip when the disk view matches what we already have — a daemon save
        // batch fires a reload per layout write, and identical payloads would
        // re-emit the model on each one.
        if (m_layouts != localLayouts) {
            m_layouts = std::move(localLayouts);
            Q_EMIT layoutsChanged();
        }
    });

    // Load the user's layouts immediately so localLayoutPreviews() returns
    // a populated list on first call (before any QML query has had a
    // chance to trigger the legacy D-Bus loadLayoutsAsync path).
    // PhosphorZones::LayoutRegistry scans ~/.local/share/phosphor-works/layouts/
    // only when loadLayouts() is called — it watches nothing, so an explicit
    // call is the sole reload trigger. This one covers startup;
    // loadLayoutsAsync() re-calls it off the daemon's D-Bus layout signals.
    // That is enough because every PlasmaZones layout write goes through the
    // daemon (the editor saves over D-Bus, DBusLayoutService), so a change it
    // makes is always followed by one of those signals. A file copied or
    // edited by hand in the layouts directory is the one change that arrives
    // without one, and it is picked up at the next reload.
    m_localLayoutManager->loadLayouts();
    // `loadLayouts()` emits `layoutsChanged` synchronously, which the
    // handler wired above already routes through `recalcLocalLayouts()`
    // — so manual layouts with fixed-geometry zones have a non-empty
    // `lastRecalcGeometry()` and ZonesLayoutSource populates
    // LayoutPreview::zones / referenceAspectRatio without needing a
    // second explicit call here. Daemon runs the same recalc in
    // EngineRuntime::init(); settings owns an in-process LayoutRegistry
    // independent of the daemon and gets there via the signal path.

    // Load scripted algorithms so they appear in the algorithm dropdown.
    // The daemon owns its own AlgorithmRegistry + loader; the settings app
    // runs in a separate process and binds to its own per-process registry
    // (m_localAlgorithmRegistry) so picker-side previews stay live even
    // when the daemon is down.
    //
    // Owned by unique_ptr (not parented to `this`) so reverse member-
    // destruction tears the loader down BEFORE m_localAlgorithmRegistry.
    // Parenting to `this` would defer destruction to ~QObject, which runs
    // AFTER the registry's unique_ptr has already been reset — a UAF in
    // ~ScriptedAlgorithmLoader's unregisterAlgorithm loop.
    m_scriptLoader = std::make_unique<PhosphorTiles::ScriptedAlgorithmLoader>(scriptedAlgorithmSubdir(),
                                                                              m_localAlgorithmRegistry.get());

    // Algorithm-registry / scripted-loader surface. Owned via unique_ptr so
    // reverse-order destruction runs the service's dtor (which disconnects
    // its watchers) BEFORE m_scriptLoader and m_localAlgorithmRegistry
    // reset — the service holds raw-pointer borrows of both.
    //
    // Construct the service and wire all algorithmsChanged consumers
    // BEFORE scanAndRegister so the canonical
    //   make_unique → connect → scanAndRegister
    // ordering holds — the empty→populated `algorithmsChanged` emit
    // from the initial scan must reach every subscriber, otherwise a
    // future consumer that relies on the transition (rather than
    // querying availableAlgorithms() directly) silently misses initial
    // population.
    m_algorithmService = std::make_unique<AlgorithmService>(m_settings, *m_localAlgorithmRegistry, *m_scriptLoader);
    connect(m_algorithmService.get(), &AlgorithmService::algorithmCreated, this, &SettingsController::algorithmCreated);
    connect(m_algorithmService.get(), &AlgorithmService::algorithmOperationFailed, this,
            &SettingsController::algorithmOperationFailed);
    connect(m_algorithmService.get(), &AlgorithmService::availableAlgorithmsChanged, this,
            &SettingsController::availableAlgorithmsChanged);

    // Also refresh the layout list when scripted algorithms change (hot-reload):
    // LayoutComboBox's model includes autotile entries from the registry.
    connect(m_scriptLoader.get(), &PhosphorTiles::ScriptedAlgorithmLoader::algorithmsChanged, this,
            &SettingsController::layoutsChanged);

    m_scriptLoader->scanAndRegister();

    // All D-Bus broadcast subscriptions (settings reload, layout
    // mutations, virtual desktop / activity changes, rules mirror) are wired in
    // settingscontroller_dbuswire.cpp. Any subscription that returns false at
    // construction is appended to @c failedSubscriptions so the post-ctor
    // summary below can surface them in one batched warning.
    QStringList failedSubscriptions;
    wireDaemonSubscriptions(failedSubscriptions);

    // Seed the primary scale recalcLocalLayouts reads. The initial local load
    // above ran before any answer could arrive, so a device-pixel layout's
    // first preview keeps its last scale until this reply reloads it. A new
    // primary screen invalidates the cache, which keys on the screen.
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &SettingsController::refreshPrimaryScreenScale);
    refreshPrimaryScreenScale();

    // Client-side timeout for the async window picker. If the daemon
    // never fans out a runningWindowsAvailable signal (KWin effect
    // unloaded, crashed, or slow), the timer fires runningWindowsTimedOut()
    // so the UI can switch from a spinner to an error state.
    m_runningWindowsTimeout.setSingleShot(true);
    m_runningWindowsTimeout.setInterval(RunningWindowsTimeoutMs);
    connect(&m_runningWindowsTimeout, &QTimer::timeout, this, [this]() {
        qCWarning(PlasmaZones::lcCore) << "requestRunningWindows: no reply within" << RunningWindowsTimeoutMs
                                       << "ms — KWin effect unresponsive?";
        Q_EMIT runningWindowsTimedOut();
    });

    // From here on Settings announces flips (m_configUnreadable was seeded at
    // the top of this constructor).
    connect(&m_settings, &Settings::configUnreadableChanged, this, &SettingsController::refreshConfigUnreadable);

    // Forward daemon running state changes and refresh data when daemon starts
    connect(&m_daemonController, &DaemonController::runningChanged, this, [this]() {
        Q_EMIT daemonRunningChanged();
        if (m_daemonController.isRunning()) {
            // The freshly started daemon has just read the current rendering
            // config, so the General page's "restart required" banner must
            // stop comparing against the values this app started with.
            if (m_generalController) {
                m_generalController->rebaselineStartupSnapshots();
            }
            // Daemon just came online — reload all D-Bus-dependent data.
            // scheduleLayoutLoad() and ScreenHelper::refreshScreens() emit their
            // own NOTIFY (layoutsChanged / screensChanged). refreshVirtualDesktops
            // and refreshActivities do NOT: they are plain fetch helpers and the
            // emit lives in their callers (onVirtualDesktopsChanged /
            // onActivitiesChanged in settingscontroller_session.cpp). Without the
            // emits below, everything the daemon just told us about desktops and
            // activities sat in the members while QML kept rendering the
            // daemon-down view — virtualDesktopCount / virtualDesktopNames and
            // activitiesAvailable / activities / currentActivity all stayed stale
            // until some unrelated signal happened along.
            //
            // Snapshot and compare rather than emitting flat: this fires on every
            // daemon start, and the common case (a daemon restart that enumerates
            // the same desktops and activities) must not churn every bound view.
            scheduleLayoutLoad();
            refreshPrimaryScreenScale();
            const int desktopCountBefore = m_virtualDesktopCount;
            const QStringList desktopNamesBefore = m_virtualDesktopNames;
            refreshVirtualDesktops();
            if (m_virtualDesktopCount != desktopCountBefore || m_virtualDesktopNames != desktopNamesBefore) {
                Q_EMIT virtualDesktopsChanged();
            }
            const bool activitiesAvailableBefore = m_activitiesAvailable;
            const QVariantList activitiesBefore = m_activities;
            const QString currentActivityBefore = m_currentActivity;
            refreshActivities();
            if (m_activitiesAvailable != activitiesAvailableBefore || m_activities != activitiesBefore
                || m_currentActivity != currentActivityBefore) {
                Q_EMIT activitiesChanged();
            }
            m_screenHelper.refreshScreens();
            scheduleScreenStatesRefresh();
        }
    });

    // Mark needsSave when any Settings property changes (from QML edits).
    // Use a meta-object connection to catch all NOTIFY signals.
    //
    // Replaced the previous string-based `indexOfSlot("onSettings…")` lookup
    // with `QMetaMethod::fromSignal` over a private forwarder signal:
    // routing through a signal-to-signal hop keeps the connect(QMetaMethod,
    // QMetaMethod) overload (the only path that lets us connect a property
    // notifySignal — discovered reflectively — to a sink) while making the
    // sink side PMF-typed at compile time. A future rename of
    // `onSettingsPropertyChanged` or `_settingsPropertyNotifyForwarder`
    // now fails compilation instead of returning -1 from indexOfSlot at
    // runtime and silently no-op'ing the entire dirty-tracking loop.
    static const QMetaMethod settingsChangedSink =
        QMetaMethod::fromSignal(&SettingsController::_settingsPropertyNotifyForwarder);
    connect(this, &SettingsController::_settingsPropertyNotifyForwarder, this,
            &SettingsController::onSettingsPropertyChanged);
    connectSettingsEdits(m_settings, this, settingsChangedSink);

    // Per-screen override maps have no Q_PROPERTY, so the meta-object loop
    // above never wires their change signals. Connect them explicitly. The
    // Settings layer emits these ONLY when an override actually changes — a
    // no-op write (same value) or a rejected key early-returns without
    // emitting — so routing them through onValueBlindSettingsChanged() gives
    // change-only dirty tracking while SUSPENDING the value-based reconcile:
    // per-screen values live outside every page manifest, so the reconcile
    // would otherwise clear a page whose edit is real but invisible to it
    // (load() populates the maps directly, never via the setters, so this
    // stays quiet during load).
    // Re-emitting perScreenOverridesChanged() refreshes MonitorStatePage.
    // The `overrides` parts (PerScreenOverrides) do NOT mark dirty or emit
    // themselves — this change signal is the single source of truth, which is
    // also why clicking a value already set no longer flips the page to
    // "unsaved changes".
    const auto wirePerScreenOverrideSignal = [this](void (Settings::*signal)()) {
        connect(&m_settings, signal, this, &SettingsController::onValueBlindSettingsChanged);
        connect(&m_settings, signal, this, &SettingsController::perScreenOverridesChanged);
    };
    wirePerScreenOverrideSignal(&Settings::perScreenAutotileSettingsChanged);
    wirePerScreenOverrideSignal(&Settings::perScreenSnappingSettingsChanged);
    wirePerScreenOverrideSignal(&Settings::perScreenZoneSelectorSettingsChanged);
    wirePerScreenOverrideSignal(&Settings::perScreenScrollingZoneSelectorSettingsChanged);
    wirePerScreenOverrideSignal(&Settings::perScreenScrollingSettingsChanged);

    // Dynamic workspaces: the named-list forward and the inputs of
    // workspacesActive. Every workspace chord and slot target is a Settings
    // Q_PROPERTY, so the meta-object loop above already wires their dirty
    // tracking.
    wireWorkspaces();

    // The three ordering pages (and the layout library's Priority sort
    // availability) bind to the staged*OrderChanged signals only. When
    // nothing is staged the effective order is the Settings value, so a
    // settings-layer-only change (factory reset, profile apply, external
    // config reload) must re-emit the staged signal or those surfaces keep
    // rendering the stale order until restart. Gated on the optional being
    // disengaged: an engaged staged edit already shadows the settings value,
    // and the save()/defaults() flush paths emit their own transition signal
    // after resetting the optional — this guard is what stops each of those
    // from double-firing (their Settings write lands while the optional is
    // still engaged).
    connect(&m_settings, &Settings::snappingLayoutOrderChanged, this, [this] {
        if (!m_stagedSnappingOrder.has_value())
            Q_EMIT stagedSnappingOrderChanged();
    });
    connect(&m_settings, &Settings::tilingAlgorithmOrderChanged, this, [this] {
        if (!m_stagedTilingOrder.has_value())
            Q_EMIT stagedTilingOrderChanged();
    });
    connect(&m_settings, &Settings::scrollingTemplateOrderChanged, this, [this] {
        if (!m_stagedScrollingOrder.has_value())
            Q_EMIT stagedScrollingOrderChanged();
    });

    // An external config reload parks while the user has unsaved edits, so it
    // drains on the same signal the dirty tracking above emits.
    connect(this, &SettingsController::dirtyPagesChanged, this, &SettingsController::maybeDrainPendingExternalReload);

    // The pages whose settings are data (pagedata.h) bind them through one
    // value source. The Editor.* settings lack Q_PROPERTY on Settings, so the
    // meta-object loop above misses them: the page's changed() drives dirty
    // tracking here.
    m_settingsValues = std::make_unique<SettingsValueSource>(m_settings);
    // The per-monitor scope that every per-monitor page shares as its `scope`
    // part. The screen list moves are wired with the other screen signals.
    m_monitorScope = new MonitorScope(
        [this] {
            return m_screenHelper.screens();
        },
        this);
    connect(m_monitorScope, &MonitorScope::scopeScreenNameChanged, this, &SettingsController::scopeScreenNameChanged);
    // The layouts, virtual desktops and activities that several pages show
    // names from. It reads this controller and follows its change signals.
    m_catalog = new SettingsCatalog({[this] {
                                         return layouts();
                                     },
                                     [this] {
                                         return activeLayoutMatchOptions();
                                     },
                                     [this] {
                                         return virtualDesktopCount();
                                     },
                                     [this] {
                                         return virtualDesktopNames();
                                     },
                                     [this] {
                                         return activitiesAvailable();
                                     },
                                     [this] {
                                         return activities();
                                     },
                                     [this] {
                                         return currentActivity();
                                     }},
                                    this);
    connect(this, &SettingsController::layoutsChanged, m_catalog, &SettingsCatalog::layoutsChanged);
    connect(this, &SettingsController::virtualDesktopsChanged, m_catalog, &SettingsCatalog::virtualDesktopsChanged);
    connect(this, &SettingsController::activitiesChanged, m_catalog, &SettingsCatalog::activitiesChanged);
    // The app-wide state, as slices. Each slice reads and acts through this
    // controller and follows its signals, so the data keeps one owner. The
    // shell gets the whole object, and a page gets the slices it reads as
    // parts.
    AppState::Slices slices;
    slices.dirty = {
        .needsSave =
            [this] {
                return needsSave();
            },
        .dirtyPages =
            [this] {
                return dirtyPages();
            },
        .activeScope =
            [this] {
                return activeDirtyScope();
            },
        .isPageDirty =
            [this](const QString& page) {
                return isPageDirty(page);
            },
        .scopeFor =
            [this](const QString& page) {
                return dirtyScopeFor(page);
            },
        .supportsReset =
            [this](const QString& page) {
                return pageSupportsReset(page);
            },
        .supportsDiscard =
            [this](const QString& page) {
                return pageSupportsDiscard(page);
            },
    };
    slices.edits = {
        .beginExternal =
            [this](const QString& page) {
                beginExternalEdit(page);
            },
        .endExternal =
            [this] {
                endExternalEdit();
            },
        .resetPage =
            [this](const QString& page) {
                resetPage(page);
            },
        .discardPage =
            [this](const QString& page) {
                discardPage(page);
            },
        .resetAll =
            [this] {
                defaults();
            },
    };
    slices.view = {
        .advancedMode =
            [this] {
                return advancedMode();
            },
        .setAdvancedMode =
            [this](bool advanced) {
                setAdvancedMode(advanced);
            },
        .navigateTo =
            [this](const QString& address) {
                navigateTo(address);
            },
    };
    slices.transfer = {
        .exportAll =
            [this](const QString& filePath) {
                return exportAllSettings(filePath);
            },
        .importAll =
            [this](const QString& filePath) {
                return importAllSettings(filePath);
            },
    };
    slices.configFile = {
        .path =
            [this] {
                return configFilePath();
            },
        .unreadable =
            [this] {
                return configUnreadable();
            },
    };
    slices.whatsNew = {
        .entries =
            [this] {
                return whatsNewEntries();
            },
        .baselineVersion =
            [this] {
                return whatsNewBaselineVersion();
            },
        .unseenReleaseCount =
            [this] {
                return unseenWhatsNewReleaseCount();
            },
        .hasUnseen =
            [this] {
                return hasUnseenWhatsNew();
            },
        .markSeen =
            [this] {
                markWhatsNewSeen();
            },
    };
    m_appState = new AppState(std::move(slices), &m_daemonController, this);
    connect(this, &SettingsController::dirtyPagesChanged, m_appState->dirty(), &DirtyState::dirtyPagesChanged);
    connect(this, &SettingsController::activeDirtyScopeChanged, m_appState->dirty(), &DirtyState::activeScopeChanged);
    connect(this, &SettingsController::pageResetFailed, m_appState->edits(), &EditActions::resetFailed);
    connect(this, &SettingsController::pageDiscardFailed, m_appState->edits(), &EditActions::discardFailed);
    connect(this, &SettingsController::advancedModeChanged, m_appState->view(), &ViewState::advancedModeChanged);
    connect(this, &SettingsController::settingsTransferFailed, m_appState->transfer(), &SettingsTransfer::failed);
    connect(this, &SettingsController::configUnreadableChanged, m_appState->configFile(),
            &ConfigFileState::unreadableChanged);
    connect(this, &SettingsController::configWriteFailed, m_appState->configFile(), &ConfigFileState::writeFailed);
    connect(this, &SettingsController::configQuarantined, m_appState->configFile(), &ConfigFileState::quarantined);
    connect(this, &SettingsController::lastSeenWhatsNewVersionChanged, m_appState->whatsNew(),
            &WhatsNew::hasUnseenChanged);
    // The Overview page. Its edits are staged assignments, not config: the
    // controller keeps their dirty mark (the external-edit envelope of
    // "overview"), Apply and Discard. A change of the dirty set covers an
    // edit, an Apply, a Discard and a Reset, so the page reads its state again
    // on it. A per-monitor override can change the strip axis.
    ScreenAssignments::Access assignments;
    assignments.daemonRunning = [this] {
        return daemonRunning();
    };
    assignments.screenStates = [this] {
        return screenStates();
    };
    assignments.readScreenStates = [this] {
        return getScreenStates();
    };
    assignments.stripPreview = [this](const QString& screenId) {
        return getScrollingStripPreview(screenId);
    };
    assignments.blueprintProgress = [this](const QString& screenId) {
        return getScrollingBlueprintProgress(screenId);
    };
    assignments.stripVertical = [this](const QString& screenName) {
        return scrollingStripVerticalForScreen(screenName);
    };
    assignments.stagedAssignment = [this](const QString& screenName, int desktop, const QString& activity) {
        return getStagedAssignment(screenName, desktop, activity);
    };
    assignments.stageEntry = [this](const QString& screenName, int desktop, const QString& activity, int mode,
                                    const QString& snapping, const QString& tiling) {
        stageAssignmentEntry(screenName, desktop, activity, mode, snapping, tiling);
    };
    assignments.stageTemplate = [this](const QString& screenName, int desktop, const QString& activity,
                                       const QString& templateId) {
        stageScrollingTemplate(screenName, desktop, activity, templateId);
    };
    assignments.scheduleRefresh = [this] {
        scheduleScreenStatesRefresh();
    };
    m_screenAssignments = new ScreenAssignments(std::move(assignments), this);
    connect(this, &SettingsController::daemonRunningChanged, m_screenAssignments,
            &ScreenAssignments::daemonRunningChanged);
    connect(this, &SettingsController::screenStatesChanged, m_screenAssignments,
            &ScreenAssignments::screenStatesChanged);
    connect(this, &SettingsController::screenLayoutChanged, m_screenAssignments,
            &ScreenAssignments::screenLayoutChanged);
    connect(this, &SettingsController::scrollingStripChanged, m_screenAssignments,
            &ScreenAssignments::scrollingStripChanged);
    connect(this, &SettingsController::perScreenOverridesChanged, m_screenAssignments,
            &ScreenAssignments::stripAxisChanged);
    connect(this, &SettingsController::dirtyPagesChanged, m_screenAssignments, &ScreenAssignments::stagingChanged);
    m_overviewPage =
        new ConfigPage(QStringLiteral("overview"), *m_settingsValues, {},
                       {{QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                        {QStringLiteral("catalog"), QVariant::fromValue<QObject*>(m_catalog)},
                        {QStringLiteral("assignments"), QVariant::fromValue<QObject*>(m_screenAssignments)}},
                       this);
    // The Virtual Screens page. Its state is staged, not config: the
    // controller keeps its dirty mark, Reset and Discard (the "virtualscreens"
    // branches of isPageDirty, resetPage and discardPage). A change of the
    // dirty set covers an edit, an Apply, a Discard and a Reset, so the page
    // reads its configuration again on it.
    m_virtualScreenStaging = new VirtualScreenStaging({[this](const QString& id) {
                                                           return getVirtualScreenConfig(id);
                                                       },
                                                       [this](const QString& id) {
                                                           return getStagedVirtualScreenConfig(id);
                                                       },
                                                       [this](const QString& id) {
                                                           return hasUnsavedVirtualScreenConfig(id);
                                                       },
                                                       [this](const QString& id, const QVariantList& screens) {
                                                           stageVirtualScreenConfig(id, screens);
                                                       },
                                                       [this](const QString& id) {
                                                           stageVirtualScreenRemoval(id);
                                                       }},
                                                      this);
    connect(this, &SettingsController::dirtyPagesChanged, m_virtualScreenStaging,
            &VirtualScreenStaging::stagingChanged);
    m_virtualScreensPage =
        new ConfigPage(QStringLiteral("virtualscreens"), *m_settingsValues, {},
                       {{QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                        {QStringLiteral("virtualScreens"), QVariant::fromValue<QObject*>(m_virtualScreenStaging)}},
                       this);
    // The chord recorders of the Editor page and the workspace pages: the
    // `shortcuts` part.
    m_shortcutRecorder = new ShortcutRecorder({.canonical =
                                                   [this](const QString& chord) {
                                                       return canonicalShortcut(chord);
                                                   },
                                               .conflict =
                                                   [this](const QString& chord, const QString& selfKey) {
                                                       return workspaceShortcutConflict(chord, selfKey);
                                                   },
                                               .canBlock =
                                                   [this] {
                                                       return canBlockGlobalShortcuts();
                                                   },
                                               .setBlocked =
                                                   [this](bool blocked) {
                                                       return setGlobalShortcutsBlocked(blocked);
                                                   }},
                                              this);
    // The Workspaces pages. Their Settings keys are Q_PROPERTY on Settings,
    // and the two HostSettings keys reach dirty tracking through
    // Settings::hostValueChanged, so no changed() of these pages is
    // connected.
    {
        const QVariant workspacesPart = QVariant::fromValue<QObject*>(m_workspaces);
        const QVariant shortcutsPart = QVariant::fromValue<QObject*>(m_shortcutRecorder);
        m_workspacesBehaviorPage =
            new ConfigPage(QStringLiteral("workspaces-behavior"), *m_settingsValues, workspacesBehaviorPageEntries(),
                           {{QStringLiteral("workspaces"), workspacesPart}}, this);
        m_workspacesNamedPage =
            new ConfigPage(QStringLiteral("workspaces-named"), *m_settingsValues, workspacesNamedPageEntries(),
                           {{QStringLiteral("workspaces"), workspacesPart},
                            {QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                            {QStringLiteral("shortcuts"), shortcutsPart}},
                           this);
        m_workspacesShortcutsPage = new ConfigPage(
            QStringLiteral("workspaces-shortcuts"), *m_settingsValues, workspacesShortcutsPageEntries(),
            {{QStringLiteral("workspaces"), workspacesPart}, {QStringLiteral("shortcuts"), shortcutsPart}}, this);
    }
    m_editorPage =
        new ConfigPage(QStringLiteral("editor"), *m_settingsValues, editorPageEntries(),
                       {{QStringLiteral("shortcuts"), QVariant::fromValue<QObject*>(m_shortcutRecorder)}}, this);
    connect(m_editorPage, &ConfigPage::changed, this, &SettingsController::onSettingsPropertyChanged);
    m_fontStyles = new FontStyles(this);
    // The Scrolling.TabIndicator settings are Q_PROPERTY on Settings, so the
    // meta-object loop above already drives dirty tracking for them, and
    // this page's changed() is not connected.
    m_scrollingTabsPage =
        new ConfigPage(QStringLiteral("scrolling-tabs"), *m_settingsValues, scrollingTabsPageEntries(),
                       {{QStringLiteral("fonts"), QVariant::fromValue<QObject*>(m_fontStyles)},
                        {QStringLiteral("scrollingConstants"), scrollingConstants()}},
                       this);
    // Appearance > Overlays > Appearance. Its settings are Q_PROPERTY on
    // Settings too, so its changed() is not connected.
    m_overlaysAppearancePage =
        new ConfigPage(QStringLiteral("overlays-appearance"), *m_settingsValues, overlaysAppearancePageEntries(),
                       {{QStringLiteral("fonts"), QVariant::fromValue<QObject*>(m_fontStyles)}}, this);
    // The Snapping, Tiling and Scrolling pages that share the trigger lists
    // of their mode, as their `triggers` part. Their settings are Q_PROPERTY on
    // Settings, so their changed() is not connected either.
    const auto triggersPage = [this](const QString& id, const QList<PhosphorControl::ConfigEntry>& entries,
                                     QObject* triggers) {
        return new ConfigPage(id, *m_settingsValues, entries,
                              {{QStringLiteral("triggers"), QVariant::fromValue(triggers)}}, this);
    };
    m_snappingTriggers = new SnappingTriggers(m_settings, this);
    m_snappingSimplePage =
        triggersPage(QStringLiteral("snapping-simple"), snappingSimplePageEntries(), m_snappingTriggers);
    m_snappingOverlayBehaviorPage = triggersPage(QStringLiteral("snapping-overlay-behavior"),
                                                 snappingOverlayBehaviorPageEntries(), m_snappingTriggers);
    m_snappingWindowBehaviorPage = triggersPage(QStringLiteral("snapping-window-behavior"),
                                                snappingWindowBehaviorPageEntries(), m_snappingTriggers);
    m_tilingTriggers = new TilingTriggers(m_settings, this);
    m_tilingBehaviorPage =
        triggersPage(QStringLiteral("tiling-behavior"), tilingBehaviorPageEntries(), m_tilingTriggers);
    // The simple Tiling page binds only the shared cards, which use no
    // trigger list, so it has no part.
    // The per-screen overrides of autotile and of scrolling, which the
    // per-monitor cards of their mode share as their `overrides` part.
    m_autotileOverrides = PerScreenOverrides::autotile(m_settings, this);
    m_scrollingOverrides = PerScreenOverrides::scrolling(m_settings, this);
    // The algorithm catalog and the tuning of each algorithm, the `tuning`
    // part of Tiling > Algorithm and of the simple Tiling page. It borrows the
    // algorithm registry, so a unique_ptr declared after the registry destroys
    // it first. The parent `this` only marks the owner: the unique_ptr deletes
    // it, and ~QObject then finds nothing to delete. Its writes go to the
    // per-algorithm map only, so its changed() drives the dirty mark.
    m_algorithmTuning = std::make_unique<AlgorithmTuning>(
        m_settings, *m_localAlgorithmRegistry,
        [this] {
            return availableAlgorithms();
        },
        this);
    connect(this, &SettingsController::availableAlgorithmsChanged, m_algorithmTuning.get(),
            &AlgorithmTuning::algorithmsChanged);
    connect(m_algorithmTuning.get(), &AlgorithmTuning::changed, this, &SettingsController::onSettingsPropertyChanged);
    // The algorithm list and the zone previews: the `algorithms` part of the
    // tiling pages and the library pages.
    m_algorithmCatalog = new AlgorithmCatalog(
        {.available =
             [this] {
                 return availableAlgorithms();
             },
         .preview =
             [this](const QString& id, int windows, double split, int master, const QVariantMap& params) {
                 return generateAlgorithmPreview(id, windows, split, master, params);
             }},
        this);
    connect(this, &SettingsController::availableAlgorithmsChanged, m_algorithmCatalog,
            &AlgorithmCatalog::availableAlgorithmsChanged);
    // Tiling > Algorithm and the simple Tiling page. The Algorithm card is
    // per-monitor, and the simple page shows a notice while a monitor has an
    // override of the "algorithm" section, so both have the `scope` and
    // `overrides` parts. The algorithm card reads the `catalog` and the
    // `algorithms` parts. Their settings are Q_PROPERTY on Settings, so their
    // changed() is not connected.
    const auto tilingAlgorithmPage = [this](const QString& id, const QList<PhosphorControl::ConfigEntry>& entries) {
        return new ConfigPage(id, *m_settingsValues, entries,
                              {{QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                               {QStringLiteral("overrides"), QVariant::fromValue<QObject*>(m_autotileOverrides)},
                               {QStringLiteral("tuning"), QVariant::fromValue<QObject*>(m_algorithmTuning.get())},
                               {QStringLiteral("catalog"), QVariant::fromValue<QObject*>(m_catalog)},
                               {QStringLiteral("algorithms"), QVariant::fromValue<QObject*>(m_algorithmCatalog)}},
                              this);
    };
    m_tilingSimplePage = tilingAlgorithmPage(QStringLiteral("tiling-simple"), tilingSimplePageEntries());
    m_tilingAlgorithmPage = tilingAlgorithmPage(QStringLiteral("tiling-algorithm"), tilingAlgorithmPageEntries());
    m_scrollingTriggers = new ScrollingTriggers(m_settings, this);
    // Scrolling > Window hosts the Strip direction card, which is
    // per-monitor, so it has the `scope` and `overrides` parts too.
    m_scrollingWindowPage =
        new ConfigPage(QStringLiteral("scrolling-window"), *m_settingsValues, scrollingWindowPageEntries(),
                       {{QStringLiteral("triggers"), QVariant::fromValue<QObject*>(m_scrollingTriggers)},
                        {QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                        {QStringLiteral("overrides"), QVariant::fromValue<QObject*>(m_scrollingOverrides)}},
                       this);
    // The simple Scrolling page shows a notice while a monitor has an
    // override of the "sizing" section, hosts the per-monitor Strip direction
    // card, and its width rows take their ranges from the scrolling
    // constants.
    m_scrollingSimplePage =
        new ConfigPage(QStringLiteral("scrolling-simple"), *m_settingsValues, scrollingSimplePageEntries(),
                       {{QStringLiteral("triggers"), QVariant::fromValue<QObject*>(m_scrollingTriggers)},
                        {QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                        {QStringLiteral("overrides"), QVariant::fromValue<QObject*>(m_scrollingOverrides)},
                        {QStringLiteral("scrollingConstants"), scrollingConstants()}},
                       this);
    // The Quick Shortcuts pages have no settings: the daemon keeps the slots,
    // and the dirty tracking of the staged slots is isPageDirty's.
    const auto quickShortcutsPage = [this](int wireMode) {
        return new ConfigPage(quickShortcutsPageId(wireMode), *m_settingsValues, {},
                              {{QStringLiteral("quickLayoutSlots"),
                                QVariant::fromValue<QObject*>(new QuickLayoutSlots(*this, wireMode, this))}},
                              this);
    };
    m_snappingShortcutsPage = quickShortcutsPage(QuickSlotModeSnapping);
    m_tilingShortcutsPage = quickShortcutsPage(QuickSlotModeTiling);
    m_scrollingShortcutsPage = quickShortcutsPage(QuickSlotModeScrolling);
    // The Priority pages have no settings either: the order stages here until
    // Save, and the dirty tracking of the staged order is isPageDirty's.
    // @p itemsChanged and @p orderChanged are the signals of this controller
    // that change the items and the staged order of the mode.
    // The library page of the same mode reads the order too, as its `order`
    // part: @p order receives the object.
    const auto orderingPage = [this](const QString& id, PlacementOrder::Access access, auto itemsChanged,
                                     auto orderChanged, PlacementOrder*& order) {
        order = new PlacementOrder(std::move(access), this);
        connect(this, itemsChanged, order, &PlacementOrder::itemsChanged);
        connect(this, orderChanged, order, &PlacementOrder::orderChanged);
        return new ConfigPage(id, *m_settingsValues, {},
                              {{QStringLiteral("order"), QVariant::fromValue<QObject*>(order)}}, this);
    };
    m_snappingOrderingPage = orderingPage(QStringLiteral("snapping-ordering"),
                                          {[this] {
                                               return resolvedSnappingOrder();
                                           },
                                           [this](int from, int to) {
                                               moveSnappingLayout(from, to);
                                           },
                                           [this] {
                                               resetSnappingOrder();
                                           },
                                           [this] {
                                               return hasCustomSnappingOrder();
                                           },
                                           [this] {
                                               return effectiveSnappingOrder();
                                           }},
                                          &SettingsController::layoutsChanged,
                                          &SettingsController::stagedSnappingOrderChanged, m_snappingOrder);
    m_tilingOrderingPage = orderingPage(QStringLiteral("tiling-ordering"),
                                        {[this] {
                                             return resolvedTilingOrder();
                                         },
                                         [this](int from, int to) {
                                             moveTilingAlgorithm(from, to);
                                         },
                                         [this] {
                                             resetTilingOrder();
                                         },
                                         [this] {
                                             return hasCustomTilingOrder();
                                         },
                                         [this] {
                                             return effectiveTilingOrder();
                                         }},
                                        &SettingsController::availableAlgorithmsChanged,
                                        &SettingsController::stagedTilingOrderChanged, m_tilingOrder);
    m_scrollingOrderingPage = orderingPage(QStringLiteral("scrolling-ordering"),
                                           {[this] {
                                                return resolvedScrollingOrder();
                                            },
                                            [this](int from, int to) {
                                                moveScrollingTemplate(from, to);
                                            },
                                            [this] {
                                                resetScrollingOrder();
                                            },
                                            [this] {
                                                return hasCustomScrollingOrder();
                                            },
                                            [this] {
                                                return effectiveScrollingOrder();
                                            }},
                                           &SettingsController::layoutsChanged,
                                           &SettingsController::stagedScrollingOrderChanged, m_scrollingOrder);

    // The two drag selector pages are per-monitor: the `scope` part and the
    // `overrides` part of their selector. Their settings are Q_PROPERTY on
    // Settings, so their changed() is not connected. Both show the same
    // preview size presets.
    const QVariantMap previewSizes{
        {QStringLiteral("small"), ConfigDefaults::previewWidthSmall()},
        {QStringLiteral("medium"), ConfigDefaults::previewWidth()},
        {QStringLiteral("large"), ConfigDefaults::previewWidthLarge()},
    };
    const auto zoneSelectorPage = [this, &previewSizes](const QString& id,
                                                        const QList<PhosphorControl::ConfigEntry>& entries,
                                                        PerScreenOverrides* overrides) {
        return new ConfigPage(id, *m_settingsValues, entries,
                              {{QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                               {QStringLiteral("overrides"), QVariant::fromValue<QObject*>(overrides)},
                               {QStringLiteral("previewSizes"), previewSizes}},
                              this);
    };
    m_snappingZoneSelectorPage =
        zoneSelectorPage(QStringLiteral("snapping-zoneselector"), snappingZoneSelectorPageEntries(),
                         PerScreenOverrides::zoneSelector(m_settings, this));
    m_scrollingZoneSelectorPage =
        zoneSelectorPage(QStringLiteral("scrolling-zoneselector"), scrollingZoneSelectorPageEntries(),
                         PerScreenOverrides::scrollingZoneSelector(m_settings, this));
    // Scrolling > Columns binds the "sizing" section of the scrolling
    // overrides. Its settings are Q_PROPERTY on Settings, so its changed() is
    // not connected.
    m_scrollingColumnsPage =
        new ConfigPage(QStringLiteral("scrolling-columns"), *m_settingsValues, scrollingColumnsPageEntries(),
                       {{QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                        {QStringLiteral("overrides"), QVariant::fromValue<QObject*>(m_scrollingOverrides)},
                        {QStringLiteral("scrollingConstants"), scrollingConstants()}},
                       this);

    // Appearance > Decorations > General. Its Gaps card is per-monitor (the
    // "gap" section of the autotile overrides). Its settings are Q_PROPERTY
    // on Settings, so its changed() is not connected.
    m_windowAppearancePage =
        new ConfigPage(QStringLiteral("window-appearance"), *m_settingsValues, windowAppearancePageEntries(),
                       {{QStringLiteral("scope"), QVariant::fromValue<QObject*>(m_monitorScope)},
                        {QStringLiteral("overrides"), QVariant::fromValue<QObject*>(m_autotileOverrides)},
                        {QStringLiteral("view"), QVariant::fromValue<QObject*>(m_appState->view())}},
                       this);

    // General page — its `general` part owns the rendering-backend picker
    // data, the shader frame-rate and audio-spectrum bounds with the cava
    // probe, and the window-filtering bounds. Its startup backend snapshot is captured at ctor
    // time, so this must run AFTER m_settings is fully initialised (which is
    // guaranteed by it being a value member: the member-init list runs to
    // completion before any of this ctor body does. Declaration position has
    // nothing to do with it — m_localRuleStore is the first member, and says
    // so itself).
    m_generalController = new GeneralPageController(m_hostSettings, this);
    // Its keys are Q_PROPERTY on Settings, and the two HostSettings keys reach
    // dirty tracking through Settings::hostValueChanged, so no changed() of
    // this page is connected.
    m_generalPage =
        new ConfigPage(QStringLiteral("general"), *m_settingsValues, generalPageEntries(),
                       {{QStringLiteral("general"), QVariant::fromValue<QObject*>(m_generalController)},
                        {QStringLiteral("daemon"), QVariant::fromValue<QObject*>(m_appState->daemon())},
                        {QStringLiteral("view"), QVariant::fromValue<QObject*>(m_appState->view())},
                        {QStringLiteral("edits"), QVariant::fromValue<QObject*>(m_appState->edits())},
                        {QStringLiteral("transfer"), QVariant::fromValue<QObject*>(m_appState->transfer())}},
                       this);

    // Animation shader registry — settings-side mirror of the daemon's.
    // Both processes scan the same XDG dirs independently; FS watching
    // keeps each in sync without IPC. Mirrors daemon.cpp:setupAnimation
    // ShaderEffects (XDG search paths + user dir, materialised before
    // registration so the watcher attaches a direct watch).
    m_animationShaderRegistry = new PhosphorAnimationShaders::AnimationShaderRegistry(this);
    // The centralised subdir constant matches
    // AnimationsPageController::userShaderDirectoryPath so the two
    // settings-side consumers can never drift apart.
    registerXdgPackDirs(m_animationShaderRegistry, ConfigDefaults::userAnimationsSubdir());

    // Animations page sub-controller — Q_PROPERTY surface for the new
    // animation-event drilldown. Both halves of an event persist as config
    // keys since schema v8: timing via Settings::motionProfileTree and the
    // pack assignment via Settings::shaderProfileTree.
    m_animationsPage = new AnimationsPageController(m_animationShaderRegistry, &m_settings, this);
    // Mark dirty whenever the user has unsaved animation changes the
    // Discard button could revert. We don't auto-clear when pending
    // becomes false (commit/revert do that explicitly) — that would
    // race with `setNeedsSave(false)` in load()/save().
    connect(m_animationsPage, &AnimationsPageController::pendingChangesChanged, this, [this]() {
        if (m_loading || m_saving || !m_animationsPage->hasPendingChanges())
            return;
        // An animations pending-change flip can fire from a daemon-side
        // profile-file watcher or registry repopulation, not just from the
        // user viewing the animations page — target the page explicitly
        // so dirty state attaches to the right tab even when the user is
        // currently viewing a different page. Symmetric with the
        // rules handler below.
        //
        // Prefer the user's current animations sub-page when they're
        // already in the animations branch (animations-windows /
        // animations-overlays / animations-side-panels / animations-
        // shaders) so the dirty marker lands where the edit actually
        // happened, not always on the General sub-page. The daemon-
        // file-watcher case (user off the animations tree) still
        // falls back to "animations-general" as a stable parent.
        const QString animationsTarget =
            m_activePage.startsWith(QLatin1String("animations-")) ? m_activePage : QStringLiteral("animations-general");
        beginExternalEdit(animationsTarget);
        setNeedsSave(true);
        endExternalEdit();
    });

    // Surface shader registry — settings-side mirror of the daemon's /
    // compositor's. Scans the same XDG surface pack dirs
    // independently; FS watching keeps each in sync without IPC. Mirrors
    // the animation-shader registry block above (XDG search paths + user
    // dir, materialised before registration so the watcher attaches a
    // direct watch).
    m_surfaceShaderRegistry = new PhosphorSurfaceShaders::SurfaceShaderRegistry(this);
    registerXdgPackDirs(m_surfaceShaderRegistry, ConfigDefaults::userSurfaceSubdir());

    // Pointer shader registry — the fourth pack family, scanning the XDG
    // `plasmazones/pointer` dirs the same way the two registries above scan
    // theirs. Built BEFORE the decoration page: the pointer is a decoration
    // surface, so that page owns the pointer chain and takes this registry.
    m_pointerShaderRegistry = new PhosphorPointerShaders::PointerShaderRegistry(this);
    registerXdgPackDirs(m_pointerShaderRegistry, ConfigDefaults::userPointerSubdir());

    // ── Shader presets ────────────────────────────────────────────────────
    //
    // After the four pack registries, because the store is seeded from what
    // they have already discovered rather than waiting for a reload that may
    // never come. Before the page controllers below, which hand a bridge to
    // QML.
    m_presetStore = std::make_unique<PhosphorShaders::ShaderPresetStore>(nullptr);
    m_presetStore->load(PhosphorShaders::standardUserPresetRoot(ConfigDefaults::shaderPresetsSubdir()));
    {
        // Push each family's pack-declared presets now, and again on every
        // reload, so a pack dropped in while the window is open brings its
        // presets with it.
        //
        // The projection is PhosphorShaders::seedPackPresets, shared with the
        // daemon and the compositor rather than written out here: all three
        // built the same two hashes from a pack list and whole-family replaced,
        // so a fix to it had to land in all three.
        //
        // Each lambda reaches the store through `m_presetStore` and checks it,
        // rather than capturing a reference into the registry. Every other
        // late-bound dependency in this controller is hand-cleared in the
        // destructor precisely so a deferred callback cannot reach a dangling
        // one, and a captured `ShaderPresetRegistry&` could not join that
        // discipline: these are connected with `this` as context, so Qt
        // disconnects them in ~QObject, which runs AFTER the unique_ptr members
        // are destroyed. An effectsChanged arriving in that window would have
        // seeded freed memory. Asking the owning pointer each time puts this
        // dependency back under the rule the destructor enforces for every
        // other late-bound one, with no extra teardown bookkeeping to forget.
        const auto syncAnimation = [this]() {
            if (m_presetStore && m_animationShaderRegistry) {
                PhosphorShaders::seedPackPresets(m_presetStore->registry(), PhosphorShaders::ShaderFamily::Animation,
                                                 m_animationShaderRegistry->availableEffects());
            }
        };
        const auto syncSurface = [this]() {
            if (m_presetStore && m_surfaceShaderRegistry) {
                PhosphorShaders::seedPackPresets(m_presetStore->registry(), PhosphorShaders::ShaderFamily::Surface,
                                                 m_surfaceShaderRegistry->availableEffects());
            }
        };
        const auto syncPointer = [this]() {
            if (m_presetStore && m_pointerShaderRegistry) {
                PhosphorShaders::seedPackPresets(m_presetStore->registry(), PhosphorShaders::ShaderFamily::Pointer,
                                                 m_pointerShaderRegistry->availableEffects());
            }
        };

        syncAnimation();
        syncSurface();
        syncPointer();
        // Overlay is NOT seeded here: m_overlayShaderRegistry does not exist
        // yet. It is built after installRuleLabelLookups(), further down this
        // ctor, so seeding it from this block only ever hit its own null guard
        // and every overlay pack's shipped presets stayed invisible to the
        // settings UI. It is seeded, and its reload edge connected,
        // immediately after that registry is built.

        connect(m_animationShaderRegistry, &PhosphorAnimationShaders::AnimationShaderRegistry::effectsChanged, this,
                syncAnimation);
        connect(m_surfaceShaderRegistry, &PhosphorSurfaceShaders::SurfaceShaderRegistry::effectsChanged, this,
                syncSurface);
        connect(m_pointerShaderRegistry, &PhosphorPointerShaders::PointerShaderRegistry::effectsChanged, this,
                syncPointer);

        m_animationPresets =
            std::make_unique<ShaderPresetBridge>(*m_presetStore, PhosphorShaders::ShaderFamily::Animation, this);
        m_surfacePresets =
            std::make_unique<ShaderPresetBridge>(*m_presetStore, PhosphorShaders::ShaderFamily::Surface, this);
        m_pointerPresets =
            std::make_unique<ShaderPresetBridge>(*m_presetStore, PhosphorShaders::ShaderFamily::Pointer, this);
        m_overlayPresets =
            std::make_unique<ShaderPresetBridge>(*m_presetStore, PhosphorShaders::ShaderFamily::Overlay, this);
    }

    // Decoration drill-down sub-controller. PER-SURFACE scope: edits a
    // DecorationProfileTree (per-surface chains of decoration packs) with a
    // baseline global default + walk-up inheritance. The tree persists via the
    // Settings decorationProfileTreeJson Q_PROPERTY, whose NOTIFY
    // (decorationProfileTreeChanged) the meta-object loop above already routes
    // into onSettingsPropertyChanged for dirty tracking — so this controller
    // needs no per-page staging (isDirty/apply/discard are no-ops). It is
    // registered with the framework as a headless domain (the drill-down nav
    // nodes are virtual PageAdapters) in buildApplicationController. It takes
    // both pack registries: `pointer` is one of its surfaces.
    m_decorationPage =
        new DecorationPageController(m_surfaceShaderRegistry, &m_settings, m_pointerShaderRegistry, this);

    // Rules page sub-controller — the unified rule surface. It owns
    // its own RuleModel and talks to the daemon's
    // org.phosphor_works.Placement.Rules adaptor. Dirty-tracking mirrors the
    // animations page: a staged edit flips needsSave; commit/revert run
    // from this controller's save()/load() so they don't race the
    // setNeedsSave(false) those methods emit.
    m_rulesPage = new RuleController(this);
    // Attribute rule-model dirtiness to the Rules page. Window appearance and
    // per-monitor gaps are config-backed now (refreshed via
    // perScreenAutotileSettingsChanged, wired above), so the Rules page is the
    // only page riding this shared controller's dirty state.
    // reconcileRuleBackedDirty() is value-based — it compares the staged model
    // to the last daemon-synced snapshot — so it stays correct even when the
    // shared dirty bit does not transition (e.g. editing a baseline while user
    // rules are already dirty). It is driven off the model's per-EDIT signals
    // (dataChanged / rows{Inserted,Removed,Moved}), plus revert/apply/load
    // completion.
    //
    // NOTE: modelReset is deliberately NOT wired here. The only source of a
    // model reset is RuleController::fetchAndLoad's setRules(), whose
    // beginResetModel/endResetModel fires modelReset SYNCHRONOUSLY *before* the
    // controller re-baselines its saved snapshot (captureSavedSnapshot runs on
    // the next line). Reconciling on modelReset would therefore compare the
    // fresh model against the STALE snapshot and spuriously mark the Rules page
    // dirty on every startup / daemon rulesChanged broadcast. That
    // repopulation is instead handled by the rulesLoaded / revertFinished
    // connections below, which fire AFTER the re-baseline.
    const auto reattributeRuleDirty = [this]() {
        if (m_loading || m_saving)
            return;
        reconcileRuleBackedDirty();
    };
    connect(m_rulesPage, &RuleController::dirtyChanged, this, reattributeRuleDirty);
    // rulesLoaded fires after fetchAndLoad re-baselines the snapshot (both the
    // initial/broadcast reload and the revert path), so reconciling here sees the
    // fresh snapshot and clears any dirty the daemon set didn't actually change.
    // revertFinished / applyResult land after load()/save() have run their
    // setNeedsSave(false) blanket-clear; reconcile unconditionally so a failed
    // revert/push (model still divergent from the snapshot) re-marks the right
    // page, and a successful one leaves both clean.
    connect(m_rulesPage, &RuleController::rulesLoaded, this, [this]() {
        reconcileRuleBackedDirty();
    });
    connect(m_rulesPage, &RuleController::revertFinished, this, [this](bool) {
        reconcileRuleBackedDirty();
    });
    connect(m_rulesPage, &RuleController::applyResult, this, [this](bool, const QString&) {
        reconcileRuleBackedDirty();
    });
    if (m_rulesPage->model() != nullptr) {
        RuleModel* ruleModel = m_rulesPage->model();
        connect(ruleModel, &QAbstractItemModel::dataChanged, this, reattributeRuleDirty);
        connect(ruleModel, &QAbstractItemModel::rowsInserted, this, reattributeRuleDirty);
        connect(ruleModel, &QAbstractItemModel::rowsRemoved, this, reattributeRuleDirty);
        connect(ruleModel, &QAbstractItemModel::rowsMoved, this, reattributeRuleDirty);
    }

    // Profiles page — settings-profile CRUD + inheritance. Its ProfileStore is
    // owned internally. The controller stages only the active-profile pointer
    // into the Save footer; the applied config changes ride the normal Settings
    // staging path (owning pages badge value-based). Registered as a headless
    // domain in buildApplicationController() and attached to the "profiles"
    // page (m_profilesConfigPage), so its isDirty / apply / discard
    // participate in the framework's Save/Discard.
    m_profilesPage = std::make_unique<ProfilePageController>(m_settings, *m_rulesPage, this);

    // The rule-list label lookups, the two zone enumerators the rule editor's
    // pickers read, and the refreshes that keep them live. Installed exactly
    // once; see settingscontroller_rulelookups.cpp for the full set.
    installRuleLabelLookups();

    // Overlay shader registry — settings-side mirror of the daemon's. The
    // PlasmaZones::ShaderRegistry subclass auto-wires the standard system
    // + user search paths (`plasmazones/overlays`), so no extra path
    // bookkeeping is needed here. Assignments live in the config as the
    // OverlayShaderTree (Settings::overlayShaderTree — global baseline +
    // per-layout overrides); the Overlays pages edit that tree and resolve
    // layout names through m_localLayoutManager's catalogue.
    //
    // The page controller is a `unique_ptr<>` declared after
    // `m_localLayoutManager` (see header), so member-destructor reverse-order
    // tears it down BEFORE the borrowed layout registry. It does take a QObject
    // parent as well; see its construction below for what that is for.
    m_overlayShaderRegistry = new PlasmaZones::ShaderRegistry(this);
    // Overlay-pack rescans change id→name mappings the OverrideOverlayShader
    // rule labels resolve live — refresh them like the animation and surface
    // registries (connected here rather than in installRuleLabelLookups because
    // the registry is built after that call).
    connect(m_overlayShaderRegistry, &PhosphorShaders::ShaderRegistry::shadersChanged, this,
            &SettingsController::refreshRuleLabels);

    // Seed the overlay family's pack-declared presets, and re-seed on every
    // rescan. This lives here rather than with the other three families because
    // the registry it reads did not exist at that point — seeding it there only
    // ever hit a null guard, which is why an overlay pack's shipped presets
    // never appeared in the picker even though overlay packs were the one family
    // that could declare them before this feature existed.
    {
        // No outer `if (m_presetStore)` here: it is unconditionally make_unique'd
        // above with nothing in between that could reset it, so the test could only
        // ever be true. The guard that matters is the one INSIDE the lambda, which
        // runs later and after the destructor has cleared the pointer.
        //
        // Through m_presetStore, not a captured registry reference, for the
        // teardown reason given on the three-family block above.
        const auto syncOverlay = [this]() {
            if (m_presetStore && m_overlayShaderRegistry) {
                PhosphorShaders::seedPackPresets(m_presetStore->registry(), PhosphorShaders::ShaderFamily::Overlay,
                                                 m_overlayShaderRegistry->availableShaders());
            }
        };
        syncOverlay();
        connect(m_overlayShaderRegistry, &PhosphorShaders::ShaderRegistry::shadersChanged, this, syncOverlay);
    }

    // Shared live-preview feed (T3.1): backed by the local overlay registry +
    // settings (audio-visualizer config). Owned here (unique_ptr, no QObject
    // parent) so it tears down before m_overlayShaderRegistry / m_settings; the
    // browser bridge below borrows it.
    m_shaderPreviewBackend = std::make_unique<RegistryShaderPreviewBackend>(m_overlayShaderRegistry, &m_settings);
    m_shaderPreviewController = std::make_unique<ShaderPreviewController>(m_shaderPreviewBackend.get());

    // Parented to `this` because registerPage adopts a page with no parent to
    // m_app (destroyed first), and the unique_ptr would then double-free it on
    // close. The unique_ptr still drives destruction in member order, before
    // the borrowed registries.
    m_overlaysPage = std::make_unique<OverlaysPageController>(m_overlayShaderRegistry, m_localLayoutManager.get(),
                                                              &m_settings, m_shaderPreviewController.get(), this);

    // The pages that edit or browse the shader domains through their domain
    // controller: a ConfigPage each, with the controller (or its set store)
    // as a part. Only Overlays > Layouts owns a key. Its writes go through
    // the overlays part, and the key is Q_PROPERTY on Settings, so no
    // changed() of these pages is connected.
    const auto domainPage = [this](const QString& id, const QList<PhosphorControl::ConfigEntry>& entries,
                                   const QVariantMap& parts) {
        return new ConfigPage(id, *m_settingsValues, entries, parts, this);
    };
    const auto part = [](QObject* object) {
        return QVariant::fromValue(object);
    };
    m_animationsSetsPage = domainPage(QStringLiteral("animations-motionsets"), {},
                                      {{QStringLiteral("sets"), part(m_animationsPage->setsBridge())},
                                       {QStringLiteral("dirty"), part(m_appState->dirty())}});
    // A Shaders page takes the presets of its family too: the detail dialog
    // of its browser previews them.
    m_animationsShadersPage = domainPage(QStringLiteral("animations-shaders"), {},
                                         {{QStringLiteral("shaders"), part(m_animationsPage)},
                                          {QStringLiteral("presets"), part(m_animationPresets.get())}});
    // The animation event pages and Animations > Presets edit the per-event
    // trees through the animations controller. Their state is not a config
    // entry: the Animations tree keeps their dirty mark, Reset and Discard
    // (animationPageScope()).
    const QVariantMap animationParts{{QStringLiteral("shaders"), part(m_animationsPage)},
                                     {QStringLiteral("presets"), part(m_animationPresets.get())}};
    for (const QString& id : animationControllerPageIds()) {
        m_animationControllerPages.insert(id, domainPage(id, {}, animationParts));
    }
    // The simple Animations page lists event cards too, and hosts the two
    // cards of Animations > General, so it has their data. Its settings are
    // Q_PROPERTY on Settings, so its changed() is not connected.
    m_animationsSimplePage =
        domainPage(QStringLiteral("animations-simple"), animationsGeneralPageEntries(), animationParts);
    // Animations > General hosts the same two cards. The `shaders` part gives
    // the profile editor of the timing card its duration bounds, and its curve
    // dialog the spring bounds and the preset save.
    m_animationsGeneralPage = domainPage(QStringLiteral("animations-general"), animationsGeneralPageEntries(),
                                         {{QStringLiteral("animationConstants"), animationConstants()},
                                          {QStringLiteral("shaders"), part(m_animationsPage)}});
    // The decoration surface pages edit the decoration tree through the
    // decoration controller. Their state is not a config entry: the
    // Decorations tree keeps their dirty mark, Reset and Discard
    // (isDecorationPage()). The pointer card takes the pointer presets, and
    // every other card takes the surface presets.
    const QVariantMap decorationSurfaceParts{{QStringLiteral("shaders"), part(m_decorationPage)},
                                             {QStringLiteral("presets"), part(m_surfacePresets.get())},
                                             {QStringLiteral("pointerPresets"), part(m_pointerPresets.get())}};
    for (const QString& id : pageGroupChildren().value(QStringLiteral("decorations-surfaces"))) {
        m_decorationSurfacePages.insert(id, domainPage(id, {}, decorationSurfaceParts));
    }
    m_decorationSetsPage = domainPage(QStringLiteral("decorations-sets"), {},
                                      {{QStringLiteral("sets"), part(m_decorationPage->setsBridge())},
                                       {QStringLiteral("dirty"), part(m_appState->dirty())}});
    m_decorationShadersPage = domainPage(QStringLiteral("decorations-shaders"), {}, decorationSurfaceParts);
    m_overlaysSetsPage = domainPage(QStringLiteral("overlays-sets"), {},
                                    {{QStringLiteral("sets"), part(m_overlaysPage->setsBridge())},
                                     {QStringLiteral("overlays"), part(m_overlaysPage.get())},
                                     {QStringLiteral("dirty"), part(m_appState->dirty())}});
    m_overlaysAssignmentsPage = domainPage(QStringLiteral("overlays-assignments"), overlaysAssignmentsPageEntries(),
                                           {{QStringLiteral("overlays"), part(m_overlaysPage.get())},
                                            {QStringLiteral("presets"), part(m_overlayPresets.get())}});
    m_overlaysShadersPage = domainPage(QStringLiteral("overlays-shaders"), {},
                                       {{QStringLiteral("shaders"), part(m_overlaysPage.get())},
                                        {QStringLiteral("presets"), part(m_overlayPresets.get())}});
    // A refusal of a domain controller can come while another page is shown,
    // so the shell shows its toast. One forwarded signal in place of three.
    connect(m_animationsPage, &AnimationsPageController::toastRequested, m_appState, &AppState::toastRequested);
    connect(m_decorationPage, &DecorationPageController::toastRequested, m_appState, &AppState::toastRequested);
    connect(m_overlaysPage.get(), &OverlaysPageController::toastRequested, m_appState, &AppState::toastRequested);
    // The Rules page. RuleController stages the rules and is the page object,
    // so the catalogs and helpers that the rule editor reads are its parts.
    m_runningWindows = new RunningWindows({.cached =
                                               [this] {
                                                   return cachedRunningWindows();
                                               },
                                           .request =
                                               [this] {
                                                   requestRunningWindows();
                                               }},
                                          this);
    connect(this, &SettingsController::runningWindowsAvailable, m_runningWindows, &RunningWindows::available);
    connect(this, &SettingsController::runningWindowsTimedOut, m_runningWindows, &RunningWindows::timedOut);
    m_rulesPage->setParts({{QStringLiteral("catalog"), part(m_catalog)},
                           {QStringLiteral("scope"), part(m_monitorScope)},
                           {QStringLiteral("assignments"), part(m_screenAssignments)},
                           {QStringLiteral("workspaces"), part(m_workspaces)},
                           {QStringLiteral("animationPresets"), part(m_animationPresets.get())},
                           {QStringLiteral("overlayPresets"), part(m_overlayPresets.get())},
                           {QStringLiteral("surfacePresets"), part(m_surfacePresets.get())},
                           {QStringLiteral("animations"), part(m_animationsPage)},
                           {QStringLiteral("overlays"), part(m_overlaysPage.get())},
                           {QStringLiteral("decorations"), part(m_decorationPage)},
                           {QStringLiteral("tuning"), part(m_algorithmTuning.get())},
                           {QStringLiteral("runningWindows"), part(m_runningWindows)}});
    // The three library pages: the layout list, the actions on the stores,
    // the algorithm list and the order of their mode. The stores write at
    // once, so the pages have no settings and are never dirty.
    m_layoutLibrary = new LayoutLibrary(layoutLibraryAccess(), this);
    connect(this, &SettingsController::layoutAdded, m_layoutLibrary, &LayoutLibrary::layoutAdded);
    connect(this, &SettingsController::kzonesImportFinished, m_layoutLibrary, &LayoutLibrary::kzonesImportFinished);
    connect(this, &SettingsController::algorithmCreated, m_layoutLibrary, &LayoutLibrary::algorithmCreated);
    connect(this, &SettingsController::algorithmOperationFailed, m_layoutLibrary,
            &LayoutLibrary::algorithmOperationFailed);
    connect(this, &SettingsController::layoutOperationFailed, m_layoutLibrary, &LayoutLibrary::layoutOperationFailed);
    const auto libraryPage = [this, &part](const QString& id, PlacementOrder* order) {
        return new ConfigPage(id, *m_settingsValues, {},
                              {{QStringLiteral("catalog"), part(m_catalog)},
                               {QStringLiteral("library"), part(m_layoutLibrary)},
                               {QStringLiteral("algorithms"), part(m_algorithmCatalog)},
                               {QStringLiteral("order"), part(order)}},
                              this);
    };
    m_snappingLayoutsPage = libraryPage(QStringLiteral("snapping-layouts"), m_snappingOrder);
    m_tilingLibraryPage = libraryPage(QStringLiteral("tiling-library"), m_tilingOrder);
    m_scrollingTemplatesPage = libraryPage(QStringLiteral("scrolling-templates"), m_scrollingOrder);
    // The Profiles page. Its state is the profile files and the staged active
    // profile, not config: m_profilesPage stages the pointer and is attached
    // to the page at registration. The profile diff names layouts, screens,
    // desktops and shader packs, so the page takes their catalogs.
    m_profilesConfigPage = domainPage(QStringLiteral("profiles"), {},
                                      {{QStringLiteral("profiles"), part(m_profilesPage->bridge())},
                                       {QStringLiteral("catalog"), part(m_catalog)},
                                       {QStringLiteral("scope"), part(m_monitorScope)},
                                       {QStringLiteral("animations"), part(m_animationsPage)},
                                       {QStringLiteral("decorations"), part(m_decorationPage)},
                                       {QStringLiteral("overlays"), part(m_overlaysPage.get())},
                                       {QStringLiteral("dirty"), part(m_appState->dirty())}});

    // Screen helper signals — wire BEFORE the initial refreshScreens()
    // so a synchronous screensChanged emit from the refresh reaches our
    // forwarders (and the dirty-tracking guard). Previously refreshScreens
    // ran first and any same-tick screensChanged was lost, leaving QML
    // bindings stale until the next external daemon-driven refresh.
    connect(&m_screenStatesCache, &ScreenStatesCache::refreshDue, this, &SettingsController::refreshScreenStates);
    connect(&m_screenStatesCache, &ScreenStatesCache::statesChanged, this, &SettingsController::screenStatesChanged);
    connect(&m_screenHelper, &ScreenHelper::screensChanged, this, &SettingsController::scheduleScreenStatesRefresh);
    // The daemon's screenStatesChanged reports each state move. The states
    // are also re-read whenever the window regains focus, which is when the
    // user comes back to look, so a signal missed while the daemon was
    // restarting cannot leave the tiles stale. refreshScreenStates skips a
    // daemon that is not running, so focusing the window never starts one.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) {
            scheduleScreenStatesRefresh();
        }
    });
    m_screenHelper.connectToDaemonSignals();
    // Hot-unplug: if the monitor the per-monitor groups are scoped to goes
    // away, the scope falls back to "All Monitors" (MonitorScope). Lives here
    // (not in the transient DisplayMap popover) so the scope is pruned even
    // when no scope UI is open. Connected BEFORE the QML-facing screensChanged
    // forward below so a QML onScreensChanged handler observes the
    // already-pruned scope.
    connect(&m_screenHelper, &ScreenHelper::screensChanged, m_monitorScope, &MonitorScope::refreshScreens);
    connect(&m_screenHelper, &ScreenHelper::screensChanged, this, &SettingsController::screensChanged);
    connect(&m_screenHelper, &ScreenHelper::needsSave, this, [this]() {
        // A daemon-driven screen refresh that fires while load()/save() is
        // batching its own state-transitions must not flip the page dirty
        // — the same guard every other dirty-tracking path uses.
        if (m_loading || m_saving)
            return;
        setNeedsSave(true);
    });
    m_screenHelper.refreshScreens();
    // Seed the states with one blocking call, as the screen list above was,
    // so the Rules page's first tiles already evaluate against them rather
    // than drawing a stateless pass and redrawing when an asynchronous reply
    // lands. The refresh above may also have scheduled an asynchronous
    // re-read, whose reply republishes only on a difference.
    m_screenStatesCache.seed(getScreenStates());

    // PhosphorZones::Layout load timer (debounce). The five layout-mutation
    // subscriptions (layoutCreated / layoutDeleted / layoutChanged /
    // layoutPropertyChanged / layoutListChanged) start it directly, so a burst
    // of them coalesces into a single loadLayoutsAsync(). They are wired in
    // settingscontroller_dbuswire.cpp::wireDaemonSubscriptions along with every
    // other daemon broadcast this class listens to. Of those, settingsChanged
    // reaches this timer as well, by way of onExternalSettingsChanged() ->
    // load(). quickLayoutSlotsChanged and the Scrolling interface's
    // stripChanged relay straight back out as signals for QML. The rest run
    // their own slots and never touch it.
    m_layoutLoadTimer.setSingleShot(true);
    m_layoutLoadTimer.setInterval(50);
    connect(&m_layoutLoadTimer, &QTimer::timeout, this, &SettingsController::loadLayoutsAsync);

    // (The Editor page reads its values through its ConfigPage, so no
    // SettingsController-side plumbing is needed here.)

    // Load the last-seen What's New version from app-local settings
    {
        QSettings appSettings;
        m_lastSeenWhatsNewVersion =
            appSettings.value(ConfigDefaults::settingsAppLastSeenWhatsNewVersionKey()).toString();
        m_whatsNewBaselineVersion = m_lastSeenWhatsNewVersion;
    }

    loadWhatsNew();

    // PhosphorControl integration — must run AFTER every page controller
    // has been constructed (the registry holds stable pointers to them).
    buildApplicationController();

    // Summary if any D-Bus subscription dropped during ctor. Surfaces a
    // single boot-time line listing every unwired route so the operator
    // can quickly see "daemon was not up at settings-app start, these
    // signals are silently dead" — far easier to diagnose than scattered
    // per-call warnings throughout the log.
    if (!failedSubscriptions.isEmpty()) {
        qCWarning(PlasmaZones::lcCore)
            << "SettingsController: " << failedSubscriptions.size()
            << " D-Bus signal subscription(s) failed at construction — affected routes:"
            << failedSubscriptions.join(QStringLiteral(", "))
            << "— corresponding live-update features will be inert until the next settings-app launch.";
    }

    // Initial loads
    scheduleLayoutLoad();
    refreshVirtualDesktops();
    refreshActivities();
}

OverlaysPageController* SettingsController::overlaysPage() const
{
    return m_overlaysPage.get();
}

AlgorithmTuning* SettingsController::algorithmTuning() const
{
    return m_algorithmTuning.get();
}

// setActivePage / dirty-tracking / external-edit methods live in
// settingscontroller_pagestate.cpp.

ShaderPresetBridge* SettingsController::animationPresets() const
{
    return m_animationPresets.get();
}

ShaderPresetBridge* SettingsController::surfacePresets() const
{
    return m_surfacePresets.get();
}

ShaderPresetBridge* SettingsController::pointerPresets() const
{
    return m_pointerPresets.get();
}

ShaderPresetBridge* SettingsController::overlayPresets() const
{
    return m_overlayPresets.get();
}

} // namespace PlasmaZones
