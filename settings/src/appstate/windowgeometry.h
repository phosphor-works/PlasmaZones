// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QVariantMap>
#include <qqmlintegration.h>

namespace PlasmaZones {

/// The size and position of the settings window, kept between runs. It reads
/// and writes the app's QSettings and has no state, so it is a QML singleton.
class WindowGeometry : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit WindowGeometry(QObject* parent = nullptr);

    /// The stored geometry: "width", "height", "x", "y", and "hasPosition",
    /// which is true when both coordinates are stored and the center of the
    /// window is on a screen. A stored size is clamped to the screens and to a
    /// minimum of 480x360.
    Q_INVOKABLE static QVariantMap load();
    Q_INVOKABLE static void save(int x, int y, int width, int height);
};

} // namespace PlasmaZones
