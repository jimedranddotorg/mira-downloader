// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/models/Models.h"

namespace mira::core {

QString downloadTypeToString(DownloadType type) {
    switch (type) {
        case DownloadType::Auto:    return QStringLiteral("auto");
        case DownloadType::Audio:   return QStringLiteral("audio");
        case DownloadType::Video:   return QStringLiteral("video");
        case DownloadType::Command: return QStringLiteral("command");
    }
    return QStringLiteral("video");
}

DownloadType downloadTypeFromString(const QString& value) {
    const auto lower = value.trimmed().toLower();
    if (lower == QStringLiteral("auto"))    return DownloadType::Auto;
    if (lower == QStringLiteral("audio"))   return DownloadType::Audio;
    if (lower == QStringLiteral("command")) return DownloadType::Command;
    return DownloadType::Video;
}

QString downloadStatusToString(DownloadStatus status) {
    switch (status) {
        case DownloadStatus::Active:           return QStringLiteral("Active");
        case DownloadStatus::Cancelled:        return QStringLiteral("Cancelled");
        case DownloadStatus::Error:            return QStringLiteral("Error");
        case DownloadStatus::Paused:           return QStringLiteral("Paused");
        case DownloadStatus::PausedRedownload: return QStringLiteral("PausedRedownload");
        case DownloadStatus::Scheduled:        return QStringLiteral("Scheduled");
        case DownloadStatus::Queued:           return QStringLiteral("Queued");
        case DownloadStatus::QueuedRedownload: return QStringLiteral("QueuedRedownload");
        case DownloadStatus::Saved:            return QStringLiteral("Saved");
        case DownloadStatus::Processing:       return QStringLiteral("Processing");
        case DownloadStatus::Duplicate:        return QStringLiteral("Duplicate");
    }
    return QStringLiteral("Queued");
}

DownloadStatus downloadStatusFromString(const QString& value) {
    const auto v = value.trimmed();
    if (v == QStringLiteral("Active"))           return DownloadStatus::Active;
    if (v == QStringLiteral("Cancelled"))        return DownloadStatus::Cancelled;
    if (v == QStringLiteral("Error"))            return DownloadStatus::Error;
    if (v == QStringLiteral("Paused"))           return DownloadStatus::Paused;
    if (v == QStringLiteral("PausedRedownload")) return DownloadStatus::PausedRedownload;
    if (v == QStringLiteral("Scheduled"))        return DownloadStatus::Scheduled;
    if (v == QStringLiteral("QueuedRedownload")) return DownloadStatus::QueuedRedownload;
    if (v == QStringLiteral("Saved"))            return DownloadStatus::Saved;
    if (v == QStringLiteral("Processing"))       return DownloadStatus::Processing;
    if (v == QStringLiteral("Duplicate"))        return DownloadStatus::Duplicate;
    return DownloadStatus::Queued;
}

QJsonObject Format::toJson() const {
    return {
        {QStringLiteral("format_id"), formatId},
        {QStringLiteral("ext"), container},
        {QStringLiteral("vcodec"), vcodec},
        {QStringLiteral("acodec"), acodec},
        {QStringLiteral("encoding"), encoding},
        {QStringLiteral("filesize"), static_cast<qint64>(filesize)},
        {QStringLiteral("format_note"), formatNote},
        {QStringLiteral("fps"), fps},
        {QStringLiteral("asr"), asr},
        {QStringLiteral("url"), url},
        {QStringLiteral("language"), lang},
        {QStringLiteral("tbr"), tbr},
    };
}

Format Format::fromJson(const QJsonObject& obj) {
    Format f;
    f.formatId = obj.value(QStringLiteral("format_id")).toString(
        obj.value(QStringLiteral("itag")).toString());
    f.container = obj.value(QStringLiteral("ext")).toString(
        obj.value(QStringLiteral("container")).toString(
            obj.value(QStringLiteral("format")).toString()));
    f.vcodec = obj.value(QStringLiteral("vcodec")).toString();
    f.acodec = obj.value(QStringLiteral("acodec")).toString();
    f.encoding = obj.value(QStringLiteral("encoding")).toString();
    if (obj.contains(QStringLiteral("filesize"))) {
        f.filesize = static_cast<std::int64_t>(obj.value(QStringLiteral("filesize")).toDouble());
    } else if (obj.contains(QStringLiteral("filesize_approx"))) {
        f.filesize = static_cast<std::int64_t>(obj.value(QStringLiteral("filesize_approx")).toDouble());
    } else if (obj.contains(QStringLiteral("clen"))) {
        f.filesize = static_cast<std::int64_t>(obj.value(QStringLiteral("clen")).toDouble());
    }
    f.formatNote = obj.value(QStringLiteral("format_note")).toString(
        obj.value(QStringLiteral("resolution")).toString(
            obj.value(QStringLiteral("audioQuality")).toString(
                obj.value(QStringLiteral("quality")).toString())));
    if (obj.contains(QStringLiteral("fps"))) {
        const auto v = obj.value(QStringLiteral("fps"));
        f.fps = v.isString() ? v.toString() : QString::number(v.toDouble());
    }
    if (obj.contains(QStringLiteral("asr"))) {
        const auto v = obj.value(QStringLiteral("asr"));
        f.asr = v.isString() ? v.toString() : QString::number(v.toDouble());
    }
    f.url = obj.value(QStringLiteral("url")).toString();
    f.lang = obj.value(QStringLiteral("language")).toString(
        obj.value(QStringLiteral("audioTrackLocale")).toString());
    if (obj.contains(QStringLiteral("tbr"))) {
        const auto v = obj.value(QStringLiteral("tbr"));
        f.tbr = v.isString() ? v.toString() : QString::number(v.toDouble());
    }
    return f;
}

QJsonObject ChapterItem::toJson() const {
    return {
        {QStringLiteral("start_time"), static_cast<qint64>(startTime)},
        {QStringLiteral("end_time"), static_cast<qint64>(endTime)},
        {QStringLiteral("title"), title},
    };
}

ChapterItem ChapterItem::fromJson(const QJsonObject& obj) {
    ChapterItem c;
    c.startTime = static_cast<std::int64_t>(obj.value(QStringLiteral("start_time")).toDouble());
    c.endTime = static_cast<std::int64_t>(obj.value(QStringLiteral("end_time")).toDouble());
    c.title = obj.value(QStringLiteral("title")).toString();
    return c;
}

QJsonObject AudioPreferences::toJson() const {
    QJsonObject obj{
        {QStringLiteral("embedThumb"), embedThumb},
        {QStringLiteral("splitByChapters"), splitByChapters},
        {QStringLiteral("sponsorBlockFilters"), QJsonArray::fromStringList(sponsorBlockFilters)},
        {QStringLiteral("bitrate"), bitrate},
    };
    if (cropThumb.has_value()) {
        obj.insert(QStringLiteral("cropThumb"), *cropThumb);
    }
    return obj;
}

AudioPreferences AudioPreferences::fromJson(const QJsonObject& obj) {
    AudioPreferences p;
    p.embedThumb = obj.value(QStringLiteral("embedThumb")).toBool(true);
    if (obj.contains(QStringLiteral("cropThumb")) && !obj.value(QStringLiteral("cropThumb")).isNull()) {
        p.cropThumb = obj.value(QStringLiteral("cropThumb")).toBool();
    }
    p.splitByChapters = obj.value(QStringLiteral("splitByChapters")).toBool(false);
    for (const auto& v : obj.value(QStringLiteral("sponsorBlockFilters")).toArray()) {
        p.sponsorBlockFilters.append(v.toString());
    }
    p.bitrate = obj.value(QStringLiteral("bitrate")).toString();
    return p;
}

QJsonObject VideoPreferences::toJson() const {
    return {
        {QStringLiteral("embedSubs"), embedSubs},
        {QStringLiteral("addChapters"), addChapters},
        {QStringLiteral("splitByChapters"), splitByChapters},
        {QStringLiteral("sponsorBlockFilters"), QJsonArray::fromStringList(sponsorBlockFilters)},
        {QStringLiteral("writeSubs"), writeSubs},
        {QStringLiteral("writeAutoSubs"), writeAutoSubs},
        {QStringLiteral("subsLanguages"), subsLanguages},
        {QStringLiteral("audioFormatIDs"), QJsonArray::fromStringList(audioFormatIDs)},
        {QStringLiteral("removeAudio"), removeAudio},
        {QStringLiteral("alsoDownloadAsAudio"), alsoDownloadAsAudio},
        {QStringLiteral("recodeVideo"), recodeVideo},
        {QStringLiteral("liveFromStart"), liveFromStart},
        {QStringLiteral("waitForVideoMinutes"), waitForVideoMinutes},
        {QStringLiteral("compatibilityMode"), compatibilityMode},
        {QStringLiteral("embedThumbnail"), embedThumbnail},
    };
}

VideoPreferences VideoPreferences::fromJson(const QJsonObject& obj) {
    VideoPreferences p;
    p.embedSubs = obj.value(QStringLiteral("embedSubs")).toBool(true);
    p.addChapters = obj.value(QStringLiteral("addChapters")).toBool(true);
    p.splitByChapters = obj.value(QStringLiteral("splitByChapters")).toBool(false);
    for (const auto& v : obj.value(QStringLiteral("sponsorBlockFilters")).toArray()) {
        p.sponsorBlockFilters.append(v.toString());
    }
    p.writeSubs = obj.value(QStringLiteral("writeSubs")).toBool(false);
    p.writeAutoSubs = obj.value(QStringLiteral("writeAutoSubs")).toBool(false);
    p.subsLanguages = obj.value(QStringLiteral("subsLanguages")).toString(QStringLiteral("en.*,.*-orig"));
    for (const auto& v : obj.value(QStringLiteral("audioFormatIDs")).toArray()) {
        p.audioFormatIDs.append(v.toString());
    }
    p.removeAudio = obj.value(QStringLiteral("removeAudio")).toBool(false);
    p.alsoDownloadAsAudio = obj.value(QStringLiteral("alsoDownloadAsAudio")).toBool(false);
    p.recodeVideo = obj.value(QStringLiteral("recodeVideo")).toBool(false);
    p.liveFromStart = obj.value(QStringLiteral("liveFromStart")).toBool(false);
    p.waitForVideoMinutes = obj.value(QStringLiteral("waitForVideoMinutes")).toInt(0);
    p.compatibilityMode = obj.value(QStringLiteral("compatibilityMode")).toBool(false);
    p.embedThumbnail = obj.value(QStringLiteral("embedThumbnail")).toBool(false);
    return p;
}

QJsonObject DownloadItem::toJson() const {
    QJsonObject obj{
        {QStringLiteral("id"), static_cast<qint64>(id)},
        {QStringLiteral("url"), url},
        {QStringLiteral("title"), title},
        {QStringLiteral("author"), author},
        {QStringLiteral("thumb"), thumb},
        {QStringLiteral("duration"), duration},
        {QStringLiteral("type"), downloadTypeToString(type)},
        {QStringLiteral("format"), format.toJson()},
        {QStringLiteral("container"), container},
        {QStringLiteral("downloadSections"), downloadSections},
        {QStringLiteral("allFormats"), formatsToJsonArray(allFormats)},
        {QStringLiteral("downloadPath"), downloadPath},
        {QStringLiteral("website"), website},
        {QStringLiteral("downloadSize"), downloadSize},
        {QStringLiteral("playlistTitle"), playlistTitle},
        {QStringLiteral("audioPreferences"), audioPreferences.toJson()},
        {QStringLiteral("videoPreferences"), videoPreferences.toJson()},
        {QStringLiteral("extraCommands"), extraCommands},
        {QStringLiteral("customFileNameTemplate"), customFileNameTemplate},
        {QStringLiteral("SaveThumb"), saveThumb},
        {QStringLiteral("status"), status},
        {QStringLiteral("downloadStartTime"), static_cast<qint64>(downloadStartTime)},
        {QStringLiteral("playlistURL"), playlistUrl},
        {QStringLiteral("incognito"), incognito},
        {QStringLiteral("availableSubtitles"), QJsonArray::fromStringList(availableSubtitles)},
        {QStringLiteral("rowNumber"), rowNumber},
    };
    if (logId.has_value()) obj.insert(QStringLiteral("logID"), static_cast<qint64>(*logId));
    if (playlistIndex.has_value()) obj.insert(QStringLiteral("playlistIndex"), *playlistIndex);
    return obj;
}

DownloadItem DownloadItem::fromJson(const QJsonObject& obj) {
    DownloadItem d;
    d.id = static_cast<std::int64_t>(obj.value(QStringLiteral("id")).toDouble());
    d.url = obj.value(QStringLiteral("url")).toString();
    d.title = obj.value(QStringLiteral("title")).toString();
    d.author = obj.value(QStringLiteral("author")).toString();
    d.thumb = obj.value(QStringLiteral("thumb")).toString();
    d.duration = obj.value(QStringLiteral("duration")).toString();
    d.type = downloadTypeFromString(obj.value(QStringLiteral("type")).toString());
    d.format = Format::fromJson(obj.value(QStringLiteral("format")).toObject());
    d.container = obj.value(QStringLiteral("container")).toString(QStringLiteral("Default"));
    d.downloadSections = obj.value(QStringLiteral("downloadSections")).toString();
    d.allFormats = formatsFromJsonArray(obj.value(QStringLiteral("allFormats")).toArray());
    d.downloadPath = obj.value(QStringLiteral("downloadPath")).toString();
    d.website = obj.value(QStringLiteral("website")).toString();
    d.downloadSize = obj.value(QStringLiteral("downloadSize")).toString();
    d.playlistTitle = obj.value(QStringLiteral("playlistTitle")).toString();
    d.audioPreferences = AudioPreferences::fromJson(obj.value(QStringLiteral("audioPreferences")).toObject());
    d.videoPreferences = VideoPreferences::fromJson(obj.value(QStringLiteral("videoPreferences")).toObject());
    d.extraCommands = obj.value(QStringLiteral("extraCommands")).toString();
    d.customFileNameTemplate = obj.value(QStringLiteral("customFileNameTemplate")).toString();
    d.saveThumb = obj.value(QStringLiteral("SaveThumb")).toBool(false);
    d.status = obj.value(QStringLiteral("status")).toString(QStringLiteral("Queued"));
    d.downloadStartTime = static_cast<std::int64_t>(obj.value(QStringLiteral("downloadStartTime")).toDouble());
    if (obj.contains(QStringLiteral("logID")) && !obj.value(QStringLiteral("logID")).isNull()) {
        d.logId = static_cast<std::int64_t>(obj.value(QStringLiteral("logID")).toDouble());
    }
    d.playlistUrl = obj.value(QStringLiteral("playlistURL")).toString();
    if (obj.contains(QStringLiteral("playlistIndex")) && !obj.value(QStringLiteral("playlistIndex")).isNull()) {
        d.playlistIndex = obj.value(QStringLiteral("playlistIndex")).toInt();
    }
    d.incognito = obj.value(QStringLiteral("incognito")).toBool(false);
    for (const auto& v : obj.value(QStringLiteral("availableSubtitles")).toArray()) {
        d.availableSubtitles.append(v.toString());
    }
    d.rowNumber = obj.value(QStringLiteral("rowNumber")).toInt(0);
    return d;
}

QJsonArray formatsToJsonArray(const std::vector<Format>& formats) {
    QJsonArray arr;
    for (const auto& f : formats) arr.append(f.toJson());
    return arr;
}

std::vector<Format> formatsFromJsonArray(const QJsonArray& arr) {
    std::vector<Format> out;
    out.reserve(static_cast<std::size_t>(arr.size()));
    for (const auto& v : arr) out.push_back(Format::fromJson(v.toObject()));
    return out;
}

QJsonArray chaptersToJsonArray(const std::vector<ChapterItem>& chapters) {
    QJsonArray arr;
    for (const auto& c : chapters) arr.append(c.toJson());
    return arr;
}

std::vector<ChapterItem> chaptersFromJsonArray(const QJsonArray& arr) {
    std::vector<ChapterItem> out;
    out.reserve(static_cast<std::size_t>(arr.size()));
    for (const auto& v : arr) out.push_back(ChapterItem::fromJson(v.toObject()));
    return out;
}

} // namespace mira::core
