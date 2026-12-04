// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_layout_library_parts.cpp
 * @brief The three library pages and the layout context menu read the layout
 *        library as parts, not from settingsController.
 *
 * LayoutLibrary, AlgorithmCatalog and the effective order of PlacementOrder
 * forward to the functions that SettingsController gives them. These cases
 * drive them with fakes. They also check that each QML call on a part names
 * a real invokable or signal of that part, that the controller wires the
 * parts and registers the pages with passesContext, and that the layout QML
 * no longer reads settingsController.
 */

#include <QDir>
#include <QFile>
#include <QMetaMethod>
#include <QRegularExpression>
#include <QSet>
#include <QTest>

#include "pages/algorithmcatalog.h"
#include "pages/layoutlibrary.h"
#include "pages/placementorder.h"

using namespace PlasmaZones;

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
    void library_forwardsEachAction()
    {
        QStringList calls;
        LayoutLibrary::Access access;
        access.createLayout = [&calls](const QString& name, const QString& type, int aspect, bool open) {
            calls << QStringLiteral("create %1 %2 %3 %4").arg(name, type).arg(aspect).arg(open);
            return true;
        };
        access.setHidden = [&calls](const QString& id, bool hidden) {
            calls << QStringLiteral("hidden %1 %2").arg(id).arg(hidden);
        };
        access.importFromKZonesFile = [&calls](const QString& path) {
            calls << QStringLiteral("kzones %1").arg(path);
            return 3;
        };
        access.createAlgorithm = [](const QString& name, const QString&, const QVariantMap&) {
            return name + QStringLiteral("-id");
        };
        access.exportTemplate = [&calls](const QString& id, const QString& path) {
            calls << QStringLiteral("export %1 %2").arg(id, path);
        };
        access.isLibraryPage = [](const QString& page) {
            return page == QLatin1String("tiling-library");
        };
        LayoutLibrary library(std::move(access));

        QVERIFY(library.createLayout(QStringLiteral("Grid"), QStringLiteral("grid"), 2, true));
        library.setHidden(QStringLiteral("a"), true);
        QCOMPARE(library.importFromKZonesFile(QStringLiteral("/k.json")), 3);
        QCOMPARE(library.createAlgorithm(QStringLiteral("spiral"), QString(), {}), QStringLiteral("spiral-id"));
        library.exportTemplate(QStringLiteral("t"), QStringLiteral("/t.json"));
        QCOMPARE(calls,
                 (QStringList{QStringLiteral("create Grid grid 2 1"), QStringLiteral("hidden a 1"),
                              QStringLiteral("kzones /k.json"), QStringLiteral("export t /t.json")}));
        QVERIFY(library.isLibraryPage(QStringLiteral("tiling-library")));
        QVERIFY(!library.isLibraryPage(QStringLiteral("general")));
    }

    /// A missing action is a no-op that returns the default value.
    void library_missingActionsGiveDefaults()
    {
        LayoutLibrary library({});
        QVERIFY(!library.createLayout(QStringLiteral("x"), QString(), 0, false));
        QVERIFY(!library.hasKZonesConfig());
        QCOMPARE(library.importFromKZones(), 0);
        QCOMPARE(library.createAlgorithm(QStringLiteral("x"), QString(), {}), QString());
        QVERIFY(!library.importAlgorithm(QStringLiteral("/a.luau")));
        QVERIFY(!library.isLibraryPage(QStringLiteral("snapping-layouts")));
        library.editLayout(QStringLiteral("a"));
        library.openTemplatesFolder();
    }

    void library_algorithmIdFromLayoutId()
    {
        QCOMPARE(LayoutLibrary::algorithmIdFromLayoutId(QStringLiteral("autotile:bsp")), QStringLiteral("bsp"));
        QCOMPARE(LayoutLibrary::algorithmIdFromLayoutId(QStringLiteral("1234-uuid")), QStringLiteral("1234-uuid"));
    }

    void algorithms_forwardTheListAndThePreview()
    {
        const QVariantList list{QVariantMap{{QStringLiteral("id"), QStringLiteral("bsp")}}};
        AlgorithmCatalog catalog({.available =
                                      [list] {
                                          return list;
                                      },
                                  .preview =
                                      [](const QString& id, int windows, double, int, const QVariantMap&) {
                                          return QVariantList{id, windows};
                                      }});
        QCOMPARE(catalog.availableAlgorithms(), list);
        QCOMPARE(catalog.generateAlgorithmPreview(QStringLiteral("bsp"), 4, 0.5, 1, {}),
                 (QVariantList{QStringLiteral("bsp"), 4}));
        AlgorithmCatalog empty({});
        QCOMPARE(empty.availableAlgorithms(), QVariantList());
        QCOMPARE(empty.generateAlgorithmPreview(QStringLiteral("bsp"), 4, 0.5, 1, {}), QVariantList());
    }

    void order_forwardsTheEffectiveOrder()
    {
        PlacementOrder::Access access;
        access.effectiveOrder = [] {
            return QStringList{QStringLiteral("b"), QStringLiteral("a")};
        };
        PlacementOrder order(std::move(access));
        QCOMPARE(order.effectiveOrder(), (QStringList{QStringLiteral("b"), QStringLiteral("a")}));
        PlacementOrder none({});
        QCOMPARE(none.effectiveOrder(), QStringList());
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

    /// SettingsController builds the parts, forwards their signals, gives the
    /// shell the library and the scope, and registers the three pages with
    /// passesContext.
    void controller_wiresThePages()
    {
        const QString ctor = readSource(QStringLiteral("settings/src/controller/settingscontroller.cpp"));
        for (const char* signalName : {"layoutAdded", "kzonesImportFinished", "algorithmCreated",
                                       "algorithmOperationFailed", "layoutOperationFailed"}) {
            const QString needle =
                QStringLiteral("&SettingsController::%1, m_layoutLibrary").arg(QLatin1String(signalName));
            QVERIFY2(ctor.contains(needle), signalName);
        }
        QVERIFY(ctor.contains(QStringLiteral("&SettingsController::availableAlgorithmsChanged, m_algorithmCatalog")));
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
