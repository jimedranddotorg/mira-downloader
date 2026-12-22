// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/database/DatabaseManager.h"
#include "core/settings/PreferenceKeys.h"
#include "core/settings/SettingsStore.h"
#include "platform/BinaryManager.h"
#include "platform/DownloadManager.h"
#include "platform/Logger.h"
#include "ui/MainWindow.h"
#include "ui/theme/ThemeManager.h"

#include <QApplication>
#include <QMessageBox>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("mira-downloader"));
    app.setApplicationDisplayName(QStringLiteral("Mira Downloader"));
    app.setOrganizationName(QStringLiteral("MiraDownloader"));
#ifdef MIRA_ROLLING_VERSION
    app.setApplicationVersion(QStringLiteral(MIRA_ROLLING_VERSION));
#else
    app.setApplicationVersion(QStringLiteral("0.1.0"));
#endif

    mira::platform::Logger::installMessageHandler();

    mira::core::SettingsStore settings;
    const auto themeMode = mira::ui::ThemeManager::modeFromString(
        settings.getString(QString::fromLatin1(mira::core::PreferenceKeys::kTheme), QStringLiteral("System")));
    const QColor accent(settings.getString(QString::fromLatin1(mira::core::PreferenceKeys::kAccent),
                                           QStringLiteral("#3b82f6")));
    mira::ui::ThemeManager::apply(app, themeMode, accent);

    mira::core::DatabaseManager db;
    if (!db.open()) {
        QMessageBox::critical(nullptr,
                              QStringLiteral("Mira Downloader"),
                              QStringLiteral("Failed to open SQLite database:\n%1").arg(db.lastError()));
        return 1;
    }

    mira::platform::BinaryManager binaries(settings);
    mira::platform::DownloadManager downloads(binaries);

    mira::ui::MainWindow window(db, settings, binaries, downloads);
    window.show();

    return app.exec();
}
