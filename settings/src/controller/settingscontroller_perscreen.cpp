// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// The per-monitor scope forwards of SettingsController and the strip
// direction of a screen. The per-monitor pages read and write their overrides
// through their `overrides` part (PerScreenOverrides), and their scope through
// the `scope` part (MonitorScope). The pages that are not ConfigPages yet
// (MonitorStatePage, VirtualScreensPage) still read the scope here.
//
// All methods here are members of PlasmaZones::SettingsController and use its
// private state. Same class, separate translation unit, no API change.

#include "settingscontroller.h"
#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Settings.h>
#include <PhosphorEngineRuntime/SettingsInterfaces.h>

#include <PhosphorIdentity/VirtualScreenId.h>
#include <PhosphorProtocol/ScrollAxisEnum.h>
#include <PhosphorScreens/ScreenIdentity.h>

#include <QScreen>

namespace PlasmaZones {

// ── Per-monitor editing scope ─────────────────────────────────────────────

void SettingsController::setScopeScreenName(const QString& name)
{
    m_monitorScope->setScopeScreenName(name);
}

QString SettingsController::physicalScreenId(const QString& name) const
{
    return m_monitorScope->physicalScreenId(name);
}

// ── Per-screen strip direction ───────────────────────────────────────────

bool SettingsController::scrollingStripVerticalForScreen(const QString& screenName) const
{
    // The SETTINGS ladder the engine's seed walks (per-screen override, then
    // the global value, then the Auto rule). Two documented approximations
    // keep this a preview rather than the engine's own answer: the Auto arm
    // measures the screen rect rather than the gap-adjusted work area (the
    // settings app does not resolve per-screen gaps, and the two disagree
    // only when reserved panels are deep enough to flip the longer side),
    // and the SetScrollStripAxis RULE tier is not consulted at all — this
    // process has no rule-resolution seam, so a rule-flipped axis previews
    // the settings answer. EditorController's template preview shares both
    // limits.
    //
    // ONE store read: getPerScreenScrollingSettings itself resolves every
    // config spelling (id and connector, any /vs:N suffix preserved) through
    // perScreenKeyVariants, so a spellings loop here re-asked the same two.
    // The virtual→physical retry mirrors the daemon's seed
    // (EngineRuntime::updateScrollingScreens) byte for byte: a virtual sub-screen
    // with NO map of its own inherits its physical parent's wholesale.
    QVariantMap overrides = m_settings.getPerScreenScrollingSettings(screenName);
    if (overrides.isEmpty() && PhosphorIdentity::VirtualScreenId::isVirtual(screenName)) {
        overrides =
            m_settings.getPerScreenScrollingSettings(PhosphorIdentity::VirtualScreenId::extractPhysicalId(screenName));
    }
    const QVariant axisOverride = overrides.value(QLatin1String(PerScreenScrollingKey::StripAxis));
    const int configured = axisOverride.isValid() ? axisOverride.toInt() : m_settings.scrollingStripAxis();

    if (configured == ConfigDefaults::scrollingStripAxisVertical())
        return true;
    if (configured == ConfigDefaults::scrollingStripAxisHorizontal())
        return false;

    // Auto, and any out-of-range value a hand-edited config could carry.
    QScreen* screen = PhosphorScreens::ScreenIdentity::findByIdOrName(screenName);
    if (!screen)
        return false;
    const QSize size = screen->geometry().size();
    return PhosphorProtocol::autoScrollAxisFor(size.width(), size.height()) == PhosphorProtocol::ScrollAxis::Vertical;
}

} // namespace PlasmaZones
