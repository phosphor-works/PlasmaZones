// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

#include <functional>

namespace PlasmaZones {

/// The actions on the stores of the layout library pages: snapping layouts,
/// tiling algorithms and scrolling templates. Create, edit, duplicate,
/// import, export, delete, and the per-layout flags. It is the `library` part
/// of the three library pages, and Main gives it to the layout context menu.
///
/// It holds no data. The layout list is the `catalog` part, the order of each
/// mode is its `order` part, and the algorithm list is the `algorithms` part.
/// It takes its actions as functions, so it does not depend on
/// SettingsController and a test can give fakes. The owner emits the signals.
class LayoutLibrary : public QObject
{
    Q_OBJECT

public:
    struct Access
    {
        // Snapping layouts.
        std::function<bool(const QString&, const QString&, int, bool)> createLayout;
        std::function<void(const QString&)> editLayout;
        std::function<void(const QString&, const QString&)> editLayoutOnScreen;
        std::function<void(const QString&)> openLayoutFile;
        std::function<void(const QString&)> duplicateLayout;
        std::function<void(const QString&)> deleteLayout;
        std::function<void(const QString&)> importLayout;
        std::function<void(const QString&, const QString&)> exportLayout;
        std::function<void()> openLayoutsFolder;
        std::function<bool()> hasKZonesConfig;
        std::function<int()> importFromKZones;
        std::function<int(const QString&)> importFromKZonesFile;
        std::function<void(const QString&, bool)> setHidden;
        std::function<void(const QString&, bool)> setAutoAssign;
        std::function<void(const QString&, int)> setAspectRatio;
        // Tiling algorithms.
        std::function<QString(const QString&, const QString&, const QVariantMap&)> createAlgorithm;
        std::function<void(const QString&)> openAlgorithm;
        std::function<bool(const QString&)> duplicateAlgorithm;
        std::function<bool(const QString&)> deleteAlgorithm;
        std::function<bool(const QString&)> importAlgorithm;
        std::function<bool(const QString&, const QString&)> exportAlgorithm;
        std::function<void()> openAlgorithmsFolder;
        // Scrolling templates.
        std::function<void(const QString&)> editTemplate;
        std::function<void(const QString&)> openTemplateFile;
        std::function<void(const QString&)> duplicateTemplate;
        std::function<void(const QString&)> deleteTemplate;
        std::function<void(const QString&)> importTemplate;
        std::function<void(const QString&, const QString&)> exportTemplate;
        std::function<void()> openTemplatesFolder;
        /// The predicate that names the three library pages.
        std::function<bool(const QString&)> isLibraryPage;
    };

    explicit LayoutLibrary(Access access, QObject* parent = nullptr);

    Q_INVOKABLE bool createLayout(const QString& name, const QString& type, int aspectRatioClass, bool openInEditor);
    Q_INVOKABLE void editLayout(const QString& layoutId);
    Q_INVOKABLE void editLayoutOnScreen(const QString& layoutId, const QString& screenId);
    Q_INVOKABLE void openLayoutFile(const QString& layoutId);
    Q_INVOKABLE void duplicateLayout(const QString& layoutId);
    Q_INVOKABLE void deleteLayout(const QString& layoutId);
    Q_INVOKABLE void importLayout(const QString& filePath);
    Q_INVOKABLE void exportLayout(const QString& layoutId, const QString& filePath);
    Q_INVOKABLE void openLayoutsFolder();
    Q_INVOKABLE bool hasKZonesConfig() const;
    Q_INVOKABLE int importFromKZones();
    Q_INVOKABLE int importFromKZonesFile(const QString& filePath);
    Q_INVOKABLE void setHidden(const QString& layoutId, bool hidden);
    Q_INVOKABLE void setAutoAssign(const QString& layoutId, bool enabled);
    Q_INVOKABLE void setAspectRatio(const QString& layoutId, int aspectRatioClass);

    Q_INVOKABLE QString createAlgorithm(const QString& name, const QString& baseTemplate,
                                        const QVariantMap& capabilities);
    Q_INVOKABLE void openAlgorithm(const QString& algorithmId);
    Q_INVOKABLE bool duplicateAlgorithm(const QString& algorithmId);
    Q_INVOKABLE bool deleteAlgorithm(const QString& algorithmId);
    Q_INVOKABLE bool importAlgorithm(const QString& filePath);
    Q_INVOKABLE bool exportAlgorithm(const QString& algorithmId, const QString& filePath);
    Q_INVOKABLE void openAlgorithmsFolder();
    /// The algorithm id in a layout id of the form "autotile:<id>".
    Q_INVOKABLE static QString algorithmIdFromLayoutId(const QString& layoutId);
    /// True for the id of one of the three library pages.
    Q_INVOKABLE bool isLibraryPage(const QString& pageId) const;

    Q_INVOKABLE void editTemplate(const QString& templateId);
    Q_INVOKABLE void openTemplateFile(const QString& templateId);
    Q_INVOKABLE void duplicateTemplate(const QString& templateId);
    Q_INVOKABLE void deleteTemplate(const QString& templateId);
    Q_INVOKABLE void importTemplate(const QString& filePath);
    Q_INVOKABLE void exportTemplate(const QString& templateId, const QString& filePath);
    Q_INVOKABLE void openTemplatesFolder();

Q_SIGNALS:
    /// A layout or template with @p layoutId was created, imported or
    /// duplicated.
    void layoutAdded(const QString& layoutId);
    /// The KZones import ended. @p message is the text to show.
    void kzonesImportFinished(int count, const QString& message);
    /// The algorithm registry loaded the new algorithm @p algorithmId.
    void algorithmCreated(const QString& algorithmId);
    void algorithmOperationFailed(const QString& reason);
    void layoutOperationFailed(const QString& reason);

private:
    Access m_access;
};

} // namespace PlasmaZones
