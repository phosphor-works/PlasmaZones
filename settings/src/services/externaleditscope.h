// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// RAII envelope around PageRegistry::beginExternalEdit / endExternalEdit.

#pragma once

#include <QString>

namespace PlasmaZones {

class PageRegistry;

/// RAII envelope for begin/end external-edit pairs. The reference
/// member implicitly deletes copy/move so the scope is unique. The bodies
/// are one-line forwards to PageRegistry.
class ExternalEditScope
{
public:
    ExternalEditScope(PageRegistry& owner, const QString& page);
    ~ExternalEditScope();
    ExternalEditScope(const ExternalEditScope&) = delete;
    ExternalEditScope& operator=(const ExternalEditScope&) = delete;

private:
    PageRegistry& m_owner;
};

} // namespace PlasmaZones
