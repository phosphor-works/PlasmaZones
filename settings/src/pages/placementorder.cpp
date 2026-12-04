// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "placementorder.h"

#include <utility>

namespace PlasmaZones {

PlacementOrder::PlacementOrder(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

QVariantList PlacementOrder::items() const
{
    return m_access.items();
}

void PlacementOrder::move(int fromIndex, int toIndex)
{
    m_access.move(fromIndex, toIndex);
}

void PlacementOrder::reset()
{
    m_access.reset();
}

bool PlacementOrder::hasCustomOrder() const
{
    return m_access.hasCustomOrder();
}

QStringList PlacementOrder::effectiveOrder() const
{
    return m_access.effectiveOrder ? m_access.effectiveOrder() : QStringList();
}

} // namespace PlasmaZones
