// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fileurl.h"

namespace PlasmaZones {

FileUrl::FileUrl(QObject* parent)
    : QObject(parent)
{
}

QString FileUrl::toLocalFile(const QUrl& url)
{
    return url.toLocalFile();
}

} // namespace PlasmaZones
