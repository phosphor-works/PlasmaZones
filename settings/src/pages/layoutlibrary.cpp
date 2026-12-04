// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "layoutlibrary.h"

#include <PhosphorLayoutApi/LayoutId.h>

#include <utility>

namespace PlasmaZones {

LayoutLibrary::LayoutLibrary(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

bool LayoutLibrary::createLayout(const QString& name, const QString& type, int aspectRatioClass, bool openInEditor)
{
    return m_access.createLayout ? m_access.createLayout(name, type, aspectRatioClass, openInEditor) : false;
}

void LayoutLibrary::editLayout(const QString& layoutId)
{
    if (m_access.editLayout) {
        m_access.editLayout(layoutId);
    }
}

void LayoutLibrary::editLayoutOnScreen(const QString& layoutId, const QString& screenId)
{
    if (m_access.editLayoutOnScreen) {
        m_access.editLayoutOnScreen(layoutId, screenId);
    }
}

void LayoutLibrary::openLayoutFile(const QString& layoutId)
{
    if (m_access.openLayoutFile) {
        m_access.openLayoutFile(layoutId);
    }
}

void LayoutLibrary::duplicateLayout(const QString& layoutId)
{
    if (m_access.duplicateLayout) {
        m_access.duplicateLayout(layoutId);
    }
}

void LayoutLibrary::deleteLayout(const QString& layoutId)
{
    if (m_access.deleteLayout) {
        m_access.deleteLayout(layoutId);
    }
}

void LayoutLibrary::importLayout(const QString& filePath)
{
    if (m_access.importLayout) {
        m_access.importLayout(filePath);
    }
}

void LayoutLibrary::exportLayout(const QString& layoutId, const QString& filePath)
{
    if (m_access.exportLayout) {
        m_access.exportLayout(layoutId, filePath);
    }
}

void LayoutLibrary::openLayoutsFolder()
{
    if (m_access.openLayoutsFolder) {
        m_access.openLayoutsFolder();
    }
}

bool LayoutLibrary::hasKZonesConfig() const
{
    return m_access.hasKZonesConfig ? m_access.hasKZonesConfig() : false;
}

int LayoutLibrary::importFromKZones()
{
    return m_access.importFromKZones ? m_access.importFromKZones() : 0;
}

int LayoutLibrary::importFromKZonesFile(const QString& filePath)
{
    return m_access.importFromKZonesFile ? m_access.importFromKZonesFile(filePath) : 0;
}

void LayoutLibrary::setHidden(const QString& layoutId, bool hidden)
{
    if (m_access.setHidden) {
        m_access.setHidden(layoutId, hidden);
    }
}

void LayoutLibrary::setAutoAssign(const QString& layoutId, bool enabled)
{
    if (m_access.setAutoAssign) {
        m_access.setAutoAssign(layoutId, enabled);
    }
}

void LayoutLibrary::setAspectRatio(const QString& layoutId, int aspectRatioClass)
{
    if (m_access.setAspectRatio) {
        m_access.setAspectRatio(layoutId, aspectRatioClass);
    }
}

QString LayoutLibrary::createAlgorithm(const QString& name, const QString& baseTemplate,
                                       const QVariantMap& capabilities)
{
    return m_access.createAlgorithm ? m_access.createAlgorithm(name, baseTemplate, capabilities) : QString();
}

void LayoutLibrary::openAlgorithm(const QString& algorithmId)
{
    if (m_access.openAlgorithm) {
        m_access.openAlgorithm(algorithmId);
    }
}

bool LayoutLibrary::duplicateAlgorithm(const QString& algorithmId)
{
    return m_access.duplicateAlgorithm ? m_access.duplicateAlgorithm(algorithmId) : false;
}

bool LayoutLibrary::deleteAlgorithm(const QString& algorithmId)
{
    return m_access.deleteAlgorithm ? m_access.deleteAlgorithm(algorithmId) : false;
}

bool LayoutLibrary::importAlgorithm(const QString& filePath)
{
    return m_access.importAlgorithm ? m_access.importAlgorithm(filePath) : false;
}

bool LayoutLibrary::exportAlgorithm(const QString& algorithmId, const QString& filePath)
{
    return m_access.exportAlgorithm ? m_access.exportAlgorithm(algorithmId, filePath) : false;
}

void LayoutLibrary::openAlgorithmsFolder()
{
    if (m_access.openAlgorithmsFolder) {
        m_access.openAlgorithmsFolder();
    }
}

void LayoutLibrary::editTemplate(const QString& templateId)
{
    if (m_access.editTemplate) {
        m_access.editTemplate(templateId);
    }
}

void LayoutLibrary::openTemplateFile(const QString& templateId)
{
    if (m_access.openTemplateFile) {
        m_access.openTemplateFile(templateId);
    }
}

void LayoutLibrary::duplicateTemplate(const QString& templateId)
{
    if (m_access.duplicateTemplate) {
        m_access.duplicateTemplate(templateId);
    }
}

void LayoutLibrary::deleteTemplate(const QString& templateId)
{
    if (m_access.deleteTemplate) {
        m_access.deleteTemplate(templateId);
    }
}

void LayoutLibrary::importTemplate(const QString& filePath)
{
    if (m_access.importTemplate) {
        m_access.importTemplate(filePath);
    }
}

void LayoutLibrary::exportTemplate(const QString& templateId, const QString& filePath)
{
    if (m_access.exportTemplate) {
        m_access.exportTemplate(templateId, filePath);
    }
}

void LayoutLibrary::openTemplatesFolder()
{
    if (m_access.openTemplatesFolder) {
        m_access.openTemplatesFolder();
    }
}

QString LayoutLibrary::algorithmIdFromLayoutId(const QString& layoutId)
{
    return PhosphorLayout::LayoutId::isAutotile(layoutId) ? PhosphorLayout::LayoutId::extractAlgorithmId(layoutId)
                                                          : layoutId;
}

bool LayoutLibrary::isLibraryPage(const QString& pageId) const
{
    return m_access.isLibraryPage ? m_access.isLibraryPage(pageId) : false;
}

} // namespace PlasmaZones
