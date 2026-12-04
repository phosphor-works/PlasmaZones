// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_settings_transfer.cpp
 * @brief SettingsTransfer, the whole-config export and import.
 *
 * The cases run against an isolated config home and a private bus with no
 * daemon. They pin the refusals and their messages, the export of the
 * in-memory store without a Save, the round trip of an import, and that an
 * import that the daemon did not reload still lands and tells the session.
 */

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "appstate/settingstransfer.h"
#include "common/engineruntimenamespace.h"
#include "helpers/IsolatedConfigGuard.h"

#include <PhosphorEngineRuntime/ConfigDefaults.h>
#include <PhosphorEngineRuntime/ConfigMigration.h>
#include <PhosphorEngineRuntime/Settings.h>

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

namespace {

QByteArray readBytes(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QJsonObject readJson(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QJsonDocument::fromJson(file.readAll()).object();
}

bool writeFile(const QString& path, const QByteArray& bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

QString lastReason(const QSignalSpy& spy)
{
    return spy.isEmpty() ? QString() : spy.last().at(0).toString();
}

} // namespace

class TestSettingsTransfer : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// An empty path is a URL that is not a local file, and a path with
    /// traversal that stays after cleaning is refused. Each says why.
    void refusesPathsItCannotUse()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        SettingsTransfer transfer(settings);
        QSignalSpy failed(&transfer, &SettingsTransfer::failed);
        QSignalSpy imported(&transfer, &SettingsTransfer::imported);

        QVERIFY(!transfer.exportAll(QString()));
        QCOMPARE(lastReason(failed), QStringLiteral("Settings can only be exported to a local file."));
        QVERIFY(!transfer.exportAll(QStringLiteral("../etc/x.json")));
        QCOMPARE(lastReason(failed), QStringLiteral("That export path is not allowed."));
        QVERIFY(!transfer.importAll(QString()));
        QCOMPARE(lastReason(failed), QStringLiteral("Settings can only be imported from a local file."));
        QVERIFY(!transfer.importAll(QStringLiteral("../etc/x.json")));
        QCOMPARE(lastReason(failed), QStringLiteral("That file path is not allowed."));
        QCOMPARE(imported.count(), 0);
    }

    /// Export onto the live config file is refused.
    void export_refusesTheLiveConfig()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        QVERIFY(settings.save());
        SettingsTransfer transfer(settings);
        QSignalSpy failed(&transfer, &SettingsTransfer::failed);
        QVERIFY(!transfer.exportAll(ConfigDefaults::configFilePath()));
        QCOMPARE(lastReason(failed),
                 QStringLiteral("That is the settings file this app is using. Export to a different file."));
    }

    /// Export writes the in-memory values, an unsaved edit included, and
    /// does not save the live config.
    void export_writesTheUnsavedStore()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        QVERIFY(settings.save());
        const QByteArray liveBefore = readBytes(ConfigDefaults::configFilePath());
        settings.setSnappingLayoutOrder({QStringLiteral("unsaved")});
        SettingsTransfer transfer(settings);
        QTemporaryDir dir;
        const QString out = dir.filePath(QStringLiteral("export.json"));
        QVERIFY(transfer.exportAll(out));
        QVERIFY(readBytes(out).contains("unsaved"));
        QCOMPARE(readBytes(ConfigDefaults::configFilePath()), liveBefore);
    }

    /// A file that is gone, not JSON, or from a newer schema is refused,
    /// and the live config stays as it was.
    void import_refusesWhatItCannotRead()
    {
        IsolatedConfigGuard guard;
        Settings settings;
        QVERIFY(settings.save());
        const QJsonObject liveBefore = readJson(ConfigDefaults::configFilePath());
        SettingsTransfer transfer(settings);
        QSignalSpy failed(&transfer, &SettingsTransfer::failed);
        QSignalSpy imported(&transfer, &SettingsTransfer::imported);
        QTemporaryDir dir;

        QVERIFY(!transfer.importAll(dir.filePath(QStringLiteral("missing.json"))));
        QCOMPARE(lastReason(failed), QStringLiteral("That settings file is no longer there."));

        const QString garbage = dir.filePath(QStringLiteral("garbage.json"));
        QVERIFY(writeFile(garbage, "{ not json"));
        QVERIFY(!transfer.importAll(garbage));
        QVERIFY(!lastReason(failed).isEmpty());

        const QString newer = dir.filePath(QStringLiteral("newer.json"));
        QJsonObject newerRoot;
        newerRoot.insert(ConfigDefaults::versionKey(), ConfigSchemaVersion + 1);
        QVERIFY(writeFile(newer, QJsonDocument(newerRoot).toJson()));
        const int before = failed.count();
        QVERIFY(!transfer.importAll(newer));
        QCOMPARE(failed.count(), before + 1);

        QCOMPARE(imported.count(), 0);
        QCOMPARE(readJson(ConfigDefaults::configFilePath()), liveBefore);
    }

    /// An exported file imports back: the live config takes its values and
    /// imported() tells the session. With no daemon to reload it, the import
    /// reports that it did not fully land.
    void import_roundTripsAnExport()
    {
        IsolatedConfigGuard guard;
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("export.json"));
        {
            Settings source;
            source.setSnappingLayoutOrder({QStringLiteral("from-export")});
            SettingsTransfer exporter(source);
            QVERIFY(exporter.exportAll(file));
        }
        Settings settings;
        QVERIFY(settings.save());
        SettingsTransfer transfer(settings);
        QSignalSpy failed(&transfer, &SettingsTransfer::failed);
        QSignalSpy imported(&transfer, &SettingsTransfer::imported);
        QVERIFY(!transfer.importAll(file));
        QCOMPARE(imported.count(), 1);
        QVERIFY(!failed.isEmpty());
        QVERIFY(lastReason(failed).startsWith(QStringLiteral("Your settings were imported")));
        QVERIFY(readBytes(ConfigDefaults::configFilePath()).contains("from-export"));
        QVERIFY(!QFile::exists(ConfigDefaults::configFilePath() + QStringLiteral(".bak")));
    }
};

QTEST_MAIN(TestSettingsTransfer)
#include "test_settings_transfer.moc"
