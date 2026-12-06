// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <PhosphorEngine/PlacementDecorationPaths.h>
#include <PhosphorSurface/DecorationSurfaceRegistry.h>

#include <QList>
#include <QString>

namespace PlasmaZones {

/// The plasmashell surfaces that the effect decorates in place: foreign
/// windows that plasmashell owns, not PlasmaZones or an application. They are
/// leaves of the `shell` family, which phosphor-surface isolates from the
/// baseline, so a shell surface stays undecorated until the user engages a
/// chain at `shell` or at one of these leaves. Only KWin with Plasma has them,
/// so they belong to the effect alone.
inline QString decorationShellPanelPath()
{
    return QStringLiteral("shell.panel");
}
inline QString decorationShellAppletPopupPath()
{
    return QStringLiteral("shell.appletPopup");
}

/// The decoration surfaces that the effect resolves: the window placement
/// states of the engine and the plasmashell leaves above. The pointer is a row
/// of the library. The daemon draws the OSD and the popups, so the effect does
/// not register them, and its parse of the tree drops their overrides.
inline QList<PhosphorSurfaceShaders::DecorationSurface> effectDecorationSurfaces()
{
    QList<PhosphorSurfaceShaders::DecorationSurface> rows;
    for (const QString& path : PhosphorEngine::placementDecorationPaths())
        rows.append({path});
    rows.append({decorationShellPanelPath()});
    rows.append({decorationShellAppletPopupPath()});
    return rows;
}

} // namespace PlasmaZones
