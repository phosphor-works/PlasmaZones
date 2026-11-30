// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <PhosphorControl/ConfigPageController.h>

#include <QList>

namespace PlasmaZones {

// The data of each page whose settings are a ConfigPage: one entry for each
// setting, with the anchor that the page shows it at, its config key, and the
// anchor of its section. The page controller and the page's key manifest
// (SettingsController::pageOwnedConfigKeys) come from these tables, and the
// page QML binds each setting by the anchor given here.

/// The Editor page (EditorPage.qml): the Editor.* settings.
const QList<PhosphorControl::ConfigEntry>& editorPageEntries();

/// Scrolling > Tabs (ScrollingTabsPage.qml): the Scrolling.TabIndicator
/// settings.
const QList<PhosphorControl::ConfigEntry>& scrollingTabsPageEntries();

} // namespace PlasmaZones
