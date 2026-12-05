// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_animations_windows_config_page.cpp
 * @brief Animations > Windows, a ConfigPage over Settings with the Focused
 *        animation host setting as its data.
 *
 * These cases pin what AnimationsWindowsPage.qml relies on: the data has the
 * one key that the page owns (the Animations tree dirties, resets and
 * discards it with the page), the picker offers the three modes, the value
 * reads and writes the host setting, a discard puts back the saved value,
 * and the row is in the Focused card with its search anchor. Animations >
 * General no longer has the key.
 */

#include "common/engineruntimenamespace.h"
#include "common/hostsettings.h"

#include <QFile>
#include <QJSEngine>
#include <QQmlPropertyMap>
#include <QRegularExpression>
#include <QTest>

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/Settings.h>
#include "helpers/IsolatedConfigGuard.h"
#include "pages/configpage.h"
#include "pages/pagedata.h"
#include "pages/settingsvaluesource.h"

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

namespace {

QString readSource(const QString& path)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/settings/qml/") + path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

const PhosphorControl::ConfigKey& focusedModeKey()
{
    static const PhosphorControl::ConfigKey key{ConfigDefaults::animationsGroup(), HostSettings::focusedModeKey()};
    return key;
}

} // namespace

class TestAnimationsWindowsConfigPage : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// The data has the Focused animation key and nothing else, and the data
    /// of Animations > General does not have it, so only Windows (and the
    /// library leaves, which act on every key) dirty, reset and discard it.
    void data_hasOnlyTheFocusedModeKey()
    {
        QCOMPARE(PhosphorControl::configKeys(animationsWindowsPageEntries()),
                 PhosphorControl::ConfigKeyList{focusedModeKey()});
        QVERIFY(!PhosphorControl::configKeys(animationsGeneralPageEntries()).contains(focusedModeKey()));
    }

    /// The key is a key of the schema, so the page drops no entry.
    void page_keepsEveryEntry()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        SettingsValueSource source(settings);
        ConfigPage page(QStringLiteral("animations-windows"), source, animationsWindowsPageEntries());
        QCOMPARE(page.anchors().size(), animationsWindowsPageEntries().size());
    }

    /// The Focused animation picker offers the three modes, in order, with the
    /// words of the label table.
    void options_focusedModeOffersTheThreeModes()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        SettingsValueSource source(settings);
        ConfigPage page(QStringLiteral("animations-windows"), source, animationsWindowsPageEntries());
        const QVariantList options = page.options(QStringLiteral("animationFocusedMode"));
        QStringList values;
        for (const QVariant& option : options) {
            const QVariantMap map = option.toMap();
            QVERIFY(!map.value(QStringLiteral("text")).toString().isEmpty());
            values.append(map.value(QStringLiteral("value")).toString());
        }
        QCOMPARE(values,
                 (QStringList{QStringLiteral("always"), QStringLiteral("covered"), QStringLiteral("revealed")}));
    }

    /// The value is the one the host setting holds, and a write from the page
    /// is a staged edit of the host setting that the key's reset undoes.
    void values_readAndWriteTheHostSetting()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        HostSettings host(&settings);
        SettingsValueSource source(settings);
        ConfigPage page(QStringLiteral("animations-windows"), source, animationsWindowsPageEntries());
        const auto value = [&page] {
            return page.values()->value(QStringLiteral("animationFocusedMode")).toString();
        };
        QCOMPARE(value(), host.animationFocusedMode());

        QJSEngine engine;
        QJSEngine::setObjectOwnership(&page, QJSEngine::CppOwnership);
        engine.globalObject().setProperty(QStringLiteral("page"), engine.newQObject(&page));
        engine.evaluate(QStringLiteral("page.values.animationFocusedMode = \"revealed\""));
        QCOMPARE(host.animationFocusedMode(), QStringLiteral("revealed"));
        QVERIFY(settings.isKeyModified(focusedModeKey().first, focusedModeKey().second));

        host.setAnimationFocusedMode(QStringLiteral("covered"));
        QCOMPARE(value(), QStringLiteral("covered"));

        settings.resetKeys(PhosphorControl::configKeys(animationsWindowsPageEntries()));
        QCOMPARE(host.animationFocusedMode(), QStringLiteral("always"));
        QCOMPARE(value(), QStringLiteral("always"));
    }

    /// The key's discard puts back the saved value, in the host setting and in
    /// the page's values, and the key is then no longer modified.
    void values_discardRestoresTheSavedValue()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        HostSettings host(&settings);
        SettingsValueSource source(settings);
        ConfigPage page(QStringLiteral("animations-windows"), source, animationsWindowsPageEntries());
        host.setAnimationFocusedMode(QStringLiteral("covered"));
        QVERIFY(settings.save());

        host.setAnimationFocusedMode(QStringLiteral("revealed"));
        QVERIFY(settings.isKeyModified(focusedModeKey().first, focusedModeKey().second));

        settings.discardKeys(PhosphorControl::configKeys(animationsWindowsPageEntries()));
        QCOMPARE(host.animationFocusedMode(), QStringLiteral("covered"));
        QCOMPARE(page.values()->value(QStringLiteral("animationFocusedMode")).toString(), QStringLiteral("covered"));
        QVERIFY(!settings.isKeyModified(focusedModeKey().first, focusedModeKey().second));
    }

    /// The row binds the key through a ConfigComboBox and has its search
    /// anchor. It is the extraComponent of the Focused card, the card named by
    /// the entry's section, and that entry also gives the anchor to the card's
    /// placeholder. The page holds the anchor once, in focusedModeAnchor, and
    /// all three places read it. Animations > General has no such row any more.
    void qml_rowIsInTheFocusedCard()
    {
        const QString source = readSource(QStringLiteral("pages/animations/AnimationsWindowsPage.qml"));
        QVERIFY(!source.isEmpty());
        const QList<PhosphorControl::ConfigEntry> entries = animationsWindowsPageEntries();
        QCOMPARE(entries.size(), 1);
        const PhosphorControl::ConfigEntry& entry = entries.first();
        QCOMPARE(entry.section, QStringLiteral("window.appearance.focus"));
        QVERIFY2(
            source.contains(QStringLiteral("readonly property string focusedModeAnchor: \"%1\"").arg(entry.anchor)),
            qPrintable(entry.anchor));
        QVERIFY(source.contains(QLatin1String(" anchor: windowsPage.focusedModeAnchor")));
        QVERIFY(source.contains(QLatin1String("searchAnchor: windowsPage.focusedModeAnchor")));

        static const QRegularExpression kFocusedEntry(
            QStringLiteral("\"eventPath\":\\s*\"window\\.appearance\\.focus\"[^}]*"
                           "\"extraComponent\":\\s*(\\w+)[^}]*"
                           "\"extraAnchors\":\\s*\\[\\s*windowsPage\\.focusedModeAnchor\\s*\\]"));
        const QRegularExpressionMatch match = kFocusedEntry.match(source);
        QVERIFY2(match.hasMatch(), "the Focused entry has no extraComponent and extraAnchors");
        QVERIFY(source.contains(QStringLiteral("id: %1").arg(match.captured(1))));

        const QString general = readSource(QStringLiteral("pages/animations/AnimationsGeneralPage.qml"));
        QVERIFY(!general.isEmpty());
        QVERIFY(!general.contains(QLatin1String("animationFocusedMode")));
    }
};

QTEST_MAIN(TestAnimationsWindowsConfigPage)
#include "test_animations_windows_config_page.moc"
