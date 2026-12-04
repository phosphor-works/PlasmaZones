// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcutrecorder.h"

#include <utility>

namespace PlasmaZones {

ShortcutRecorder::ShortcutRecorder(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

QString ShortcutRecorder::canonical(const QString& chord) const
{
    return m_access.canonical ? m_access.canonical(chord) : QString();
}

QVariantMap ShortcutRecorder::conflict(const QString& chord, const QString& selfKey) const
{
    return m_access.conflict ? m_access.conflict(chord, selfKey) : QVariantMap{{QStringLiteral("conflict"), false}};
}

bool ShortcutRecorder::canBlock() const
{
    return m_access.canBlock && m_access.canBlock();
}

bool ShortcutRecorder::setBlocked(bool blocked)
{
    return m_access.setBlocked && m_access.setBlocked(blocked);
}

} // namespace PlasmaZones
