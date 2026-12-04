// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_workspaces_config_pages.cpp
 * @brief The Workspaces pages (Behavior, Named Workspaces, Quick Shortcuts)
 *        and their `workspaces` part, NamedWorkspaces.
 *
 * The cases pin that each page owns the same keys as the hand-written
 * manifest that its data replaced, that the Behavior rows write through the
 * page, that NamedWorkspaces gives the same answers as the SettingsController
 * functions it replaced, and that the page QML reads its parts and not
 * settingsController. SettingsController keeps the dirty mark, Reset and
 * Discard of these pages (ConfigPage::isDirty is always false).
 */

#include "common/engineruntimenamespace.h"

#include <QFile>
#include <QJSEngine>
#include <QSet>
#include <QTest>

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Settings.h>
#include "common/hostsettings.h"
#include "helpers/IsolatedConfigGuard.h"
#include "pages/configpage.h"
#include "pages/namedworkspaces.h"
#include "pages/pagedata.h"
#include "pages/settingsvaluesource.h"

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

namespace {

using KeySet = QSet<std::pair<QString, QString>>;

KeySet keySet(const QList<PhosphorControl::ConfigEntry>& entries)
{
    KeySet out;
    for (const PhosphorControl::ConfigEntry& entry : entries) {
        out.insert({entry.group, entry.key});
    }
    return out;
}

QString readQml(const QString& name)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/settings/qml/pages/workspaces/") + name);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

QVariantMap entry(const QString& id, const QString& name)
{
    return {{ConfigDefaults::namedEntryIdField(), id}, {ConfigDefaults::namedEntryNameField(), name}};
}

const QString kId1 = QStringLiteral("{11111111-1111-1111-1111-111111111111}");
const QString kId2 = QStringLiteral("{22222222-2222-2222-2222-222222222222}");

} // namespace

class TestWorkspacesConfigPages : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// Each page owns the keys that its manifest listed by hand before the
    /// page became data, and no key is listed twice.
    void data_ownsTheSameKeys()
    {
        using CD = ConfigDefaults;
        const QString behavior = CD::workspacesBehaviorGroup();
        const KeySet behaviorKeys{
            {behavior, CD::enabledKey()},
            {behavior, HostSettings::manageKWinPerOutputKey()},
            {behavior, CD::snapBackOsdHintKey()},
            {behavior, CD::fullscreenOwnWorkspaceKey()},
            {behavior, CD::maximizedOwnWorkspaceKey()},
            {behavior, CD::borderlessOwnWorkspaceKey()},
            {behavior, HostSettings::rebindKWinDesktopShortcutsKey()},
        };
        QCOMPARE(keySet(workspacesBehaviorPageEntries()), behaviorKeys);
        QCOMPARE(workspacesBehaviorPageEntries().size(), behaviorKeys.size());

        QCOMPARE(keySet(workspacesNamedPageEntries()), (KeySet{{CD::workspacesNamedGroup(), CD::entriesKey()}}));
        QCOMPARE(workspacesNamedPageEntries().size(), 1);

        const QString chords = CD::shortcutsGlobalGroup();
        KeySet shortcutKeys{
            {chords, CD::workspaceFocusUpKey()},           {chords, CD::workspaceFocusDownKey()},
            {chords, CD::workspaceMoveWindowUpKey()},      {chords, CD::workspaceMoveWindowDownKey()},
            {chords, CD::workspaceMoveColumnUpKey()},      {chords, CD::workspaceMoveColumnDownKey()},
            {chords, CD::workspaceReorderUpKey()},         {chords, CD::workspaceReorderDownKey()},
            {chords, CD::workspaceMoveToMonitorLeftKey()}, {chords, CD::workspaceMoveToMonitorRightKey()},
        };
        for (int slot = 1; slot <= CD::WorkspaceSlotCount; ++slot) {
            shortcutKeys.insert({chords, CD::workspaceFocusSlotKey(slot)});
            shortcutKeys.insert({chords, CD::workspaceMoveSlotKey(slot)});
            shortcutKeys.insert({CD::workspacesSlotsGroup(), CD::workspaceSlotTargetIdKey(slot)});
            shortcutKeys.insert({CD::workspacesSlotsGroup(), CD::workspaceSlotTargetKey(slot)});
        }
        QCOMPARE(keySet(workspacesShortcutsPageEntries()), shortcutKeys);
        QCOMPARE(workspacesShortcutsPageEntries().size(), shortcutKeys.size());
    }

    /// Every key of the data is a key of the schema, the two HostSettings
    /// keys included, so the page can read it.
    void data_keysAreInTheSchema()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        for (const auto* entries :
             {&workspacesBehaviorPageEntries(), &workspacesNamedPageEntries(), &workspacesShortcutsPageEntries()}) {
            for (const PhosphorControl::ConfigEntry& e : *entries) {
                QVERIFY2(settings.schema().findKey(e.group, e.key), qPrintable(e.group + QLatin1Char('/') + e.key));
            }
        }
    }

    /// A Behavior switch writes its key through the page.
    void behavior_switchWritesThroughThePage()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        SettingsValueSource source(settings);
        ConfigPage page(QStringLiteral("workspaces-behavior"), source, workspacesBehaviorPageEntries());
        const bool before = settings.workspacesMaximizedOwnWorkspace();

        QJSEngine engine;
        QJSEngine::setObjectOwnership(&page, QJSEngine::CppOwnership);
        engine.globalObject().setProperty(QStringLiteral("page"), engine.newQObject(&page));
        engine.evaluate(QStringLiteral("page.values.workspacesMaximizedOwnWorkspace = %1")
                            .arg(before ? QStringLiteral("false") : QStringLiteral("true")));

        QCOMPARE(settings.workspacesMaximizedOwnWorkspace(), !before);
    }

    /// The anchors of the Behavior rows are bound in the page, and their
    /// section is the Behavior card.
    void behavior_anchorsAreThePageAnchors()
    {
        const QString text = readQml(QStringLiteral("WorkspacesBehaviorPage.qml"));
        QVERIFY(!text.isEmpty());
        for (const PhosphorControl::ConfigEntry& e : workspacesBehaviorPageEntries()) {
            if (e.section.isEmpty()) {
                continue;
            }
            QVERIFY2(text.contains(QStringLiteral("searchAnchor: \"%1\"").arg(e.anchor)), qPrintable(e.anchor));
            QVERIFY2(text.contains(QStringLiteral("searchAnchor: \"%1\"").arg(e.section)), qPrintable(e.section));
        }
    }

    /// The named list leaves out an entry with no name and keeps the id and
    /// name of the others, in order.
    void part_namedListsTheDeclaredEntries()
    {
        const QVariantList stored{entry(kId1, QStringLiteral("Mail")), entry(QString(), QString()),
                                  entry(QString(), QStringLiteral("Chat"))};
        NamedWorkspaces part({.active =
                                  [] {
                                      return false;
                                  },
                              .atCap =
                                  [] {
                                      return false;
                                  },
                              .entries =
                                  [stored] {
                                      return stored;
                                  },
                              .available =
                                  [] {
                                      return true;
                                  }},
                             20);
        QVERIFY(part.available());
        const QVariantList named = part.named();
        QCOMPARE(named.size(), 2);
        QCOMPARE(named.at(0).toMap(), entry(kId1, QStringLiteral("Mail")));
        QCOMPARE(named.at(1).toMap(), entry(QString(), QStringLiteral("Chat")));

        QCOMPARE(part.name(kId1), QStringLiteral("Mail"));
        QCOMPARE(part.name(kId2), QString());
        QCOMPARE(part.name(QString()), QString());
    }

    /// withEntryIds keeps an id and gives a new one only to an entry without
    /// one.
    void part_withEntryIdsKeepsIds()
    {
        NamedWorkspaces part({.active =
                                  [] {
                                      return false;
                                  },
                              .atCap =
                                  [] {
                                      return false;
                                  },
                              .entries =
                                  [] {
                                      return QVariantList();
                                  },
                              .available =
                                  [] {
                                      return true;
                                  }},
                             20);
        const QVariantList out =
            part.withEntryIds({entry(kId1, QStringLiteral("Mail")), entry(QString(), QStringLiteral("Chat"))});
        QCOMPARE(out.size(), 2);
        QCOMPARE(out.at(0).toMap().value(ConfigDefaults::namedEntryIdField()).toString(), kId1);
        const QString minted = out.at(1).toMap().value(ConfigDefaults::namedEntryIdField()).toString();
        QVERIFY(!canonicalWorkspaceEntryId(minted).isEmpty());
        QVERIFY(!canonicalWorkspaceEntryId(part.newEntryId()).isEmpty());
    }

    /// The shortcut key uses the id, or the name while the entry has no id.
    void part_shortcutKey()
    {
        const QString field = ConfigDefaults::namedEntryFocusShortcutField();
        QCOMPARE(namedEntryShortcutKey(entry(kId1, QStringLiteral("Mail")), field),
                 QStringLiteral("entry:%1:%2").arg(kId1, field));
        QCOMPARE(namedEntryShortcutKey(entry(QString(), QStringLiteral(" Chat ")), field),
                 QStringLiteral("entry:Chat:%1").arg(field));
    }

    /// The name rule, the constants and the field names.
    void part_rulesAndConstants()
    {
        NamedWorkspaces part({.active =
                                  [] {
                                      return true;
                                  },
                              .atCap =
                                  [] {
                                      return true;
                                  },
                              .entries =
                                  [] {
                                      return QVariantList();
                                  },
                              .available =
                                  [] {
                                      return true;
                                  }},
                             20);
        QVERIFY(part.active());
        QVERIFY(part.atCap());
        QCOMPARE(part.desktopCap(), 20);
        QCOMPARE(part.slotCount(), ConfigDefaults::WorkspaceSlotCount);
        QCOMPARE(part.nameMaxLength(), ConfigDefaults::WorkspaceNameMaxLength);
        QCOMPARE(part.entryMaxCount(), ConfigDefaults::WorkspaceNamedEntryMaxCount);
        QCOMPARE(part.fields().value(QStringLiteral("id")).toString(), ConfigDefaults::namedEntryIdField());
        QCOMPARE(part.fields().size(), 6);

        const QVariantMap accepted = part.checkName(QStringLiteral("  Mail  "));
        QVERIFY(accepted.value(QStringLiteral("accepted")).toBool());
        QCOMPARE(accepted.value(QStringLiteral("verdict")).toString(), QStringLiteral("accepted"));
        QCOMPARE(accepted.value(QStringLiteral("name")).toString(), QStringLiteral("Mail"));
        QCOMPARE(part.checkName(QStringLiteral("   ")).value(QStringLiteral("verdict")).toString(),
                 QStringLiteral("empty"));
        QCOMPARE(part.checkName(QString(ConfigDefaults::WorkspaceNameMaxLength + 1, QLatin1Char('a')))
                     .value(QStringLiteral("verdict"))
                     .toString(),
                 QStringLiteral("tooLong"));
    }

    /// Each page QML takes its ConfigPage as `controller`, reads the
    /// `workspaces` part, and reads nothing from settingsController.
    void pages_readTheirParts_data()
    {
        QTest::addColumn<QString>("file");
        QTest::newRow("behavior") << QStringLiteral("WorkspacesBehaviorPage.qml");
        QTest::newRow("named") << QStringLiteral("NamedWorkspacesPage.qml");
        QTest::newRow("shortcuts") << QStringLiteral("WorkspacesShortcutsPage.qml");
        QTest::newRow("named row") << QStringLiteral("NamedWorkspaceRow.qml");
    }
    void pages_readTheirParts()
    {
        QFETCH(QString, file);
        const QString text = readQml(file);
        QVERIFY(!text.isEmpty());
        QVERIFY(!text.contains(QStringLiteral("settingsController")));
        QVERIFY(text.contains(QStringLiteral("controller.parts.workspaces"))
                || text.contains(QStringLiteral("required property QtObject workspaces")));
    }
};

QTEST_MAIN(TestWorkspacesConfigPages)
#include "test_workspaces_config_pages.moc"
