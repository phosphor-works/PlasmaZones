// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// FilterMenuButton, loaded from the source tree: the rows of its menu follow
// `groups` in order (checkbox rows, a separator between groups, a separator
// and Reset at the end), with no QML or item-stacking warning. The button is
// built again and again in an asynchronous Loader, as the settings pages are,
// while `groups` changes and the menu opens and closes. Rows that an
// asynchronous build finishes out of order must still go to their place.

#include <QFileInfo>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTest>

#include <memory>

namespace {

// i18nc() as the settings app's QML calls it, for a test engine with no
// translations.
class I18nStub : public QObject
{
    Q_OBJECT
public:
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

class TestFilterMenuOrder : public QObject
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
    }

    void theMenuRowsFollowTheGroupsInOrder()
    {
        QQmlEngine engine;
        I18nStub i18n;
        engine.rootContext()->setContextObject(&i18n);
        QQmlComponent component(
            &engine,
            QUrl::fromLocalFile(QStringLiteral(P_SOURCE_DIR "/settings/tests/components/FilterMenuOrderScenario.qml")));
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
        // The last check runs on the turn after the last step.
        QTest::qWait(50);
        const QStringList failures = root->property("failures").toStringList();
        QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QLatin1Char('\n'))));
    }
};

QTEST_MAIN(TestFilterMenuOrder)
#include "test_filter_menu_order.moc"
