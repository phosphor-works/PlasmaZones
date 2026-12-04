// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "runningwindows.h"

#include <utility>

namespace PlasmaZones {

RunningWindows::RunningWindows(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

QVariantList RunningWindows::cached() const
{
    return m_access.cached ? m_access.cached() : QVariantList();
}

void RunningWindows::request()
{
    if (m_access.request) {
        m_access.request();
    }
}

} // namespace PlasmaZones
