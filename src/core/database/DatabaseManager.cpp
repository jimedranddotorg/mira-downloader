// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/database/DatabaseManager.h"
#include "core/settings/SettingsStore.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

namespace mira::core {

namespace {

QString nonNull(const QString& value) {
    return value.isNull() ? QStringLiteral("") : value;
}

QString jsonObjectToString(const QJsonObject& obj) {
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

QString jsonArrayToString(const QJsonArray& arr) {
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QJsonObject parseObject(const QString& text) {
    return QJsonDocument::fromJson(text.toUtf8()).object();
}

QJsonArray parseArray(const QString& text) {
    return QJsonDocument::fromJson(text.toUtf8()).array();
}

QStringList parseStringList(const QString& text) {
    QStringList list;
    for (const auto& v : parseArray(text)) {
        list.append(v.toString());
    }
    return list;
}

DownloadItem readDownloadRow(const QSqlQuery& q) {
    DownloadItem item;
    item.id = q.value(QStringLiteral("id")).toLongLong();
    item.url = q.value(QStringLiteral("url")).toString();
    item.title = q.value(QStringLiteral("title")).toString();
    item.author = q.value(QStringLiteral("author")).toString();
    item.thumb = q.value(QStringLiteral("thumb")).toString();
    item.duration = q.value(QStringLiteral("duration")).toString();
    item.type = downloadTypeFromString(q.value(QStringLiteral("type")).toString());
    item.format = Format::fromJson(parseObject(q.value(QStringLiteral("format")).toString()));
    item.container = q.value(QStringLiteral("container")).toString();
    item.downloadSections = q.value(QStringLiteral("downloadSections")).toString();
    item.allFormats = formatsFromJsonArray(parseArray(q.value(QStringLiteral("allFormats")).toString()));
    item.downloadPath = q.value(QStringLiteral("downloadPath")).toString();
    item.website = q.value(QStringLiteral("website")).toString();
    item.downloadSize = q.value(QStringLiteral("downloadSize")).toString();
    item.playlistTitle = q.value(QStringLiteral("playlistTitle")).toString();
    item.audioPreferences = AudioPreferences::fromJson(parseObject(q.value(QStringLiteral("audioPreferences")).toString()));
    item.videoPreferences = VideoPreferences::fromJson(parseObject(q.value(QStringLiteral("videoPreferences")).toString()));
    item.extraCommands = q.value(QStringLiteral("extraCommands")).toString();
    item.customFileNameTemplate = q.value(QStringLiteral("customFileNameTemplate")).toString();
    item.saveThumb = q.value(QStringLiteral("SaveThumb")).toInt() != 0;
    item.status = q.value(QStringLiteral("status")).toString();
    item.downloadStartTime = q.value(QStringLiteral("downloadStartTime")).toLongLong();
    if (!q.value(QStringLiteral("logID")).isNull()) {
        item.logId = q.value(QStringLiteral("logID")).toLongLong();
    }
    item.playlistUrl = q.value(QStringLiteral("playlistURL")).toString();
    if (!q.value(QStringLiteral("playlistIndex")).isNull()) {
        item.playlistIndex = q.value(QStringLiteral("playlistIndex")).toInt();
    }
    item.incognito = q.value(QStringLiteral("incognito")).toInt() != 0;
    item.availableSubtitles = parseStringList(q.value(QStringLiteral("availableSubtitles")).toString());
    item.rowNumber = q.value(QStringLiteral("rowNumber")).toInt();
    return item;
}

} // namespace

DatabaseManager::DatabaseManager(const QString& dbPath)
    : m_dbPath(dbPath.isEmpty() ? defaultDatabasePath() : dbPath)
    , m_connectionName(QStringLiteral("mira_db_%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces))) {}

DatabaseManager::~DatabaseManager() {
    if (m_db.isValid()) {
        if (m_db.isOpen()) {
            m_db.close();
        }
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

QString DatabaseManager::defaultDatabasePath() {
    const QString dataDir = SettingsStore::defaultAppDataDir();
    return QDir(dataDir).filePath(QStringLiteral("mira-downloader.db"));
}

bool DatabaseManager::open() {
    if (m_dbPath != QStringLiteral(":memory:")) {
        QDir().mkpath(QFileInfo(m_dbPath).absolutePath());
    }
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(m_dbPath);
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        return false;
    }
    execStatement(QStringLiteral("PRAGMA foreign_keys = ON;"));
    execStatement(QStringLiteral("PRAGMA journal_mode = WAL;"));
    return runSchemaMigrations();
}

bool DatabaseManager::isOpen() const {
    return m_db.isValid() && m_db.isOpen();
}

QString DatabaseManager::lastError() const {
    return m_lastError;
}

QString DatabaseManager::databasePath() const {
    return m_dbPath;
}

bool DatabaseManager::execStatement(const QString& sql) {
    QSqlQuery q(m_db);
    if (!q.exec(sql)) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::runSchemaMigrations() {
    // Compatible with YtdlnisDatabase.sq; unused legacy join tables are not recreated.
    const QStringList ddl = {
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS downloads (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                url TEXT NOT NULL,
                title TEXT NOT NULL,
                author TEXT NOT NULL,
                thumb TEXT NOT NULL,
                duration TEXT NOT NULL,
                type TEXT NOT NULL,
                format TEXT NOT NULL,
                container TEXT NOT NULL DEFAULT 'Default',
                downloadSections TEXT NOT NULL DEFAULT '',
                allFormats TEXT NOT NULL,
                downloadPath TEXT NOT NULL,
                website TEXT NOT NULL,
                downloadSize TEXT NOT NULL,
                playlistTitle TEXT NOT NULL,
                audioPreferences TEXT NOT NULL,
                videoPreferences TEXT NOT NULL,
                extraCommands TEXT NOT NULL DEFAULT '',
                customFileNameTemplate TEXT NOT NULL,
                SaveThumb INTEGER NOT NULL,
                status TEXT NOT NULL DEFAULT 'Queued',
                downloadStartTime INTEGER NOT NULL DEFAULT 0,
                logID INTEGER,
                playlistURL TEXT DEFAULT '',
                playlistIndex INTEGER,
                incognito INTEGER NOT NULL DEFAULT 0,
                availableSubtitles TEXT NOT NULL DEFAULT '[]',
                rowNumber INTEGER NOT NULL DEFAULT 0
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS history (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                url TEXT NOT NULL,
                title TEXT NOT NULL,
                author TEXT NOT NULL,
                duration TEXT NOT NULL,
                thumb TEXT NOT NULL,
                type TEXT NOT NULL,
                time INTEGER NOT NULL,
                downloadPath TEXT NOT NULL,
                website TEXT NOT NULL,
                format TEXT NOT NULL,
                filesize INTEGER NOT NULL DEFAULT 0,
                downloadId INTEGER NOT NULL DEFAULT 0,
                command TEXT NOT NULL DEFAULT ''
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS command_templates (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                content TEXT NOT NULL,
                useAsExtraCommand INTEGER NOT NULL,
                useAsExtraCommandAudio INTEGER NOT NULL,
                useAsExtraCommandVideo INTEGER NOT NULL,
                useAsExtraCommandDataFetching INTEGER NOT NULL,
                preferredCommandTemplate INTEGER NOT NULL,
                urlRegex TEXT NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS cookies (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                content TEXT NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS logs (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                log TEXT NOT NULL,
                time INTEGER NOT NULL,
                type TEXT NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS observe_sources (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                url TEXT NOT NULL,
                name TEXT NOT NULL,
                type TEXT NOT NULL,
                downloadItemTemplate TEXT NOT NULL,
                everyNr INTEGER NOT NULL,
                everyCategory TEXT NOT NULL,
                everyTime INTEGER NOT NULL,
                weeklyConfig TEXT,
                monthlyConfig TEXT,
                status TEXT NOT NULL,
                startsTime INTEGER NOT NULL,
                endsDate INTEGER NOT NULL DEFAULT 0,
                endsAfterCount INTEGER NOT NULL DEFAULT 0,
                runCount INTEGER NOT NULL DEFAULT 0,
                getOnlyNewUploads INTEGER NOT NULL DEFAULT 0,
                retryMissingDownloads INTEGER NOT NULL DEFAULT 0,
                ignoredLinks TEXT NOT NULL DEFAULT '[]',
                alreadyProcessedLinks TEXT NOT NULL DEFAULT '[]',
                syncWithSource INTEGER NOT NULL DEFAULT 0,
                lastObserved INTEGER NOT NULL DEFAULT 0
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS search_history (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                query TEXT NOT NULL,
                time INTEGER NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS terminal_history (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                command TEXT NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS template_shortcuts (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                content TEXT NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS results (
                id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,
                url TEXT NOT NULL,
                title TEXT NOT NULL,
                author TEXT NOT NULL,
                duration TEXT NOT NULL,
                thumb TEXT NOT NULL,
                website TEXT NOT NULL,
                playlistTitle TEXT NOT NULL,
                formats TEXT NOT NULL,
                urls TEXT NOT NULL,
                chapters TEXT NOT NULL,
                playlistURL TEXT NOT NULL,
                playlistIndex INTEGER,
                creationTime INTEGER NOT NULL,
                availableSubtitles TEXT NOT NULL
            )
        )"),
    };

    for (const auto& stmt : ddl) {
        if (!execStatement(stmt)) {
            return false;
        }
    }
    return true;
}

std::vector<DownloadItem> DatabaseManager::getAllDownloads() const {
    std::vector<DownloadItem> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM downloads ORDER BY id DESC"))) {
        while (q.next()) {
            out.push_back(readDownloadRow(q));
        }
    }
    return out;
}

std::optional<DownloadItem> DatabaseManager::getDownloadById(std::int64_t id) const {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT * FROM downloads WHERE id = ? LIMIT 1"));
    q.addBindValue(static_cast<qint64>(id));
    if (q.exec() && q.next()) {
        return readDownloadRow(q);
    }
    return std::nullopt;
}

std::int64_t DatabaseManager::insertDownload(const DownloadItem& item) {
    QSqlQuery q(m_db);
    if (item.id > 0) {
        q.prepare(QStringLiteral(R"(
            INSERT OR REPLACE INTO downloads (
                id, url, title, author, thumb, duration, type, format, container,
                downloadSections, allFormats, downloadPath, website, downloadSize,
                playlistTitle, audioPreferences, videoPreferences, extraCommands,
                customFileNameTemplate, SaveThumb, status, downloadStartTime, logID,
                playlistURL, playlistIndex, incognito, availableSubtitles, rowNumber
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        )"));
        q.addBindValue(static_cast<qint64>(item.id));
    } else {
        q.prepare(QStringLiteral(R"(
            INSERT INTO downloads (
                url, title, author, thumb, duration, type, format, container,
                downloadSections, allFormats, downloadPath, website, downloadSize,
                playlistTitle, audioPreferences, videoPreferences, extraCommands,
                customFileNameTemplate, SaveThumb, status, downloadStartTime, logID,
                playlistURL, playlistIndex, incognito, availableSubtitles, rowNumber
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        )"));
    }

    q.addBindValue(nonNull(item.url));
    q.addBindValue(nonNull(item.title));
    q.addBindValue(nonNull(item.author));
    q.addBindValue(nonNull(item.thumb));
    q.addBindValue(nonNull(item.duration));
    q.addBindValue(downloadTypeToString(item.type));
    q.addBindValue(jsonObjectToString(item.format.toJson()));
    q.addBindValue(nonNull(item.container));
    q.addBindValue(nonNull(item.downloadSections));
    q.addBindValue(jsonArrayToString(formatsToJsonArray(item.allFormats)));
    q.addBindValue(nonNull(item.downloadPath));
    q.addBindValue(nonNull(item.website));
    q.addBindValue(nonNull(item.downloadSize));
    q.addBindValue(nonNull(item.playlistTitle));
    q.addBindValue(jsonObjectToString(item.audioPreferences.toJson()));
    q.addBindValue(jsonObjectToString(item.videoPreferences.toJson()));
    q.addBindValue(nonNull(item.extraCommands));
    q.addBindValue(nonNull(item.customFileNameTemplate));
    q.addBindValue(item.saveThumb ? 1 : 0);
    q.addBindValue(nonNull(item.status));
    q.addBindValue(static_cast<qint64>(item.downloadStartTime));
    q.addBindValue(item.logId.has_value() ? QVariant(static_cast<qint64>(*item.logId)) : QVariant());
    q.addBindValue(nonNull(item.playlistUrl));
    q.addBindValue(item.playlistIndex.has_value() ? QVariant(*item.playlistIndex) : QVariant());
    q.addBindValue(item.incognito ? 1 : 0);
    q.addBindValue(jsonArrayToString(QJsonArray::fromStringList(item.availableSubtitles)));
    q.addBindValue(item.rowNumber);

    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return item.id > 0 ? item.id : q.lastInsertId().toLongLong();
}

bool DatabaseManager::updateDownloadStatus(std::int64_t id, const QString& status) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE downloads SET status = ? WHERE id = ?"));
    q.addBindValue(status);
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::updateDownloadMetadata(std::int64_t id,
                                             const QString& title,
                                             const QString& author,
                                             const QString& duration,
                                             const QString& thumb) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE downloads SET title = ?, author = ?, duration = ?, thumb = ? WHERE id = ?"));
    q.addBindValue(nonNull(title));
    q.addBindValue(nonNull(author));
    q.addBindValue(nonNull(duration));
    q.addBindValue(nonNull(thumb));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::deleteDownload(std::int64_t id) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM downloads WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::deleteDownloadsByStatus(const QString& status) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM downloads WHERE status = ?"));
    q.addBindValue(status);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

std::vector<HistoryItem> DatabaseManager::getAllHistory() const {
    std::vector<HistoryItem> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM history ORDER BY id DESC"))) {
        while (q.next()) {
            HistoryItem h;
            h.id = q.value(QStringLiteral("id")).toLongLong();
            h.url = q.value(QStringLiteral("url")).toString();
            h.title = q.value(QStringLiteral("title")).toString();
            h.author = q.value(QStringLiteral("author")).toString();
            h.duration = q.value(QStringLiteral("duration")).toString();
            h.thumb = q.value(QStringLiteral("thumb")).toString();
            h.type = downloadTypeFromString(q.value(QStringLiteral("type")).toString());
            h.time = q.value(QStringLiteral("time")).toLongLong();
            h.downloadPath = parseStringList(q.value(QStringLiteral("downloadPath")).toString());
            h.website = q.value(QStringLiteral("website")).toString();
            h.format = Format::fromJson(parseObject(q.value(QStringLiteral("format")).toString()));
            h.filesize = q.value(QStringLiteral("filesize")).toLongLong();
            h.downloadId = q.value(QStringLiteral("downloadId")).toLongLong();
            h.command = q.value(QStringLiteral("command")).toString();
            out.push_back(std::move(h));
        }
    }
    return out;
}

std::int64_t DatabaseManager::insertHistory(const HistoryItem& item) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"(
        INSERT INTO history (
            url, title, author, duration, thumb, type, time,
            downloadPath, website, format, filesize, downloadId, command
        ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    )"));
    q.addBindValue(nonNull(item.url));
    q.addBindValue(nonNull(item.title));
    q.addBindValue(nonNull(item.author));
    q.addBindValue(nonNull(item.duration));
    q.addBindValue(nonNull(item.thumb));
    q.addBindValue(downloadTypeToString(item.type));
    q.addBindValue(static_cast<qint64>(item.time));
    q.addBindValue(jsonArrayToString(QJsonArray::fromStringList(item.downloadPath)));
    q.addBindValue(nonNull(item.website));
    q.addBindValue(jsonObjectToString(item.format.toJson()));
    q.addBindValue(static_cast<qint64>(item.filesize));
    q.addBindValue(static_cast<qint64>(item.downloadId));
    q.addBindValue(nonNull(item.command));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool DatabaseManager::deleteHistory(std::int64_t id) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM history WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::clearHistory() {
    return execStatement(QStringLiteral("DELETE FROM history"));
}

std::vector<CommandTemplate> DatabaseManager::getAllTemplates() const {
    std::vector<CommandTemplate> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM command_templates ORDER BY id DESC"))) {
        while (q.next()) {
            CommandTemplate t;
            t.id = q.value(QStringLiteral("id")).toLongLong();
            t.title = q.value(QStringLiteral("title")).toString();
            t.content = q.value(QStringLiteral("content")).toString();
            t.useAsExtraCommand = q.value(QStringLiteral("useAsExtraCommand")).toInt() != 0;
            t.useAsExtraCommandAudio = q.value(QStringLiteral("useAsExtraCommandAudio")).toInt() != 0;
            t.useAsExtraCommandVideo = q.value(QStringLiteral("useAsExtraCommandVideo")).toInt() != 0;
            t.useAsExtraCommandDataFetching = q.value(QStringLiteral("useAsExtraCommandDataFetching")).toInt() != 0;
            t.preferredCommandTemplate = q.value(QStringLiteral("preferredCommandTemplate")).toInt() != 0;
            t.urlRegex = parseStringList(q.value(QStringLiteral("urlRegex")).toString());
            out.push_back(std::move(t));
        }
    }
    return out;
}

std::int64_t DatabaseManager::insertTemplate(const CommandTemplate& tmpl) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"(
        INSERT INTO command_templates (
            title, content, useAsExtraCommand, useAsExtraCommandAudio,
            useAsExtraCommandVideo, useAsExtraCommandDataFetching,
            preferredCommandTemplate, urlRegex
        ) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
    )"));
    q.addBindValue(tmpl.title);
    q.addBindValue(tmpl.content);
    q.addBindValue(tmpl.useAsExtraCommand ? 1 : 0);
    q.addBindValue(tmpl.useAsExtraCommandAudio ? 1 : 0);
    q.addBindValue(tmpl.useAsExtraCommandVideo ? 1 : 0);
    q.addBindValue(tmpl.useAsExtraCommandDataFetching ? 1 : 0);
    q.addBindValue(tmpl.preferredCommandTemplate ? 1 : 0);
    q.addBindValue(jsonArrayToString(QJsonArray::fromStringList(tmpl.urlRegex)));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool DatabaseManager::deleteTemplate(std::int64_t id) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM command_templates WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

std::vector<CookieItem> DatabaseManager::getAllCookies() const {
    std::vector<CookieItem> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM cookies ORDER BY id DESC"))) {
        while (q.next()) {
            CookieItem c;
            c.id = q.value(QStringLiteral("id")).toLongLong();
            c.title = q.value(QStringLiteral("title")).toString();
            c.content = q.value(QStringLiteral("content")).toString();
            out.push_back(std::move(c));
        }
    }
    return out;
}

std::int64_t DatabaseManager::insertCookie(const CookieItem& cookie) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO cookies (title, content) VALUES (?, ?)"));
    q.addBindValue(cookie.title);
    q.addBindValue(cookie.content);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool DatabaseManager::deleteCookie(std::int64_t id) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM cookies WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

std::vector<LogItem> DatabaseManager::getAllLogs() const {
    std::vector<LogItem> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM logs ORDER BY id DESC"))) {
        while (q.next()) {
            LogItem l;
            l.id = q.value(QStringLiteral("id")).toLongLong();
            l.title = q.value(QStringLiteral("title")).toString();
            l.log = q.value(QStringLiteral("log")).toString();
            l.time = q.value(QStringLiteral("time")).toLongLong();
            l.type = q.value(QStringLiteral("type")).toString();
            out.push_back(std::move(l));
        }
    }
    return out;
}

std::int64_t DatabaseManager::insertLog(const LogItem& log) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO logs (title, log, time, type) VALUES (?, ?, ?, ?)"));
    q.addBindValue(log.title);
    q.addBindValue(log.log);
    q.addBindValue(static_cast<qint64>(log.time));
    q.addBindValue(log.type);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool DatabaseManager::deleteLog(std::int64_t id) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM logs WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::clearLogs() {
    return execStatement(QStringLiteral("DELETE FROM logs"));
}

std::vector<TerminalItem> DatabaseManager::getTerminalHistory() const {
    std::vector<TerminalItem> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM terminal_history ORDER BY id DESC"))) {
        while (q.next()) {
            TerminalItem t;
            t.id = q.value(QStringLiteral("id")).toLongLong();
            t.command = q.value(QStringLiteral("command")).toString();
            out.push_back(std::move(t));
        }
    }
    return out;
}

std::int64_t DatabaseManager::insertTerminalCommand(const QString& command) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO terminal_history (command) VALUES (?)"));
    q.addBindValue(command);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool DatabaseManager::deleteTerminalCommand(std::int64_t id) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM terminal_history WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

std::vector<SearchHistoryItem> DatabaseManager::getSearchHistory() const {
    std::vector<SearchHistoryItem> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM search_history ORDER BY time DESC"))) {
        while (q.next()) {
            SearchHistoryItem s;
            s.id = q.value(QStringLiteral("id")).toLongLong();
            s.query = q.value(QStringLiteral("query")).toString();
            s.time = q.value(QStringLiteral("time")).toLongLong();
            out.push_back(std::move(s));
        }
    }
    return out;
}

std::int64_t DatabaseManager::insertSearchQuery(const QString& query, std::int64_t epochSecs) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO search_history (query, time) VALUES (?, ?)"));
    q.addBindValue(nonNull(query));
    q.addBindValue(static_cast<qint64>(epochSecs));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

namespace {

QString everyCategoryToString(EveryCategory cat) {
    switch (cat) {
        case EveryCategory::Minute: return QStringLiteral("MINUTE");
        case EveryCategory::Hour:   return QStringLiteral("HOUR");
        case EveryCategory::Day:    return QStringLiteral("DAY");
        case EveryCategory::Week:   return QStringLiteral("WEEK");
        case EveryCategory::Month:  return QStringLiteral("MONTH");
    }
    return QStringLiteral("DAY");
}

EveryCategory everyCategoryFromString(const QString& s) {
    const QString u = s.trimmed().toUpper();
    if (u == QStringLiteral("MINUTE")) return EveryCategory::Minute;
    if (u == QStringLiteral("HOUR"))   return EveryCategory::Hour;
    if (u == QStringLiteral("WEEK"))   return EveryCategory::Week;
    if (u == QStringLiteral("MONTH"))  return EveryCategory::Month;
    return EveryCategory::Day;
}

} // namespace

std::vector<ObserveSourcesItem> DatabaseManager::getAllObserveSources() const {
    std::vector<ObserveSourcesItem> out;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT * FROM observe_sources ORDER BY id DESC"))) {
        while (q.next()) {
            ObserveSourcesItem item;
            item.id = q.value(QStringLiteral("id")).toLongLong();
            item.url = q.value(QStringLiteral("url")).toString();
            item.name = q.value(QStringLiteral("name")).toString();
            item.type = q.value(QStringLiteral("type")).toString();
            item.downloadItemTemplate = DownloadItem::fromJson(parseObject(q.value(QStringLiteral("downloadItemTemplate")).toString()));
            item.everyNr = q.value(QStringLiteral("everyNr")).toInt();
            item.everyCategory = everyCategoryFromString(q.value(QStringLiteral("everyCategory")).toString());
            item.everyTime = q.value(QStringLiteral("everyTime")).toLongLong();
            item.weeklyConfig = q.value(QStringLiteral("weeklyConfig")).toString();
            item.monthlyConfig = q.value(QStringLiteral("monthlyConfig")).toString();
            item.status = q.value(QStringLiteral("status")).toString().toUpper() == QStringLiteral("ACTIVE")
                              ? ObserveSourceStatus::Active
                              : ObserveSourceStatus::Stopped;
            item.startsTime = q.value(QStringLiteral("startsTime")).toLongLong();
            item.endsDate = q.value(QStringLiteral("endsDate")).toLongLong();
            item.endsAfterCount = q.value(QStringLiteral("endsAfterCount")).toInt();
            item.runCount = q.value(QStringLiteral("runCount")).toInt();
            item.getOnlyNewUploads = q.value(QStringLiteral("getOnlyNewUploads")).toInt() != 0;
            item.retryMissingDownloads = q.value(QStringLiteral("retryMissingDownloads")).toInt() != 0;
            item.ignoredLinks = parseStringList(q.value(QStringLiteral("ignoredLinks")).toString());
            item.alreadyProcessedLinks = parseStringList(q.value(QStringLiteral("alreadyProcessedLinks")).toString());
            item.syncWithSource = q.value(QStringLiteral("syncWithSource")).toInt() != 0;
            item.lastObserved = q.value(QStringLiteral("lastObserved")).toLongLong();
            out.push_back(std::move(item));
        }
    }
    return out;
}

std::int64_t DatabaseManager::insertObserveSource(const ObserveSourcesItem& item) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"(
        INSERT INTO observe_sources (
            url, name, type, downloadItemTemplate, everyNr, everyCategory, everyTime,
            weeklyConfig, monthlyConfig, status, startsTime, endsDate, endsAfterCount,
            runCount, getOnlyNewUploads, retryMissingDownloads, ignoredLinks,
            alreadyProcessedLinks, syncWithSource, lastObserved
        ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    )"));
    q.addBindValue(nonNull(item.url));
    q.addBindValue(nonNull(item.name));
    q.addBindValue(nonNull(item.type));
    q.addBindValue(jsonObjectToString(item.downloadItemTemplate.toJson()));
    q.addBindValue(item.everyNr);
    q.addBindValue(everyCategoryToString(item.everyCategory));
    q.addBindValue(static_cast<qint64>(item.everyTime));
    q.addBindValue(item.weeklyConfig.isEmpty() ? QVariant() : QVariant(item.weeklyConfig));
    q.addBindValue(item.monthlyConfig.isEmpty() ? QVariant() : QVariant(item.monthlyConfig));
    q.addBindValue(item.status == ObserveSourceStatus::Active ? QStringLiteral("ACTIVE") : QStringLiteral("STOPPED"));
    q.addBindValue(static_cast<qint64>(item.startsTime));
    q.addBindValue(static_cast<qint64>(item.endsDate));
    q.addBindValue(item.endsAfterCount);
    q.addBindValue(item.runCount);
    q.addBindValue(item.getOnlyNewUploads ? 1 : 0);
    q.addBindValue(item.retryMissingDownloads ? 1 : 0);
    q.addBindValue(jsonArrayToString(QJsonArray::fromStringList(item.ignoredLinks)));
    q.addBindValue(jsonArrayToString(QJsonArray::fromStringList(item.alreadyProcessedLinks)));
    q.addBindValue(item.syncWithSource ? 1 : 0);
    q.addBindValue(static_cast<qint64>(item.lastObserved));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

bool DatabaseManager::updateObserveSourceStatus(std::int64_t id, ObserveSourceStatus status) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE observe_sources SET status = ? WHERE id = ?"));
    q.addBindValue(status == ObserveSourceStatus::Active ? QStringLiteral("ACTIVE") : QStringLiteral("STOPPED"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::markObserveSourceChecked(std::int64_t id, std::int64_t epochSecs) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE observe_sources SET lastObserved = ?, runCount = runCount + 1 WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(epochSecs));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::deleteObserveSource(std::int64_t id) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM observe_sources WHERE id = ?"));
    q.addBindValue(static_cast<qint64>(id));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

} // namespace mira::core
