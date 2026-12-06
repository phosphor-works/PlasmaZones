// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QJsonArray>
#include <QString>
#include <QVariantList>

namespace PlasmaZones {

/// The release history that the What's New page shows, as plain data. The
/// `whatsNew` slice owns one, and the functions below make it.
struct WhatsNewHistory
{
    /// One map for each release, newest first: version, date, series,
    /// highlights ({kind, text}), notes ({kind, title, paragraphs}, the
    /// announcements first) and unseen.
    QVariantList entries;
    /// The last seen version when the app started. The "new to you" marks
    /// compare against it, so they do not move while the user reads them.
    QString baselineVersion;
    /// The number of entries newer than the baseline.
    int unseenReleaseCount = 0;
    /// The version of the running app. An entry newer than it is left out.
    QString appVersion;
};

/// The history of @p releases (the "releases" array of whatsnew.json) for a
/// user whose last seen version is @p baseline, on the app version
/// @p appVersion. A release newer than the app is left out. An empty
/// @p baseline marks no release as new. The entries are sorted newest first,
/// and the entries whose version does not parse go last.
WhatsNewHistory whatsNewHistory(const QJsonArray& releases, const QString& baseline, const QString& appVersion);

/// The highest version in @p entries that parses, or an empty string.
QString latestWhatsNewVersion(const QVariantList& entries);

/// Whether the newest release of @p entries is newer than @p lastSeen. An
/// empty @p lastSeen counts as unseen, so a first launch shows the page. A
/// newest release above @p appVersion counts as seen.
bool whatsNewHasUnseen(const QVariantList& entries, const QString& lastSeen, const QString& appVersion);

/// The history in the resource :/whatsnew.json, validated against
/// :/schemas/whatsnew.schema.json, for the last seen version stored in the
/// app settings and the version of this build. A missing, broken or invalid
/// file gives an empty history and logs why.
WhatsNewHistory loadWhatsNewHistory();

/// Store @p version as the last seen version in the app settings.
void storeLastSeenWhatsNewVersion(const QString& version);

} // namespace PlasmaZones
