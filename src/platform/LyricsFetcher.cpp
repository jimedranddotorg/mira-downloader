// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/LyricsFetcher.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrlQuery>

namespace mira::platform {

namespace {

QString sanitizeFileName(const QString& name) {
    QString out = name.trimmed();
    static const QRegularExpression kBadChars(QStringLiteral(R"([\\/:*?"<>|])"));
    out.replace(kBadChars, QStringLiteral("_"));
    return out.isEmpty() ? QStringLiteral("lyrics") : out;
}

} // namespace

LyricsFetcher::LyricsFetcher(HttpClient& http, QObject* parent)
    : QObject(parent)
    , m_http(http) {}

void LyricsFetcher::fetchAndSave(const QString& title,
                                 const QString& artist,
                                 const QString& outputDir,
                                 const QString& baseFileName) {
    if (title.trimmed().isEmpty()) {
        emit lyricsNotFound(tr("Missing track title for lyrics lookup."));
        return;
    }

    QUrl url(QStringLiteral("https://lrclib.net/api/get"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("track_name"), title.trimmed());
    if (!artist.trimmed().isEmpty()) {
        query.addQueryItem(QStringLiteral("artist_name"), artist.trimmed());
    }
    url.setQuery(query);

    m_http.get(url, [this, outputDir, baseFileName, title](bool ok, const QByteArray& body, const QString& err) {
        if (!ok) {
            emit lyricsNotFound(err.isEmpty() ? tr("Lyrics not found on LRCLIB.") : err);
            return;
        }
        const auto doc = QJsonDocument::fromJson(body);
        if (!doc.isObject()) {
            emit lyricsNotFound(tr("Invalid LRCLIB response."));
            return;
        }
        const QJsonObject obj = doc.object();
        QString lyrics = obj.value(QStringLiteral("syncedLyrics")).toString();
        if (lyrics.trimmed().isEmpty()) {
            lyrics = obj.value(QStringLiteral("plainLyrics")).toString();
        }
        if (lyrics.trimmed().isEmpty()) {
            emit lyricsNotFound(tr("No lyrics available for this track."));
            return;
        }

        QDir().mkpath(outputDir);
        const QString fileName = sanitizeFileName(baseFileName.isEmpty() ? title : baseFileName) + QStringLiteral(".lrc");
        const QString fullPath = QDir(outputDir).filePath(fileName);
        QFile file(fullPath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            emit lyricsNotFound(tr("Could not write lyrics file: %1").arg(fullPath));
            return;
        }
        file.write(lyrics.toUtf8());
        file.close();
        emit lyricsSaved(fullPath);
    });
}

} // namespace mira::platform
