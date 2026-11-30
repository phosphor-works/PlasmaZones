// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <PhosphorControl/ConfigPageController.h>

namespace PlasmaZones {

/// A page of the settings app whose settings are data (pagedata.h).
///
/// The app stages the whole config file in one domain, SettingsStagingDomain,
/// and keeps the dirty mark, Reset and Discard of each page in
/// SettingsController, from the same data (pageOwnedConfigKeys). So this page
/// reports clean to the framework, as every page of the app does, and its
/// apply and discard only answer. The values, the schema data and the
/// section resets are those of ConfigPageController.
class ConfigPage : public PhosphorControl::ConfigPageController
{
    Q_OBJECT

public:
    using PhosphorControl::ConfigPageController::ConfigPageController;

    bool isDirty() const override;
    void apply() override;
    void discard() override;
    void resetToDefaults() override;
};

} // namespace PlasmaZones
