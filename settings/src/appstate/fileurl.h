// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <qqmlintegration.h>

namespace PlasmaZones {

/// The local path of a file URL, for the file dialogs of the pages. It is a
/// function with no state, so it is a QML singleton and no page needs an
/// object for it.
class FileUrl : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit FileUrl(QObject* parent = nullptr);

    /// The local path of @p url. Empty when @p url is not a local file.
    /// QUrl::toLocalFile decodes the percent escapes and drops the query and
    /// the fragment, which a string edit in QML does not do.
    Q_INVOKABLE static QString toLocalFile(const QUrl& url);
};

} // namespace PlasmaZones
