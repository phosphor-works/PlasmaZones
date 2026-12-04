// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_layout_library_parts.cpp
 * @brief The three library pages and the layout context menu read the layout
 *        library as parts, not from settingsController.
 *
 * LayoutLibrary forwards to LayoutStore and AlgorithmService, and
 * AlgorithmCatalog reads AlgorithmService (test_placement_order covers the
 * order part). These cases drive them over the real services. They also check that each QML call on a part names
 * a real invokable or signal of that part, that the controller wires the
 * parts and registers the pages with passesContext, and that the layout QML
 * no longer reads settingsController.
 */

#include <QDir>
#include <QFile>
#include <QMetaMethod>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSet>
#include <QSignalSpy>
#include <QTest>

#include "common/engineruntimenamespace.h"
#include "helpers/IsolatedConfigGuard.h"
#include "pages/algorithmcatalog.h"
#include "pages/layoutlibrary.h"
#include "pages/placementorder.h"
#include "services/algorithmservice.h"
#include "services/layoutstore.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Constants.h>
#include <PhosphorEngineRuntime/LayoutBundleBuilder.h>
#include <PhosphorEngineRuntime/Settings.h>
#include <PhosphorLayoutApi/LayoutSourceBundle.h>
#include <PhosphorTiles/AlgorithmRegistry.h>
#include <PhosphorTiles/ScriptedAlgorithmLoader.h>
#include <PhosphorRules/RuleStore.h>
#include <PhosphorZones/LayoutRegistry.h>
#include <PhosphorZones/ScrollingTemplateStore.h>

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

namespace {

QString readSource(const QString& relativePath)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/") + relativePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

QString stripComments(QString text)
{
    static const QRegularExpression block(QStringLiteral("/\\*.*?\\*/"),
                                          QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression line(QStringLiteral("(?<![:\"'])//[^\\n]*"));
    return text.remove(block).remove(line);
}

QSet<QByteArray> memberNames(const QMetaObject& meta)
{
    QSet<QByteArray> names;
    for (int i = meta.methodOffset(); i < meta.methodCount(); ++i) {
        names.insert(meta.method(i).name());
    }
    for (int i = meta.propertyOffset(); i < meta.propertyCount(); ++i) {
        names.insert(meta.property(i).name());
    }
    return names;
}

/// The names that @p text calls or reads on a receiver that ends in
/// @p receiver (for example `library` matches `root.library.editLayout(`).
QSet<QString> namesOn(const QString& text, const QString& receiver)
{
    QSet<QString> names;
    const QRegularExpression re(QStringLiteral("\\b%1\\.([A-Za-z_][A-Za-z0-9_]*)").arg(receiver));
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        names.insert(it.next().captured(1));
    }
    return names;
}

/// The `function onXxx` handler names of the Connections blocks of @p text
/// whose target is @p target, as signal names.
QSet<QString> handlersFor(const QString& text, const QString& target)
{
    QSet<QString> signalNames;
    static const QRegularExpression block(QStringLiteral("Connections \\{(.*?)\\n    \\}"),
                                          QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression handler(QStringLiteral("function on([A-Z][A-Za-z0-9_]*)\\("));
    auto it = block.globalMatch(text);
    while (it.hasNext()) {
        const QString body = it.next().captured(1);
        if (!body.contains(QStringLiteral("target: ") + target)) {
            continue;
        }
        auto h = handler.globalMatch(body);
        while (h.hasNext()) {
            QString name = h.next().captured(1);
            name[0] = name[0].toLower();
            signalNames.insert(name);
        }
    }
    return signalNames;
}

/// The two services that the library forwards to, over the in-process
/// registries as SettingsController builds them. Construct inside an
/// IsolatedConfigGuard.
struct Services
{
    Settings settings;
    PhosphorTiles::AlgorithmRegistry algorithmRegistry{nullptr};
    PhosphorTiles::ScriptedAlgorithmLoader loader{scriptedAlgorithmSubdir(), &algorithmRegistry};
    PhosphorZones::ScrollingTemplateStore templates{ConfigDefaults::scrollingTemplatesSubdir()};
    PhosphorRules::RuleStore rules{ConfigDefaults::rulesFilePath()};
    PhosphorZones::LayoutRegistry layouts{&rules, ConfigDefaults::layoutsSubdir()};
    PhosphorLayout::LayoutSourceBundle sources;
    AlgorithmService algorithms{settings, algorithmRegistry, loader};
    LayoutStore store{layouts, sources, templates};

    Services()
    {
        PhosphorEngineRuntime::buildStandardLayoutSourceBundle(sources, &layouts, &algorithmRegistry, &templates);
        layouts.setScrollingTemplateStore(&templates);
    }
};

const QStringList& layoutQmlFiles()
{
    static const QStringList kFiles{
        QStringLiteral("settings/qml/pages/layouts/LayoutBrowserPage.qml"),
        QStringLiteral("settings/qml/pages/layouts/LayoutContextMenu.qml"),
        QStringLiteral("settings/qml/pages/layouts/LayoutFilterBar.qml"),
        QStringLiteral("settings/qml/pages/layouts/LayoutGridDelegate.qml"),
        QStringLiteral("settings/qml/pages/layouts/LayoutManageCard.qml"),
        QStringLiteral("settings/qml/pages/layouts/NewLayoutDialog.qml"),
        QStringLiteral("settings/qml/pages/tiling/NewAlgorithmDialog.qml"),
        QStringLiteral("settings/qml/Main.qml"),
    };
    return kFiles;
}

} // namespace

class TestLayoutLibraryParts : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// The library forwards the signals of the two services, and an action
    /// reaches the service that owns it.
    void library_forwardsTheServices()
    {
        IsolatedConfigGuard guard;
        Services s;
        LayoutLibrary library(s.store, s.algorithms);
        QSignalSpy kzones(&library, &LayoutLibrary::kzonesImportFinished);
        QSignalSpy added(&library, &LayoutLibrary::layoutAdded);
        QSignalSpy layoutFailed(&library, &LayoutLibrary::layoutOperationFailed);
        QSignalSpy algorithmFailed(&library, &LayoutLibrary::algorithmOperationFailed);
        QSignalSpy created(&library, &LayoutLibrary::algorithmCreated);

        // The KZones import refuses the path and reports through the store.
        QCOMPARE(library.importFromKZonesFile(QStringLiteral("../k.json")), 0);
        QCOMPARE(kzones.count(), 1);
        // The algorithm import refuses the path and reports through the
        // service, once.
        QVERIFY(!library.importAlgorithm(QStringLiteral("../a.luau")));
        QVERIFY(!library.exportAlgorithm(QStringLiteral("bsp"), QStringLiteral("~/a.luau")));
        QCOMPARE(algorithmFailed.count(), 2);

        Q_EMIT s.store.layoutAdded(QStringLiteral("x"));
        Q_EMIT s.store.operationFailed(QStringLiteral("no"));
        Q_EMIT s.algorithms.algorithmCreated(QStringLiteral("spiral"));
        QCOMPARE(added.count(), 1);
        QCOMPARE(layoutFailed.count(), 1);
        QCOMPARE(created.count(), 1);
    }

    void library_namesTheLibraryPages()
    {
        IsolatedConfigGuard guard;
        Services s;
        LayoutLibrary library(s.store, s.algorithms);
        for (const char* page : {"snapping-layouts", "tiling-library", "scrolling-templates"}) {
            QVERIFY2(library.isLibraryPage(QLatin1String(page)), page);
        }
        QVERIFY(!library.isLibraryPage(QStringLiteral("general")));
    }

    void library_algorithmIdFromLayoutId()
    {
        QCOMPARE(LayoutLibrary::algorithmIdFromLayoutId(QStringLiteral("autotile:bsp")), QStringLiteral("bsp"));
        QCOMPARE(LayoutLibrary::algorithmIdFromLayoutId(QStringLiteral("1234-uuid")), QStringLiteral("1234-uuid"));
    }

    /// The catalog reads the service's list and forwards its change signal.
    void algorithms_readTheService()
    {
        IsolatedConfigGuard guard;
        Services s;
        AlgorithmCatalog catalog(s.algorithms);
        QCOMPARE(catalog.availableAlgorithms(), s.algorithms.availableAlgorithms());
        QSignalSpy changed(&catalog, &AlgorithmCatalog::availableAlgorithmsChanged);
        Q_EMIT s.algorithms.availableAlgorithmsChanged();
        QCOMPARE(changed.count(), 1);
    }

    /// The layout QML reads no settingsController, and every name that it
    /// reads or calls on a part is a member of that part.
    void qml_callsOnlyRealMembers()
    {
        const QSet<QByteArray> library = memberNames(LayoutLibrary::staticMetaObject);
        const QSet<QByteArray> algorithms = memberNames(AlgorithmCatalog::staticMetaObject);
        const QSet<QByteArray> order = memberNames(PlacementOrder::staticMetaObject);
        int checked = 0;
        for (const QString& path : layoutQmlFiles()) {
            const QString text = stripComments(readSource(path));
            QVERIFY2(!text.isEmpty(), qPrintable(path));
            QVERIFY2(!text.contains(QStringLiteral("settingsController")), qPrintable(path));
            const QList<std::pair<QString, const QSet<QByteArray>*>> receivers{
                {QStringLiteral("library"), &library},
                {QStringLiteral("layoutLibrary"), &library},
                {QStringLiteral("algorithms"), &algorithms},
                {QStringLiteral("order"), &order},
            };
            for (const auto& [receiver, members] : receivers) {
                for (const QString& name : namesOn(text, receiver)) {
                    QVERIFY2(members->contains(name.toUtf8()),
                             qPrintable(QStringLiteral("%1: %2.%3 is no member").arg(path, receiver, name)));
                    ++checked;
                }
                QString target = QStringLiteral("root.") + receiver;
                if (receiver == QLatin1String("layoutLibrary")) {
                    target = QStringLiteral("window.layoutLibrary");
                }
                for (const QString& signalName : handlersFor(text, target)) {
                    QVERIFY2(members->contains(signalName.toUtf8()),
                             qPrintable(QStringLiteral("%1: no signal %2 on %3").arg(path, signalName, receiver)));
                    ++checked;
                }
            }
        }
        // The pages call about 30 names on the parts. A collapse means the
        // scrape broke, not that the calls went away.
        QVERIFY2(checked >= 30, qPrintable(QString::number(checked)));
    }

    /// SettingsController builds the parts over the services, gives the
    /// shell the library and the scope, and registers the three pages with
    /// passesContext.
    void controller_wiresThePages()
    {
        const QString ctor = readSource(QStringLiteral("settings/src/controller/settingscontroller.cpp"));
        QVERIFY(ctor.contains(QStringLiteral("new LayoutLibrary(*m_layoutStore, *m_algorithmService, this)")));
        QVERIFY(ctor.contains(QStringLiteral("new AlgorithmCatalog(*m_algorithmService, this)")));
        // Save reports a failed assignment apply through the library too.
        QVERIFY(ctor.contains(QStringLiteral("&SettingsController::layoutOperationFailed, m_layoutLibrary")));
        for (const char* name : {"catalog", "library", "algorithms", "order"}) {
            QVERIFY2(ctor.contains(QStringLiteral("{QStringLiteral(\"%1\"), part(").arg(QLatin1String(name))), name);
        }
        for (const char* mode : {"m_snappingOrder", "m_tilingOrder", "m_scrollingOrder"}) {
            QVERIFY2(ctor.contains(QLatin1String(mode) + QStringLiteral(");")), mode);
        }

        const QString reg =
            readSource(QStringLiteral("settings/src/controller/settingscontroller_pageregistration.cpp"));
        for (const char* member : {"m_snappingLayoutsPage", "m_tilingLibraryPage", "m_scrollingTemplatesPage"}) {
            const int at = reg.indexOf(QStringLiteral("regPage(%1, ").arg(QLatin1String(member)));
            QVERIFY2(at >= 0, member);
            const int end = reg.indexOf(QLatin1Char(';'), at);
            QVERIFY2(reg.mid(at, end - at).contains(QStringLiteral("/*passesContext=*/true")), member);
        }

        const QString mainCpp = readSource(QStringLiteral("settings/src/main.cpp"));
        QVERIFY(mainCpp.contains(QStringLiteral("{QStringLiteral(\"layoutLibrary\"), ")));
        QVERIFY(mainCpp.contains(QStringLiteral("{QStringLiteral(\"scope\"), ")));
        const QString mainQml = readSource(QStringLiteral("settings/qml/Main.qml"));
        QVERIFY(mainQml.contains(QStringLiteral("required property QtObject layoutLibrary")));
        QVERIFY(mainQml.contains(QStringLiteral("required property QtObject scope")));
        QVERIFY(mainQml.contains(QStringLiteral("library: window.layoutLibrary")));
        QVERIFY(mainQml.contains(QStringLiteral("edits: window.appState.edits")));
    }

    /// The browser page takes its controller and reads the four parts.
    void page_readsItsParts()
    {
        const QString text = readSource(QStringLiteral("settings/qml/pages/layouts/LayoutBrowserPage.qml"));
        QVERIFY(text.contains(QStringLiteral("required property QtObject controller")));
        QVERIFY(text.contains(QStringLiteral("required property ApplicationController settingsApp")));
        for (const char* name : {"catalog", "library", "algorithms", "order"}) {
            QVERIFY2(text.contains(QStringLiteral("controller.parts.%1").arg(QLatin1String(name))), name);
        }
        QVERIFY(text.contains(QStringLiteral("target: root.catalog")));
    }
};

QTEST_MAIN(TestLayoutLibraryParts)
#include "test_layout_library_parts.moc"
