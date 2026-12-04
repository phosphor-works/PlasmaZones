// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_decoration_surface_pages.cpp
 * @brief The decoration surface pages, ConfigPages with the decoration
 *        controller as their `shaders` part and the preset stores of the
 *        surface and pointer families as their `presets` and
 *        `pointerPresets` parts.
 *
 * SettingsController makes one ConfigPage for each child of
 * "decorations-surfaces" in pageGroupChildren() and registers each one by its
 * id. These cases pin that the group, the constructor, the registration and
 * the QML agree: an id that the registration names but the group does not
 * have is a null page at startup, and a page whose QML still reads
 * settingsController is not moved.
 */

#include "common/engineruntimenamespace.h"

#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QTest>

#include "controller/settingscontroller.h"
#include "controller/settingscontroller_pagekeys.h"

using namespace PlasmaZones;

namespace {

QString readSource(const QString& path)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/settings/") + path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

/// The (id, QML file, whole call) of each registration of a page of
/// m_decorationSurfacePages, in the order of the file.
struct Registration
{
    QString id;
    QString qmlFile;
    QString call;
};

QList<Registration> registeredPages()
{
    static const QRegularExpression kCall(
        QStringLiteral("regPage\\(m_decorationSurfacePages\\.value\\(QStringLiteral\\(\"([^\"]+)\"\\)\\),"
                       "[^;]*?QStringLiteral\\(\"(pages/[^\"]+\\.qml)\"\\)[^;]*;"));
    const QString src = readSource(QStringLiteral("src/controller/settingscontroller_pageregistration.cpp"));
    QList<Registration> out;
    auto it = kCall.globalMatch(src);
    while (it.hasNext()) {
        const auto m = it.next();
        out.append({m.captured(1), m.captured(2), m.captured(0)});
    }
    return out;
}

QSet<QString> surfaceIds()
{
    return SettingsController::pageGroupChildren().value(QStringLiteral("decorations-surfaces"));
}

} // namespace

class TestDecorationSurfacePages : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// Each surface page is a leaf of the Decorations tree, so the tree keeps
    /// its dirty mark, Reset and Discard. The library pages are not in the
    /// group.
    void ids_areDecorationLeaves()
    {
        const QSet<QString> ids = surfaceIds();
        QCOMPARE(ids,
                 (QSet<QString>{QStringLiteral("decorations-windows"), QStringLiteral("decorations-osds"),
                                QStringLiteral("decorations-popups"), QStringLiteral("decorations-shell"),
                                QStringLiteral("decorations-pointer")}));
        for (const QString& id : ids) {
            QVERIFY2(isDecorationPage(id), qPrintable(id));
        }
    }

    /// The constructor makes a page for each child of the group, so no
    /// registration below gets a null page.
    void constructor_makesAPageForEachChildOfTheGroup()
    {
        const QString src = readSource(QStringLiteral("src/controller/settingscontroller.cpp"));
        static const QRegularExpression kLoop(
            QStringLiteral("for \\(const QString& id : pageGroupChildren\\(\\)\\.value\\(QStringLiteral\\("
                           "\"decorations-surfaces\"\\)\\)\\) \\{\\s*m_decorationSurfacePages\\.insert\\(id,"));
        QVERIFY(kLoop.match(src).hasMatch());
    }

    /// The registration takes exactly the pages of the group, each once, and
    /// each passes the context that the list declares as required.
    void registration_takesEveryPageOfTheGroup()
    {
        const auto pages = registeredPages();
        QSet<QString> registered;
        for (const auto& page : pages) {
            registered.insert(page.id);
            QVERIFY2(page.call.contains(QLatin1String("/*passesContext=*/true")), qPrintable(page.id));
        }
        QCOMPARE(registered, surfaceIds());
        QCOMPARE(pages.size(), surfaceIds().size());
    }

    /// Each page and the list and card components reach the decoration
    /// controller and the presets through the ConfigPage, not through
    /// settingsController.
    void qml_readsTheParts()
    {
        QStringList files;
        for (const auto& page : registeredPages()) {
            files << QStringLiteral("qml/") + page.qmlFile;
        }
        files << QStringLiteral("qml/pages/decoration/DecorationSurfaceCardList.qml")
              << QStringLiteral("qml/pages/decoration/DecorationSurfaceCard.qml");
        for (const QString& file : files) {
            const QString text = readSource(file);
            QVERIFY2(!text.isEmpty(), qPrintable(file));
            QVERIFY2(!text.contains(QLatin1String("settingsController")), qPrintable(file));
        }
        const QString list = readSource(QStringLiteral("qml/pages/decoration/DecorationSurfaceCardList.qml"));
        QVERIFY(list.contains(QLatin1String("bridge: page.controller.parts.shaders")));
        QVERIFY(list.contains(QLatin1String("presets: page.controller.parts.presets")));
        QVERIFY(list.contains(QLatin1String("pointerPresets: page.controller.parts.pointerPresets")));
        const QString card = readSource(QStringLiteral("qml/pages/decoration/DecorationSurfaceCard.qml"));
        QVERIFY(card.contains(QLatin1String("presetBridge: root._isPointer ? root.pointerPresets : root.presets")));
    }
};

QTEST_MAIN(TestDecorationSurfacePages)
#include "test_decoration_surface_pages.moc"
