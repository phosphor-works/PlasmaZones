// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appstate.h"

#include "services/pageregistry.h"

#include <utility>

namespace PlasmaZones {

// ── DirtyState ─────────────────────────────────────────────────────────────

DirtyState::DirtyState(const PageRegistry& pages, const ISettingsSession& session, QObject* parent)
    : QObject(parent)
    , m_pages(pages)
    , m_session(session)
{
    connect(&pages, &PageRegistry::dirtyPagesChanged, this, &DirtyState::dirtyPagesChanged);
    connect(&pages, &PageRegistry::activeDirtyScopeChanged, this, &DirtyState::activeScopeChanged);
}

bool DirtyState::needsSave() const
{
    return m_pages.hasDirtyPages();
}

QStringList DirtyState::dirtyPages() const
{
    return m_pages.dirtyPages();
}

QString DirtyState::activeScope() const
{
    return m_pages.activeDirtyScope();
}

bool DirtyState::isPageDirty(const QString& page) const
{
    return m_session.isPageDirty(page);
}

QString DirtyState::scopeFor(const QString& page) const
{
    return m_pages.dirtyScopeFor(page);
}

bool DirtyState::supportsReset(const QString& page) const
{
    return m_session.pageSupportsReset(page);
}

bool DirtyState::supportsDiscard(const QString& page) const
{
    return m_session.pageSupportsDiscard(page);
}

// ── EditActions ────────────────────────────────────────────────────────────

EditActions::EditActions(PageRegistry& pages, ISettingsSession& session, QObject* parent)
    : QObject(parent)
    , m_pages(pages)
    , m_session(session)
{
}

void EditActions::beginExternal(const QString& page)
{
    m_pages.beginExternalEdit(page);
}

void EditActions::endExternal()
{
    m_pages.endExternalEdit();
}

void EditActions::resetPage(const QString& page)
{
    m_session.resetPage(page);
}

void EditActions::discardPage(const QString& page)
{
    m_session.discardPage(page);
}

void EditActions::resetAll()
{
    m_session.defaults();
}

// ── ViewState ──────────────────────────────────────────────────────────────

ViewState::ViewState(PageRegistry& pages, QObject* parent)
    : QObject(parent)
    , m_pages(pages)
{
    connect(&pages, &PageRegistry::advancedModeChanged, this, &ViewState::advancedModeChanged);
}

bool ViewState::advancedMode() const
{
    return m_pages.advancedMode();
}

void ViewState::setAdvancedMode(bool advanced)
{
    m_pages.setAdvancedMode(advanced);
}

void ViewState::navigateTo(const QString& address)
{
    m_pages.navigateTo(address);
}

// ── ConfigFileState ────────────────────────────────────────────────────────

ConfigFileState::ConfigFileState(const ISettingsSession& session, QObject* parent)
    : QObject(parent)
    , m_session(session)
{
}

QString ConfigFileState::path() const
{
    return m_session.configFilePath();
}

bool ConfigFileState::unreadable() const
{
    return m_session.configUnreadable();
}

// ── WhatsNew ───────────────────────────────────────────────────────────────

WhatsNew::WhatsNew(WhatsNewHistory history, QObject* parent)
    : QObject(parent)
    , m_history(std::move(history))
    , m_lastSeenVersion(m_history.baselineVersion)
{
}

QVariantList WhatsNew::entries() const
{
    return m_history.entries;
}

QString WhatsNew::baselineVersion() const
{
    return m_history.baselineVersion;
}

int WhatsNew::unseenReleaseCount() const
{
    return m_history.unseenReleaseCount;
}

bool WhatsNew::hasUnseen() const
{
    return whatsNewHasUnseen(m_history.entries, m_lastSeenVersion, m_history.appVersion);
}

QString WhatsNew::lastSeenVersion() const
{
    return m_lastSeenVersion;
}

void WhatsNew::markSeen()
{
    const QString latest = latestWhatsNewVersion(m_history.entries);
    if (latest.isEmpty() || m_lastSeenVersion == latest) {
        return;
    }
    m_lastSeenVersion = latest;
    storeLastSeenWhatsNewVersion(latest);
    Q_EMIT hasUnseenChanged();
}

// ── AppState ───────────────────────────────────────────────────────────────

AppState::AppState(PageRegistry& pages, ISettingsSession& session, SettingsTransfer* transfer, WhatsNewHistory whatsNew,
                   QObject* daemon, QObject* parent)
    : QObject(parent)
    , m_dirty(new DirtyState(pages, session, this))
    , m_edits(new EditActions(pages, session, this))
    , m_view(new ViewState(pages, this))
    , m_daemon(daemon)
    , m_transfer(transfer)
    , m_configFile(new ConfigFileState(session, this))
    , m_whatsNew(new WhatsNew(std::move(whatsNew), this))
{
}

DirtyState* AppState::dirty() const
{
    return m_dirty;
}

EditActions* AppState::edits() const
{
    return m_edits;
}

ViewState* AppState::view() const
{
    return m_view;
}

QObject* AppState::daemon() const
{
    return m_daemon;
}

SettingsTransfer* AppState::transfer() const
{
    return m_transfer;
}

ConfigFileState* AppState::configFile() const
{
    return m_configFile;
}

WhatsNew* AppState::whatsNew() const
{
    return m_whatsNew;
}

} // namespace PlasmaZones
