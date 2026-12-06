// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// The golden test of the rule vocabulary, through the paths that the
// processes of PlasmaZones take. config/rules-golden/rules.json has one rule
// for each action type, written by the tree before the vocabulary moved out
// of phosphor-rules. expected.json records what that tree did with it. The
// test process is set up as every PlasmaZones executable is (the test support
// runs initPlasmaZonesHost before main), so it has the vocabulary that they
// have.
//
//  - The daemon and the editor open a RuleStore on rules.json and save it.
//  - The daemon sends the store to the effect and to the settings app as the
//    JSON of the rule set, and each of them parses it with RuleSet::fromJson.
//
// Each path must keep every rule and every action, write the file back
// unchanged, and resolve the same slots.

#include <PhosphorEngineRules/MatchFields.h>
#include <PhosphorRules/MatchTypes.h>
#include <PhosphorRules/Rule.h>
#include <PhosphorRules/RuleAction.h>
#include <PhosphorRules/RuleEvaluator.h>
#include <PhosphorRules/RuleSet.h>
#include <PhosphorRules/RuleStore.h>
#include <PhosphorRules/WindowQuery.h>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace PhosphorRules;

namespace {

QString goldenPath(const QString& name)
{
    return QStringLiteral(PZ_RULES_GOLDEN_DIR "/") + name;
}

QJsonObject readObject(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QJsonDocument::fromJson(file.readAll()).object();
}

QJsonArray sorted(QStringList list)
{
    std::sort(list.begin(), list.end());
    return QJsonArray::fromStringList(list);
}

QJsonObject descriptorSnapshot(const ActionDescriptor& d)
{
    QJsonArray params;
    for (const ParamSchema& p : d.params) {
        QJsonObject o{{QStringLiteral("key"), p.key}, {QStringLiteral("kind"), p.kind}};
        if (p.min) {
            o.insert(QStringLiteral("min"), *p.min);
        }
        if (p.max) {
            o.insert(QStringLiteral("max"), *p.max);
        }
        if (p.scale) {
            o.insert(QStringLiteral("scale"), *p.scale);
        }
        if (p.defaultDisplay) {
            o.insert(QStringLiteral("defaultDisplay"), *p.defaultDisplay);
        }
        if (!p.enumWireValues.isEmpty()) {
            o.insert(QStringLiteral("enum"), QJsonArray::fromStringList(p.enumWireValues));
        }
        params.append(o);
    }
    return QJsonObject{
        {QStringLiteral("domain"),
         d.domain == ActionDomain::Context ? QStringLiteral("context") : QStringLiteral("window")},
        {QStringLiteral("terminal"), d.terminal},
        {QStringLiteral("allowedKeys"), sorted(d.allowedKeys)},
        {QStringLiteral("params"), params},
        {QStringLiteral("userAuthorable"), d.userAuthorable},
        {QStringLiteral("category"), d.category},
        {QStringLiteral("displayOrder"), d.displayOrder},
        {QStringLiteral("tags"), sorted(d.tags)},
    };
}

QList<QPair<QString, WindowQuery>> goldenQueries()
{
    const QStringList screens{QStringLiteral("DP-1"), QStringLiteral("DP-2"), QStringLiteral("HDMI-1")};
    const QStringList modes{QStringLiteral("snapping"), QStringLiteral("tiling"), QStringLiteral("scrolling")};
    QStringList apps{QStringLiteral("org.example.alpha"), QStringLiteral("org.example.beta"),
                     QStringLiteral("org.example.gamma")};
    // One app for each exclusion: a rule with the exclusion alone, and a rule
    // with the exclusion beside every other action.
    for (const QLatin1StringView terminal :
         {QLatin1StringView("exclude"), QLatin1StringView("excludeAnimations"), QLatin1StringView("excludeDecorations"),
          QLatin1StringView("excludePlacement")}) {
        apps.append(QStringLiteral("org.example.excluded-") + terminal);
        apps.append(QStringLiteral("org.example.mixed-") + terminal);
    }
    QList<QPair<QString, WindowQuery>> out;
    for (int s = 0; s < screens.size(); ++s) {
        WindowQuery context;
        context.screenId = screens.at(s);
        context.virtualDesktop = s + 1;
        context.registeredValues.insert(PhosphorEngineRules::MatchField::Mode, modes.at(s));
        out.append({QStringLiteral("context:") + screens.at(s), context});
        for (const QString& app : apps) {
            WindowQuery window = context;
            window.appId = app;
            window.windowClass = app;
            window.title = QStringLiteral("Window");
            window.registeredValues.insert(PhosphorEngineRules::MatchField::IsFloating, false);
            out.append({QStringLiteral("window:") + app + QLatin1Char('@') + screens.at(s), window});
        }
    }
    return out;
}

QJsonObject resolvedSnapshot(const ResolvedActions& resolved)
{
    QJsonObject slots;
    const QStringList filled = resolved.filledSlots();
    for (const QString& slot : filled) {
        slots.insert(slot, resolved.slot(slot)->toJson());
    }
    return QJsonObject{{QStringLiteral("excluded"), resolved.isExcluded()}, {QStringLiteral("slots"), slots}};
}

QJsonObject evaluationSnapshot(const RuleSet& set)
{
    const ActionRegistry& registry = ActionRegistry::instance();
    QJsonObject descriptors;
    QStringList types = registry.registeredTypes();
    std::sort(types.begin(), types.end());
    for (const QString& type : std::as_const(types)) {
        descriptors.insert(type, descriptorSnapshot(*registry.descriptor(type)));
    }

    const QList<QPair<QString, QSet<QString>>> scopes{
        {QStringLiteral("all"), {}},
        {QStringLiteral("exclude"), {QStringLiteral("exclude")}},
        {QStringLiteral("excludePlacement"), {QStringLiteral("exclude"), QStringLiteral("excludePlacement")}},
        {QStringLiteral("excludeAnimations"), {QStringLiteral("exclude"), QStringLiteral("excludeAnimations")}},
    };
    QJsonObject resolutions;
    for (const auto& [scopeName, scope] : scopes) {
        RuleEvaluator evaluator(set);
        if (!scope.isEmpty()) {
            evaluator.setTerminalActionScope(scope);
        }
        QJsonObject perQuery;
        for (const auto& [name, query] : goldenQueries()) {
            perQuery.insert(name, resolvedSnapshot(evaluator.resolve(query)));
        }
        resolutions.insert(scopeName, perQuery);
    }

    QJsonObject issues;
    for (const Rule& rule : set.rules()) {
        QJsonArray codes;
        const QList<ValidationIssue> list = rule.validationIssues();
        for (const ValidationIssue& issue : list) {
            codes.append(QJsonObject{{QStringLiteral("code"), static_cast<int>(issue.code)},
                                     {QStringLiteral("action"), issue.actionIndex}});
        }
        issues.insert(rule.name, codes);
    }

    return QJsonObject{{QStringLiteral("descriptors"), descriptors},
                       {QStringLiteral("resolutions"), resolutions},
                       {QStringLiteral("validation"), issues}};
}

int actionCount(const QJsonObject& rulesFile)
{
    int count = 0;
    const QJsonArray rules = rulesFile.value(QStringLiteral("rules")).toArray();
    for (const QJsonValue& rule : rules) {
        count += rule.toObject().value(QStringLiteral("actions")).toArray().size();
    }
    return count;
}

int actionCount(const RuleSet& set)
{
    int count = 0;
    for (const Rule& rule : set.rules()) {
        count += rule.actions.size();
    }
    return count;
}

void compareSnapshot(const QJsonObject& actual, const QJsonObject& expected)
{
    for (const QString& section : expected.keys()) {
        const QJsonObject want = expected.value(section).toObject();
        const QJsonObject got = actual.value(section).toObject();
        for (const QString& key : want.keys()) {
            if (got.value(key) != want.value(key)) {
                qWarning().noquote() << section << key << "differs";
            }
        }
        QCOMPARE(got.keys(), want.keys());
        QCOMPARE(got, want);
    }
    QCOMPARE(actual.keys(), expected.keys());
}

} // namespace

class TestRulesGolden : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// The daemon's and the editor's path: a RuleStore on the file keeps every
    /// rule and action, and its save writes the same rules back.
    void storeKeepsAndSavesTheGoldenFile()
    {
        const QJsonObject golden = readObject(goldenPath(QStringLiteral("rules.json")));
        QVERIFY(!golden.isEmpty());
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("rules.json"));
        QVERIFY(QFile::copy(goldenPath(QStringLiteral("rules.json")), path));
        QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);

        RuleStore store(path);
        QCOMPARE(store.ruleSet().rules().size(), golden.value(QStringLiteral("rules")).toArray().size());
        QCOMPARE(actionCount(store.ruleSet()), actionCount(golden));
        QVERIFY(store.save());
        QCOMPARE(readObject(path), golden);
    }

    /// The effect's and the settings app's path: the rule set the daemon
    /// sends parses into the same rules and resolves the recorded slots.
    void pushedRuleSetResolvesTheRecordedSnapshot()
    {
        const auto loaded = RuleSet::loadFromFile(goldenPath(QStringLiteral("rules.json")));
        QVERIFY(loaded.has_value());
        const QByteArray wire = QJsonDocument(loaded->toJson()).toJson(QJsonDocument::Compact);
        const auto pushed = RuleSet::fromJson(QJsonDocument::fromJson(wire).object());
        QVERIFY(pushed.has_value());
        QCOMPARE(pushed->toJson(), readObject(goldenPath(QStringLiteral("rules.json"))));

        const QJsonObject expected = readObject(goldenPath(QStringLiteral("expected.json")));
        QVERIFY(!expected.isEmpty());
        compareSnapshot(evaluationSnapshot(*pushed), expected);
    }
};

QTEST_MAIN(TestRulesGolden)
#include "test_rules_golden.moc"
