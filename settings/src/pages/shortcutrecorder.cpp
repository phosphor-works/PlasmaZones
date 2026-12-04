// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcutrecorder.h"

#include "pages/namedworkspaces.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Settings.h>
#include "phosphor_i18n.h"
#include <PhosphorShortcuts/GlobalShortcutBlock.h>

#include <QKeySequence>
#include <QLatin1String>
#include <QMetaProperty>

namespace PlasmaZones {

namespace {

/// The Settings Q_PROPERTYs that hold a chord the daemon grabs globally: every
/// QString property whose name ends in "Shortcut". The editor's own shortcuts
/// are app-local, not global grabs, and carry the "editor" prefix.
bool isGlobalChordProperty(const QMetaProperty& prop)
{
    if (prop.metaType().id() != QMetaType::QString) {
        return false;
    }
    const QLatin1String name(prop.name());
    return name.endsWith(QLatin1String("Shortcut")) && !name.startsWith(QLatin1String("editor"));
}

/// The display label for the workspace chord a Settings property names, in
/// the daemon's own wording (shortcutmanager_table.cpp and the slot loops in
/// shortcutmanager.cpp), so a conflict message names the action the way the
/// cheatsheet and System Settings do. Empty for a property outside the
/// workspace family.
QString workspaceChordLabel(const QString& property)
{
    if (property == QLatin1String("workspaceFocusUpShortcut")) {
        return PhosphorI18n::tr("Focus Workspace Above");
    }
    if (property == QLatin1String("workspaceFocusDownShortcut")) {
        return PhosphorI18n::tr("Focus Workspace Below");
    }
    if (property == QLatin1String("workspaceMoveWindowUpShortcut")) {
        return PhosphorI18n::tr("Move Window to Workspace Above");
    }
    if (property == QLatin1String("workspaceMoveWindowDownShortcut")) {
        return PhosphorI18n::tr("Move Window to Workspace Below");
    }
    if (property == QLatin1String("workspaceMoveColumnUpShortcut")) {
        return PhosphorI18n::tr("Move Column to Workspace Above");
    }
    if (property == QLatin1String("workspaceMoveColumnDownShortcut")) {
        return PhosphorI18n::tr("Move Column to Workspace Below");
    }
    if (property == QLatin1String("workspaceReorderUpShortcut")) {
        return PhosphorI18n::tr("Move Workspace Up");
    }
    if (property == QLatin1String("workspaceReorderDownShortcut")) {
        return PhosphorI18n::tr("Move Workspace Down");
    }
    if (property == QLatin1String("workspaceMoveToMonitorLeftShortcut")) {
        return PhosphorI18n::tr("Move Workspace to Monitor on the Left");
    }
    if (property == QLatin1String("workspaceMoveToMonitorRightShortcut")) {
        return PhosphorI18n::tr("Move Workspace to Monitor on the Right");
    }
    for (int slot = 1; slot <= ConfigDefaults::WorkspaceSlotCount; ++slot) {
        if (property == QStringLiteral("workspaceFocusSlot%1Shortcut").arg(slot)) {
            return PhosphorI18n::tr("Focus Workspace %1", "single workspace slot number").arg(slot);
        }
        if (property == QStringLiteral("workspaceMoveSlot%1Shortcut").arg(slot)) {
            return PhosphorI18n::tr("Move Window to Workspace Slot %1", "single workspace slot number").arg(slot);
        }
    }
    return {};
}

} // namespace

QString canonicalChord(const QString& chord)
{
    const QString trimmed = chord.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    const QKeySequence sequence = QKeySequence::fromString(trimmed, QKeySequence::PortableText);
    if (sequence.isEmpty()) {
        return {};
    }
    for (int i = 0; i < sequence.count(); ++i) {
        if (sequence[i].key() == Qt::Key_unknown) {
            return {};
        }
    }
    // PortableText in Qt's own modifier order (Meta, Ctrl, Alt, Shift), the
    // spelling the daemon registers and the config stores.
    return sequence.toString(QKeySequence::PortableText);
}

ShortcutRecorder::ShortcutRecorder(const Settings& settings, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
{
}

QString ShortcutRecorder::canonical(const QString& chord) const
{
    return canonicalChord(chord);
}

QVariantMap ShortcutRecorder::conflict(const QString& chord, const QString& selfKey) const
{
    QVariantMap none{{QStringLiteral("conflict"), false}};
    const QString wanted = canonicalChord(chord);
    if (wanted.isEmpty()) {
        return none;
    }
    const auto conflict = [](const QString& owner, const QString& label) {
        return QVariantMap{
            {QStringLiteral("conflict"), true},
            {QStringLiteral("owner"), owner},
            {QStringLiteral("label"), label},
        };
    };

    // Every chord the config holds for a global PlasmaZones action, pending
    // edits included: the store is what the daemon registers on the next
    // reload.
    const QMetaObject* mo = m_settings.metaObject();
    for (int i = 0; i < mo->propertyCount(); ++i) {
        const QMetaProperty prop = mo->property(i);
        if (!isGlobalChordProperty(prop)) {
            continue;
        }
        const QString property = QString::fromLatin1(prop.name());
        if (property == selfKey) {
            continue;
        }
        if (canonicalChord(prop.read(&m_settings).toString()) != wanted) {
            continue;
        }
        const QString label = workspaceChordLabel(property);
        return conflict(property, label.isEmpty() ? PhosphorI18n::tr("another PlasmaZones action") : label);
    }

    // The named workspaces' own chords, from the in-memory list (so another
    // row's unsaved chord counts too).
    const QVariantList entries = m_settings.workspacesNamedEntries();
    for (const QVariant& value : entries) {
        const QVariantMap entry = value.toMap();
        const QString name = entry.value(ConfigDefaults::namedEntryNameField()).toString();
        for (const QString& field :
             {ConfigDefaults::namedEntryFocusShortcutField(), ConfigDefaults::namedEntryMoveShortcutField()}) {
            const QString owner = namedEntryShortcutKey(entry, field);
            if (owner == selfKey || canonicalChord(entry.value(field).toString()) != wanted) {
                continue;
            }
            const QString label = field == ConfigDefaults::namedEntryFocusShortcutField()
                ? PhosphorI18n::tr("Focus Workspace \"%1\"", "named workspace shortcut").arg(name)
                : PhosphorI18n::tr("Move Window to Workspace \"%1\"", "named workspace shortcut").arg(name);
            return conflict(owner, label);
        }
    }
    return none;
}

bool ShortcutRecorder::canBlock() const
{
    return PhosphorShortcuts::canBlockGlobalShortcuts();
}

bool ShortcutRecorder::setBlocked(bool blocked)
{
    return PhosphorShortcuts::setGlobalShortcutsBlocked(blocked);
}

} // namespace PlasmaZones
