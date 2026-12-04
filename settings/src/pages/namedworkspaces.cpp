// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "namedworkspaces.h"

#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/SettingsSchema.h>

#include <QUuid>

#include <utility>

namespace PlasmaZones {

namespace {

QString nameVerdictToken(WorkspaceNameVerdict verdict)
{
    switch (verdict) {
    case WorkspaceNameVerdict::Accepted:
        return QStringLiteral("accepted");
    case WorkspaceNameVerdict::Empty:
        return QStringLiteral("empty");
    case WorkspaceNameVerdict::TooLong:
        return QStringLiteral("tooLong");
    case WorkspaceNameVerdict::ForbiddenCharacter:
        return QStringLiteral("forbiddenCharacter");
    }
    return QStringLiteral("empty");
}

} // namespace

QString namedEntryShortcutKey(const QVariantMap& entry, const QString& field)
{
    const QString id = canonicalWorkspaceEntryId(entry.value(ConfigDefaults::namedEntryIdField()));
    const QString key = id.isEmpty() ? entry.value(ConfigDefaults::namedEntryNameField()).toString().trimmed() : id;
    return QStringLiteral("entry:%1:%2").arg(key, field);
}

NamedWorkspaces::NamedWorkspaces(Access access, int desktopCap, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
    , m_desktopCap(desktopCap)
{
}

bool NamedWorkspaces::active() const
{
    return m_access.active();
}

bool NamedWorkspaces::atCap() const
{
    return m_access.atCap();
}

bool NamedWorkspaces::available() const
{
    return m_access.available && m_access.available();
}

int NamedWorkspaces::desktopCap() const
{
    return m_desktopCap;
}

int NamedWorkspaces::slotCount() const
{
    return ConfigDefaults::WorkspaceSlotCount;
}

int NamedWorkspaces::nameMaxLength() const
{
    return ConfigDefaults::WorkspaceNameMaxLength;
}

int NamedWorkspaces::entryMaxCount() const
{
    return ConfigDefaults::WorkspaceNamedEntryMaxCount;
}

QVariantMap NamedWorkspaces::fields() const
{
    return {
        {QStringLiteral("id"), ConfigDefaults::namedEntryIdField()},
        {QStringLiteral("name"), ConfigDefaults::namedEntryNameField()},
        {QStringLiteral("output"), ConfigDefaults::namedEntryOutputField()},
        {QStringLiteral("position"), ConfigDefaults::namedEntryPositionField()},
        {QStringLiteral("focusShortcut"), ConfigDefaults::namedEntryFocusShortcutField()},
        {QStringLiteral("moveShortcut"), ConfigDefaults::namedEntryMoveShortcutField()},
    };
}

QVariantList NamedWorkspaces::named() const
{
    // The validator (canonicalNamedEntries) runs on every store read, so each
    // name here is already canonical and unique, and each id is canonical or
    // empty.
    QVariantList out;
    const QVariantList entries = m_access.entries();
    out.reserve(entries.size());
    for (const QVariant& value : entries) {
        const QVariantMap entry = value.toMap();
        const QString entryName = entry.value(ConfigDefaults::namedEntryNameField()).toString();
        if (entryName.isEmpty()) {
            continue;
        }
        out.append(QVariantMap{
            {ConfigDefaults::namedEntryIdField(), entry.value(ConfigDefaults::namedEntryIdField()).toString()},
            {ConfigDefaults::namedEntryNameField(), entryName},
        });
    }
    return out;
}

QString NamedWorkspaces::name(const QString& entryId) const
{
    const QString wanted = canonicalWorkspaceEntryId(entryId);
    if (wanted.isEmpty()) {
        return {};
    }
    const QVariantList entries = m_access.entries();
    for (const QVariant& value : entries) {
        const QVariantMap entry = value.toMap();
        if (canonicalWorkspaceEntryId(entry.value(ConfigDefaults::namedEntryIdField())) == wanted) {
            return entry.value(ConfigDefaults::namedEntryNameField()).toString();
        }
    }
    return {};
}

QVariantMap NamedWorkspaces::checkName(const QString& raw) const
{
    const WorkspaceNameCheck check = checkWorkspaceName(raw);
    return {
        {QStringLiteral("accepted"), check.verdict == WorkspaceNameVerdict::Accepted},
        {QStringLiteral("verdict"), nameVerdictToken(check.verdict)},
        {QStringLiteral("name"), check.name},
    };
}

QString NamedWorkspaces::newEntryId() const
{
    return QUuid::createUuid().toString();
}

QVariantList NamedWorkspaces::withEntryIds(const QVariantList& entries) const
{
    // The validator keeps ids but never makes one, so the writer does. Only
    // an entry with no usable id gets a new one: an existing id is what slot
    // targets, rule targets and the daemon follow through a rename.
    QVariantList out;
    out.reserve(entries.size());
    for (const QVariant& value : entries) {
        QVariantMap entry = value.toMap();
        if (canonicalWorkspaceEntryId(entry.value(ConfigDefaults::namedEntryIdField())).isEmpty()) {
            entry.insert(ConfigDefaults::namedEntryIdField(), newEntryId());
        }
        out.append(entry);
    }
    return out;
}

QString NamedWorkspaces::shortcutKey(const QVariantMap& entry, const QString& field) const
{
    return namedEntryShortcutKey(entry, field);
}

} // namespace PlasmaZones
