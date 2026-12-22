// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "platform/HttpClient.h"

#include <QObject>
#include <QString>

namespace mira::platform {

/**
 * Fetches synced (.lrc) or plain lyrics from LRCLIB (matching YTDLnis YouTube Music workflow).
 */
class LyricsFetcher : public QObject {
    Q_OBJECT

public:
    explicit LyricsFetcher(HttpClient& http, QObject* parent = nullptr);

    void fetchAndSave(const QString& title,
                      const QString& artist,
                      const QString& outputDir,
                      const QString& baseFileName);

signals:
    void lyricsSaved(const QString& lrcPath);
    void lyricsNotFound(const QString& reason);

private:
    HttpClient& m_http;
};

} // namespace mira::platform
