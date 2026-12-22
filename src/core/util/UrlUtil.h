// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>
#include <optional>

namespace mira::core::UrlUtil {

bool isYoutubeUrl(const QString& url);
bool isYoutubeWatchVideosUrl(const QString& url);
bool isUrl(const QString& text);
std::optional<QString> getIdFromYoutubeUrl(const QString& url);
QString formatDuration(std::int64_t seconds);

} // namespace mira::core::UrlUtil
