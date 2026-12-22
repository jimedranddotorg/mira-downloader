// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>

namespace mira::platform::Logger {

void installMessageHandler();
QString logFilePath();
void writeLine(const QString& level, const QString& message);

} // namespace mira::platform::Logger
