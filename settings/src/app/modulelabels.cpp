// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/modulelabels.h"
#include "common/engineruntimenamespace.h"

#include <PhosphorControl/PageRegistry.h>
#include <PhosphorControl/SearchController.h>
#include <PhosphorControl/SearchEntry.h>
#include <PhosphorEngineRuntime/Logging.h>

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace PlasmaZones {

namespace {

/// The local page id of @p reference, a page of another module written as
/// `<module>:<page>`.
QString localPage(const QString& reference)
{
    const qsizetype colon = reference.indexOf(QLatin1Char(':'));
    return colon < 0 ? reference : reference.mid(colon + 1);
}

} // namespace

const QStringList& ModuleLabels::moduleIds()
{
    static const QStringList ids{QStringLiteral("placement"), QStringLiteral("plasmazones")};
    return ids;
}

ModuleLabels::ModuleLabels(const QLocale& locale)
{
    for (const QString& id : moduleIds()) {
        const QString path = QStringLiteral(":/org/plasmazones/settings/modules/%1.json").arg(id);
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            qCWarning(lcCore) << "ModuleLabels: cannot read the metadata of module" << id << "at" << path;
            continue;
        }
        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
        QStringList errors;
        PhosphorControl::ModuleMetadata metadata;
        if (error.error != QJsonParseError::NoError || !document.isObject()) {
            errors.append(error.errorString());
        } else {
            metadata = PhosphorControl::ModuleMetadata::parse(document.object(), locale, &errors);
        }
        if (!errors.isEmpty()) {
            qCWarning(lcCore) << "ModuleLabels: the metadata of module" << id << "is not valid:" << errors;
            continue;
        }
        m_modules.append(metadata);
    }
}

QString ModuleLabels::pageName(const QString& pageId) const
{
    for (const PhosphorControl::ModuleMetadata& module : m_modules) {
        if (const PhosphorControl::ModulePageMetadata* page = module.page(pageId)) {
            return page->name;
        }
    }
    return QString();
}

QStringList ModuleLabels::pageKeywords(const QString& pageId) const
{
    for (const PhosphorControl::ModuleMetadata& module : m_modules) {
        if (const PhosphorControl::ModulePageMetadata* page = module.page(pageId)) {
            return page->keywords;
        }
    }
    return {};
}

void ModuleLabels::seedSearch(PhosphorControl::SearchController* search,
                              const PhosphorControl::PageRegistry& registry) const
{
    if (search == nullptr) {
        return;
    }
    // SearchController drops an entry on a page that is not registered, or
    // that has no QML (a category), with a warning. A build without KDE
    // Frameworks registers no workspace page, so their entries are left out
    // here, quietly.
    const auto registered = [&registry](const QString& pageId) {
        return registry.hasNavigablePage(pageId);
    };
    for (const PhosphorControl::ModuleMetadata& module : m_modules) {
        for (const PhosphorControl::ModulePageMetadata& page : module.pages) {
            if (!page.keywords.isEmpty() && registry.controller(page.id) != nullptr) {
                search->setPageKeywords(page.id, page.keywords);
            }
        }
        for (const PhosphorControl::ModuleSearchEntryMetadata& item : module.search) {
            QString pageId = item.page;
            if (!item.extension.isEmpty()) {
                const PhosphorControl::ModuleExtensionMetadata* section = module.extension(item.extension);
                pageId = section ? localPage(section->target) : QString();
            }
            if (pageId.isEmpty() || !registered(pageId)) {
                continue;
            }
            PhosphorControl::SearchEntry entry;
            entry.kind = item.section ? PhosphorControl::SearchEntry::Kind::Section
                                      : PhosphorControl::SearchEntry::Kind::Setting;
            entry.pageId = pageId;
            entry.anchor = item.anchor;
            entry.title = item.title;
            entry.keywords = item.keywords;
            entry.advancedOnly = item.advancedOnly;
            search->addEntry(entry);
        }
        // Each section on a page of another module, at its id.
        for (const PhosphorControl::ModuleExtensionMetadata& section : module.extensions) {
            const QString pageId = localPage(section.target);
            if (!registered(pageId)) {
                continue;
            }
            PhosphorControl::SearchEntry entry;
            entry.kind = PhosphorControl::SearchEntry::Kind::Section;
            entry.pageId = pageId;
            entry.anchor = section.id;
            entry.title = section.name;
            entry.keywords = section.keywords;
            search->addEntry(entry);
        }
    }
}

} // namespace PlasmaZones
