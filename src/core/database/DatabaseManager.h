// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/models/Models.h"

#include <QSqlDatabase>
#include <QString>
#include <optional>
#include <vector>

namespace mira::core {

class DatabaseManager {
public:
    explicit DatabaseManager(const QString& dbPath = {});
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool open();
    bool isOpen() const;
    QString lastError() const;
    QString databasePath() const;

    // Downloads
    std::vector<DownloadItem> getAllDownloads() const;
    std::optional<DownloadItem> getDownloadById(std::int64_t id) const;
    std::int64_t insertDownload(const DownloadItem& item);
    bool updateDownloadStatus(std::int64_t id, const QString& status);
    bool updateDownloadMetadata(std::int64_t id,
                                const QString& title,
                                const QString& author,
                                const QString& duration,
                                const QString& thumb);
    bool deleteDownload(std::int64_t id);
    bool deleteDownloadsByStatus(const QString& status);

    // History
    std::vector<HistoryItem> getAllHistory() const;
    std::int64_t insertHistory(const HistoryItem& item);
    bool deleteHistory(std::int64_t id);
    bool clearHistory();

    // Command templates
    std::vector<CommandTemplate> getAllTemplates() const;
    std::int64_t insertTemplate(const CommandTemplate& tmpl);
    bool deleteTemplate(std::int64_t id);

    // Cookies
    std::vector<CookieItem> getAllCookies() const;
    std::int64_t insertCookie(const CookieItem& cookie);
    bool deleteCookie(std::int64_t id);

    // Logs
    std::vector<LogItem> getAllLogs() const;
    std::int64_t insertLog(const LogItem& log);
    bool deleteLog(std::int64_t id);
    bool clearLogs();

    // Terminal history
    std::vector<TerminalItem> getTerminalHistory() const;
    std::int64_t insertTerminalCommand(const QString& command);
    bool deleteTerminalCommand(std::int64_t id);

    // Search history
    std::vector<SearchHistoryItem> getSearchHistory() const;
    std::int64_t insertSearchQuery(const QString& query, std::int64_t epochSecs);

    // Observe sources
    std::vector<ObserveSourcesItem> getAllObserveSources() const;
    std::int64_t insertObserveSource(const ObserveSourcesItem& item);
    bool updateObserveSourceStatus(std::int64_t id, ObserveSourceStatus status);
    bool markObserveSourceChecked(std::int64_t id, std::int64_t epochSecs);
    bool deleteObserveSource(std::int64_t id);

    static QString defaultDatabasePath();

private:
    bool runSchemaMigrations();
    bool execStatement(const QString& sql);

    QString m_dbPath;
    QString m_connectionName;
    QString m_lastError;
    QSqlDatabase m_db;
};

} // namespace mira::core
