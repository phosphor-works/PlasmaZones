// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <PhosphorControl/ModuleMetadata.h>

#include <QList>
#include <QLocale>
#include <QString>

namespace PhosphorControl {
class PageRegistry;
class SearchController;
}

namespace PlasmaZones {

/**
 * @brief The labels of the settings pages, from the metadata of the modules
 *        that the app builds in.
 *
 * Each module of the settings app (`placement`, `plasmazones`) has its
 * metadata in settings/modules/<module>.json: its pages with their names and
 * keywords, its sections on the pages of other modules (`Extensions`), and
 * its search entries. The build adds the translations from the catalog of
 * the module (control-module-<module>_<lang>.ts) and puts the result into the
 * app as the resource `:/org/plasmazones/settings/modules/<module>.json`
 * (phosphor_add_control_module_metadata(RESOURCE)).
 *
 * The app registers its pages itself, under their local ids, so a reference
 * `<module>:<page>` names the page `<page>`. A section that a module adds to
 * the page of another module is found at the anchor that is its extension id,
 * and its rows at their own anchors, because the page QML registers those
 * anchors.
 */
class ModuleLabels
{
public:
    /// Reads the metadata of every module for @p locale. A module whose
    /// metadata is missing or not valid is left out with a warning.
    explicit ModuleLabels(const QLocale& locale = QLocale());

    /// The ids of the modules, in the order that the app reads them.
    static const QStringList& moduleIds();

    /// The name of the page @p pageId, or an empty string when no module
    /// declares the page.
    QString pageName(const QString& pageId) const;

    /// The search keywords of the page @p pageId.
    QStringList pageKeywords(const QString& pageId) const;

    /// Adds the page keywords and the search entries of every module to
    /// @p search, for the pages that @p registry has. A build without KDE
    /// Frameworks does not register the workspace pages, so their entries
    /// are left out.
    void seedSearch(PhosphorControl::SearchController* search, const PhosphorControl::PageRegistry& registry) const;

    const QList<PhosphorControl::ModuleMetadata>& modules() const
    {
        return m_modules;
    }

private:
    QList<PhosphorControl::ModuleMetadata> m_modules;
};

} // namespace PlasmaZones
