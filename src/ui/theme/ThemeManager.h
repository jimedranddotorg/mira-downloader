// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QColor>
#include <QString>

class QApplication;

namespace mira::ui {

enum class ThemeMode {
    System,
    Light,
    Dark
};

class ThemeManager {
public:
    static void apply(QApplication& app, ThemeMode mode, const QColor& accent = QColor(0x3b, 0x82, 0xf6));
    static ThemeMode modeFromString(const QString& name);
    static QString modeToString(ThemeMode mode);
    static bool isDarkActive(ThemeMode mode);
};

} // namespace mira::ui
