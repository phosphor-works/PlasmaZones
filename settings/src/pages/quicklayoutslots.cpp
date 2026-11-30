// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "quicklayoutslots.h"

#include "controller/settingscontroller.h"

#include <PhosphorEngineRuntime/Settings.h>

namespace PlasmaZones {

QuickLayoutSlots::QuickLayoutSlots(SettingsController& controller, int mode, QObject* parent)
    : QObject(parent)
    , m_controller(controller)
    , m_mode(mode)
{
    connect(&m_controller, &SettingsController::layoutsChanged, this, &QuickLayoutSlots::layoutsChanged);
    connect(&m_controller, &SettingsController::quickLayoutSlotsChanged, this, &QuickLayoutSlots::slotsChanged);
    connect(m_controller.settings(), &Settings::autoAssignAllLayoutsChanged, this,
            &QuickLayoutSlots::autoAssignAllLayoutsChanged);
}

int QuickLayoutSlots::mode() const
{
    return m_mode;
}

QVariantList QuickLayoutSlots::layouts() const
{
    return m_controller.layouts();
}

bool QuickLayoutSlots::autoAssignAllLayouts() const
{
    return m_controller.settings()->autoAssignAllLayouts();
}

QString QuickLayoutSlots::layoutId(int slotNumber) const
{
    return m_controller.quickLayoutSlot(m_mode, slotNumber);
}

void QuickLayoutSlots::setLayoutId(int slotNumber, const QString& layoutId)
{
    m_controller.setQuickLayoutSlot(m_mode, slotNumber, layoutId);
}

QString QuickLayoutSlots::shortcut(int slotNumber) const
{
    return m_controller.quickLayoutShortcut(slotNumber);
}

} // namespace PlasmaZones
