// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "virtualscreenstaging.h"

#include <utility>

namespace PlasmaZones {

VirtualScreenStaging::VirtualScreenStaging(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

QVariantList VirtualScreenStaging::savedConfig(const QString& physicalScreenId) const
{
    return m_access.saved ? m_access.saved(physicalScreenId) : QVariantList();
}

QVariantList VirtualScreenStaging::stagedConfig(const QString& physicalScreenId) const
{
    return m_access.staged ? m_access.staged(physicalScreenId) : QVariantList();
}

bool VirtualScreenStaging::hasStagedConfig(const QString& physicalScreenId) const
{
    return m_access.hasStaged && m_access.hasStaged(physicalScreenId);
}

void VirtualScreenStaging::stage(const QString& physicalScreenId, const QVariantList& screens)
{
    if (m_access.stage) {
        m_access.stage(physicalScreenId, screens);
    }
}

void VirtualScreenStaging::stageRemoval(const QString& physicalScreenId)
{
    if (m_access.stageRemoval) {
        m_access.stageRemoval(physicalScreenId);
    }
}

} // namespace PlasmaZones
