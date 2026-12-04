// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "screenassignments.h"

#include <utility>

namespace PlasmaZones {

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
