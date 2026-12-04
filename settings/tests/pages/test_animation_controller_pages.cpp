// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_animation_controller_pages.cpp
 * @brief The animation event pages and Animations > Presets, ConfigPages with
 *        the animations controller as their `shaders` part.
 *
 * SettingsController makes one ConfigPage for each id of
 * animationControllerPageIds() and registers each one by its id. These cases
 * pin that the list, the registration and the QML agree: an id that the
 * registration names but the list does not have is a null page at startup,
 * and a page whose QML still reads settingsController is not moved.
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

/// The (id, QML file) of each registration of a page of
/// m_animationControllerPages, in the order of the file.
QList<std::pair<QString, QString>> registeredPages()
{
    static const QRegularExpression kCall(
        QStringLiteral("regPage\\(m_animationControllerPages\\.value\\(QStringLiteral\\(\"([^\"]+)\"\\)\\),"
                       "[^;]*?QStringLiteral\\(\"(pages/[^\"]+\\.qml)\"\\)"));
    const QString src = readSource(QStringLiteral("src/controller/settingscontroller_pageregistration.cpp"));
    QList<std::pair<QString, QString>> out;
    auto it = kCall.globalMatch(src);
    while (it.hasNext()) {
        const auto m = it.next();
        out.append({m.captured(1), m.captured(2)});
    }
    return out;
}

} // namespace

class TestAnimationControllerPages : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// Each id is a leaf of the Animations tree, so the tree keeps its dirty
    /// mark, Reset and Discard. The pages with page data or a part of their
    /// own are not in the list.
    void ids_areAnimationLeaves()
    {
        const QStringList& ids = animationControllerPageIds();
        QCOMPARE(ids.size(), 12);
        QCOMPARE(QSet<QString>(ids.cbegin(), ids.cend()).size(), ids.size());
        for (const QString& id : ids) {
            QVERIFY2(isAnimationPage(id), qPrintable(id));
        }
        for (const char* other :
             {"animations-general", "animations-simple", "animations-motionsets", "animations-shaders"}) {
            QVERIFY2(!ids.contains(QLatin1String(other)), other);
        }
    }

    /// The registration takes exactly the pages of the list, so no
    /// registration gets a null page.
    void registration_takesEveryPageOfTheList()
    {
        const auto pages = registeredPages();
        QSet<QString> registered;
        for (const auto& page : pages) {
            registered.insert(page.first);
        }
        const QStringList& ids = animationControllerPageIds();
        QCOMPARE(registered, QSet<QString>(ids.cbegin(), ids.cend()));
        QCOMPARE(pages.size(), ids.size());
    }

    /// Each page and the components of the event cards reach the controller
    /// through the ConfigPage, not through settingsController.
    void qml_readsTheParts()
    {
        QStringList files;
        for (const auto& page : registeredPages()) {
            files << QStringLiteral("qml/") + page.second;
        }
        for (const char* component :
             {"AnimationEventCardList.qml", "AnimationEventCard.qml", "AnimationEventCardWriters.qml",
              "AnimationEventCardShaderIo.qml", "AnimationEventCardBanners.qml", "AnimationsSimplePage.qml",
              "AnimationProfileEditor.qml", "CurveEditorDialog.qml"}) {
            files << QStringLiteral("qml/pages/animations/") + QLatin1String(component);
        }
        for (const QString& file : files) {
            const QString text = readSource(file);
            QVERIFY2(!text.isEmpty(), qPrintable(file));
            QVERIFY2(!text.contains(QLatin1String("settingsController")), qPrintable(file));
        }
        const QString list = readSource(QStringLiteral("qml/pages/animations/AnimationEventCardList.qml"));
        QVERIFY(list.contains(QLatin1String("shaders: page.controller.parts.shaders")));
        QVERIFY(list.contains(QLatin1String("presets: page.controller.parts.presets")));
        // The profile editor and its curve dialog take the animations
        // controller from their host, and the timing card gives it from the
        // `shaders` part of its page.
        const QString card = readSource(QStringLiteral("qml/pages/animations/AnimationEventCard.qml"));
        QVERIFY(card.contains(QLatin1String("animations: root.shaders")));
        const QString timing = readSource(QStringLiteral("qml/components/GlobalTimingDefaultsCard.qml"));
        QVERIFY(timing.contains(QLatin1String("animations: card.controller.parts.shaders")));
        QVERIFY(!timing.contains(QLatin1String("settingsController")));
    }
};

QTEST_MAIN(TestAnimationControllerPages)
#include "test_animation_controller_pages.moc"
