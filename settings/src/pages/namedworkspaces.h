// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

#include "common/engineruntimenamespace.h"

class QFileSystemWatcher;

namespace PhosphorEngineRuntime {
class Settings;
}

namespace PlasmaZones {

class HostSettings;

/// The key that the chord recorders and the conflict check use for the chord
/// @p field of the named entry @p entry: "entry:<id or name>:<field>". The id
/// is the persistent id of the entry, or its name while no writer has stamped
/// an id (the same key that ShortcutIds::workspaceNamed* uses).
QString namedEntryShortcutKey(const QVariantMap& entry, const QString& field);

/// The dynamic workspaces state that the Workspaces pages, the rule editor
/// and the sidebar read: whether the feature runs, the cap banner, the
/// constants that QML cannot read on its own, the declared named workspaces
/// and the shared name rule. It is the `workspaces` part of each Workspaces
/// page.
///
/// It owns `active`: it follows the enable key, the consent key and KWin's
/// per-output flag in the user's kwinrc, which it watches. The named list is
/// the Workspaces.Named key of Settings. The desktop count belongs to the
/// desktop state, so `atCap` is a function, and the owner of the count emits
/// atCapChanged.
class NamedWorkspaces : public QObject
{
    Q_OBJECT

    /// The feature is enabled, and KWin's per-output desktops are on or the
    /// user consented to PlasmaZones turning them on.
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    /// KWin's desktop count, as the daemon reports it, is at the default cap.
    Q_PROPERTY(bool atCap READ atCap NOTIFY atCapChanged)
    /// WorkspaceReconciler::DefaultDesktopCap, the bound on the Position of
    /// an entry.
    Q_PROPERTY(int desktopCap READ desktopCap CONSTANT)
    /// ConfigDefaults::WorkspaceSlotCount.
    Q_PROPERTY(int slotCount READ slotCount CONSTANT)
    /// ConfigDefaults::WorkspaceNameMaxLength.
    Q_PROPERTY(int nameMaxLength READ nameMaxLength CONSTANT)
    /// ConfigDefaults::WorkspaceNamedEntryMaxCount.
    Q_PROPERTY(int entryMaxCount READ entryMaxCount CONSTANT)
    /// The field names inside one Workspaces.Named entry map, keyed by role:
    /// `id`, `name`, `output`, `position`, `focusShortcut`, `moveShortcut`.
    Q_PROPERTY(QVariantMap fields READ fields CONSTANT)
    /// The declared named workspaces in list order, each a map of the id and
    /// name fields of the entry. The id is empty for an entry that no writer
    /// has stamped yet. An entry with no name is left out.
    Q_PROPERTY(QVariantList named READ named NOTIFY namedChanged)
    /// The build has the dynamic workspaces feature. False in a build without
    /// KDE Frameworks, where no Workspaces page is registered.
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    /// @p atCap answers whether KWin's desktop count is at @p desktopCap.
    NamedWorkspaces(Settings& settings, HostSettings& hostSettings, std::function<bool()> atCap, int desktopCap,
                    QObject* parent = nullptr);

    bool active() const;
    bool atCap() const;
    int desktopCap() const;
    int slotCount() const;
    int nameMaxLength() const;
    int entryMaxCount() const;
    QVariantMap fields() const;
    QVariantList named() const;
    bool available() const;

    /// The current name of the declared workspace with @p entryId, or empty
    /// when no entry has it.
    Q_INVOKABLE QString name(const QString& entryId) const;
    /// The shared workspace name rule on the raw field text: `{accepted,
    /// verdict: "accepted" | "empty" | "tooLong" | "forbiddenCharacter",
    /// name}`. The name is the canonical name. The caller compares names for
    /// duplicates.
    Q_INVOKABLE QVariantMap checkName(const QString& raw) const;
    /// A new persistent id for a new named entry (a braced QUuid).
    Q_INVOKABLE QString newEntryId() const;
    /// @p entries with a new id on each entry that has no usable id. An
    /// entry that has an id keeps it.
    Q_INVOKABLE QVariantList withEntryIds(const QVariantList& entries) const;
    /// namedEntryShortcutKey() for QML.
    Q_INVOKABLE QString shortcutKey(const QVariantMap& entry, const QString& field) const;

Q_SIGNALS:
    void activeChanged();
    void atCapChanged();
    void namedChanged();

private:
    /// Recompute `active` from its inputs, announcing a change.
    void refreshActive();
    /// Watch kwinrc, or its directory while the file does not exist.
    void armKWinConfigWatch();

    Settings& m_settings;
    HostSettings& m_hostSettings;
    std::function<bool()> m_atCap;
    int m_desktopCap;
    bool m_active = false;
    /// Follows the user's kwinrc for KWin's per-output flag. Null in a build
    /// without dynamic workspaces.
    QFileSystemWatcher* m_kwinConfigWatcher = nullptr;
};

} // namespace PlasmaZones
