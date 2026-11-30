// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QVariantMap>

namespace PlasmaZones {

/// The scrolling kind vocabularies, steps and value bounds, from
/// ConfigDefaults. See the definition for what the map holds and why.
/// SettingsController::scrollingConstants gives it to the pages that do not
/// have a ConfigPage yet, and a scrolling ConfigPage gives it as its
/// `scrollingConstants` part.
QVariantMap scrollingConstants();

} // namespace PlasmaZones
