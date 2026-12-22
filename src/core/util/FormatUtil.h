// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/models/Models.h"
#include <QStringList>
#include <vector>

namespace mira::core::FormatUtil {

QStringList supportedAudioContainers();
QStringList supportedVideoContainers();
std::vector<Format> genericAudioFormats();
std::vector<Format> genericVideoFormats();
QString formatFileSize(std::int64_t bytes);

} // namespace mira::core::FormatUtil
