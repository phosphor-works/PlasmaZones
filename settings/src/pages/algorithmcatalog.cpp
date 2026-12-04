// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "algorithmcatalog.h"

#include <utility>

namespace PlasmaZones {

AlgorithmCatalog::AlgorithmCatalog(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

QVariantList AlgorithmCatalog::availableAlgorithms() const
{
    return m_access.available ? m_access.available() : QVariantList();
}

QVariantList AlgorithmCatalog::generateAlgorithmPreview(const QString& algorithmId, int windowCount, double splitRatio,
                                                        int masterCount, const QVariantMap& customParams) const
{
    return m_access.preview ? m_access.preview(algorithmId, windowCount, splitRatio, masterCount, customParams)
                            : QVariantList();
}

} // namespace PlasmaZones
