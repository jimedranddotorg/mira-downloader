// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/util/UrlUtil.h"

#include <QRegularExpression>
#include <array>

namespace mira::core::UrlUtil {

bool isYoutubeUrl(const QString& url) {
    return url.contains(QStringLiteral("youtube.com")) ||
           url.contains(QStringLiteral("youtu.be"));
}

bool isYoutubeWatchVideosUrl(const QString& url) {
    return url.contains(QStringLiteral("youtube.com/watch_videos"));
}

bool isUrl(const QString& text) {
    return text.startsWith(QStringLiteral("http://")) ||
           text.startsWith(QStringLiteral("https://"));
}

std::optional<QString> getIdFromYoutubeUrl(const QString& url) {
    static const std::array<QRegularExpression, 4> kPatterns = {
        QRegularExpression(QStringLiteral(R"((?:youtube\.com/watch\?v=|youtu\.be/)([a-zA-Z0-9_-]{11}))")),
        QRegularExpression(QStringLiteral(R"(youtube\.com/shorts/([a-zA-Z0-9_-]{11}))")),
        QRegularExpression(QStringLiteral(R"(youtube\.com/embed/([a-zA-Z0-9_-]{11}))")),
        QRegularExpression(QStringLiteral(R"(youtube\.com/v/([a-zA-Z0-9_-]{11}))")),
    };
    for (const auto& re : kPatterns) {
        const auto match = re.match(url);
        if (match.hasMatch()) {
            return match.captured(1);
        }
    }
    return std::nullopt;
}

QString formatDuration(std::int64_t seconds) {
    if (seconds < 0) {
        return {};
    }
    const std::int64_t hours = seconds / 3600;
    const std::int64_t minutes = (seconds % 3600) / 60;
    const std::int64_t secs = seconds % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(minutes)
        .arg(secs, 2, 10, QLatin1Char('0'));
}

} // namespace mira::core::UrlUtil
