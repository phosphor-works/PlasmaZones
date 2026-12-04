// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingscatalog.h"

#include <utility>

namespace PlasmaZones {

namespace {

template<typename T>
T read(const std::function<T()>& fn)
{
    return fn ? fn() : T();
}

} // namespace

SettingsCatalog::SettingsCatalog(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

QVariantList SettingsCatalog::layouts() const
{
    return read(m_access.layouts);
}

QVariantList SettingsCatalog::activeLayoutMatchOptions() const
{
    return read(m_access.activeLayoutMatchOptions);
}

int SettingsCatalog::virtualDesktopCount() const
{
    return read(m_access.virtualDesktopCount);
}

QStringList SettingsCatalog::virtualDesktopNames() const
{
    return read(m_access.virtualDesktopNames);
}

bool SettingsCatalog::activitiesAvailable() const
{
    return read(m_access.activitiesAvailable);
}

QVariantList SettingsCatalog::activities() const
{
    return read(m_access.activities);
}

QString SettingsCatalog::currentActivity() const
{
    return read(m_access.currentActivity);
}

} // namespace PlasmaZones
