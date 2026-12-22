// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/util/AnsiStripper.h"

#include <QRegularExpression>

namespace mira::core::AnsiStripper {

QString strip(const QString& input) {
    static const QRegularExpression kAnsiRegex(QStringLiteral(R"(\x1B\[[0-?]*[ -/]*[@-~])"));
    QString out = input;
    out.remove(kAnsiRegex);
    return out;
}

} // namespace mira::core::AnsiStripper
