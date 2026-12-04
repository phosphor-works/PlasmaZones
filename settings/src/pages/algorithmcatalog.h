// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

namespace PlasmaZones {

/// The tiling algorithms that the registry knows, and the zone preview of
/// each. It is the `algorithms` part of the library pages. AlgorithmPreview
/// reads it under the names `availableAlgorithms` and
/// `generateAlgorithmPreview`.
///
/// It takes its reads as functions, so it does not depend on
/// SettingsController and a test can give fakes. The owner emits the signal.
class AlgorithmCatalog : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList availableAlgorithms READ availableAlgorithms NOTIFY availableAlgorithmsChanged)

public:
    struct Access
    {
        std::function<QVariantList()> available;
        std::function<QVariantList(const QString&, int, double, int, const QVariantMap&)> preview;
    };

    explicit AlgorithmCatalog(Access access, QObject* parent = nullptr);

    QVariantList availableAlgorithms() const;
    /// The zones of @p algorithmId for @p windowCount windows, as maps.
    Q_INVOKABLE QVariantList generateAlgorithmPreview(const QString& algorithmId, int windowCount, double splitRatio,
                                                      int masterCount, const QVariantMap& customParams) const;

Q_SIGNALS:
    void availableAlgorithmsChanged();

private:
    Access m_access;
};

} // namespace PlasmaZones
