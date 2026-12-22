// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <cstdint>
#include <optional>
#include <vector>

namespace mira::core {

enum class DownloadType {
    Auto,
    Audio,
    Video,
    Command
};

QString downloadTypeToString(DownloadType type);
DownloadType downloadTypeFromString(const QString& value);

enum class DownloadStatus {
    Active,
    Cancelled,
    Error,
    Paused,
    PausedRedownload,
    Scheduled,
    Queued,
    QueuedRedownload,
    Saved,
    Processing,
    Duplicate
};

QString downloadStatusToString(DownloadStatus status);
DownloadStatus downloadStatusFromString(const QString& value);

struct Format {
    QString formatId;
    QString container;
    QString vcodec;
    QString acodec;
    QString encoding;
    std::int64_t filesize = 0;
    QString formatNote;
    QString fps;
    QString asr;
    QString url;
    QString lang;
    QString tbr;

    QJsonObject toJson() const;
    static Format fromJson(const QJsonObject& obj);
};

struct ChapterItem {
    std::int64_t startTime = 0;
    std::int64_t endTime = 0;
    QString title;

    QJsonObject toJson() const;
    static ChapterItem fromJson(const QJsonObject& obj);
};

struct AudioPreferences {
    bool embedThumb = true;
    std::optional<bool> cropThumb;
    bool splitByChapters = false;
    QStringList sponsorBlockFilters;
    QString bitrate;

    QJsonObject toJson() const;
    static AudioPreferences fromJson(const QJsonObject& obj);
};

struct VideoPreferences {
    bool embedSubs = true;
    bool addChapters = true;
    bool splitByChapters = false;
    QStringList sponsorBlockFilters;
    bool writeSubs = false;
    bool writeAutoSubs = false;
    QString subsLanguages = QStringLiteral("en.*,.*-orig");
    QStringList audioFormatIDs;
    bool removeAudio = false;
    bool alsoDownloadAsAudio = false;
    bool recodeVideo = false;
    bool liveFromStart = false;
    int waitForVideoMinutes = 0;
    bool compatibilityMode = false;
    bool embedThumbnail = false;

    QJsonObject toJson() const;
    static VideoPreferences fromJson(const QJsonObject& obj);
};

struct DownloadItem {
    std::int64_t id = 0;
    QString url;
    QString title;
    QString author;
    QString thumb;
    QString duration;
    DownloadType type = DownloadType::Video;
    Format format;
    QString container = QStringLiteral("Default");
    QString downloadSections;
    std::vector<Format> allFormats;
    QString downloadPath;
    QString website;
    QString downloadSize;
    QString playlistTitle;
    AudioPreferences audioPreferences;
    VideoPreferences videoPreferences;
    QString extraCommands;
    QString customFileNameTemplate;
    bool saveThumb = false;
    QString status = QStringLiteral("Queued");
    std::int64_t downloadStartTime = 0;
    std::optional<std::int64_t> logId;
    QString playlistUrl;
    std::optional<int> playlistIndex;
    bool incognito = false;
    QStringList availableSubtitles;
    int rowNumber = 0;

    QJsonObject toJson() const;
    static DownloadItem fromJson(const QJsonObject& obj);
};

struct HistoryItem {
    std::int64_t id = 0;
    QString url;
    QString title;
    QString author;
    QString duration;
    QString thumb;
    DownloadType type = DownloadType::Video;
    std::int64_t time = 0;
    QStringList downloadPath;
    QString website;
    Format format;
    std::int64_t filesize = 0;
    std::int64_t downloadId = 0;
    QString command;
};

struct CommandTemplate {
    std::int64_t id = 0;
    QString title;
    QString content;
    bool useAsExtraCommand = false;
    bool useAsExtraCommandAudio = true;
    bool useAsExtraCommandVideo = true;
    bool useAsExtraCommandDataFetching = false;
    bool preferredCommandTemplate = false;
    QStringList urlRegex;
};

struct CookieItem {
    std::int64_t id = 0;
    QString title;
    QString content;
};

struct LogItem {
    std::int64_t id = 0;
    QString title;
    QString log;
    std::int64_t time = 0;
    QString type;
};

enum class ObserveSourceStatus {
    Active,
    Stopped
};

enum class EveryCategory {
    Day,
    Week,
    Month,
    Hour,
    Minute
};

struct ObserveSourcesItem {
    std::int64_t id = 0;
    QString url;
    QString name;
    QString type;
    DownloadItem downloadItemTemplate;
    int everyNr = 1;
    EveryCategory everyCategory = EveryCategory::Day;
    std::int64_t everyTime = 0;
    QString weeklyConfig;
    QString monthlyConfig;
    ObserveSourceStatus status = ObserveSourceStatus::Active;
    std::int64_t startsTime = 0;
    std::int64_t endsDate = 0;
    int endsAfterCount = 0;
    int runCount = 0;
    bool getOnlyNewUploads = false;
    bool retryMissingDownloads = false;
    QStringList ignoredLinks;
    QStringList alreadyProcessedLinks;
    bool syncWithSource = false;
    std::int64_t lastObserved = 0;
};

struct ResultItem {
    std::int64_t id = 0;
    QString url;
    QString title;
    QString author;
    QString duration;
    QString thumb;
    QString website;
    QString playlistTitle;
    std::vector<Format> formats;
    QString urls;
    std::vector<ChapterItem> chapters;
    QString playlistUrl;
    std::optional<int> playlistIndex;
    std::int64_t creationTime = 0;
    QStringList availableSubtitles;
};

struct SearchHistoryItem {
    std::int64_t id = 0;
    QString query;
    std::int64_t time = 0;
};

struct TerminalItem {
    std::int64_t id = 0;
    QString command;
};

QJsonArray formatsToJsonArray(const std::vector<Format>& formats);
std::vector<Format> formatsFromJsonArray(const QJsonArray& arr);
QJsonArray chaptersToJsonArray(const std::vector<ChapterItem>& chapters);
std::vector<ChapterItem> chaptersFromJsonArray(const QJsonArray& arr);

} // namespace mira::core
