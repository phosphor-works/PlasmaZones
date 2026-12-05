// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_page_slices.cpp
 * @brief The last pages read app-wide slices and helpers as parts, and no
 *        QML file reads the settingsController context property.
 *
 * ShortcutRecorder gives the canonical spelling of a chord and the conflict
 * check against a real Settings store. These cases also check that each
 * page gets the parts
 * that its QML reads, that every chord recorder is given its part, and that
 * the whole QML tree is free of settingsController, and that the controller
 * stays out of QML.
 */

#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QMetaMethod>
#include <QRegularExpression>
#include <QTest>

#include "appstate/appstate.h"
#include "common/engineruntimenamespace.h"
#include "helpers/IsolatedConfigGuard.h"
#include "pages/namedworkspaces.h"
#include "pages/shortcutrecorder.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Settings.h>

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

bool hasSignal(const QMetaObject& meta, const QByteArray& name)
{
    for (int i = meta.methodOffset(); i < meta.methodCount(); ++i) {
        if (meta.method(i).methodType() == QMetaMethod::Signal && meta.method(i).name() == name) {
            return true;
        }
    }
    return false;
}

/// The text of the ConfigPage construction of @p pageId in the controller,
/// up to the end of its statement.
QString pageConstruction(const QString& ctor, const QString& pageId)
{
    const QRegularExpression start(QStringLiteral("(?:ConfigPage|domainPage)\\(\\s*QStringLiteral\\(\"%1\"\\)")
                                       .arg(QRegularExpression::escape(pageId)));
    const int at = ctor.indexOf(start);
    if (at < 0) {
        return QString();
    }
    return ctor.mid(at, ctor.indexOf(QStringLiteral(");"), at) - at);
}

} // namespace

class TestPageSlices : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// The canonical spelling: Qt's modifier order, trimmed, and empty for an
    /// empty or unknown chord.
    void recorder_canonicalSpelling()
    {
        QCOMPARE(canonicalChord(QStringLiteral(" Shift+Meta+A ")), QStringLiteral("Meta+Shift+A"));
        QCOMPARE(canonicalChord(QStringLiteral("ctrl+alt+t")), QStringLiteral("Ctrl+Alt+T"));
        QCOMPARE(canonicalChord(QString()), QString());
        QCOMPARE(canonicalChord(QStringLiteral("   ")), QString());
        QCOMPARE(canonicalChord(QStringLiteral("Meta+NoSuchKey")), QString());
        IsolatedConfigGuard guard;
        Settings settings;
        ShortcutRecorder recorder(settings);
        QCOMPARE(recorder.canonical(QStringLiteral("Shift+Meta+A")), QStringLiteral("Meta+Shift+A"));
    }

    /// A chord conflicts with a global chord property in any spelling, and
    /// names it in the daemon's words. A property does not conflict with
    /// itself, and an editor chord is not a global one.
    void recorder_conflictWithAProperty()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        ShortcutRecorder recorder(settings);
        const QString chord = QStringLiteral("Meta+Ctrl+Alt+F11");
        QCOMPARE(recorder.conflict(chord, QString()).value(QStringLiteral("conflict")).toBool(), false);
        QCOMPARE(recorder.conflict(QString(), QString()), (QVariantMap{{QStringLiteral("conflict"), false}}));

        QVERIFY(settings.setProperty("workspaceFocusUpShortcut", QStringLiteral("Alt+Ctrl+Meta+F11")));
        const QVariantMap taken = recorder.conflict(chord, QString());
        QVERIFY(taken.value(QStringLiteral("conflict")).toBool());
        QCOMPARE(taken.value(QStringLiteral("owner")).toString(), QStringLiteral("workspaceFocusUpShortcut"));
        QCOMPARE(taken.value(QStringLiteral("label")).toString(), QStringLiteral("Focus Workspace Above"));
        QCOMPARE(recorder.conflict(chord, QStringLiteral("workspaceFocusUpShortcut")).value(QStringLiteral("conflict")),
                 QVariant(false));

        QVERIFY(settings.setProperty("workspaceFocusUpShortcut", QString()));
        QVERIFY(settings.setProperty("autotileRetileShortcut", chord));
        const QVariantMap other = recorder.conflict(chord, QString());
        QCOMPARE(other.value(QStringLiteral("owner")).toString(), QStringLiteral("autotileRetileShortcut"));
        QCOMPARE(other.value(QStringLiteral("label")).toString(), QStringLiteral("another PlasmaZones action"));
    }

    /// A chord conflicts with the focus or move chord of a named workspace,
    /// keyed by namedEntryShortcutKey, unless that is the field recorded.
    void recorder_conflictWithANamedWorkspace()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        ShortcutRecorder recorder(settings);
        const QString chord = QStringLiteral("Meta+Ctrl+Alt+F12");
        const QVariantMap mail{{ConfigDefaults::namedEntryNameField(), QStringLiteral("Mail")},
                               {ConfigDefaults::namedEntryMoveShortcutField(), chord}};
        settings.setWorkspacesNamedEntries({mail});
        const QString key = namedEntryShortcutKey(mail, ConfigDefaults::namedEntryMoveShortcutField());
        const QVariantMap taken = recorder.conflict(chord, QString());
        QVERIFY(taken.value(QStringLiteral("conflict")).toBool());
        QCOMPARE(taken.value(QStringLiteral("owner")).toString(), key);
        QCOMPARE(taken.value(QStringLiteral("label")).toString(), QStringLiteral("Move Window to Workspace \"Mail\""));
        QCOMPARE(recorder.conflict(chord, key).value(QStringLiteral("conflict")).toBool(), false);
    }

    /// Each chord recorder in the tree is given the `shortcuts` part, and
    /// the field calls only members of ShortcutRecorder.
    void recorder_everyFieldGetsThePart()
    {
        const QString field = readSource(QStringLiteral("settings/qml/components/ShortcutCaptureField.qml"));
        QVERIFY(field.contains(QStringLiteral("required property QtObject shortcuts")));
        static const QRegularExpression call(QStringLiteral("root\\.shortcuts\\.(\\w+)\\("));
        int calls = 0;
        for (auto it = call.globalMatch(field); it.hasNext();) {
            const QByteArray name = it.next().captured(1).toUtf8();
            bool found = false;
            const QMetaObject& meta = ShortcutRecorder::staticMetaObject;
            for (int i = meta.methodOffset(); i < meta.methodCount() && !found; ++i) {
                found = meta.method(i).name() == name;
            }
            QVERIFY2(found, name.constData());
            ++calls;
        }
        QVERIFY(calls >= 4);

        int hosts = 0;
        QDirIterator it(QStringLiteral(P_SOURCE_DIR "/settings/qml"), {QStringLiteral("*.qml")}, QDir::Files,
                        QDirIterator::Subdirectories);
        static const QRegularExpression instance(QStringLiteral("\\bShortcutCaptureField \\{([^}]*)"));
        while (it.hasNext()) {
            const QString path = it.next();
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadOnly));
            const QString text = QString::fromUtf8(file.readAll());
            for (auto m = instance.globalMatch(text); m.hasNext();) {
                const QString body = m.next().captured(1);
                QVERIFY2(body.contains(QStringLiteral("shortcuts: ")), qPrintable(QFileInfo(path).fileName()));
                ++hosts;
            }
        }
        // ConfigShortcutField, two in NamedWorkspaceRow, three in
        // WorkspacesShortcutsPage.
        QCOMPARE(hosts, 6);
        const QString config = readSource(QStringLiteral("settings/qml/components/ConfigShortcutField.qml"));
        QVERIFY(config.contains(QStringLiteral("shortcuts: root.controller.parts.shortcuts")));
    }

    /// The controller gives each page the parts that its QML reads.
    void controller_givesEachPageItsParts()
    {
        const QString ctor = readSource(QStringLiteral("settings/src/app/compositionroot.cpp"));
        const QList<std::pair<QString, QStringList>> expected{
            {QStringLiteral("general"),
             {QStringLiteral("daemon"), QStringLiteral("view"), QStringLiteral("edits"), QStringLiteral("transfer"),
              QStringLiteral("rendering")}},
            {QStringLiteral("window-appearance"), {QStringLiteral("view")}},
            {QStringLiteral("editor"), {QStringLiteral("shortcuts")}},
            {QStringLiteral("workspaces-named"), {QStringLiteral("shortcuts")}},
            {QStringLiteral("workspaces-shortcuts"), {QStringLiteral("shortcuts")}},
            {QStringLiteral("profiles"), {QStringLiteral("dirty")}},
            {QStringLiteral("animations-motionsets"), {QStringLiteral("dirty")}},
            {QStringLiteral("decorations-sets"), {QStringLiteral("dirty")}},
            {QStringLiteral("overlays-sets"), {QStringLiteral("dirty")}},
        };
        for (const auto& [pageId, parts] : expected) {
            const QString construction = pageConstruction(ctor, pageId);
            QVERIFY2(!construction.isEmpty(), qPrintable(pageId));
            for (const QString& name : parts) {
                QVERIFY2(construction.contains(QStringLiteral("{QStringLiteral(\"%1\"), ").arg(name)),
                         qPrintable(pageId + QLatin1Char(' ') + name));
            }
        }
        // The two tiling pages share one construction lambda.
        const int lambda = ctor.indexOf(QStringLiteral("const auto tilingAlgorithmPage = "));
        QVERIFY(lambda >= 0);
        const QString tiling = ctor.mid(lambda, ctor.indexOf(QStringLiteral("};"), lambda) - lambda);
        QVERIFY(tiling.contains(QStringLiteral("{QStringLiteral(\"algorithms\"), ")));
        QVERIFY(tiling.contains(QStringLiteral("{QStringLiteral(\"catalog\"), ")));
    }

    /// The General page listens to the failure signal of the transfer slice.
    void general_readsItsSlices()
    {
        const QString text = readSource(QStringLiteral("settings/qml/GeneralPage.qml"));
        for (const char* name : {"daemon", "view", "edits", "transfer"}) {
            QVERIFY2(text.contains(QStringLiteral("root.controller.parts.%1").arg(QLatin1String(name))), name);
        }
        QVERIFY(text.contains(QStringLiteral("function onFailed(reason)")));
        QVERIFY(text.contains(QStringLiteral("target: root.transfer")));
        QVERIFY(hasSignal(SettingsTransfer::staticMetaObject, "failed"));
        // The Rendering card reads the daemon slice that the page gives it.
        QVERIFY(text.contains(QStringLiteral("daemon: root.daemon")));
        QVERIFY(readSource(QStringLiteral("settings/qml/RenderingCard.qml"))
                    .contains(QStringLiteral("root.daemon.running")));
    }

    /// No QML file reads the settingsController context property.
    void qmlTree_readsNoControllerContextProperty()
    {
        QStringList readers;
        int files = 0;
        QDirIterator it(QStringLiteral(P_SOURCE_DIR "/settings/qml"), {QStringLiteral("*.qml"), QStringLiteral("*.js")},
                        QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadOnly));
            ++files;
            if (QString::fromUtf8(file.readAll()).contains(QStringLiteral("settingsController"))) {
                readers << QFileInfo(path).fileName();
            }
        }
        QVERIFY2(files >= 100, qPrintable(QString::number(files)));
        QVERIFY2(readers.isEmpty(), qPrintable(readers.join(QLatin1String(", "))));
    }

    /// The settings app has no controller class of its own. The composition root
    /// builds and owns the services and the pages, and it is not a QObject:
    /// it has no signal, no slot, no property and no invokable, and main.cpp
    /// gives QML none of it. No file of the settings tree has the old name in
    /// its path or its text, so the class cannot come back.
    void settingsController_isGone()
    {
        const QString oldName = QStringLiteral("Settings") + QStringLiteral("Controller");
        const QString oldFile = oldName.toLower();
        QStringList hits;
        int files = 0;
        QDirIterator it(QStringLiteral(P_SOURCE_DIR "/settings"),
                        {QStringLiteral("*.cpp"), QStringLiteral("*.h"), QStringLiteral("*.qml"),
                         QStringLiteral("*.js"), QStringLiteral("*.txt"), QStringLiteral("*.md")},
                        QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadOnly));
            ++files;
            if (path.contains(oldFile) || QString::fromUtf8(file.readAll()).contains(oldName)) {
                hits << path.mid(qstrlen(P_SOURCE_DIR) + 1);
            }
        }
        QVERIFY2(files >= 450, qPrintable(QString::number(files)));
        QVERIFY2(hits.isEmpty(), qPrintable(hits.join(QLatin1String(", "))));

        const QString header = readSource(QStringLiteral("settings/src/app/compositionroot.h"));
        QVERIFY(header.contains(QStringLiteral("class CompositionRoot\n{")));
        for (const char* macro : {"Q_OBJECT", "Q_GADGET", "Q_SIGNALS", "Q_SLOTS", "Q_PROPERTY(", "Q_INVOKABLE"}) {
            QVERIFY2(!header.contains(QLatin1String(macro)), macro);
        }
        const QString main = readSource(QStringLiteral("settings/src/main.cpp"));
        QVERIFY(main.contains(QStringLiteral("PlasmaZones::CompositionRoot root;")));
        QVERIFY(!main.contains(QStringLiteral("QVariant::fromValue<QObject*>(&root)")));
    }
};

QTEST_MAIN(TestPageSlices)
#include "test_page_slices.moc"
