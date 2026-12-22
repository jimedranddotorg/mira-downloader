// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/database/DatabaseManager.h"
#include "core/settings/SettingsStore.h"
#include "platform/BinaryManager.h"
#include "platform/DownloadManager.h"
#include "platform/HttpClient.h"
#include "platform/LyricsFetcher.h"
#include "platform/MetadataFetcher.h"
#include "platform/ObserveScheduler.h"
#include "platform/TerminalExecutor.h"
#include "platform/UpdateChecker.h"

#include <QHash>
#include <QMainWindow>
#include <QSet>

class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QStackedWidget;
class QSystemTrayIcon;
class QTableWidget;
class QQuickWidget;

namespace mira::ui {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(core::DatabaseManager& db,
               core::SettingsStore& settings,
               platform::BinaryManager& binaries,
               platform::DownloadManager& downloads,
               QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    QWidget* buildHomePage();
    QWidget* buildDownloadsPage();
    QWidget* buildHistoryPage();
    QWidget* buildSettingsPage();
    void setupTrayIcon();

    void startFromUrl(const QString& url, bool showCard);
    void enqueueAndStart(core::DownloadItem item, bool fetchLyrics = false);
    void syncQmlCardTheme();
    void refreshDownloadsTable();
    void refreshHistoryTable();
    void updateBinaryStatusLabel();

    core::DatabaseManager& m_db;
    core::SettingsStore& m_settings;
    platform::BinaryManager& m_binaries;
    platform::DownloadManager& m_downloads;
    platform::TerminalExecutor m_terminalExec;
    platform::ObserveScheduler m_observeScheduler;
    platform::HttpClient m_http;
    platform::LyricsFetcher m_lyrics;
    platform::MetadataFetcher m_quickMetaFetcher;
    platform::UpdateChecker m_updater;

    QListWidget* m_sidebar = nullptr;
    QStackedWidget* m_stack = nullptr;
    QSystemTrayIcon* m_tray = nullptr;

    QLineEdit* m_urlInput = nullptr;
    QLineEdit* m_historySearch = nullptr;
    QLabel* m_binaryStatus = nullptr;
    QTableWidget* m_downloadsTable = nullptr;
    QTableWidget* m_historyTable = nullptr;
    QPlainTextEdit* m_logOutput = nullptr;
#ifdef MIRA_HAS_QML_CARDS
    QQuickWidget* m_qmlCard = nullptr;
#endif
    QHash<std::int64_t, int> m_downloadRows;
    QSet<std::int64_t> m_lyricsRequestedIds;
};

} // namespace mira::ui
