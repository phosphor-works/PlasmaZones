// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "config/configmigration.h"
#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/ConfigKeys.h>
#include "config/configmigrationutil.h"

#include <QJsonObject>
#include <QLatin1String>
#include <QString>

namespace PlasmaZones {

// ── v9 → v10: the rendering backend choice is retired ──────────────────────
//
// plasmazonesd renders through Vulkan only, so Rendering.Backend ("auto",
// "vulkan" or "opengl") selects nothing. The step removes the key, and the
// Rendering group too when the key was all it held. Rendering.Gpu stays.
//
// The group and key are frozen here as literals, so that a later schema
// change cannot retarget this step.

void ConfigMigration::migrateV9ToV10(QJsonObject& root)
{
    // Defense-in-depth idempotency guard, mirroring the earlier steps.
    if (root.value(ConfigKeys::versionKey()).toInt(0) >= 10) {
        return;
    }

    const QString renderingGroup = QStringLiteral("Rendering");
    if (root.value(renderingGroup).isObject()) {
        QJsonObject rendering = root.value(renderingGroup).toObject();
        rendering.remove(QLatin1String("Backend"));
        if (rendering.isEmpty()) {
            root.remove(renderingGroup);
        } else {
            root.insert(renderingGroup, rendering);
        }
    }

    // Stamp the literal, not ConfigSchemaVersion — the historical step's
    // output must stay frozen when the chain grows again.
    root[ConfigKeys::versionKey()] = 10;
}

} // namespace PlasmaZones
