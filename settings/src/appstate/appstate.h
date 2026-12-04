// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include "whatsnewhistory.h"

#include <functional>

namespace PlasmaZones {

// The app-wide state of the settings app, as slices. Each slice is a group of
// data that pages read together, with the actions that change it. A page gets
// only the slices that it reads, as parts of its ConfigPage. The shell
// (Main.qml) gets the whole AppState.
//
// A slice either owns its data (WhatsNew) or takes its reads and its actions
// as functions from the owner, which emits the change signals. Either way the
// data has one owner, and a test can give fakes or plain data. A property is
// data and has no side effect. An action is a Q_INVOKABLE function.

/// The unsaved changes: whether a Save has anything to write, which pages are
/// dirty, and the scope that the Reset and Discard of the active page act on.
class DirtyState : public QObject
{
    Q_OBJECT

    /// True when a Save has something to write.
    Q_PROPERTY(bool needsSave READ needsSave NOTIFY dirtyPagesChanged)
    /// The ids of the pages with unsaved changes.
    Q_PROPERTY(QStringList dirtyPages READ dirtyPages NOTIFY dirtyPagesChanged)
    /// The page id that the Reset and Discard of the active page act on. In
    /// simple mode a condensed page acts on its whole feature area.
    Q_PROPERTY(QString activeScope READ activeScope NOTIFY activeScopeChanged)

public:
    struct Access
    {
        std::function<bool()> needsSave;
        std::function<QStringList()> dirtyPages;
        std::function<QString()> activeScope;
        std::function<bool(const QString&)> isPageDirty;
        std::function<QString(const QString&)> scopeFor;
        std::function<bool(const QString&)> supportsReset;
        std::function<bool(const QString&)> supportsDiscard;
    };

    explicit DirtyState(Access access, QObject* parent = nullptr);

    bool needsSave() const;
    QStringList dirtyPages() const;
    QString activeScope() const;

    /// True when @p page, or a page in its group, has unsaved changes.
    Q_INVOKABLE bool isPageDirty(const QString& page) const;
    /// The id whose dirty state the sidebar row of @p page shows.
    Q_INVOKABLE QString scopeFor(const QString& page) const;
    Q_INVOKABLE bool supportsReset(const QString& page) const;
    Q_INVOKABLE bool supportsDiscard(const QString& page) const;

Q_SIGNALS:
    void dirtyPagesChanged();
    void activeScopeChanged();

private:
    Access m_access;
};

/// The actions that change settings outside one page: the external edit
/// envelope, Reset and Discard of a page, and the reset of all settings.
class EditActions : public QObject
{
    Q_OBJECT

public:
    struct Access
    {
        std::function<void(const QString&)> beginExternal;
        std::function<void()> endExternal;
        std::function<void(const QString&)> resetPage;
        std::function<void(const QString&)> discardPage;
        std::function<void()> resetAll;
    };

    explicit EditActions(Access access, QObject* parent = nullptr);

    /// Starts an edit that a control outside @p page makes on the settings of
    /// @p page, so that the edit marks @p page dirty. Each call needs one
    /// endExternal().
    Q_INVOKABLE void beginExternal(const QString& page);
    Q_INVOKABLE void endExternal();
    /// Stages the default values of @p page until Save.
    Q_INVOKABLE void resetPage(const QString& page);
    /// Reverts the unsaved changes of @p page.
    Q_INVOKABLE void discardPage(const QString& page);
    /// Resets every setting to its default value.
    Q_INVOKABLE void resetAll();

Q_SIGNALS:
    /// resetPage() or resetAll() changed nothing. @p page is empty for
    /// resetAll().
    void resetFailed(const QString& page, const QString& reason);
    /// discardPage() left some settings unchanged.
    void discardFailed(const QString& page, const QString& reason);

private:
    Access m_access;
};

/// What the window shows: the simple or the advanced mode, and the action that
/// opens a page. The active page is the `currentPageId` of the
/// ApplicationController, so it is not copied here.
class ViewState : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool advancedMode READ advancedMode NOTIFY advancedModeChanged)

public:
    struct Access
    {
        std::function<bool()> advancedMode;
        std::function<void(bool)> setAdvancedMode;
        std::function<void(const QString&)> navigateTo;
    };

    explicit ViewState(Access access, QObject* parent = nullptr);

    bool advancedMode() const;

    /// Shows the advanced pages and rows, or hides them. A page that the new
    /// mode hides is replaced by one that it shows.
    Q_INVOKABLE void setAdvancedMode(bool advanced);
    /// Opens the page of @p address ("page" or "page#anchor") and reveals the
    /// anchor.
    Q_INVOKABLE void navigateTo(const QString& address);

Q_SIGNALS:
    void advancedModeChanged();

private:
    Access m_access;
};

/// Export and import of all settings to and from a file.
class SettingsTransfer : public QObject
{
    Q_OBJECT

public:
    struct Access
    {
        std::function<bool(const QString&)> exportAll;
        std::function<bool(const QString&)> importAll;
    };

    explicit SettingsTransfer(Access access, QObject* parent = nullptr);

    /// Writes all settings to @p filePath. False and failed() when it cannot.
    Q_INVOKABLE bool exportAll(const QString& filePath);
    /// Reads all settings from @p filePath. False and failed() when it cannot.
    Q_INVOKABLE bool importAll(const QString& filePath);

Q_SIGNALS:
    void failed(const QString& reason);

private:
    Access m_access;
};

/// The health of the config file: where it is, and whether it can be read.
class ConfigFileState : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString path READ path CONSTANT)
    /// True while the config file cannot be read. Then the pages can show
    /// defaults, and a Save does not write that file.
    Q_PROPERTY(bool unreadable READ unreadable NOTIFY unreadableChanged)

public:
    struct Access
    {
        std::function<QString()> path;
        std::function<bool()> unreadable;
    };

    explicit ConfigFileState(Access access, QObject* parent = nullptr);

    QString path() const;
    bool unreadable() const;

Q_SIGNALS:
    void unreadableChanged();
    /// A Save did not write the config file.
    void writeFailed(const QString& reason);
    /// The service moved a config file that it could not read to
    /// @p backupPath.
    void quarantined(const QString& backupPath);

private:
    Access m_access;
};

/// The release history and what the user has not seen of it yet. It owns the
/// history (WhatsNewHistory) and the last seen version, which markSeen()
/// stores in the app settings.
class WhatsNew : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList entries READ entries CONSTANT)
    /// The version that the user saw last, when the app started.
    Q_PROPERTY(QString baselineVersion READ baselineVersion CONSTANT)
    /// The count of releases after the baseline version, when the app started.
    Q_PROPERTY(int unseenReleaseCount READ unseenReleaseCount CONSTANT)
    Q_PROPERTY(bool hasUnseen READ hasUnseen NOTIFY hasUnseenChanged)

public:
    /// The last seen version starts at the baseline of @p history.
    explicit WhatsNew(WhatsNewHistory history, QObject* parent = nullptr);

    QVariantList entries() const;
    QString baselineVersion() const;
    int unseenReleaseCount() const;
    bool hasUnseen() const;
    QString lastSeenVersion() const;

    /// Records that the user saw the newest release, and stores it.
    Q_INVOKABLE void markSeen();

Q_SIGNALS:
    void hasUnseenChanged();

private:
    WhatsNewHistory m_history;
    QString m_lastSeenVersion;
};

/// The one app-wide state object: the slices above, and the daemon. It holds
/// no data of its own. The owner gives the functions of each slice, and the
/// release history that the WhatsNew slice owns.
class AppState : public QObject
{
    Q_OBJECT

    Q_PROPERTY(PlasmaZones::DirtyState* dirty READ dirty CONSTANT)
    Q_PROPERTY(PlasmaZones::EditActions* edits READ edits CONSTANT)
    Q_PROPERTY(PlasmaZones::ViewState* view READ view CONSTANT)
    /// The DaemonController: `running`, `busy` and `setEnabled(bool)`. A
    /// QObject here, so that this file does not depend on D-Bus.
    Q_PROPERTY(QObject* daemon READ daemon CONSTANT)
    Q_PROPERTY(PlasmaZones::SettingsTransfer* transfer READ transfer CONSTANT)
    Q_PROPERTY(PlasmaZones::ConfigFileState* configFile READ configFile CONSTANT)
    Q_PROPERTY(PlasmaZones::WhatsNew* whatsNew READ whatsNew CONSTANT)

public:
    struct Slices
    {
        DirtyState::Access dirty;
        EditActions::Access edits;
        ViewState::Access view;
        SettingsTransfer::Access transfer;
        ConfigFileState::Access configFile;
        WhatsNewHistory whatsNew;
    };

    /// Makes the slices from @p slices. @p daemon is not owned.
    AppState(Slices slices, QObject* daemon, QObject* parent = nullptr);

    DirtyState* dirty() const;
    EditActions* edits() const;
    ViewState* view() const;
    QObject* daemon() const;
    SettingsTransfer* transfer() const;
    ConfigFileState* configFile() const;
    WhatsNew* whatsNew() const;

Q_SIGNALS:
    /// A controller outside the active page has a message for the user.
    void toastRequested(const QString& text);

private:
    DirtyState* m_dirty;
    EditActions* m_edits;
    ViewState* m_view;
    QObject* m_daemon;
    SettingsTransfer* m_transfer;
    ConfigFileState* m_configFile;
    WhatsNew* m_whatsNew;
};

} // namespace PlasmaZones
