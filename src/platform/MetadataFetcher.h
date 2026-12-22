// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/models/Models.h"
#include "platform/BinaryManager.h"

#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>
#include <vector>

namespace mira::platform {

struct MediaMetadata {
    bool ok = false;
    QString title;
    QString author;
    QString duration;
    QString thumbnail;
    QString website;
    std::vector<core::Format> formats;
    QString error;
};

/**
 * Fetches available formats via `yt-dlp -F <url>` and metadata in a single call.
 */
class MetadataFetcher : public QObject {
    Q_OBJECT

public:
    explicit MetadataFetcher(const BinaryManager& binaries, QObject* parent = nullptr);
    ~MetadataFetcher() override;

    void fetch(const QString& url);
    void cancel();

    static std::vector<core::Format> parseListFormatsOutput(const QString& text);
    static void parseMetaLine(const QString& line, MediaMetadata& meta);

signals:
    void finished(const mira::platform::MediaMetadata& metadata);

private:
    const BinaryManager& m_binaries;
    QProcess* m_process = nullptr;
    QTimer m_timeoutTimer;
};

} // namespace mira::platform
