// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

namespace PhosphorControl {
class PageRegistry;
class SearchController;
}

namespace PlasmaZones {

class ModuleLabels;

/**
 * @brief Seed the global search index with what the page registry cannot
 *        give.
 *
 * Page entries come from the registry (title and breadcrumb). The modules add
 * the synonyms of their pages (so "opacity" finds an "Appearance" page) and
 * their section and setting anchors (so "rendering backend" lands on that row
 * and reveals it), from their metadata (ModuleLabels). The app itself adds its
 * actions. Dynamic content (rules, shaders and others) comes separately,
 * through ISearchProvider.
 */
void seedSearchCatalog(PhosphorControl::SearchController* search, const ModuleLabels& labels,
                       const PhosphorControl::PageRegistry& registry);

} // namespace PlasmaZones
