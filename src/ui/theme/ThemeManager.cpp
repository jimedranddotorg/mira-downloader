// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/theme/ThemeManager.h"

#include <QApplication>
#include <QPalette>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

namespace mira::ui {

namespace {

QPalette makeBreezeDarkPalette(const QColor& accent) {
    QPalette pal;
    const QColor window(0x20, 0x23, 0x26);
    const QColor base(0x14, 0x16, 0x18);
    const QColor altBase(0x1b, 0x1e, 0x21);
    const QColor button(0x2b, 0x2f, 0x34);
    const QColor text(0xef, 0xf0, 0xf1);
    const QColor muted(0x9a, 0x9f, 0xa5);
    const QColor mid(0x3b, 0x40, 0x46);
    const QColor midlight(0x2d, 0x31, 0x36);

    pal.setColor(QPalette::Window, window);
    pal.setColor(QPalette::WindowText, text);
    pal.setColor(QPalette::Base, base);
    pal.setColor(QPalette::AlternateBase, altBase);
    pal.setColor(QPalette::ToolTipBase, button);
    pal.setColor(QPalette::ToolTipText, text);
    pal.setColor(QPalette::Text, text);
    pal.setColor(QPalette::PlaceholderText, muted);
    pal.setColor(QPalette::Button, button);
    pal.setColor(QPalette::ButtonText, text);
    pal.setColor(QPalette::BrightText, Qt::white);
    pal.setColor(QPalette::Link, accent);
    pal.setColor(QPalette::Highlight, accent);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::Mid, mid);
    pal.setColor(QPalette::Midlight, midlight);
    pal.setColor(QPalette::Dark, QColor(0x10, 0x12, 0x14));
    pal.setColor(QPalette::Light, QColor(0x3a, 0x3f, 0x45));

    pal.setColor(QPalette::Disabled, QPalette::Text, muted);
    pal.setColor(QPalette::Disabled, QPalette::WindowText, muted);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    return pal;
}

QPalette makeBreezeLightPalette(const QColor& accent) {
    QPalette pal;
    const QColor window(0xef, 0xf0, 0xf1);
    const QColor base(0xfc, 0xfc, 0xfc);
    const QColor altBase(0xf5, 0xf6, 0xf7);
    const QColor button(0xe8, 0xea, 0xec);
    const QColor text(0x23, 0x26, 0x29);
    const QColor muted(0x6e, 0x73, 0x78);
    const QColor mid(0xc3, 0xc7, 0xcb);
    const QColor midlight(0xdd, 0xe0, 0xe3);

    pal.setColor(QPalette::Window, window);
    pal.setColor(QPalette::WindowText, text);
    pal.setColor(QPalette::Base, base);
    pal.setColor(QPalette::AlternateBase, altBase);
    pal.setColor(QPalette::ToolTipBase, base);
    pal.setColor(QPalette::ToolTipText, text);
    pal.setColor(QPalette::Text, text);
    pal.setColor(QPalette::PlaceholderText, muted);
    pal.setColor(QPalette::Button, button);
    pal.setColor(QPalette::ButtonText, text);
    pal.setColor(QPalette::BrightText, Qt::black);
    pal.setColor(QPalette::Link, accent);
    pal.setColor(QPalette::Highlight, accent);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::Mid, mid);
    pal.setColor(QPalette::Midlight, midlight);
    pal.setColor(QPalette::Dark, QColor(0xa6, 0xaa, 0xae));
    pal.setColor(QPalette::Light, Qt::white);

    pal.setColor(QPalette::Disabled, QPalette::Text, muted);
    pal.setColor(QPalette::Disabled, QPalette::WindowText, muted);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    return pal;
}

} // namespace

ThemeMode ThemeManager::modeFromString(const QString& name) {
    const QString lower = name.trimmed().toLower();
    if (lower == QStringLiteral("dark")) return ThemeMode::Dark;
    if (lower == QStringLiteral("light")) return ThemeMode::Light;
    return ThemeMode::System;
}

QString ThemeManager::modeToString(ThemeMode mode) {
    switch (mode) {
        case ThemeMode::Light: return QStringLiteral("Light");
        case ThemeMode::Dark:  return QStringLiteral("Dark");
        case ThemeMode::System:
        default:               return QStringLiteral("System");
    }
}

bool ThemeManager::isDarkActive(ThemeMode mode) {
    if (mode == ThemeMode::Dark) return true;
    if (mode == ThemeMode::Light) return false;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
    return QApplication::palette().color(QPalette::Window).lightness() < 128;
#endif
}

void ThemeManager::apply(QApplication& app, ThemeMode mode, const QColor& accent) {
    const QColor effAccent = accent.isValid() ? accent : QColor(0x3d, 0xae, 0xe9); // KDE Breeze blue

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    switch (mode) {
        case ThemeMode::System:
            app.styleHints()->unsetColorScheme();
            break;
        case ThemeMode::Light:
            app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
            break;
        case ThemeMode::Dark:
            app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
            break;
    }
#endif

    // Ensure a reliable cross-platform native/Breeze palette is applied immediately.
    if (mode == ThemeMode::Dark) {
        app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
        app.setPalette(makeBreezeDarkPalette(effAccent));
    } else if (mode == ThemeMode::Light) {
        app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
        app.setPalette(makeBreezeLightPalette(effAccent));
    } else {
        if (const QString breeze = QStringLiteral("Breeze"); QStyleFactory::keys().contains(breeze, Qt::CaseInsensitive)) {
            app.setStyle(QStyleFactory::create(breeze));
        }
        app.setPalette(app.style()->standardPalette());
    }

    // Subtle KDE-compatible rounded corner polish (no heavy web CSS overrides).
    app.setStyleSheet(QStringLiteral(R"(
        QGroupBox {
            border: 1px solid palette(mid);
            border-radius: 8px;
            margin-top: 10px;
            padding-top: 8px;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
        }
        QListWidget#SidebarNav {
            background: transparent;
            border: none;
            outline: 0;
        }
        QListWidget#SidebarNav::item {
            padding: 6px 10px;
            border-radius: 6px;
        }
        QListWidget#SidebarNav::item:selected {
            background-color: palette(highlight);
            color: palette(highlighted-text);
        }
        QLineEdit, QPlainTextEdit, QTableWidget {
            border-radius: 6px;
        }
        QPushButton {
            border-radius: 6px;
            padding: 5px 12px;
        }
    )"));
}

} // namespace mira::ui
