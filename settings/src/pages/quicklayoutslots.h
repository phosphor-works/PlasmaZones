// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

namespace PlasmaZones {

class SettingsController;

/// The quick layout slots of one placement mode: the nine Meta+Alt+digit
/// slots, each holding a layout of that mode. A Quick Shortcuts page gives it
/// to QuickLayoutSlotsCard as its `quickLayoutSlots` part (ConfigPage::parts).
///
/// The slots are not config. The daemon keeps them, and an edit stages in
/// SettingsController until Save, so this part forwards to it. The part is
/// also the source of LayoutComboBox, which reads `layouts`,
/// `autoAssignAllLayouts` and `layoutsChanged`.
class QuickLayoutSlots : public QObject
{
    Q_OBJECT

    /// The wire mode of the slots (QuickSlotMode* in
    /// settingscontroller_pagekeys.h): 0 snapping, 1 tiling, 2 scrolling.
    Q_PROPERTY(int mode READ mode CONSTANT)
    /// The layouts that a slot can hold, as SettingsController::layouts.
    Q_PROPERTY(QVariantList layouts READ layouts NOTIFY layoutsChanged)
    /// Settings::autoAssignAllLayouts, for the badge of the layout previews.
    Q_PROPERTY(bool autoAssignAllLayouts READ autoAssignAllLayouts NOTIFY autoAssignAllLayoutsChanged)

public:
    QuickLayoutSlots(SettingsController& controller, int mode, QObject* parent = nullptr);

    int mode() const;
    QVariantList layouts() const;
    bool autoAssignAllLayouts() const;

    /// The layout of slot @p slotNumber (1 to 9): the staged pick, else the
    /// daemon's. Empty for an empty slot or a slot out of range.
    Q_INVOKABLE QString layoutId(int slotNumber) const;
    /// Stages @p layoutId for slot @p slotNumber until Save. An empty id
    /// clears the slot.
    Q_INVOKABLE void setLayoutId(int slotNumber, const QString& layoutId);
    /// The shortcut of slot @p slotNumber, for example "Meta+Alt+1". The
    /// shortcut is the same in every mode.
    Q_INVOKABLE QString shortcut(int slotNumber) const;

Q_SIGNALS:
    void layoutsChanged();
    void autoAssignAllLayoutsChanged();
    /// A slot of any mode changed: an edit, a reset, a discard or a change in
    /// the daemon.
    void slotsChanged();

private:
    SettingsController& m_controller;
    const int m_mode;
};

} // namespace PlasmaZones
