// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// The menus whose rows come from an Instantiator, loaded from the source tree:
// their rows follow their models in order, with no QML or item-stacking
// warning. Each scenario builds a menu again and again in an asynchronous
// Loader, as the settings app does, while the model changes and the menu opens
// and closes. Rows that an asynchronous build finishes out of order must still
// go to their place.

#include <QFileInfo>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlIncubationController>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTest>

#include <memory>

namespace {

// i18n() and i18nc() as the settings app's QML calls them, for a test engine
// with no translations.
class I18nStub : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE QString i18n(const QString& text, const QVariant& a = {}, const QVariant& b = {}) const
    {
        return i18nc(QString(), text, a, b);
    }
    Q_INVOKABLE QString i18nc(const QString&, const QString& text, const QVariant& a = {}, const QVariant& b = {}) const
    {
        QString out = text;
        if (a.isValid()) {
            out = out.arg(a.toString());
        }
        if (b.isValid()) {
            out = out.arg(b.toString());
        }
        return out;
    }
};

} // namespace

class TestMenuOrder : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // The app's style when it is installed (main.cpp). The order does not
        // depend on the style, so the test runs under Basic without it.
        QQmlEngine probe;
        const QStringList paths = probe.importPathList();
        for (const QString& path : paths) {
            if (QFileInfo::exists(path + QStringLiteral("/org/kde/desktop/Menu.qml"))) {
                QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
                return;
            }
        }
        QQuickStyle::setStyle(QStringLiteral("Basic"));
    }

    void init()
    {
        QTest::failOnWarning(QRegularExpression(QStringLiteral("Cannot stack|(\\.(qml|js)|<Unknown File>):\\d+")));
        // The engine prints this when a creation that it counted never ended.
        // While such a count is open, the engine also holds back each binding
        // error, so the check above would no longer see one.
        //
        // Qt 6.12 leaves a count open when an asynchronous build stops after a
        // binding of a control reads its deferred `background` or
        // `contentItem`, and before the control completes. The org.kde.desktop
        // controls make such reads. A build stops when its Loader goes, and a
        // row stops when a model change removes it. So the scenarios let a
        // build that is still running finish before they start the next one,
        // and they do not change the model of a build while it runs.
        QTest::failOnWarning(
            QRegularExpression(QStringLiteral("in the process of being created at engine destruction")));
    }

    void theMenuRowsFollowTheModelInOrder_data()
    {
        QTest::addColumn<QString>("scenario");
        // The filter rows follow `groups`.
        QTest::newRow("FilterMenuButton") << QStringLiteral("FilterMenuOrderScenario.qml");
        // The "Edit on" items follow the screens, after Edit, and the
        // aspect-ratio items follow the aspect-ratio classes.
        QTest::newRow("LayoutContextMenu") << QStringLiteral("LayoutContextMenuOrderScenario.qml");
    }

    void theMenuRowsFollowTheModelInOrder()
    {
        QFETCH(QString, scenario);
        QQmlEngine engine;
        I18nStub i18n;
        engine.rootContext()->setContextObject(&i18n);
        QQmlComponent component(
            &engine, QUrl::fromLocalFile(QStringLiteral(P_SOURCE_DIR "/settings/tests/components/") + scenario));
        std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto* const window = qobject_cast<QQuickWindow*>(root.get());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        // The window's controller incubates in slices between frames, as in
        // the app. With none, the engine finishes an asynchronous Loader in
        // one go, and the rows never finish out of order.
        QVERIFY(!engine.incubationController());
        engine.setIncubationController(window->incubationController());
        root->setProperty("running", true);

        QTRY_VERIFY_WITH_TIMEOUT(root->property("finished").toBool(), 120000);
        // The last build of the menu finishes before the window, and with it
        // the incubation controller, goes.
        QTRY_COMPARE(engine.incubationController()->incubatingObjectCount(), 0);
        // The last check runs on the turn after the last step.
        QTest::qWait(50);
        const QStringList failures = root->property("failures").toStringList();
        QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QLatin1Char('\n'))));
    }
};

QTEST_MAIN(TestMenuOrder)
#include "test_menu_order.moc"
