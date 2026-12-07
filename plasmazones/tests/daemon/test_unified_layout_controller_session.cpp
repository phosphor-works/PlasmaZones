// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @file test_unified_layout_controller_session.cpp
 * @brief The picker, quick-slot and cycle presses with the setting
 *        "Layout switches: This session only" (workspace#138).
 *
 * The daemon opens a LayoutSwitchScope around each of those presses and
 * wires the registry's session-only provider to the setting. This suite
 * does the same with the controller and checks what each press stores:
 *
 *  - in a scope with the setting on, a manual, autotile or template card
 *    applies to the context and leaves the saved assignment as it was;
 *  - with the setting off, the same press is saved, as before;
 *  - an apply outside a scope (the mode toggle, the settings app) is saved
 *    and replaces the session switch of the context.
 */

#include <QScopedPointer>
#include "common/engineruntimenamespace.h"
#include <QTest>

#include <PhosphorLayoutApi/LayoutId.h>
#include <PhosphorZones/AssignmentEntry.h>
#include <PhosphorZones/Layout.h>
#include <PhosphorZones/LayoutRegistry.h>
#include <PhosphorZones/Zone.h>

#include <PhosphorEngineRuntime/Settings.h>
#include <PhosphorEngineRuntime/UnifiedLayoutController.h>
#include "helpers/IsolatedConfigGuard.h"
#include "helpers/LayoutRegistryTestHelpers.h"

#include <QDir>
#include <memory>

using namespace PlasmaZones;
using LayoutSupport = PhosphorEngine::IPlacementEngine::LayoutSupport;
using PhosphorZones::AssignmentEntry;
using PhosphorZones::LayoutRegistry;

namespace {
const QString Screen = QStringLiteral("DP-1");
}

class TestUnifiedLayoutControllerSession : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<TestHelpers::IsolatedConfigGuard> m_guard;
    QScopedPointer<LayoutRegistry> m_registry;
    std::unique_ptr<Settings> m_settings;
    std::unique_ptr<UnifiedLayoutController> m_controller;
    PhosphorZones::Layout* m_alpha = nullptr;
    PhosphorZones::Layout* m_beta = nullptr;
    int m_desktop = 0;

    PhosphorZones::Layout* addLayout(const QString& name)
    {
        auto* layout = new PhosphorZones::Layout(name);
        auto* zone = new PhosphorZones::Zone();
        zone->setRelativeGeometry(QRectF(0, 0, 1, 1));
        layout->addZone(zone);
        m_registry->addLayout(layout);
        return layout;
    }

    QString savedSnappingLayout() const
    {
        return m_registry->exactContextEntry(Screen, m_desktop, QString()).snappingLayout;
    }

private Q_SLOTS:
    void init()
    {
        m_guard = std::make_unique<TestHelpers::IsolatedConfigGuard>();
        m_registry.reset(TestHelpers::makeLayoutRegistry(QStringLiteral("phosphor-works/layouts")));
        const QString layoutDir = m_guard->dataPath() + QStringLiteral("/phosphor-works/layouts");
        QDir().mkpath(layoutDir);
        m_registry->setLayoutDirectory(layoutDir);
        m_settings = std::make_unique<Settings>(nullptr);
        // The daemon's wiring (EngineRuntime::initServices).
        m_registry->setSessionOnlyLayoutSwitchProvider([this]() {
            return m_settings->sessionOnlyLayoutSwitches();
        });
        m_alpha = addLayout(QStringLiteral("Alpha"));
        m_beta = addLayout(QStringLiteral("Beta"));
        m_desktop = m_registry->currentVirtualDesktopForScreen(Screen);
        m_registry->assignLayout(Screen, m_desktop, QString(), m_alpha);

        m_controller = std::make_unique<UnifiedLayoutController>(m_registry.data(), m_settings.get(), nullptr, nullptr);
        m_controller->setCurrentScreenName(Screen);
        m_controller->setCurrentLayoutSupport(LayoutSupport::Placement);
        m_controller->setLayoutFilter(/*manual=*/true, /*autotile=*/false, /*templates=*/false);
    }

    void cleanup()
    {
        m_controller.reset();
        m_registry.reset();
        m_settings.reset();
        m_guard.reset();
    }

    void defaultIsRemember()
    {
        QVERIFY(!m_settings->sessionOnlyLayoutSwitches());
    }

    void sessionOnly_pickerPressIsNotSaved()
    {
        m_settings->setSessionOnlyLayoutSwitches(true);
        {
            const LayoutRegistry::LayoutSwitchScope layoutSwitch(m_registry.data());
            QVERIFY(m_controller->applyLayoutById(m_beta->id().toString()));
        }
        QCOMPARE(m_registry->layoutForScreen(Screen, m_desktop, QString()), m_beta);
        QCOMPARE(savedSnappingLayout(), m_alpha->id().toString());
        QCOMPARE(m_registry->sessionAssignmentCount(), 1);
    }

    void sessionOnly_cycleIsNotSaved()
    {
        m_settings->setSessionOnlyLayoutSwitches(true);
        {
            const LayoutRegistry::LayoutSwitchScope layoutSwitch(m_registry.data());
            m_controller->cycleNext();
        }
        QCOMPARE(m_registry->layoutForScreen(Screen, m_desktop, QString()), m_beta);
        QCOMPARE(savedSnappingLayout(), m_alpha->id().toString());
        // The next press steps from the session layout, not the saved one.
        {
            const LayoutRegistry::LayoutSwitchScope layoutSwitch(m_registry.data());
            m_controller->cyclePrevious();
        }
        QCOMPARE(m_registry->layoutForScreen(Screen, m_desktop, QString()), m_alpha);
    }

    void sessionOnly_autotileCardIsNotSaved()
    {
        m_settings->setSessionOnlyLayoutSwitches(true);
        {
            const LayoutRegistry::LayoutSwitchScope layoutSwitch(m_registry.data());
            m_registry->assignLayoutById(Screen, m_desktop, QString(),
                                         PhosphorLayout::LayoutId::makeAutotileId(QStringLiteral("columns")));
        }
        QCOMPARE(m_registry->modeForScreen(Screen, m_desktop, QString()), AssignmentEntry::Autotile);
        QCOMPARE(m_registry->exactContextEntry(Screen, m_desktop, QString()).mode, AssignmentEntry::Snapping);
    }

    void remember_pickerPressIsSaved()
    {
        {
            const LayoutRegistry::LayoutSwitchScope layoutSwitch(m_registry.data());
            QVERIFY(m_controller->applyLayoutById(m_beta->id().toString()));
        }
        QCOMPARE(savedSnappingLayout(), m_beta->id().toString());
        QCOMPARE(m_registry->sessionAssignmentCount(), 0);
    }

    void sessionOnly_applyOutsideScopeIsSavedAndReplacesSessionSwitch()
    {
        m_settings->setSessionOnlyLayoutSwitches(true);
        {
            const LayoutRegistry::LayoutSwitchScope layoutSwitch(m_registry.data());
            QVERIFY(m_controller->applyLayoutById(m_beta->id().toString()));
        }
        // The mode toggle applies through the controller with no scope.
        QVERIFY(m_controller->applyLayoutById(m_alpha->id().toString()));
        QCOMPARE(m_registry->sessionAssignmentCount(), 0);
        QCOMPARE(m_registry->layoutForScreen(Screen, m_desktop, QString()), m_alpha);
        QCOMPARE(savedSnappingLayout(), m_alpha->id().toString());
    }
};

QTEST_MAIN(TestUnifiedLayoutControllerSession)
#include "test_unified_layout_controller_session.moc"
