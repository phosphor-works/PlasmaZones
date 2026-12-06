// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_app_state.cpp
 * @brief The app-wide state (AppState and its slices), the two QML singletons
 *        of stateless helpers, and the shell that reads them.
 *
 * Each slice forwards its reads and its actions to the functions that
 * The composition root gives it, except WhatsNew, which owns the release
 * history. These cases drive the slices with fakes and plain data, test the
 * functions that make the history, and
 * check that the shell (Main.qml) and the dialogs that it hosts read the
 * slices, that the names of the initial properties in main.cpp match the
 * required properties of Main.qml, and that each signal handler in that QML
 * names a signal that the slice has.
 */

#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QMetaMethod>
#include <QRect>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QSignalSpy>
#include <QTest>

#include "appstate/appstate.h"
#include "appstate/whatsnewhistory.h"
#include "services/pageregistry.h"
#include "common/engineruntimenamespace.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include "appstate/fileurl.h"
#include "appstate/windowgeometry.h"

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
    for (int i = 0; i < meta.methodCount(); ++i) {
        const QMetaMethod method = meta.method(i);
        if (method.methodType() == QMetaMethod::Signal && method.name() == name) {
            return true;
        }
    }
    return false;
}

QJsonObject release(const QString& version)
{
    return QJsonObject{{QStringLiteral("version"), version}};
}

QStringList versions(const QVariantList& entries)
{
    QStringList out;
    for (const QVariant& entry : entries) {
        out << entry.toMap().value(QStringLiteral("version")).toString();
    }
    return out;
}

/// A fake session: the value truth and the config file are plain data, and
/// each action is logged.
struct FakeSession : ISettingsSession
{
    QStringList dirty;
    QStringList calls;

    bool isPageDirty(const QString& page) const override
    {
        return dirty.contains(page);
    }
    bool pageSupportsReset(const QString& page) const override
    {
        return page == QLatin1String("general");
    }
    bool pageSupportsDiscard(const QString& page) const override
    {
        return page == QLatin1String("general") || page == QLatin1String("snapping");
    }
    void resetPage(const QString& page) override
    {
        calls << QStringLiteral("reset:") + page;
    }
    void discardPage(const QString& page) override
    {
        calls << QStringLiteral("discard:") + page;
    }
    void defaults() override
    {
        calls << QStringLiteral("resetAll");
    }
    QString configFilePath() const override
    {
        return QStringLiteral("/home/u/.config/plasmazones/config.json");
    }
    bool configUnreadable() const override
    {
        return true;
    }
};

WhatsNewHistory sampleHistory()
{
    return {QVariantList{QVariantMap{{QStringLiteral("version"), QStringLiteral("4.0.0")}}}, QStringLiteral("3.9.0"), 2,
            QStringLiteral("4.0.0")};
}

/// The names of the required properties declared in @p qml, in order.
QStringList requiredProperties(const QString& qml)
{
    static const QRegularExpression kRequired(QStringLiteral("^    required property \\S+ (\\w+)$"),
                                              QRegularExpression::MultilineOption);
    QStringList out;
    auto it = kRequired.globalMatch(qml);
    while (it.hasNext()) {
        out << it.next().captured(1);
    }
    return out;
}

} // namespace

class TestAppState : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// The dirty set and the scopes are the registry's, the value truth and
    /// the Reset and Discard support the session's.
    void dirty_readsTheRegistryAndTheSession()
    {
        PageRegistry pages;
        FakeSession session;
        AppState state(pages, session, nullptr, sampleHistory(), nullptr);
        DirtyState* dirty = state.dirty();
        QVERIFY(dirty);
        QSignalSpy dirtySpy(dirty, &DirtyState::dirtyPagesChanged);
        QCOMPARE(dirty->needsSave(), false);
        pages.setActivePage(QStringLiteral("general"));
        pages.markEdited();
        session.dirty = {QStringLiteral("general")};
        QCOMPARE(dirtySpy.count(), 1);
        QCOMPARE(dirty->needsSave(), true);
        QCOMPARE(dirty->dirtyPages(), QStringList{QStringLiteral("general")});
        QCOMPARE(dirty->activeScope(), pages.activeDirtyScope());
        QVERIFY(dirty->isPageDirty(QStringLiteral("general")));
        QVERIFY(!dirty->isPageDirty(QStringLiteral("snapping")));
        QCOMPARE(dirty->scopeFor(QStringLiteral("snapping-simple")),
                 pages.dirtyScopeFor(QStringLiteral("snapping-simple")));
        QVERIFY(dirty->supportsReset(QStringLiteral("general")));
        QVERIFY(!dirty->supportsReset(QStringLiteral("snapping")));
        QVERIFY(dirty->supportsDiscard(QStringLiteral("snapping")));
    }

    /// The external edit goes to the registry, Reset and Discard to the
    /// session.
    void edits_actOnTheRegistryAndTheSession()
    {
        PageRegistry pages;
        FakeSession session;
        AppState state(pages, session, nullptr, sampleHistory(), nullptr);
        EditActions* edits = state.edits();
        pages.setActivePage(QStringLiteral("general"));
        edits->beginExternal(QStringLiteral("tiling-algorithm"));
        pages.markEdited();
        edits->endExternal();
        QCOMPARE(pages.dirtyPages(), QStringList{QStringLiteral("tiling-algorithm")});
        edits->resetPage(QStringLiteral("general"));
        edits->discardPage(QStringLiteral("tiling"));
        edits->resetAll();
        QCOMPARE(session.calls,
                 (QStringList{QStringLiteral("reset:general"), QStringLiteral("discard:tiling"),
                              QStringLiteral("resetAll")}));
    }

    void view_readsAndActsOnTheRegistry()
    {
        PageRegistry pages;
        FakeSession session;
        AppState state(pages, session, nullptr, sampleHistory(), nullptr);
        ViewState* view = state.view();
        QSignalSpy modeSpy(view, &ViewState::advancedModeChanged);
        const bool before = view->advancedMode();
        QCOMPARE(before, pages.advancedMode());
        view->setAdvancedMode(!before);
        QCOMPARE(pages.advancedMode(), !before);
        QCOMPARE(view->advancedMode(), !before);
        QCOMPARE(modeSpy.count(), 1);
        view->navigateTo(QStringLiteral("general#rendering"));
        QCOMPARE(pages.activePage(), QStringLiteral("general"));
    }

    void configFileAndWhatsNew_forward()
    {
        PageRegistry pages;
        FakeSession session;
        AppState state(pages, session, nullptr, sampleHistory(), nullptr);
        QCOMPARE(state.configFile()->path(), QStringLiteral("/home/u/.config/plasmazones/config.json"));
        QVERIFY(state.configFile()->unreadable());
        QCOMPARE(state.whatsNew()->entries().size(), 1);
        QCOMPARE(state.whatsNew()->baselineVersion(), QStringLiteral("3.9.0"));
        QCOMPARE(state.whatsNew()->unseenReleaseCount(), 2);
        QVERIFY(state.whatsNew()->hasUnseen());
    }

    /// markSeen stores the newest version once, and then nothing is unseen.
    /// The baseline and the marks stay as they were at the start.
    void whatsNew_markSeen_storesTheNewestOnce()
    {
        WhatsNew whatsNew({QVariantList{QVariantMap{{QStringLiteral("version"), QStringLiteral("4.0.0")}},
                                        QVariantMap{{QStringLiteral("version"), QStringLiteral("3.10.0")}}},
                           QStringLiteral("3.9.0"), 2, QStringLiteral("4.0.0")});
        QSignalSpy spy(&whatsNew, &WhatsNew::hasUnseenChanged);
        QVERIFY(whatsNew.hasUnseen());
        whatsNew.markSeen();
        QCOMPARE(spy.count(), 1);
        QVERIFY(!whatsNew.hasUnseen());
        QCOMPARE(whatsNew.lastSeenVersion(), QStringLiteral("4.0.0"));
        QCOMPARE(QSettings().value(ConfigDefaults::settingsAppLastSeenWhatsNewVersionKey()).toString(),
                 QStringLiteral("4.0.0"));
        QCOMPARE(whatsNew.baselineVersion(), QStringLiteral("3.9.0"));
        QCOMPARE(whatsNew.unseenReleaseCount(), 2);
        whatsNew.markSeen();
        QCOMPARE(spy.count(), 1);
        // A history with no entry has nothing to mark.
        WhatsNew empty({{}, QString(), 0, QStringLiteral("4.0.0")});
        QSignalSpy emptySpy(&empty, &WhatsNew::hasUnseenChanged);
        QVERIFY(!empty.hasUnseen());
        empty.markSeen();
        QCOMPARE(emptySpy.count(), 0);
    }

    /// An entry newer than the app is left out, and an app version that does
    /// not parse keeps every entry.
    void whatsNewHistory_leavesOutNewerReleases()
    {
        const QJsonArray releases{release(QStringLiteral("4.1.0")), release(QStringLiteral("4.0.0")),
                                  release(QStringLiteral("3.9.0"))};
        QCOMPARE(versions(whatsNewHistory(releases, QString(), QStringLiteral("4.0.0")).entries),
                 (QStringList{QStringLiteral("4.0.0"), QStringLiteral("3.9.0")}));
        QCOMPARE(whatsNewHistory(releases, QString(), QString()).entries.size(), 3);
    }

    /// Newest first, by version number, with the versions that do not parse
    /// last in their order.
    void whatsNewHistory_sortsNewestFirst()
    {
        const QJsonArray releases{release(QStringLiteral("3.9.0")), release(QStringLiteral("x")),
                                  release(QStringLiteral("4.0.0")), release(QStringLiteral("y")),
                                  release(QStringLiteral("3.10.0"))};
        QCOMPARE(versions(whatsNewHistory(releases, QString(), QStringLiteral("5.0.0")).entries),
                 (QStringList{QStringLiteral("4.0.0"), QStringLiteral("3.10.0"), QStringLiteral("3.9.0"),
                              QStringLiteral("x"), QStringLiteral("y")}));
    }

    /// The entries after the baseline are new to the user. With no baseline,
    /// none is.
    void whatsNewHistory_marksTheEntriesAfterTheBaseline()
    {
        const QJsonArray releases{release(QStringLiteral("4.0.0")), release(QStringLiteral("3.10.0")),
                                  release(QStringLiteral("3.9.0"))};
        const WhatsNewHistory history = whatsNewHistory(releases, QStringLiteral("3.9.0"), QStringLiteral("4.0.0"));
        QCOMPARE(history.unseenReleaseCount, 2);
        QCOMPARE(history.baselineVersion, QStringLiteral("3.9.0"));
        QCOMPARE(history.appVersion, QStringLiteral("4.0.0"));
        QVERIFY(history.entries.at(0).toMap().value(QStringLiteral("unseen")).toBool());
        QVERIFY(history.entries.at(1).toMap().value(QStringLiteral("unseen")).toBool());
        QVERIFY(!history.entries.at(2).toMap().value(QStringLiteral("unseen")).toBool());
        const WhatsNewHistory first = whatsNewHistory(releases, QString(), QStringLiteral("4.0.0"));
        QCOMPARE(first.unseenReleaseCount, 0);
        const WhatsNewHistory broken = whatsNewHistory(releases, QStringLiteral("abc"), QStringLiteral("4.0.0"));
        QCOMPARE(broken.unseenReleaseCount, 0);
    }

    /// The series, the date and the kind of each highlight.
    void whatsNewHistory_splitsTheHighlights()
    {
        QJsonObject obj = release(QStringLiteral("3.4.13"));
        obj.insert(QStringLiteral("date"), QStringLiteral("2026-01-02"));
        obj.insert(QStringLiteral("highlights"),
                   QJsonArray{QStringLiteral("New: a"), QStringLiteral("Fixed: b: c"), QStringLiteral("Changed: d"),
                              QStringLiteral("Other text"), QStringLiteral(": e")});
        const QVariantMap entry =
            whatsNewHistory(QJsonArray{obj, release(QStringLiteral("7"))}, QString(), QStringLiteral("9.0.0"))
                .entries.at(1)
                .toMap();
        QCOMPARE(entry.value(QStringLiteral("series")).toString(), QStringLiteral("3.4"));
        QCOMPARE(entry.value(QStringLiteral("date")).toString(), QStringLiteral("2026-01-02"));
        const QVariantList highlights = entry.value(QStringLiteral("highlights")).toList();
        QCOMPARE(highlights.size(), 5);
        const auto kindText = [&highlights](int i) {
            const QVariantMap h = highlights.at(i).toMap();
            return h.value(QStringLiteral("kind")).toString() + QLatin1Char('|')
                + h.value(QStringLiteral("text")).toString();
        };
        QCOMPARE(kindText(0), QStringLiteral("new|a"));
        QCOMPARE(kindText(1), QStringLiteral("fixed|b: c"));
        QCOMPARE(kindText(2), QStringLiteral("changed|d"));
        QCOMPARE(kindText(3), QStringLiteral("|Other text"));
        QCOMPARE(kindText(4), QStringLiteral("|: e"));
        const QVariantMap single =
            whatsNewHistory(QJsonArray{release(QStringLiteral("7"))}, QString(), QString()).entries.at(0).toMap();
        QCOMPARE(single.value(QStringLiteral("series")).toString(), QStringLiteral("7"));
    }

    /// The release notes of an entry: the announcements first, then the
    /// other notes, each in the order of the file. A note of a kind that the
    /// page does not know is a plain note, and a note with no title has an
    /// empty one. A release with no notes has an empty list.
    void whatsNewHistory_readsTheNotes()
    {
        QJsonObject obj = release(QStringLiteral("4.0.0"));
        obj.insert(QStringLiteral("notes"),
                   QJsonArray{QJsonObject{{QStringLiteral("kind"), QStringLiteral("note")},
                                          {QStringLiteral("paragraphs"), QJsonArray{QStringLiteral("p1")}}},
                              QJsonObject{{QStringLiteral("kind"), QStringLiteral("announcement")},
                                          {QStringLiteral("title"), QStringLiteral("Big news")},
                                          {QStringLiteral("paragraphs"),
                                           QJsonArray{QStringLiteral("a1"), QStringLiteral("a2")}}},
                              QJsonObject{{QStringLiteral("kind"), QStringLiteral("later")},
                                          {QStringLiteral("title"), QStringLiteral("Odd")},
                                          {QStringLiteral("paragraphs"), QJsonArray{QStringLiteral("o1")}}}});
        const WhatsNewHistory history =
            whatsNewHistory(QJsonArray{obj, release(QStringLiteral("3.9.0"))}, QString(), QStringLiteral("4.0.0"));
        const QVariantList notes = history.entries.at(0).toMap().value(QStringLiteral("notes")).toList();
        QCOMPARE(notes.size(), 3);
        const auto describe = [&notes](int i) {
            const QVariantMap note = notes.at(i).toMap();
            return note.value(QStringLiteral("kind")).toString() + QLatin1Char('|')
                + note.value(QStringLiteral("title")).toString() + QLatin1Char('|')
                + note.value(QStringLiteral("paragraphs")).toStringList().join(QLatin1Char('/'));
        };
        QCOMPARE(describe(0), QStringLiteral("announcement|Big news|a1/a2"));
        QCOMPARE(describe(1), QStringLiteral("note||p1"));
        QCOMPARE(describe(2), QStringLiteral("note|Odd|o1"));
        const QVariant none = history.entries.at(1).toMap().value(QStringLiteral("notes"));
        QVERIFY(none.isValid());
        QVERIFY(none.toList().isEmpty());
    }

    /// The page opens when the newest release is newer than the last seen
    /// one, and on a first launch. A newest release above the app does not
    /// count.
    void whatsNewHasUnseen_comparesTheNewest()
    {
        const QVariantList entries{QVariantMap{{QStringLiteral("version"), QStringLiteral("bad")}},
                                   QVariantMap{{QStringLiteral("version"), QStringLiteral("3.10.0")}},
                                   QVariantMap{{QStringLiteral("version"), QStringLiteral("3.9.0")}}};
        QCOMPARE(latestWhatsNewVersion(entries), QStringLiteral("3.10.0"));
        QVERIFY(whatsNewHasUnseen(entries, QString(), QStringLiteral("3.10.0")));
        QVERIFY(whatsNewHasUnseen(entries, QStringLiteral("3.9.0"), QStringLiteral("3.10.0")));
        QVERIFY(!whatsNewHasUnseen(entries, QStringLiteral("3.10.0"), QStringLiteral("3.10.0")));
        QVERIFY(!whatsNewHasUnseen(entries, QString(), QStringLiteral("3.9.5")));
        QVERIFY(whatsNewHasUnseen(entries, QString(), QString()));
        QVERIFY(!whatsNewHasUnseen({}, QString(), QString()));
        QCOMPARE(latestWhatsNewVersion({}), QString());
    }

    void appState_withNoTransfer_hasNone()
    {
        PageRegistry pages;
        FakeSession session;
        AppState state(pages, session, nullptr, sampleHistory(), nullptr);
        QCOMPARE(state.transfer(), nullptr);
        QCOMPARE(state.daemon(), nullptr);
    }

    void appState_givesTheDaemonAndConstantSlices()
    {
        QObject daemon;
        PageRegistry pages;
        FakeSession session;
        AppState state(pages, session, nullptr, sampleHistory(), &daemon);
        QCOMPARE(state.daemon(), &daemon);
        const QMetaObject& meta = AppState::staticMetaObject;
        for (const char* name : {"dirty", "edits", "view", "daemon", "transfer", "configFile", "whatsNew"}) {
            const int index = meta.indexOfProperty(name);
            QVERIFY2(index >= 0, name);
            QVERIFY2(meta.property(index).isConstant(), name);
        }
    }

    void fileUrl_givesTheLocalPath()
    {
        QCOMPARE(FileUrl::toLocalFile(QUrl(QStringLiteral("file:///tmp/a%20b.json"))), QStringLiteral("/tmp/a b.json"));
        QCOMPARE(FileUrl::toLocalFile(QUrl(QStringLiteral("file:///tmp/c%23d.json"))), QStringLiteral("/tmp/c#d.json"));
        QCOMPARE(FileUrl::toLocalFile(QUrl(QStringLiteral("https://example.org/a.json"))), QString());
        QCOMPARE(FileUrl::toLocalFile(QUrl()), QString());
    }

    void windowGeometry_roundTripsAndFloorsATinySize()
    {
        QSettings().clear();
        QRect virtualGeo;
        for (auto* screen : QGuiApplication::screens()) {
            virtualGeo = virtualGeo.united(screen->availableGeometry());
        }
        QVERIFY(!virtualGeo.isEmpty());

        const int width = qMin(500, virtualGeo.width());
        const int height = qMin(400, virtualGeo.height());
        WindowGeometry::save(virtualGeo.x(), virtualGeo.y(), width, height);
        QVariantMap geo = WindowGeometry::load();
        QCOMPARE(geo.value(QStringLiteral("width")).toInt(), width);
        QCOMPARE(geo.value(QStringLiteral("height")).toInt(), height);
        QCOMPARE(geo.value(QStringLiteral("hasPosition")).toBool(), true);

        // A hand-edited 12x8 is floored, and a position off every screen is
        // dropped.
        WindowGeometry::save(virtualGeo.right() + 5000, virtualGeo.bottom() + 5000, 12, 8);
        geo = WindowGeometry::load();
        QCOMPARE(geo.value(QStringLiteral("width")).toInt(), qMin(480, virtualGeo.width()));
        QCOMPARE(geo.value(QStringLiteral("height")).toInt(), qMin(360, virtualGeo.height()));
        QCOMPARE(geo.value(QStringLiteral("hasPosition")).toBool(), false);
        QSettings().clear();
    }

    /// main.cpp gives Main.qml its slices as initial properties. A name that
    /// does not match a required property fails only at run time, so the two
    /// lists must agree.
    void mainCpp_initialPropertiesMatchMainQml()
    {
        const QString mainCpp = readSource("settings/src/main.cpp");
        const QString mainQml = readSource("settings/qml/Main.qml");
        QVERIFY(!mainCpp.isEmpty());
        QVERIFY(!mainQml.isEmpty());
        QCOMPARE(requiredProperties(mainQml),
                 (QStringList{QStringLiteral("appState"), QStringLiteral("profiles"), QStringLiteral("workspaces"),
                              QStringLiteral("layoutLibrary"), QStringLiteral("scope")}));
        for (const char* name : {"controller", "appState", "profiles", "workspaces", "layoutLibrary", "scope"}) {
            QVERIFY2(mainCpp.contains(QStringLiteral("{QStringLiteral(\"") + QLatin1String(name)
                                      + QStringLiteral("\"), QVariant::fromValue<QObject*>(")),
                     name);
        }
        QVERIFY(mainCpp.contains(QStringLiteral("engine.setInitialProperties(")));
        // The window's controller comes from main.cpp, not from a binding.
        QVERIFY(!mainQml.contains(QStringLiteral("controller: settingsController.app")));
    }

    /// The dialogs and header widgets that Main hosts read the slices that it
    /// gives them, not settingsController.
    void hostedComponents_readSlices()
    {
        const QHash<QString, QStringList> required{
            {QStringLiteral("settings/qml/dialogs/ConfirmDialogs.qml"),
             {QStringLiteral("dirty"), QStringLiteral("edits"), QStringLiteral("daemon"), QStringLiteral("activePage"),
              QStringLiteral("workspacesAvailable")}},
            {QStringLiteral("settings/qml/components/GlobalSearchField.qml"), {QStringLiteral("view")}},
            {QStringLiteral("settings/qml/WhatsNewPage.qml"), {QStringLiteral("whatsNew")}},
            {QStringLiteral("settings/qml/pages/profiles/ProfileSwitcherHeader.qml"),
             {QStringLiteral("profiles"), QStringLiteral("dirty")}},
        };
        for (auto it = required.cbegin(); it != required.cend(); ++it) {
            const QString text = readSource(it.key().toUtf8().constData());
            QVERIFY2(!text.isEmpty(), qPrintable(it.key()));
            QVERIFY2(!text.contains(QStringLiteral("settingsController")), qPrintable(it.key()));
            QCOMPARE(requiredProperties(text), it.value());
        }
    }

    /// A Connections handler whose signal does not exist is only a run-time
    /// warning. Each handler of the shell names a signal of its target.
    void mainQml_handlersNameRealSignals()
    {
        const QString mainQml = readSource("settings/qml/Main.qml");
        const QList<QPair<const char*, const QMetaObject*>> handlers{
            {"function onResetFailed(page, reason)", &EditActions::staticMetaObject},
            {"function onDiscardFailed(page, reason)", &EditActions::staticMetaObject},
            {"function onWriteFailed(reason)", &ConfigFileState::staticMetaObject},
            {"function onQuarantined(backupPath)", &ConfigFileState::staticMetaObject},
            {"function onToastRequested(text)", &AppState::staticMetaObject},
            {"function onAdvancedModeChanged()", &ViewState::staticMetaObject},
            {"function onDirtyPagesChanged()", &DirtyState::staticMetaObject},
        };
        for (const auto& [handler, meta] : handlers) {
            QVERIFY2(mainQml.contains(QLatin1String(handler)), handler);
            QByteArray name = QByteArray(handler).mid(int(qstrlen("function on")));
            name = name.left(name.indexOf('('));
            name[0] = char(QChar::toLower(uchar(name[0])));
            QVERIFY2(hasSignal(*meta, name), name.constData());
        }
        QVERIFY(mainQml.contains(QStringLiteral("target: window.appState.edits")));
        QVERIFY(mainQml.contains(QStringLiteral("target: window.appState.configFile")));
        QVERIFY(mainQml.contains(QStringLiteral("target: window.appState.view")));
        QVERIFY(mainQml.contains(QStringLiteral("target: window.appState.dirty")));
    }

    /// The composition forwards each signal of the session to its slice. The
    /// slices that hold the registry follow its signals themselves.
    void controller_forwardsTheSessionSignals()
    {
        // Simplified, so that a connection that clang-format wraps still matches.
        const QString ctor = readSource("settings/src/app/compositionroot.cpp").simplified();
        for (const char* forward :
             {"&SettingsSession::pageResetFailed, m_appState->edits(), &EditActions::resetFailed",
              "&SettingsSession::pageDiscardFailed, m_appState->edits(), &EditActions::discardFailed",
              "&SettingsTransfer::imported, m_session.get(), &SettingsSession::adoptImportedFiles",
              "&ConfigFileState::unreadableChanged", "&ConfigFileState::writeFailed", "&ConfigFileState::quarantined",
              "&AnimationsPageController::toastRequested, m_appState, &AppState::toastRequested",
              "&DecorationPageController::toastRequested, m_appState, &AppState::toastRequested",
              "&OverlaysPageController::toastRequested, m_appState, &AppState::toastRequested"}) {
            QVERIFY2(ctor.contains(QLatin1String(forward)), forward);
        }
        const QString slices = readSource("settings/src/appstate/appstate.cpp");
        for (const char* follow : {"&PageRegistry::dirtyPagesChanged, this, &DirtyState::dirtyPagesChanged",
                                   "&PageRegistry::activeDirtyScopeChanged, this, &DirtyState::activeScopeChanged",
                                   "&PageRegistry::advancedModeChanged, this, &ViewState::advancedModeChanged"}) {
            QVERIFY2(slices.contains(QLatin1String(follow)), follow);
        }
    }

    /// The slices emit what the shell listens to.
    void slices_emitTheirSignals()
    {
        PageRegistry pages;
        FakeSession session;
        AppState state(pages, session, nullptr, sampleHistory(), nullptr);
        QSignalSpy dirtySpy(state.dirty(), &DirtyState::dirtyPagesChanged);
        Q_EMIT state.dirty()->dirtyPagesChanged();
        QCOMPARE(dirtySpy.count(), 1);
    }
};

QTEST_MAIN(TestAppState)
#include "test_app_state.moc"
