// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// The KZones import wrappers of SettingsController, thin wrappers around
// kzonesimporter.{h,cpp}. The whole-config export and import is
// SettingsTransfer (appstate/settingstransfer.cpp).

#include "common/engineruntimenamespace.h"
#include "settingscontroller.h"

#include <PhosphorEngineRuntime/Logging.h>
#include <PhosphorEngineRuntime/Utils.h>
#include "phosphor_i18n.h"
#include "utils/kzonesimporter.h"

namespace PlasmaZones {

// ═══════════════════════════════════════════════════════════════════════════════
// KZones Import — thin wrappers around kzonesimporter.{h,cpp}
// ═══════════════════════════════════════════════════════════════════════════════

bool SettingsController::hasKZonesConfig()
{
    return KZonesImporter::hasKZonesConfig();
}

int SettingsController::importFromKZones()
{
    return finishKZonesImport(KZonesImporter::importFromKwinrc());
}

int SettingsController::importFromKZonesFile(const QString& filePath)
{
    // Defence-in-depth: same sanitiser, and same QFileDialog entry point, as
    // the layout and algorithm imports.
    const QString safe = Utils::sanitizeIOPath(filePath);
    if (safe.isEmpty()) {
        qCWarning(lcCore) << "importFromKZonesFile: refusing unsafe path" << filePath;
        Q_EMIT kzonesImportFinished(0, PhosphorI18n::tr("That file path is not allowed."));
        return 0;
    }
    return finishKZonesImport(KZonesImporter::importFromFile(safe));
}

int SettingsController::finishKZonesImport(const KZonesImporter::ImportResult& result)
{
    if (result.imported > 0) {
        m_pendingSelectLayoutId = result.pendingSelectLayoutId;
        scheduleLayoutLoad();
    }
    Q_EMIT kzonesImportFinished(result.imported, result.message);
    return result.imported;
}

} // namespace PlasmaZones
