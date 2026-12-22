// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/command/YTDLPCommandBuilder.h"
#include "core/util/UrlUtil.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QUuid>
#include <algorithm>

namespace mira::core {

YTDLPCommandBuilder::YTDLPCommandBuilder(const IPreferencesProvider& preferences,
                                         const IFileProvider& fileProvider,
                                         const IResourceProvider& resourceProvider)
    : m_preferences(preferences)
    , m_fileProvider(fileProvider)
    , m_resourceProvider(resourceProvider) {}

void YTDLPCommandBuilder::addOption(QStringList& target, const QString& flag) {
    target.append(flag);
}

void YTDLPCommandBuilder::addOption(QStringList& target, const QString& flag, const QString& value) {
    target.append(flag);
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    target.append(QStringLiteral("\"%1\"").arg(escaped));
}

bool YTDLPCommandBuilder::containsToken(const QStringList& target, const QString& needle) {
    for (const auto& token : target) {
        if (token.contains(needle)) {
            return true;
        }
    }
    return false;
}

YTDLPRequest YTDLPCommandBuilder::buildYoutubeDLRequest(const DownloadItem& downloadItem) const {
    bool useItemUrl = m_preferences.getBoolean(QStringLiteral("use_itemurl_instead_playlisturl"), false);

    // For /releases YouTube channel playlists that contain nested playlists
    if (UrlUtil::isYoutubeUrl(downloadItem.url) && !UrlUtil::getIdFromYoutubeUrl(downloadItem.url).has_value()) {
        useItemUrl = true;
    }

    QStringList request;
    QStringList arguments;
    std::optional<QString> baseUrl;

    if (downloadItem.url.endsWith(QStringLiteral(".txt"))) {
        addOption(request, QStringLiteral("-a"), downloadItem.url);
    } else if (downloadItem.playlistUrl.trimmed().isEmpty() ||
               downloadItem.playlistTitle.trimmed().isEmpty() ||
               useItemUrl) {
        if (!downloadItem.url.trimmed().isEmpty()) {
            baseUrl = downloadItem.url;
        }
    } else {
        const auto ytId = UrlUtil::getIdFromYoutubeUrl(downloadItem.url);
        if (!downloadItem.playlistIndex.has_value() ||
            (UrlUtil::isYoutubeUrl(downloadItem.url) && ytId.has_value())) {
            addOption(request,
                      QStringLiteral("--match-filter"),
                      QStringLiteral("id~='%1'").arg(ytId.value_or(QString())));
        } else {
            const int idx = *downloadItem.playlistIndex;
            addOption(request, QStringLiteral("-I"), QStringLiteral("%1:%1").arg(idx));
        }
        baseUrl = downloadItem.playlistUrl;
    }

    addOption(request, QStringLiteral("--newline"));

    QStringList metadataCommands;

    if (downloadItem.playlistIndex.has_value() && useItemUrl) {
        addOption(metadataCommands,
                  QStringLiteral("--parse-metadata"),
                  QStringLiteral(" %1: %(playlist_index)s").arg(*downloadItem.playlistIndex));
    }

    if (downloadItem.rowNumber > 0) {
        addOption(request, QStringLiteral("--autonumber-start"), QString::number(downloadItem.rowNumber));
    }

    const DownloadType type = downloadItem.type;
    const QString formattedPath = m_fileProvider.formatPath(downloadItem.downloadPath);
    const bool canWrite = m_fileProvider.canWrite(formattedPath);
    const bool writtenPath = type == DownloadType::Command &&
                             downloadItem.format.formatNote.contains(QStringLiteral("-P "));

    QString downDir;
    if (writtenPath || (!m_preferences.getBoolean(QStringLiteral("cache_downloads"), false) && canWrite)) {
        addOption(request, QStringLiteral("--no-quiet"));
        addOption(request, QStringLiteral("--no-simulate"));
        addOption(request, QStringLiteral("--print"), QStringLiteral("after_move:'%(filepath,_filename)s'"));
        downDir = formattedPath;
    } else {
        downDir = QStringLiteral("%1/%2").arg(m_fileProvider.getCachePath(), QString::number(downloadItem.id));
    }

    // Aria2 downloader
    if (m_preferences.getBoolean(QStringLiteral("aria2"), false)) {
        addOption(request, QStringLiteral("--downloader"), QStringLiteral("aria2c"));
        addOption(request, QStringLiteral("--no-check-certificates"));
    }

    // Concurrent fragments
    const int concurrentFragments = m_preferences.getInt(QStringLiteral("concurrent_fragments"), 1);
    if (concurrentFragments > 1) {
        addOption(request, QStringLiteral("-N"), QString::number(concurrentFragments));
    }

    // Retries
    const QString retries = m_preferences.getString(QStringLiteral("retries"), {});
    const QString fragmentRetries = m_preferences.getString(QStringLiteral("fragment_retries"), {});
    if (!retries.isEmpty()) addOption(request, QStringLiteral("--retries"), retries);
    if (!fragmentRetries.isEmpty()) addOption(request, QStringLiteral("--fragment-retries"), fragmentRetries);

    // Rate limit
    const QString limitRate = m_preferences.getString(QStringLiteral("limit_rate"), {});
    if (!limitRate.trimmed().isEmpty()) addOption(request, QStringLiteral("-r"), limitRate);

    // Buffer size
    const QString bufferSize = m_preferences.getString(QStringLiteral("buffer_size"), {});
    if (!bufferSize.trimmed().isEmpty()) {
        addOption(request, QStringLiteral("--buffer-size"), bufferSize);
        addOption(request, QStringLiteral("--no-resize-buffer"));
    }

    // Socket timeout
    const QString socketTimeout = m_preferences.getString(QStringLiteral("socket_timeout"), {});
    if (!socketTimeout.trimmed().isEmpty()) {
        addOption(request, QStringLiteral("--socket-timeout"), socketTimeout);
    }

    // Restrict filenames
    if (m_preferences.getBoolean(QStringLiteral("restrict_filenames"), true)) {
        addOption(request, QStringLiteral("--restrict-filenames"));
    }

    // Force IPv4
    if (m_preferences.getBoolean(QStringLiteral("force_ipv4"), false)) {
        addOption(request, QStringLiteral("-4"));
    }

    // Cookies
    if (m_preferences.getBoolean(QStringLiteral("use_cookies"), false)) {
        const auto cookieFile = m_fileProvider.getCookieFilePath();
        if (cookieFile.has_value() && !cookieFile->isEmpty()) {
            addOption(request, QStringLiteral("--cookies"), *cookieFile);
        } else {
            const QString browser = m_preferences.getString(QStringLiteral("cookies_browser"), {});
            if (!browser.trimmed().isEmpty()) {
                addOption(request, QStringLiteral("--cookies-from-browser"), browser.trimmed());
            }
        }
    }

    // No check certificates
    if (m_preferences.getBoolean(QStringLiteral("no_check_certificates"), false) &&
        !containsToken(request, QStringLiteral("--no-check-certificates"))) {
        addOption(request, QStringLiteral("--no-check-certificates"));
    }

    // Proxy
    const QString proxy = m_preferences.getString(QStringLiteral("proxy"), {});
    if (!proxy.trimmed().isEmpty()) {
        addOption(request, QStringLiteral("--proxy"), proxy);
    }

    // Keep cache/fragments
    if (m_preferences.getBoolean(QStringLiteral("keep_cache"), false)) {
        addOption(request, QStringLiteral("--keep-fragments"));
    }

    const bool embedMetadata = m_preferences.getBoolean(QStringLiteral("embed_metadata"), true);
    const QString thumbnailFormat = m_preferences.getString(QStringLiteral("thumbnail_format"), QStringLiteral("jpg"));
    QString filenameTemplate = downloadItem.customFileNameTemplate;

    if (downloadItem.type != DownloadType::Command) {
        if (m_preferences.getBoolean(QStringLiteral("no_part"), false)) {
            addOption(request, QStringLiteral("--no-part"));
        }

        const int trimLen = std::max(1, 254 - static_cast<int>(downDir.size()));
        addOption(request, QStringLiteral("--trim-filenames"), QString::number(trimLen));

        if (downloadItem.saveThumb) {
            addOption(request, QStringLiteral("--write-thumbnail"));
            addOption(request, QStringLiteral("--convert-thumbnails"), thumbnailFormat);
        }

        if (!m_preferences.getBoolean(QStringLiteral("mtime"), false)) {
            addOption(request, QStringLiteral("--no-mtime"));
        } else {
            addOption(request, QStringLiteral("--mtime"));
        }

        // SponsorBlock
        const QStringList sponsorBlockFilters =
            (downloadItem.type == DownloadType::Audio)
                ? downloadItem.audioPreferences.sponsorBlockFilters
                : downloadItem.videoPreferences.sponsorBlockFilters;

        if (m_preferences.getBoolean(QStringLiteral("use_sponsorblock"), true) &&
            !sponsorBlockFilters.isEmpty()) {
            QStringList nonEmpty;
            for (const auto& f : sponsorBlockFilters) {
                if (!f.trimmed().isEmpty()) nonEmpty.append(f.trimmed());
            }
            if (!nonEmpty.isEmpty()) {
                addOption(request, QStringLiteral("--sponsorblock-remove"), nonEmpty.join(QLatin1Char(',')));
                if (m_preferences.getBoolean(QStringLiteral("force_keyframes"), false)) {
                    addOption(request, QStringLiteral("--force-keyframes-at-cuts"));
                }
            }
        }

        // Title metadata
        if (!downloadItem.title.trimmed().isEmpty()) {
            QString escapedTitle = downloadItem.title;
            escapedTitle.replace(QLatin1Char('"'), QStringLiteral(R"(\\")"));
            metadataCommands.append(QStringLiteral("--replace-in-metadata"));
            metadataCommands.append(QStringLiteral("title"));
            metadataCommands.append(QStringLiteral("^.*$"));
            metadataCommands.append(QStringLiteral("\"%1\"").arg(escapedTitle));
            addOption(metadataCommands, QStringLiteral("--parse-metadata"), QStringLiteral("%(title)s:%(meta_title)s"));
        }

        // Author metadata
        if (!downloadItem.author.trimmed().isEmpty()) {
            QString escapedAuthor = downloadItem.author;
            escapedAuthor.replace(QLatin1Char('"'), QStringLiteral(R"(\\")"));
            metadataCommands.append(QStringLiteral("--replace-in-metadata"));
            metadataCommands.append(QStringLiteral("uploader"));
            metadataCommands.append(QStringLiteral("^.*$"));
            metadataCommands.append(QStringLiteral("\"%1\"").arg(escapedAuthor));
            addOption(metadataCommands, QStringLiteral("--parse-metadata"), QStringLiteral("%(uploader)s:%(artist)s"));
        }

        // Download sections (cuts)
        if (!downloadItem.downloadSections.trimmed().isEmpty()) {
            const QStringList sections = downloadItem.downloadSections.split(QLatin1Char(';'));
            for (const auto& section : sections) {
                if (section.trimmed().isEmpty()) continue;
                const QString firstToken = section.trimmed().split(QLatin1Char(' ')).first();
                addOption(request, QStringLiteral("--download-sections"), QStringLiteral("*%1").arg(firstToken));
                if (m_preferences.getBoolean(QStringLiteral("force_keyframes"), false) &&
                    !containsToken(request, QStringLiteral("--force-keyframes-at-cuts"))) {
                    addOption(request, QStringLiteral("--force-keyframes-at-cuts"));
                }
            }
            if (sections.size() > 1) {
                filenameTemplate = QStringLiteral("%(autonumber)d. %1 [%(section_start>%H∶%M∶%S)s]").arg(filenameTemplate);
            }
        }

        if (m_preferences.getBoolean(QStringLiteral("write_description"), false)) {
            addOption(request, QStringLiteral("--write-description"));
        }
    }

    if (m_preferences.getString(QStringLiteral("prevent_duplicate_downloads"), {}) ==
        QStringLiteral("download_archive")) {
        addOption(request, QStringLiteral("--download-archive"), m_fileProvider.getDownloadArchivePath());
    }

    switch (type) {
        case DownloadType::Audio:
            buildAudioRequest(request, metadataCommands, downloadItem, downDir,
                              filenameTemplate, embedMetadata, thumbnailFormat);
            break;
        case DownloadType::Video:
            buildVideoRequest(request, metadataCommands, downloadItem, downDir,
                              filenameTemplate, thumbnailFormat);
            break;
        case DownloadType::Command:
            if (!writtenPath) {
                addOption(request, QStringLiteral("-P"), downDir);
            }
            if (!downloadItem.format.formatNote.trimmed().isEmpty()) {
                addOption(request, downloadItem.format.formatNote);
            }
            break;
        case DownloadType::Auto:
            break;
    }

    // Fixed Kotlin infinite-recursion merge() bug: append metadata tokens directly
    request.append(metadataCommands);

    // Extra commands
    if (!downloadItem.extraCommands.trimmed().isEmpty() && downloadItem.type != DownloadType::Command) {
        static const QRegularExpression kCacheDirRegex(QStringLiteral(R"re(--cache-dir\s+(?:"([^"]+)"|(\S+)))re"));
        const auto match = kCacheDirRegex.match(downloadItem.extraCommands);
        if (match.hasMatch()) {
            const QString dirVal = !match.captured(1).isEmpty() ? match.captured(1) : match.captured(2);
            arguments.append(QStringLiteral("--cache-dir"));
            arguments.append(dirVal);
        }
        addOption(request, downloadItem.extraCommands);
    }

    // SponsorBlock API URL
    if (containsToken(request, QStringLiteral("sponsorblock"))) {
        const QString sbUrl = m_preferences.getString(QStringLiteral("sponsorblock_url"), {});
        if (!sbUrl.trimmed().isEmpty()) {
            addOption(request, QStringLiteral("--sponsorblock-api"), sbUrl);
        }
    }

    const QString cachePath = m_fileProvider.getCachePath();
    const QString uniqueId = QStringLiteral("%1%2")
                                 .arg(QDateTime::currentMSecsSinceEpoch())
                                 .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    const QString configFilePath = QStringLiteral("%1/%2.txt").arg(cachePath, uniqueId);

    arguments.append(QStringLiteral("--config-locations"));
    arguments.append(configFilePath);

    YTDLPRequest out;
    out.url = baseUrl;
    out.arguments = arguments;
    out.configFilePath = configFilePath;
    out.configContent = request.join(QLatin1Char(' '));
    return out;
}

void YTDLPCommandBuilder::buildAudioRequest(QStringList& request,
                                            QStringList& metadataCommands,
                                            const DownloadItem& downloadItem,
                                            const QString& downDir,
                                            const QString& filenameTemplate,
                                            bool embedMetadata,
                                            const QString& thumbnailFormat) const {
    const QStringList supportedContainers = m_resourceProvider.getStringArray(QStringLiteral("audio_containers"));
    const QString preferredLanguage = m_preferences.getString(QStringLiteral("audio_language"), {});

    QString audioQualityId = downloadItem.format.formatId;
    QString abrSort;

    const QString bestLabel = m_resourceProvider.getString(QStringLiteral("best_quality"));
    const QString worstLabel = m_resourceProvider.getString(QStringLiteral("worst_quality"));
    const QStringList genericFormats{
        QStringLiteral("0"), bestLabel, QStringLiteral("ba"), QStringLiteral("best"), QString(),
        worstLabel, QStringLiteral("wa"), QStringLiteral("worst"),
    };

    if (audioQualityId.trimmed().isEmpty() || genericFormats.contains(audioQualityId)) {
        audioQualityId = QStringLiteral("ba/b");
    } else if (audioQualityId.contains(QStringLiteral("kbps_ytdlnisgeneric"))) {
        abrSort = audioQualityId.split(QStringLiteral("kbps")).first();
        audioQualityId.clear();
    } else {
        audioQualityId += QStringLiteral("/ba/b");
    }

    if ((audioQualityId.isEmpty() || audioQualityId == QStringLiteral("ba/b")) && !preferredLanguage.trimmed().isEmpty()) {
        audioQualityId = QStringLiteral("ba[language^=%1]/ba/b").arg(preferredLanguage);
    }

    if (!audioQualityId.isEmpty()) {
        static const QRegularExpression kDashNumRegex(QStringLiteral(".*-[0-9]+.*"));
        if (kDashNumRegex.match(audioQualityId).hasMatch()) {
            const QString baseId = audioQualityId.split(QLatin1Char('-')).first();
            if (!downloadItem.format.lang.trimmed().isEmpty() && downloadItem.format.lang != QStringLiteral("None")) {
                audioQualityId = QStringLiteral("ba[format_id~='^(%1)'][language^=%2]/ba/b")
                                     .arg(baseId, downloadItem.format.lang);
            } else {
                audioQualityId = QStringLiteral("%1/%2").arg(audioQualityId, baseId);
            }
        }
        addOption(request, QStringLiteral("-f"), audioQualityId);
    }

    addOption(request, QStringLiteral("-x"));

    const QString ext = downloadItem.container;
    QStringList formatSorting;
    if (m_preferences.getBoolean(QStringLiteral("use_format_sorting"), false)) {
        formatSorting.append(QStringLiteral("hasaud"));
    }

    static const QRegularExpression kSkipExt(QStringLiteral("^(webm|Default)$"));
    if (!ext.trimmed().isEmpty() && !kSkipExt.match(ext).hasMatch() && supportedContainers.contains(ext)) {
        addOption(request, QStringLiteral("--audio-format"), ext);
        formatSorting.append(QStringLiteral("aext:%1").arg(ext));
    }

    if (downloadItem.format.formatId == worstLabel ||
        downloadItem.format.formatId == QStringLiteral("wa") ||
        downloadItem.format.formatId == QStringLiteral("worst")) {
        formatSorting.removeAll(QStringLiteral("size"));
        formatSorting.removeAll(QStringLiteral("+size"));
        formatSorting.prepend(QStringLiteral("+fps"));
        formatSorting.prepend(QStringLiteral("+res"));
        formatSorting.prepend(QStringLiteral("+br"));
    }

    if (!abrSort.isEmpty()) {
        formatSorting.prepend(QStringLiteral("abr:%1").arg(abrSort));
    }

    if (!downloadItem.downloadSections.trimmed().isEmpty()) {
        formatSorting.prepend(QStringLiteral("proto:https"));
    }

    if (!formatSorting.isEmpty()) {
        addOption(request, QStringLiteral("-S"), formatSorting.join(QLatin1Char(',')));
    }

    addOption(request, QStringLiteral("-P"), downDir);

    if (downloadItem.audioPreferences.splitByChapters && downloadItem.downloadSections.trimmed().isEmpty()) {
        addOption(request, QStringLiteral("--split-chapters"));
        addOption(request, QStringLiteral("-o"), QStringLiteral("chapter:%(section_title)s.%(ext)s"));
    } else {
        if (embedMetadata) {
            addOption(metadataCommands, QStringLiteral("--embed-metadata"));
        }

        const bool cropThumb = downloadItem.audioPreferences.cropThumb.value_or(
            m_preferences.getBoolean(QStringLiteral("crop_thumbnail"), true));
        if (downloadItem.audioPreferences.embedThumb) {
            addOption(metadataCommands, QStringLiteral("--embed-thumbnail"));
            if (!containsToken(request, QStringLiteral("--convert-thumbnails"))) {
                addOption(metadataCommands, QStringLiteral("--convert-thumbnails"), thumbnailFormat);
            }
            const QString cropConfig = QStringLiteral(R"(-vf crop="'if(gt(ih,iw),iw,ih)':'if(gt(iw,ih),ih,iw)'")");
            if (thumbnailFormat == QStringLiteral("jpg") && cropThumb) {
                request.append(QStringLiteral(R"(--ppa "ThumbnailsConvertor:-qmin 1 -q:v 1 %1")").arg(cropConfig));
            } else if (thumbnailFormat == QStringLiteral("jpg")) {
                request.append(QStringLiteral(R"(--ppa "ThumbnailsConvertor:-qmin 1 -q:v 1")"));
            } else if (cropThumb) {
                request.append(QStringLiteral(R"(--ppa "ThumbnailsConvertor:%1")").arg(cropConfig));
            }
        }

        if (!filenameTemplate.trimmed().isEmpty()) {
            QString tmpl = filenameTemplate;
            const QString suffix = QStringLiteral(".%(ext)s");
            if (tmpl.endsWith(suffix)) {
                tmpl.chop(suffix.size());
            }
            addOption(request, QStringLiteral("-o"), QStringLiteral("%1.%(ext)s").arg(tmpl));
        }
    }

    if (!downloadItem.audioPreferences.bitrate.trimmed().isEmpty()) {
        addOption(request, QStringLiteral("--audio-quality"), downloadItem.audioPreferences.bitrate);
    }
}

void YTDLPCommandBuilder::buildVideoRequest(QStringList& request,
                                            QStringList& metadataCommands,
                                            const DownloadItem& downloadItem,
                                            const QString& downDir,
                                            const QString& filenameTemplate,
                                            const QString& thumbnailFormat) const {
    const QStringList supportedContainers = m_resourceProvider.getStringArray(QStringLiteral("video_containers"));

    if (downloadItem.videoPreferences.addChapters) {
        if (m_preferences.getBoolean(QStringLiteral("use_sponsorblock"), true)) {
            addOption(request, QStringLiteral("--sponsorblock-mark"), QStringLiteral("all"));
        }
        addOption(request, QStringLiteral("--embed-chapters"));
    }

    const QString outputContainer = downloadItem.container;
    if (!outputContainer.isEmpty() && outputContainer != QStringLiteral("Default") &&
        supportedContainers.contains(outputContainer)) {
        const QString lower = outputContainer.toLower();
        if (downloadItem.videoPreferences.recodeVideo && lower != QStringLiteral("avi")) {
            addOption(request, QStringLiteral("--recode-video"), lower);
        } else if (downloadItem.videoPreferences.compatibilityMode) {
            addOption(request, QStringLiteral("--recode-video"), QStringLiteral("mp4"));
            addOption(request, QStringLiteral("--merge-output-format"), QStringLiteral("mp4/mkv"));
        } else {
            addOption(request, QStringLiteral("--merge-output-format"), lower);
        }

        static const QStringList kNoThumbContainers{
            QStringLiteral("webm"), QStringLiteral("avi"), QStringLiteral("flv"), QStringLiteral("gif")
        };
        if (!kNoThumbContainers.contains(lower) && downloadItem.videoPreferences.embedThumbnail) {
            addOption(metadataCommands, QStringLiteral("--embed-thumbnail"));
            if (!containsToken(request, QStringLiteral("--convert-thumbnails"))) {
                addOption(request, QStringLiteral("--convert-thumbnails"), thumbnailFormat);
            }
        }
    }

    QString videoF = downloadItem.format.formatId;
    QString audioF = downloadItem.videoPreferences.audioFormatIDs.join(QLatin1Char('+'));
    if (audioF.trimmed().isEmpty()) {
        audioF = QStringLiteral("ba");
    }
    if (downloadItem.videoPreferences.removeAudio) {
        audioF.clear();
    }

    const QString bestLabel = m_resourceProvider.getString(QStringLiteral("best_quality"));
    const QString worstLabel = m_resourceProvider.getString(QStringLiteral("worst_quality"));
    const QStringList defaultFormats = m_resourceProvider.getStringArray(QStringLiteral("video_formats_values"));
    const bool usingGeneric = defaultFormats.contains(videoF) || downloadItem.allFormats.empty();

    if (usingGeneric && (videoF == bestLabel || videoF == QStringLiteral("best") ||
                         videoF == worstLabel || videoF == QStringLiteral("worst"))) {
        videoF = QStringLiteral("bv");
    }

    QString fExpr;
    if (audioF.isEmpty()) {
        fExpr = QStringLiteral("%1/bv/b").arg(videoF);
    } else {
        fExpr = QStringLiteral("%1+%2/%1+ba/%1/b").arg(videoF, audioF);
    }
    if (fExpr.endsWith(QLatin1Char('/'))) {
        fExpr.chop(1);
    }

    QStringList formatSorting;
    if (downloadItem.format.formatId == worstLabel || downloadItem.format.formatId == QStringLiteral("worst")) {
        formatSorting.append({QStringLiteral("+br"), QStringLiteral("+res"), QStringLiteral("+fps")});
    }
    if (!downloadItem.downloadSections.trimmed().isEmpty()) {
        formatSorting.prepend(QStringLiteral("proto:https"));
    }
    if (!formatSorting.isEmpty()) {
        addOption(request, QStringLiteral("-S"), formatSorting.join(QLatin1Char(',')));
    }

    addOption(request, QStringLiteral("-f"), fExpr);

    if (downloadItem.videoPreferences.writeSubs) {
        addOption(request, QStringLiteral("--write-subs"));
    }
    if (downloadItem.videoPreferences.writeAutoSubs) {
        addOption(request, QStringLiteral("--write-auto-subs"));
    }
    if (downloadItem.videoPreferences.embedSubs) {
        if (m_preferences.getBoolean(QStringLiteral("no_keep_subs"), false) &&
            (downloadItem.videoPreferences.writeSubs || downloadItem.videoPreferences.writeAutoSubs)) {
            addOption(request, QStringLiteral("--compat-options"), QStringLiteral("no-keep-subs"));
        }
        addOption(request, QStringLiteral("--embed-subs"));
    }
    if (downloadItem.videoPreferences.embedSubs ||
        downloadItem.videoPreferences.writeSubs ||
        downloadItem.videoPreferences.writeAutoSubs) {
        const QString subFormat = m_preferences.getString(QStringLiteral("sub_format"), {});
        if (!subFormat.trimmed().isEmpty()) {
            addOption(request, QStringLiteral("--sub-format"), QStringLiteral("%1/best").arg(subFormat));
            addOption(request, QStringLiteral("--convert-subtitles"), subFormat);
        }
        const QString langs = downloadItem.videoPreferences.subsLanguages.isEmpty()
                                  ? QStringLiteral("en.*,.*-orig")
                                  : downloadItem.videoPreferences.subsLanguages;
        addOption(request, QStringLiteral("--sub-langs"), langs);
    }

    if (downloadItem.videoPreferences.removeAudio && outputContainer != QStringLiteral("gif")) {
        addOption(request, QStringLiteral("--use-postprocessor"), QStringLiteral("FFmpegCopyStream"));
        addOption(request, QStringLiteral("--ppa"), QStringLiteral("CopyStream:-c copy -an"));
    }

    addOption(request, QStringLiteral("-P"), downDir);

    if (downloadItem.videoPreferences.splitByChapters && downloadItem.downloadSections.trimmed().isEmpty()) {
        addOption(request, QStringLiteral("--split-chapters"));
        addOption(request, QStringLiteral("-o"), QStringLiteral("chapter:%(section_number)d - %(section_title)s.%(ext)s"));
    } else if (!filenameTemplate.trimmed().isEmpty()) {
        QString tmpl = filenameTemplate;
        const QString suffix = QStringLiteral(".%(ext)s");
        if (tmpl.endsWith(suffix)) {
            tmpl.chop(suffix.size());
        }
        addOption(request, QStringLiteral("-o"), QStringLiteral("%1.%(ext)s").arg(tmpl));
    }

    if (downloadItem.videoPreferences.liveFromStart) {
        addOption(request, QStringLiteral("--live-from-start"));
    }
    if (downloadItem.videoPreferences.waitForVideoMinutes > 0) {
        addOption(request, QStringLiteral("--wait-for-video"),
                  QString::number(downloadItem.videoPreferences.waitForVideoMinutes * 60));
    }
}

} // namespace mira::core
