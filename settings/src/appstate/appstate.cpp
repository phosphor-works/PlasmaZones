// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appstate.h"

#include <utility>

namespace PlasmaZones {

namespace {

template<typename R, typename... Args>
R call(const std::function<R(Args...)>& fn, Args... args)
{
    if (!fn) {
        return R();
    }
    return fn(std::forward<Args>(args)...);
}

} // namespace

// ── DirtyState ─────────────────────────────────────────────────────────────

DirtyState::DirtyState(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

bool DirtyState::needsSave() const
{
    return call(m_access.needsSave);
}

QStringList DirtyState::dirtyPages() const
{
    return call(m_access.dirtyPages);
}

QString DirtyState::activeScope() const
{
    return call(m_access.activeScope);
}

bool DirtyState::isPageDirty(const QString& page) const
{
    return call<bool, const QString&>(m_access.isPageDirty, page);
}

QString DirtyState::scopeFor(const QString& page) const
{
    return call<QString, const QString&>(m_access.scopeFor, page);
}

bool DirtyState::supportsReset(const QString& page) const
{
    return call<bool, const QString&>(m_access.supportsReset, page);
}

bool DirtyState::supportsDiscard(const QString& page) const
{
    return call<bool, const QString&>(m_access.supportsDiscard, page);
}

// ── EditActions ────────────────────────────────────────────────────────────

EditActions::EditActions(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

void EditActions::beginExternal(const QString& page)
{
    call<void, const QString&>(m_access.beginExternal, page);
}

void EditActions::endExternal()
{
    call(m_access.endExternal);
}

void EditActions::resetPage(const QString& page)
{
    call<void, const QString&>(m_access.resetPage, page);
}

void EditActions::discardPage(const QString& page)
{
    call<void, const QString&>(m_access.discardPage, page);
}

void EditActions::resetAll()
{
    call(m_access.resetAll);
}

// ── ViewState ──────────────────────────────────────────────────────────────

ViewState::ViewState(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

bool ViewState::advancedMode() const
{
    return call(m_access.advancedMode);
}

void ViewState::setAdvancedMode(bool advanced)
{
    call<void, bool>(m_access.setAdvancedMode, advanced);
}

void ViewState::navigateTo(const QString& address)
{
    call<void, const QString&>(m_access.navigateTo, address);
}

// ── SettingsTransfer ───────────────────────────────────────────────────────

SettingsTransfer::SettingsTransfer(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

bool SettingsTransfer::exportAll(const QString& filePath)
{
    return call<bool, const QString&>(m_access.exportAll, filePath);
}

bool SettingsTransfer::importAll(const QString& filePath)
{
    return call<bool, const QString&>(m_access.importAll, filePath);
}

// ── ConfigFileState ────────────────────────────────────────────────────────

ConfigFileState::ConfigFileState(Access access, QObject* parent)
    : QObject(parent)
    , m_access(std::move(access))
{
}

QString ConfigFileState::path() const
{
    return call(m_access.path);
}

bool ConfigFileState::unreadable() const
{
    return call(m_access.unreadable);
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

AppState::AppState(Slices slices, QObject* daemon, QObject* parent)
    : QObject(parent)
    , m_dirty(new DirtyState(std::move(slices.dirty), this))
    , m_edits(new EditActions(std::move(slices.edits), this))
    , m_view(new ViewState(std::move(slices.view), this))
    , m_daemon(daemon)
    , m_transfer(new SettingsTransfer(std::move(slices.transfer), this))
    , m_configFile(new ConfigFileState(std::move(slices.configFile), this))
    , m_whatsNew(new WhatsNew(std::move(slices.whatsNew), this))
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
