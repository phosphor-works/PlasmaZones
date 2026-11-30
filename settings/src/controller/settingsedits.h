// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/Settings.h>

#include <QMetaMethod>
#include <QObject>

namespace PlasmaZones {

/// Connects each signal with which @p settings announces an edit to @p sink,
/// a method of @p receiver that takes no arguments. These signals are the
/// NOTIFY signal of each Q_PROPERTY of Settings, and hostValueChanged for the
/// keys that the host declares (HostSettings), which have no Q_PROPERTY on
/// Settings. SettingsController marks the page of an edit dirty through it.
void connectSettingsEdits(Settings& settings, QObject* receiver, const QMetaMethod& sink);

} // namespace PlasmaZones
