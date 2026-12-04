// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_rules_page_parts.cpp
 * @brief The Rules page reads its catalogs and helpers as the parts of its
 *        page object (RuleController), not from settingsController.
 *
 * RunningWindows and the refresh action of ScreenAssignments forward to the
 * functions that SettingsController gives them. These cases drive them with
 * fakes, and check that the controller gives the page each part, that the
 * page is registered with passesContext, and that the page QML and its window
 * picker read only the parts.
 */

#include <QFile>
#include <QMetaMethod>
#include <QSignalSpy>
#include <QTest>

#include "pages/runningwindows.h"
#include "pages/screenassignments.h"

using namespace PlasmaZones;

namespace {

QString readSource(const char* relativePath)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/") + QLatin1String(relativePath));
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

bool hasSignal(const QMetaObject& meta, const QByteArray& name)
{
    for (int i = meta.methodOffset(); i < meta.methodCount(); ++i) {
        if (meta.method(i).methodType() == QMetaMethod::Signal && meta.method(i).name() == name) {
            return true;
        }
    }
    return false;
}

const QStringList& partNames()
{
    static const QStringList kNames{
        QStringLiteral("catalog"),          QStringLiteral("scope"),
        QStringLiteral("assignments"),      QStringLiteral("workspaces"),
        QStringLiteral("animationPresets"), QStringLiteral("overlayPresets"),
        QStringLiteral("surfacePresets"),   QStringLiteral("animations"),
        QStringLiteral("overlays"),         QStringLiteral("decorations"),
        QStringLiteral("tuning"),           QStringLiteral("runningWindows"),
    };
    return kNames;
}

} // namespace

class TestRulesPageParts : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void runningWindows_forwardsTheReadAndTheRequest()
    {
        int requests = 0;
        const QVariantList windows{QVariantMap{{QStringLiteral("windowClass"), QStringLiteral("org.kde.dolphin")}}};
        RunningWindows part({.cached =
                                 [windows] {
                                     return windows;
                                 },
                             .request =
                                 [&requests] {
                                     ++requests;
                                 }});
        QCOMPARE(part.cached(), windows);
        part.request();
        part.request();
        QCOMPARE(requests, 2);

        RunningWindows empty({});
        QCOMPARE(empty.cached(), QVariantList());
        empty.request();
    }

    void assignments_scheduleRefreshForwards()
    {
        int refreshes = 0;
        ScreenAssignments::Access access;
        access.scheduleRefresh = [&refreshes] {
            ++refreshes;
        };
        ScreenAssignments part(std::move(access));
        part.scheduleRefresh();
        QCOMPARE(refreshes, 1);
        ScreenAssignments none({});
        none.scheduleRefresh();
    }

    /// The window picker listens to the two signals of the part.
    void windowPicker_handlersNameRealSignals()
    {
        const QString text = readSource("settings/qml/dialogs/WindowPickerDialog.qml");
        QVERIFY(!text.isEmpty());
        QVERIFY(!text.contains(QStringLiteral("settingsController")));
        QVERIFY(text.contains(QStringLiteral("required property QtObject runningWindows")));
        QVERIFY(text.contains(QStringLiteral("function onAvailable(windows)")));
        QVERIFY(text.contains(QStringLiteral("function onTimedOut()")));
        QVERIFY(hasSignal(RunningWindows::staticMetaObject, "available"));
        QVERIFY(hasSignal(RunningWindows::staticMetaObject, "timedOut"));
        QVERIFY(text.contains(QStringLiteral("target: dialog.runningWindows")));
    }

    /// SettingsController gives RuleController each part, forwards the
    /// running-window signals, and registers the page with passesContext.
    void controller_givesThePartsAndRegistersThePage()
    {
        const QString ctor = readSource("settings/src/controller/settingscontroller.cpp");
        QVERIFY(ctor.contains(QStringLiteral("m_rulesPage->setParts(")));
        for (const QString& name : partNames()) {
            QVERIFY2(ctor.contains(QStringLiteral("{QStringLiteral(\"") + name + QStringLiteral("\"), part(")),
                     qPrintable(name));
        }
        QVERIFY(
            ctor.contains(QStringLiteral("&SettingsController::runningWindowsAvailable, m_runningWindows, "
                                         "&RunningWindows::available")));
        QVERIFY(
            ctor.contains(QStringLiteral("&SettingsController::runningWindowsTimedOut, m_runningWindows, "
                                         "&RunningWindows::timedOut")));
        QVERIFY(ctor.contains(QStringLiteral("assignments.scheduleRefresh = ")));

        const QString reg = readSource("settings/src/controller/settingscontroller_pageregistration.cpp");
        const int at = reg.indexOf(QStringLiteral("regPage(m_rulesPage, "));
        QVERIFY(at >= 0);
        const int end = reg.indexOf(QStringLiteral(";"), at);
        QVERIFY(reg.mid(at, end - at).contains(QStringLiteral("/*passesContext=*/true")));

        const QString header = readSource("settings/src/rules/rulecontroller.h");
        QVERIFY(header.contains(QStringLiteral("Q_PROPERTY(QVariantMap parts READ parts CONSTANT)")));
    }

    /// The page takes its controller and settingsApp, and reads each part
    /// that the controller gives it and nothing from settingsController.
    void page_readsItsParts()
    {
        const QString text = readSource("settings/qml/pages/rules/RulesPage.qml");
        QVERIFY(!text.isEmpty());
        QVERIFY(!text.contains(QStringLiteral("settingsController")));
        QVERIFY(text.contains(QStringLiteral("required property QtObject controller")));
        QVERIFY(text.contains(QStringLiteral("required property ApplicationController settingsApp")));
        for (const QString& name : {QStringLiteral("catalog"), QStringLiteral("scope"), QStringLiteral("assignments"),
                                    QStringLiteral("workspaces")}) {
            QVERIFY2(text.contains(QStringLiteral("controller.parts.") + name), qPrintable(name));
        }
        for (const QString& name :
             {QStringLiteral("animationPresets"), QStringLiteral("overlayPresets"), QStringLiteral("surfacePresets"),
              QStringLiteral("animations"), QStringLiteral("overlays"), QStringLiteral("decorations"),
              QStringLiteral("tuning"), QStringLiteral("runningWindows")}) {
            QVERIFY2(text.contains(QStringLiteral("page.controller.parts.") + name), qPrintable(name));
        }
        QVERIFY(text.contains(QStringLiteral("target: page.catalog")));
        QVERIFY(text.contains(QStringLiteral("target: page.scope")));
        QVERIFY(text.contains(QStringLiteral("page.assignments.scheduleRefresh()")));
    }
};

QTEST_MAIN(TestRulesPageParts)
#include "test_rules_page_parts.moc"
