// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "generalpagecontroller.h"

#include <QStandardPaths>

namespace PlasmaZones {

GeneralPageController::GeneralPageController(QObject* parent)
    : QObject(parent)
    , m_cavaAvailable(!QStandardPaths::findExecutable(QStringLiteral("cava")).isEmpty())
{
}

} // namespace PlasmaZones
