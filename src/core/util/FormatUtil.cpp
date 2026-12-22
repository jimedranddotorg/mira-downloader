// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/util/FormatUtil.h"

namespace mira::core::FormatUtil {

QStringList supportedAudioContainers() {
    return {
        QStringLiteral("m4a"),
        QStringLiteral("mp3"),
        QStringLiteral("ogg"),
        QStringLiteral("opus"),
        QStringLiteral("webm"),
        QStringLiteral("wav"),
        QStringLiteral("flac"),
    };
}

QStringList supportedVideoContainers() {
    return {
        QStringLiteral("mp4"),
        QStringLiteral("mkv"),
        QStringLiteral("webm"),
        QStringLiteral("flv"),
        QStringLiteral("avi"),
        QStringLiteral("gif"),
    };
}

std::vector<Format> genericAudioFormats() {
    std::vector<Format> formats;
    for (const auto& container : supportedAudioContainers()) {
        Format f;
        f.formatId = container;
        f.formatNote = QStringLiteral("ytdlnisgeneric");
        f.container = container;
        f.vcodec = QStringLiteral("none");
        f.acodec = container;
        formats.push_back(std::move(f));
    }
    return formats;
}

std::vector<Format> genericVideoFormats() {
    std::vector<Format> formats;
    const QStringList containers{
        QStringLiteral("mp4"),
        QStringLiteral("mkv"),
        QStringLiteral("webm"),
        QStringLiteral("flv"),
    };
    for (const auto& container : containers) {
        Format f;
        f.formatId = container;
        f.formatNote = QStringLiteral("ytdlnisgeneric");
        f.container = container;
        f.vcodec = container;
        f.acodec = QStringLiteral("none");
        formats.push_back(std::move(f));
    }
    return formats;
}

QString formatFileSize(std::int64_t bytes) {
    if (bytes <= 0) {
        return QStringLiteral("Unknown");
    }
    static const QStringList kUnits{
        QStringLiteral("B"),
        QStringLiteral("KiB"),
        QStringLiteral("MiB"),
        QStringLiteral("GiB"),
        QStringLiteral("TiB"),
    };
    double size = static_cast<double>(bytes);
    int unit = 0;
    while (size >= 1024.0 && unit + 1 < kUnits.size()) {
        size /= 1024.0;
        ++unit;
    }
    return QStringLiteral("%1 %2").arg(QString::number(size, 'f', unit == 0 ? 0 : 1), kUnits[unit]);
}

} // namespace mira::core::FormatUtil
