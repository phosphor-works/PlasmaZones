// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_profiles_page_staging.cpp
 * @brief The Profiles page: the "unsaved changes" mark and Apply and Discard
 *        of the staged active profile.
 *
 * Activating a profile stages it: the active profile pointer changes only on
 * Save. ProfilePageController holds the staged pointer as a staging domain.
 * These cases register it with an ApplicationController as
 * SettingsController does, and check what the window reads: the `dirty`
 * property that the footer message follows, the dirty mark of the app, the
 * "profiles" entry of dirtyPageIds() (the list that a failed Apply on close
 * shows), and what Apply and Discard do with the pointer.
 */

#include "common/engineruntimenamespace.h"

#include <QFile>
#include <QSignalSpy>
#include <QTest>
#include <QUrl>

#include <PhosphorControl/ApplicationController.h>
#include <PhosphorEngineRuntime/Settings.h>

#include "helpers/IsolatedConfigGuard.h"
#include "pages/profilepagecontroller.h"
#include "rules/rulecontroller.h"
#include "stores/profilestore.h"

using namespace PlasmaZones;
using PlasmaZones::TestHelpers::IsolatedConfigGuard;

namespace {

QString readSource(const char* relativePath)
{
    QFile file(QStringLiteral(P_SOURCE_DIR "/") + QLatin1String(relativePath));
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

/// The objects of the Profiles page, registered as the settings app
/// registers them.
struct Fixture
{
    IsolatedConfigGuard guard;
    Settings settings;
    RuleController rules;
    QObject owner;
    ProfilePageController* profiles = new ProfilePageController(settings, rules, &owner);
    PhosphorControl::ApplicationController app;

    Fixture()
    {
        app.registerPage(profiles, QString(), QStringLiteral("Profiles"),
                         QUrl(QStringLiteral("qrc:/pages/profiles/ProfilesPage.qml")));
    }

    ProfileStore* store() const
    {
        return profiles->bridge();
    }

    bool rowActive(const QString& id) const
    {
        const QVariantList rows = store()->availableProfiles();
        for (const QVariant& row : rows) {
            const QVariantMap map = row.toMap();
            if (map.value(QStringLiteral("id")).toString() == id) {
                return map.value(QStringLiteral("active")).toBool();
            }
        }
        return false;
    }
};

} // namespace

class TestProfilesPageStaging : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// With no activation, nothing is staged.
    void start_isClean()
    {
        Fixture f;
        QVERIFY(!f.profiles->property("dirty").toBool());
        QVERIFY(!f.app.isDirty());
        QVERIFY(!f.app.dirtyPageIds().contains(QStringLiteral("profiles")));
    }

    /// A new profile matches the current settings, so it becomes the staged
    /// active profile at once: the page is dirty until Save.
    void create_stagesTheNewProfile()
    {
        Fixture f;
        QSignalSpy pageDirty(f.profiles, &PhosphorControl::StagingDomain::dirtyChanged);
        const QString id = f.store()->createProfile(QStringLiteral("Work"), QString(), QString());
        QVERIFY(!id.isEmpty());

        QVERIFY(f.profiles->property("dirty").toBool());
        QCOMPARE(pageDirty.count(), 1);
        QVERIFY(f.app.isDirty());
        QVERIFY(f.app.dirtyPageIds().contains(QStringLiteral("profiles")));
        QVERIFY(f.rowActive(id));
        QVERIFY(f.store()->committedActiveId().isEmpty());
    }

    /// Activation stages the pointer: the page and the app are dirty, the
    /// row shows the profile as active, and nothing is written yet.
    void activate_marksUnsavedChanges()
    {
        Fixture f;
        const QString work = f.store()->createProfile(QStringLiteral("Work"), QString(), QString());
        const QString home = f.store()->createProfile(QStringLiteral("Home"), QString(), QString());
        f.app.applyAll();
        QCOMPARE(f.store()->committedActiveId(), home);
        QVERIFY(!f.profiles->property("dirty").toBool());
        QVERIFY(!f.app.isDirty());

        QSignalSpy pageDirty(f.profiles, &PhosphorControl::StagingDomain::dirtyChanged);
        QSignalSpy appDirty(&f.app, &PhosphorControl::ApplicationController::dirtyChanged);
        QVERIFY(f.store()->activateProfile(work));

        QVERIFY(f.profiles->property("dirty").toBool());
        QCOMPARE(pageDirty.count(), 1);
        QVERIFY(f.app.isDirty());
        QVERIFY(appDirty.count() >= 1);
        QVERIFY(f.app.dirtyPageIds().contains(QStringLiteral("profiles")));
        QVERIFY(f.rowActive(work));
        QVERIFY(!f.rowActive(home));
        QCOMPARE(f.store()->committedActiveId(), home);
    }

    /// Apply writes the pointer and clears the mark.
    void apply_commitsThePointer()
    {
        Fixture f;
        const QString id = f.store()->createProfile(QStringLiteral("Work"), QString(), QString());
        QVERIFY(f.store()->activateProfile(id));

        f.app.applyAll();

        QCOMPARE(f.store()->committedActiveId(), id);
        QVERIFY(!f.profiles->property("dirty").toBool());
        QVERIFY(!f.app.isDirty());
        QVERIFY(!f.app.dirtyPageIds().contains(QStringLiteral("profiles")));
        QVERIFY(f.rowActive(id));
    }

    /// Discard puts back the pointer that was saved and clears the mark.
    void discard_revertsThePointer()
    {
        Fixture f;
        const QString work = f.store()->createProfile(QStringLiteral("Work"), QString(), QString());
        const QString home = f.store()->createProfile(QStringLiteral("Home"), QString(), QString());
        QVERIFY(f.store()->activateProfile(work));
        f.app.applyAll();
        QCOMPARE(f.store()->committedActiveId(), work);

        QVERIFY(f.store()->activateProfile(home));
        QVERIFY(f.profiles->property("dirty").toBool());
        QVERIFY(f.rowActive(home));

        f.app.discardAll();

        QCOMPARE(f.store()->committedActiveId(), work);
        QVERIFY(!f.profiles->property("dirty").toBool());
        QVERIFY(!f.app.isDirty());
        QVERIFY(!f.app.dirtyPageIds().contains(QStringLiteral("profiles")));
        QVERIFY(f.rowActive(work));
        QVERIFY(!f.rowActive(home));
    }

    /// A staged pointer that goes back to the saved one is not a change.
    void activateSaved_isClean()
    {
        Fixture f;
        const QString work = f.store()->createProfile(QStringLiteral("Work"), QString(), QString());
        const QString home = f.store()->createProfile(QStringLiteral("Home"), QString(), QString());
        QVERIFY(f.store()->activateProfile(work));
        f.app.applyAll();

        QVERIFY(f.store()->activateProfile(home));
        QVERIFY(f.app.isDirty());
        QVERIFY(f.store()->activateProfile(work));
        QVERIFY(!f.profiles->property("dirty").toBool());
        QVERIFY(!f.app.isDirty());
    }

    /// The footer message of the window follows the `dirty` property of the
    /// staging controller, which SettingsController gives as `profilesPage`.
    void window_readsTheStagingController()
    {
        const QString header = readSource("settings/src/controller/settingscontroller.h");
        QVERIFY(header.contains(QStringLiteral("Q_PROPERTY(ProfilePageController* profilesPage READ profilesPage")));
        const QString main = readSource("settings/qml/Main.qml");
        QVERIFY(main.contains(QStringLiteral("settingsController.profilesPage.dirty")));
    }
};

QTEST_MAIN(TestProfilesPageStaging)
#include "test_profiles_page_staging.moc"
