// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "screenassignments.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Settings.h>
#include <PhosphorEngineRuntime/SettingsInterfaces.h>

#include <PhosphorIdentity/VirtualScreenId.h>
#include <PhosphorProtocol/ScrollAxisEnum.h>
#include <PhosphorScreens/ScreenIdentity.h>

#include <QScreen>

#include <utility>

namespace PlasmaZones {

bool stripVerticalForScreen(const Settings& settings, const QString& screenName)
{
    // The SETTINGS ladder the engine's seed walks (per-screen override, then
    // the global value, then the Auto rule). Two documented approximations
    // keep this a preview rather than the engine's own answer: the Auto arm
    // measures the screen rect rather than the gap-adjusted work area (the
    // settings app does not resolve per-screen gaps, and the two disagree
    // only when reserved panels are deep enough to flip the longer side),
    // and the SetScrollStripAxis RULE tier is not consulted at all: this
    // process has no rule-resolution seam, so a rule-flipped axis previews
    // the settings answer. EditorController's template preview shares both
    // limits.
    //
    // ONE store read: getPerScreenScrollingSettings itself resolves every
    // config spelling (id and connector, any /vs:N suffix preserved) through
    // perScreenKeyVariants. The virtual→physical retry mirrors the daemon's
    // seed (EngineRuntime::updateScrollingScreens): a virtual sub-screen with
    // NO map of its own inherits its physical parent's wholesale.
    QVariantMap overrides = settings.getPerScreenScrollingSettings(screenName);
    if (overrides.isEmpty() && PhosphorIdentity::VirtualScreenId::isVirtual(screenName)) {
        overrides =
            settings.getPerScreenScrollingSettings(PhosphorIdentity::VirtualScreenId::extractPhysicalId(screenName));
    }
    const QVariant axisOverride = overrides.value(QLatin1String(PerScreenScrollingKey::StripAxis));
    const int configured = axisOverride.isValid() ? axisOverride.toInt() : settings.scrollingStripAxis();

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

ScreenAssignments::ScreenAssignments(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

bool ScreenAssignments::daemonRunning() const
{
    return m_access.daemonRunning && m_access.daemonRunning();
}

QVariantList ScreenAssignments::screenStates() const
{
    return m_access.screenStates ? m_access.screenStates() : QVariantList();
}

void ScreenAssignments::scheduleRefresh()
{
    if (m_access.scheduleRefresh) {
        m_access.scheduleRefresh();
    }
}

QVariantList ScreenAssignments::readScreenStates() const
{
    return m_access.readScreenStates ? m_access.readScreenStates() : QVariantList();
}

QVariantList ScreenAssignments::stripPreview(const QString& screenId) const
{
    return m_access.stripPreview ? m_access.stripPreview(screenId) : QVariantList();
}

QVariantMap ScreenAssignments::blueprintProgress(const QString& screenId) const
{
    return m_access.blueprintProgress ? m_access.blueprintProgress(screenId) : QVariantMap();
}

bool ScreenAssignments::stripVertical(const QString& screenName) const
{
    return m_access.stripVertical && m_access.stripVertical(screenName);
}

QVariantMap ScreenAssignments::stagedAssignment(const QString& screenName, int virtualDesktop,
                                                const QString& activityId) const
{
    return m_access.stagedAssignment ? m_access.stagedAssignment(screenName, virtualDesktop, activityId)
                                     : QVariantMap();
}

void ScreenAssignments::stageEntry(const QString& screenName, int virtualDesktop, const QString& activityId, int mode,
                                   const QString& snappingLayoutId, const QString& tilingAlgorithmId)
{
    if (m_access.stageEntry) {
        m_access.stageEntry(screenName, virtualDesktop, activityId, mode, snappingLayoutId, tilingAlgorithmId);
    }
}

void ScreenAssignments::stageTemplate(const QString& screenName, int virtualDesktop, const QString& activityId,
                                      const QString& templateId)
{
    if (m_access.stageTemplate) {
        m_access.stageTemplate(screenName, virtualDesktop, activityId, templateId);
    }
}

} // namespace PlasmaZones
