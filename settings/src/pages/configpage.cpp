// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "configpage.h"

namespace PlasmaZones {

bool ConfigPage::isDirty() const
{
    return false;
}

void ConfigPage::apply()
{
    Q_EMIT applyResult(true, QString());
}

void ConfigPage::discard()
{
    Q_EMIT discardResult(true, QString());
}

void ConfigPage::resetToDefaults()
{
    // SettingsController::resetPage resets a page, from pageOwnedConfigKeys.
}

} // namespace PlasmaZones
