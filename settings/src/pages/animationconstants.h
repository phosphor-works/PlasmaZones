// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QVariantMap>

namespace PlasmaZones {

/// The value bounds of the fields of the global motion Profile that have a row
/// of their own, from ConfigDefaults. See the definition for what the map
/// holds and why. Animations > General gives it as its `animationConstants`
/// part.
QVariantMap animationConstants();

} // namespace PlasmaZones
