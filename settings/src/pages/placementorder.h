// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

#include <functional>

namespace PlasmaZones {

/// The priority order of the layouts of one placement mode: the snapping
/// layouts, the tiling algorithms or the scrolling templates. A Priority page
/// gives it to OrderingPage as its `order` part (ConfigPage::parts).
///
/// The order is not a setting of the page. SettingsController stages it until
/// Save, so the part calls the functions that the controller gives it, and
/// the controller emits itemsChanged() and orderChanged().
class PlacementOrder : public QObject
{
    Q_OBJECT

public:
    /// The functions of one mode, from SettingsController.
    struct Access
    {
        /// The items in their effective order, each a map with an "id".
        std::function<QVariantList()> items;
        /// Stages a move of the item at a position to another position.
        std::function<void(int, int)> move;
        /// Stages the default order (no custom order).
        std::function<void()> reset;
        /// Whether the effective order is a custom order.
        std::function<bool()> hasCustomOrder;
        /// The ids in the order that placement uses: the staged order, or
        /// the default order when there is none.
        std::function<QStringList()> effectiveOrder;
    };

    explicit PlacementOrder(Access access, QObject* parent = nullptr);

    Q_INVOKABLE QVariantList items() const;
    Q_INVOKABLE void move(int fromIndex, int toIndex);
    Q_INVOKABLE void reset();
    Q_INVOKABLE bool hasCustomOrder() const;
    Q_INVOKABLE QStringList effectiveOrder() const;

Q_SIGNALS:
    /// The set of items changed: a layout, algorithm or template was added,
    /// removed or changed.
    void itemsChanged();
    /// The staged order changed: a move, a reset, a discard or a save.
    void orderChanged();

private:
    Access m_access;
};

} // namespace PlasmaZones
