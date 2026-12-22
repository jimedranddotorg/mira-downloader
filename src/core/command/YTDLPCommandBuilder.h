// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/models/Models.h"
#include "core/settings/SettingsStore.h"

#include <QString>
#include <QStringList>
#include <optional>

namespace mira::core {

class IFileProvider {
public:
    virtual ~IFileProvider() = default;
    virtual QString getCachePath() const = 0;
    virtual QString formatPath(const QString& path) const = 0;
    virtual bool canWrite(const QString& path) const = 0;
    virtual std::optional<QString> getCookieFilePath() const = 0;
    virtual QString getDownloadArchivePath() const = 0;
};

class IResourceProvider {
public:
    virtual ~IResourceProvider() = default;
    virtual QString getString(const QString& key) const = 0;
    virtual QStringList getStringArray(const QString& key) const = 0;
};

struct YTDLPRequest {
    std::optional<QString> url;
    QStringList arguments;
    QString configFilePath;
    QString configContent;
};

/**
 * Strict pure C++20 port of YTDLPCommandBuilder.kt.
 * Builds yt-dlp CLI arguments and config file content without GUI dependencies.
 */
class YTDLPCommandBuilder {
public:
    YTDLPCommandBuilder(const IPreferencesProvider& preferences,
                        const IFileProvider& fileProvider,
                        const IResourceProvider& resourceProvider);

    YTDLPRequest buildYoutubeDLRequest(const DownloadItem& downloadItem) const;

private:
    void buildAudioRequest(QStringList& request,
                           QStringList& metadataCommands,
                           const DownloadItem& downloadItem,
                           const QString& downDir,
                           const QString& filenameTemplate,
                           bool embedMetadata,
                           const QString& thumbnailFormat) const;

    void buildVideoRequest(QStringList& request,
                           QStringList& metadataCommands,
                           const DownloadItem& downloadItem,
                           const QString& downDir,
                           const QString& filenameTemplate,
                           const QString& thumbnailFormat) const;

    static void addOption(QStringList& target, const QString& flag);
    static void addOption(QStringList& target, const QString& flag, const QString& value);
    static bool containsToken(const QStringList& target, const QString& needle);

    const IPreferencesProvider& m_preferences;
    const IFileProvider& m_fileProvider;
    const IResourceProvider& m_resourceProvider;
};

} // namespace mira::core
