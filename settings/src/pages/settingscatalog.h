// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <functional>

namespace PlasmaZones {

/// The lists that more than one page shows names from: the layouts (with the
/// options of the active layout match of a rule), the virtual desktops and the
/// activities. It is the `catalog` part of each page that needs them.
///
/// It takes its reads as functions, so it does not depend on
/// SettingsController and a test can give fakes. The owner emits the change
/// signals.
class SettingsCatalog : public QObject
{
    Q_OBJECT

    /// The layouts, each a map with `id` and `displayName`. The tiling
    /// algorithms are in the list with an "autotile:" prefix on the id.
    Q_PROPERTY(QVariantList layouts READ layouts NOTIFY layoutsChanged)
    /// The choices of the active layout match of a rule: the layouts, with
    /// each scrolling template under its "scrolling:" id.
    Q_PROPERTY(QVariantList activeLayoutMatchOptions READ activeLayoutMatchOptions NOTIFY layoutsChanged)
    Q_PROPERTY(int virtualDesktopCount READ virtualDesktopCount NOTIFY virtualDesktopsChanged)
    /// The names of the virtual desktops, in desktop order (desktop 1 first).
    Q_PROPERTY(QStringList virtualDesktopNames READ virtualDesktopNames NOTIFY virtualDesktopsChanged)
    Q_PROPERTY(bool activitiesAvailable READ activitiesAvailable NOTIFY activitiesChanged)
    Q_PROPERTY(QVariantList activities READ activities NOTIFY activitiesChanged)
    Q_PROPERTY(QString currentActivity READ currentActivity NOTIFY activitiesChanged)

public:
    struct Access
    {
        std::function<QVariantList()> layouts;
        std::function<QVariantList()> activeLayoutMatchOptions;
        std::function<int()> virtualDesktopCount;
        std::function<QStringList()> virtualDesktopNames;
        std::function<bool()> activitiesAvailable;
        std::function<QVariantList()> activities;
        std::function<QString()> currentActivity;
    };

    explicit SettingsCatalog(Access access, QObject* parent = nullptr);

    QVariantList layouts() const;
    QVariantList activeLayoutMatchOptions() const;
    int virtualDesktopCount() const;
    QStringList virtualDesktopNames() const;
    bool activitiesAvailable() const;
    QVariantList activities() const;
    QString currentActivity() const;

Q_SIGNALS:
    void layoutsChanged();
    void virtualDesktopsChanged();
    void activitiesChanged();

private:
    Access m_access;
};

} // namespace PlasmaZones
