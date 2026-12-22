// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/MainWindow.h"
#include "core/command/YTDLPCommandBuilder.h"
#include "core/settings/PreferenceKeys.h"
#include "core/util/FormatUtil.h"
#include "core/util/UrlUtil.h"
#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/DownloadCardDialog.h"
#include "ui/screens/CommandTemplatesScreen.h"
#include "ui/screens/CookiesScreen.h"
#include "ui/screens/ObserveSourcesScreen.h"
#include "ui/screens/TerminalScreen.h"
#include "ui/theme/ThemeManager.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QUrl>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#ifdef MIRA_HAS_QML_CARDS
#include <QQuickItem>
#include <QQuickWidget>
#endif

namespace mira::ui {

namespace {

QIcon themeIconOr(const QString& themeName, QStyle::StandardPixmap fallback, QWidget* ctx) {
    QIcon icon = QIcon::fromTheme(themeName);
    if (icon.isNull() && ctx) {
        icon = ctx->style()->standardIcon(fallback);
    }
    return icon;
}

class DesktopFileProvider final : public core::IFileProvider {
public:
    DesktopFileProvider(const core::SettingsStore& settings, const core::DatabaseManager& db)
        : m_settings(settings), m_db(db) {}
    QString getCachePath() const override {
        const QString custom = m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kCacheDirectory), {});
        return custom.isEmpty() ? core::SettingsStore::defaultCacheDir() : custom;
    }
    QString formatPath(const QString& path) const override {
        return QDir::toNativeSeparators(path);
    }
    bool canWrite(const QString& path) const override {
        QDir().mkpath(path);
        return QFileInfo(path).isWritable();
    }
    std::optional<QString> getCookieFilePath() const override {
        const auto cookies = m_db.getAllCookies();
        if (cookies.empty()) {
            return std::nullopt;
        }
        const QString& content = cookies.front().content;
        if (content.trimmed().isEmpty()) {
            return std::nullopt;
        }
        const QString dir = core::SettingsStore::defaultAppDataDir();
        QDir().mkpath(dir);
        const QString path = QDir(dir).filePath(QStringLiteral("cookies-active.txt"));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            return std::nullopt;
        }
        file.write(content.toUtf8());
        file.close();
        file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        return path;
    }
    QString getDownloadArchivePath() const override {
        return QDir(core::SettingsStore::defaultAppDataDir()).filePath(QStringLiteral("download-archive.txt"));
    }

private:
    const core::SettingsStore& m_settings;
    const core::DatabaseManager& m_db;
};

class DesktopResourceProvider final : public core::IResourceProvider {
public:
    QString getString(const QString& key) const override {
        if (key == QStringLiteral("best_quality")) return QStringLiteral("Best quality");
        if (key == QStringLiteral("worst_quality")) return QStringLiteral("Worst quality");
        return {};
    }
    QStringList getStringArray(const QString& key) const override {
        if (key == QStringLiteral("audio_containers")) return core::FormatUtil::supportedAudioContainers();
        if (key == QStringLiteral("video_containers")) return core::FormatUtil::supportedVideoContainers();
        if (key == QStringLiteral("video_formats_values")) {
            return {QStringLiteral("best"), QStringLiteral("worst")};
        }
        return {};
    }
};

void addNavItem(QListWidget* list, const QString& label, const QIcon& icon) {
    auto* item = new QListWidgetItem(icon, label, list);
    item->setSizeHint(QSize(0, 34));
    list->addItem(item);
}

} // namespace

MainWindow::MainWindow(core::DatabaseManager& db,
                       core::SettingsStore& settings,
                       platform::BinaryManager& binaries,
                       platform::DownloadManager& downloads,
                       QWidget* parent)
    : QMainWindow(parent)
    , m_db(db)
    , m_settings(settings)
    , m_binaries(binaries)
    , m_downloads(downloads)
    , m_terminalExec(binaries, this)
    , m_observeScheduler(db, this)
    , m_http(this)
    , m_lyrics(m_http, this)
    , m_quickMetaFetcher(binaries, this)
    , m_updater(m_http, this) {
    setWindowTitle(tr("Mira Downloader"));
    setWindowIcon(themeIconOr(QStringLiteral("folder-download"), QStyle::SP_ArrowDown, this));
    resize(1080, 700);

    auto* central = new QWidget(this);
    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Native KDE-style sidebar container with proper spacing & margins
    auto* navContainer = new QWidget(central);
    navContainer->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    auto* navLayout = new QVBoxLayout(navContainer);
    navLayout->setContentsMargins(10, 10, 10, 10);
    navLayout->setSpacing(10);

    auto* navHeader = new QHBoxLayout();
    navHeader->setContentsMargins(4, 2, 4, 2);
    navHeader->setSpacing(8);

    auto* toggleBtn = new QToolButton(navContainer);
    toggleBtn->setIcon(themeIconOr(QStringLiteral("application-menu"), QStyle::SP_FileDialogDetailedView, this));
    toggleBtn->setToolTip(tr("Toggle sidebar"));
    toggleBtn->setAutoRaise(true);
    toggleBtn->setIconSize(QSize(18, 18));

    auto* appTitle = new QLabel(tr("Mira Downloader"), navContainer);
    QFont titleFont = appTitle->font();
    titleFont.setBold(true);
    appTitle->setFont(titleFont);

    navHeader->addWidget(toggleBtn);
    navHeader->addWidget(appTitle, 1);
    navLayout->addLayout(navHeader);

    connect(&m_lyrics, &platform::LyricsFetcher::lyricsSaved, this, [this](const QString& path) {
        statusBar()->showMessage(tr("Lyrics saved: %1").arg(QFileInfo(path).fileName()), 5000);
        if (m_logOutput) m_logOutput->appendPlainText(tr("[lyrics] Saved %1").arg(path));
    });
    connect(&m_lyrics, &platform::LyricsFetcher::lyricsNotFound, this, [this](const QString& reason) {
        if (m_logOutput) m_logOutput->appendPlainText(tr("[lyrics] %1").arg(reason));
    });

    m_sidebar = new QListWidget(navContainer);
    m_sidebar->setObjectName(QStringLiteral("SidebarNav"));
    m_sidebar->setFrameShape(QFrame::NoFrame);
    m_sidebar->setIconSize(QSize(20, 20));
    m_sidebar->setSpacing(4);
    m_sidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_sidebar->setFixedWidth(210);

    addNavItem(m_sidebar, tr("Home"), themeIconOr(QStringLiteral("go-home"), QStyle::SP_DirHomeIcon, this));
    addNavItem(m_sidebar, tr("Downloads"), themeIconOr(QStringLiteral("download"), QStyle::SP_ArrowDown, this));
    addNavItem(m_sidebar, tr("History"), themeIconOr(QStringLiteral("view-history"), QStyle::SP_FileDialogInfoView, this));
    addNavItem(m_sidebar, tr("Command Templates"), themeIconOr(QStringLiteral("run-build"), QStyle::SP_FileIcon, this));
    addNavItem(m_sidebar, tr("Cookies"), themeIconOr(QStringLiteral("preferences-web-browser-cookies"), QStyle::SP_DriveNetIcon, this));
    addNavItem(m_sidebar, tr("Observe Sources"), themeIconOr(QStringLiteral("view-refresh"), QStyle::SP_BrowserReload, this));
    addNavItem(m_sidebar, tr("Terminal"), themeIconOr(QStringLiteral("utilities-terminal"), QStyle::SP_CommandLink, this));
    addNavItem(m_sidebar, tr("Settings"), themeIconOr(QStringLiteral("configure"), QStyle::SP_FileDialogDetailedView, this));
    m_sidebar->setCurrentRow(0);

    connect(toggleBtn, &QToolButton::clicked, this, [this, appTitle]() {
        const bool show = !m_sidebar->isVisible();
        m_sidebar->setVisible(show);
        appTitle->setVisible(show);
    });

    navLayout->addWidget(m_sidebar, 1);

    auto* sidebarAboutBtn = new QPushButton(
        themeIconOr(QStringLiteral("help-about"), QStyle::SP_MessageBoxInformation, this),
        tr("About"), navContainer);
    sidebarAboutBtn->setFlat(true);
    connect(sidebarAboutBtn, &QPushButton::clicked, this, [this]() {
        AboutDialog dlg(m_db, m_settings, m_binaries, this);
        dlg.exec();
    });
    navLayout->addWidget(sidebarAboutBtn, 0);

    auto* separator = new QFrame(central);
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Sunken);

    m_stack = new QStackedWidget(central);
    m_stack->addWidget(buildHomePage());
    m_stack->addWidget(buildDownloadsPage());
    m_stack->addWidget(buildHistoryPage());
    m_stack->addWidget(new CommandTemplatesScreen(m_db, m_stack));
    m_stack->addWidget(new CookiesScreen(m_db, m_settings, m_stack));
    m_stack->addWidget(new ObserveSourcesScreen(m_db, m_observeScheduler, m_stack));
    m_stack->addWidget(new TerminalScreen(m_db, m_terminalExec, m_stack));
    m_stack->addWidget(buildSettingsPage());

    m_observeScheduler.start();
    connect(&m_observeScheduler, &platform::ObserveScheduler::sourceDue,
            this, [this](const core::ObserveSourcesItem& src) {
                statusBar()->showMessage(tr("Observe source due: %1").arg(src.name), 5000);
                if (m_tray && m_tray->isVisible()) {
                    m_tray->showMessage(tr("Mira Downloader"),
                                        tr("Checking observed source: %1").arg(src.name),
                                        QSystemTrayIcon::Information);
                }
            });

    connect(m_sidebar, &QListWidget::currentRowChanged, m_stack, &QStackedWidget::setCurrentIndex);

    rootLayout->addWidget(navContainer);
    rootLayout->addWidget(separator);
    rootLayout->addWidget(m_stack, 1);
    setCentralWidget(central);

    statusBar()->showMessage(tr("Ready"));
    setupTrayIcon();
    updateBinaryStatusLabel();
    refreshDownloadsTable();
    refreshHistoryTable();

    connect(&m_downloads, &platform::DownloadManager::downloadStarted, this, [this](std::int64_t id) {
        m_db.updateDownloadStatus(id, QStringLiteral("Active"));
        refreshDownloadsTable();
        statusBar()->showMessage(tr("Active downloads: %1").arg(m_downloads.activeCount()));
    });

    connect(&m_downloads, &platform::DownloadManager::downloadProgress,
            this, [this](std::int64_t id, double percent, const QString& speed, const QString& eta) {
                if (m_downloadRows.contains(id)) {
                    const int row = m_downloadRows.value(id);
                    const QString text = speed.isEmpty()
                                             ? QStringLiteral("%1%").arg(percent, 0, 'f', 1)
                                             : QStringLiteral("%1% (%2, ETA %3)").arg(QString::number(percent, 'f', 1), speed, eta);
                    if (auto* cell = m_downloadsTable->item(row, 2)) {
                        cell->setText(text);
                    }
                }
#ifdef MIRA_HAS_QML_CARDS
                if (m_qmlCard && m_qmlCard->rootObject()) {
                    m_qmlCard->rootObject()->setProperty("progressValue", percent / 100.0);
                    m_qmlCard->rootObject()->setProperty("subtitleText",
                                                         speed.isEmpty() ? QStringLiteral("Downloading...") : QStringLiteral("%1 — ETA %2").arg(speed, eta));
                }
#endif
            });

    connect(&m_downloads, &platform::DownloadManager::downloadOutput, this, [this](std::int64_t, const QString& line) {
        if (m_logOutput) {
            m_logOutput->appendPlainText(line);
        }
    });

    connect(&m_downloads, &platform::DownloadManager::downloadFinished,
            this, [this](std::int64_t id, bool success, const QString& errorMsg) {
                m_db.updateDownloadStatus(id, success ? QStringLiteral("Saved") : QStringLiteral("Error"));
                if (const auto item = m_db.getDownloadById(id); item.has_value() && success) {
                    if (!item->incognito) {
                        core::HistoryItem h;
                        h.url = item->url;
                        h.title = item->title.isEmpty() ? item->url : item->title;
                        h.author = item->author;
                        h.type = item->type;
                        h.time = QDateTime::currentSecsSinceEpoch();
                        h.downloadPath = {item->downloadPath};
                        h.downloadId = id;
                        m_db.insertHistory(h);
                        refreshHistoryTable();
                    }
                    if (m_lyricsRequestedIds.remove(id) && !item->title.isEmpty()) {
                        m_lyrics.fetchAndSave(item->title, item->author, item->downloadPath, item->title);
                    }
                } else {
                    m_lyricsRequestedIds.remove(id);
                }

                core::LogItem log;
                log.title = tr("Download #%1 %2").arg(id).arg(success ? tr("completed") : tr("failed"));
                log.log = errorMsg;
                log.time = QDateTime::currentSecsSinceEpoch();
                log.type = success ? QStringLiteral("INFO") : QStringLiteral("ERROR");
                m_db.insertLog(log);

                refreshDownloadsTable();
                const int remaining = m_downloads.activeCount();
                statusBar()->showMessage(remaining > 0 ? tr("Active downloads: %1").arg(remaining)
                                                       : (success ? tr("Download complete") : tr("Ready")),
                                         remaining == 0 && success ? 4000 : 0);

#ifdef MIRA_HAS_QML_CARDS
                if (m_qmlCard && m_qmlCard->rootObject() && remaining == 0) {
                    m_qmlCard->rootObject()->setProperty("progressValue", success ? 1.0 : 0.0);
                    m_qmlCard->rootObject()->setProperty("subtitleText",
                                                         success ? tr("Download complete!") : tr("Download didn't finish."));
                    QTimer::singleShot(2500, this, [this]() {
                        if (m_downloads.activeCount() == 0 && m_qmlCard && m_qmlCard->rootObject()) {
                            m_qmlCard->rootObject()->setProperty("titleText", tr("Ready"));
                            m_qmlCard->rootObject()->setProperty("subtitleText", tr("Paste a link above to start downloading"));
                            m_qmlCard->rootObject()->setProperty("progressValue", 0.0);
                        }
                    });
                }
#endif

                if (m_tray && m_tray->isVisible()) {
                    m_tray->showMessage(tr("Mira Downloader"),
                                        success ? tr("Download completed") : tr("Download failed: %1").arg(errorMsg.left(120)),
                                        success ? QSystemTrayIcon::Information : QSystemTrayIcon::Warning);
                }

                if (!success && !errorMsg.isEmpty() && errorMsg != tr("Cancelled by user")) {
                    QMessageBox box(this);
                    box.setIcon(QMessageBox::Warning);
                    box.setWindowTitle(tr("Couldn't Finish Download"));
                    box.setText(tr("Download #%1 didn't finish. Check the details below or right-click it in the queue to retry.").arg(id));
                    box.setDetailedText(errorMsg);
                    box.exec();
                }
            });
}

QWidget* MainWindow::buildHomePage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    auto* headerGroup = new QGroupBox(tr("New Download"), page);
    auto* headerLayout = new QVBoxLayout(headerGroup);
    headerLayout->setContentsMargins(14, 14, 14, 14);
    headerLayout->setSpacing(10);

    auto* urlRow = new QHBoxLayout();
    urlRow->setSpacing(8);
    m_urlInput = new QLineEdit(headerGroup);
    m_urlInput->setPlaceholderText(tr("Paste a video, music, or playlist link here..."));
    m_urlInput->setClearButtonEnabled(true);

    auto* quickBtn = new QPushButton(themeIconOr(QStringLiteral("download"), QStyle::SP_ArrowDown, this),
                                     tr("Quick Download"), headerGroup);
    auto* downloadBtn = new QPushButton(themeIconOr(QStringLiteral("document-save"), QStyle::SP_DialogSaveButton, this),
                                        tr("Configure && Download"), headerGroup);
    downloadBtn->setDefault(true);

    connect(downloadBtn, &QPushButton::clicked, this, [this]() {
        startFromUrl(m_urlInput->text().trimmed(), true);
    });
    connect(quickBtn, &QPushButton::clicked, this, [this]() {
        startFromUrl(m_urlInput->text().trimmed(), false);
    });
    connect(m_urlInput, &QLineEdit::returnPressed, downloadBtn, &QPushButton::click);

    urlRow->addWidget(m_urlInput, 1);
    urlRow->addWidget(quickBtn);
    urlRow->addWidget(downloadBtn);
    headerLayout->addLayout(urlRow);

    m_binaryStatus = new QLabel(headerGroup);
    m_binaryStatus->setEnabled(false);
    headerLayout->addWidget(m_binaryStatus);

    layout->addWidget(headerGroup);

#ifdef MIRA_HAS_QML_CARDS
    m_qmlCard = new QQuickWidget(page);
    m_qmlCard->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_qmlCard->setFixedHeight(92);
    m_qmlCard->setSource(QUrl(QStringLiteral("qrc:/qt/qml/Mira/Cards/qml/DownloadCard.qml")));
    syncQmlCardTheme();
    layout->addWidget(m_qmlCard);
#endif

    auto* outputGroup = new QGroupBox(tr("Live Output"), page);
    auto* outputLayout = new QVBoxLayout(outputGroup);
    outputLayout->setContentsMargins(12, 12, 12, 12);

    m_logOutput = new QPlainTextEdit(outputGroup);
    m_logOutput->setReadOnly(true);
    m_logOutput->setPlaceholderText(tr("yt-dlp output will appear here..."));
    outputLayout->addWidget(m_logOutput);

    layout->addWidget(outputGroup, 1);
    return page;
}

QWidget* MainWindow::buildDownloadsPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    auto* heading = new QLabel(tr("Downloads Queue"), page);
    QFont hf = heading->font();
    hf.setBold(true);
    hf.setPointSize(hf.pointSize() + 1);
    heading->setFont(hf);

    auto* clearDoneBtn = new QPushButton(themeIconOr(QStringLiteral("edit-clear-list"), QStyle::SP_TrashIcon, this),
                                         tr("Clear Completed"), page);
    auto* cancelAllBtn = new QPushButton(themeIconOr(QStringLiteral("process-stop"), QStyle::SP_BrowserStop, this),
                                         tr("Cancel All"), page);
    connect(cancelAllBtn, &QPushButton::clicked, this, [this]() { m_downloads.cancelAll(); });
    connect(clearDoneBtn, &QPushButton::clicked, this, [this]() {
        m_db.deleteDownloadsByStatus(QStringLiteral("Saved"));
        m_db.deleteDownloadsByStatus(QStringLiteral("Cancelled"));
        refreshDownloadsTable();
    });

    toolbar->addWidget(heading);
    toolbar->addStretch(1);
    toolbar->addWidget(clearDoneBtn);
    toolbar->addWidget(cancelAllBtn);
    layout->addLayout(toolbar);

    m_downloadsTable = new QTableWidget(0, 4, page);
    m_downloadsTable->setHorizontalHeaderLabels({tr("ID"), tr("Title / URL"), tr("Status / Progress"), tr("Type")});
    m_downloadsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_downloadsTable->verticalHeader()->setVisible(false);
    m_downloadsTable->setAlternatingRowColors(true);
    m_downloadsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_downloadsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_downloadsTable->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_downloadsTable, &QTableWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        const int row = m_downloadsTable->rowAt(pos.y());
        if (row < 0) return;
        const auto id = m_downloadsTable->item(row, 0)->text().toLongLong();
        QMenu menu(this);
        auto* cancelAct = menu.addAction(tr("Cancel Download"));
        cancelAct->setEnabled(m_downloads.isRunning(id));
        auto* retryAct = menu.addAction(tr("Retry Download"));
        auto* openAct = menu.addAction(tr("Open Folder"));
        QAction* chosen = menu.exec(m_downloadsTable->viewport()->mapToGlobal(pos));
        if (!chosen) return;
        if (chosen == cancelAct) {
            m_downloads.cancelDownload(id);
        } else if (chosen == retryAct) {
            if (const auto item = m_db.getDownloadById(id); item.has_value()) {
                enqueueAndStart(*item, false);
            }
        } else if (chosen == openAct) {
            if (const auto item = m_db.getDownloadById(id); item.has_value() && !item->downloadPath.isEmpty()) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(item->downloadPath));
            }
        }
    });
    layout->addWidget(m_downloadsTable, 1);

    return page;
}

QWidget* MainWindow::buildHistoryPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    auto* heading = new QLabel(tr("Download History"), page);
    QFont hf = heading->font();
    hf.setBold(true);
    hf.setPointSize(hf.pointSize() + 1);
    heading->setFont(hf);

    m_historySearch = new QLineEdit(page);
    m_historySearch->setPlaceholderText(tr("Search history..."));
    m_historySearch->setClearButtonEnabled(true);
    connect(m_historySearch, &QLineEdit::textChanged, this, [this]() { refreshHistoryTable(); });

    auto* redownloadBtn = new QPushButton(themeIconOr(QStringLiteral("view-refresh"), QStyle::SP_BrowserReload, this),
                                          tr("Re-download"), page);
    auto* openFolderBtn = new QPushButton(themeIconOr(QStringLiteral("folder-open"), QStyle::SP_DirOpenIcon, this),
                                          tr("Open Folder"), page);
    auto* copyUrlBtn = new QPushButton(themeIconOr(QStringLiteral("edit-copy"), QStyle::SP_FileIcon, this),
                                       tr("Copy URL"), page);
    auto* clearBtn = new QPushButton(themeIconOr(QStringLiteral("edit-clear-history"), QStyle::SP_TrashIcon, this),
                                     tr("Clear All"), page);

    connect(redownloadBtn, &QPushButton::clicked, this, [this]() {
        const int row = m_historyTable->currentRow();
        if (row < 0) return;
        const QString url = m_historyTable->item(row, 1)->text();
        startFromUrl(url, true);
    });
    connect(openFolderBtn, &QPushButton::clicked, this, [this]() {
        const int row = m_historyTable->currentRow();
        if (row < 0) return;
        const QString path = m_historyTable->item(row, 3)->text().section(QLatin1Char(','), 0, 0).trimmed();
        if (!path.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    connect(copyUrlBtn, &QPushButton::clicked, this, [this]() {
        const int row = m_historyTable->currentRow();
        if (row < 0) return;
        QApplication::clipboard()->setText(m_historyTable->item(row, 1)->text());
        statusBar()->showMessage(tr("URL copied to clipboard"), 2500);
    });
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        if (QMessageBox::question(this, tr("Clear History"), tr("Delete all download history?")) == QMessageBox::Yes) {
            m_db.clearHistory();
            refreshHistoryTable();
        }
    });

    toolbar->addWidget(heading);
    toolbar->addWidget(m_historySearch, 1);
    toolbar->addWidget(redownloadBtn);
    toolbar->addWidget(openFolderBtn);
    toolbar->addWidget(copyUrlBtn);
    toolbar->addWidget(clearBtn);
    layout->addLayout(toolbar);

    m_historyTable = new QTableWidget(0, 4, page);
    m_historyTable->setHorizontalHeaderLabels({tr("Title"), tr("URL"), tr("Type"), tr("Path")});
    m_historyTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_historyTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->setAlternatingRowColors(true);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_historyTable, 1);

    return page;
}

QWidget* MainWindow::buildSettingsPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    auto* appearanceGroup = new QGroupBox(tr("Appearance & Behavior"), page);
    auto* appearanceForm = new QFormLayout(appearanceGroup);
    appearanceForm->setContentsMargins(14, 14, 14, 14);
    appearanceForm->setSpacing(10);

    auto* themeCombo = new QComboBox(appearanceGroup);
    themeCombo->addItems({QStringLiteral("System"), QStringLiteral("Light"), QStringLiteral("Dark")});
    themeCombo->setCurrentText(
        m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kTheme), QStringLiteral("System")));
    connect(themeCombo, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        m_settings.setString(QString::fromLatin1(core::PreferenceKeys::kTheme), text);
        m_settings.sync();
        if (auto* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
            const auto mode = ThemeManager::modeFromString(text);
            ThemeManager::apply(*app, mode,
                                QColor(m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kAccent),
                                                            QStringLiteral("#3daee9"))));
            syncQmlCardTheme();
        }
    });

    auto* trayCheck = new QCheckBox(tr("Minimize to system tray on close"), appearanceGroup);
    trayCheck->setChecked(
        m_settings.getBoolean(QString::fromLatin1(core::PreferenceKeys::kMinimizeToTray), false));

    appearanceForm->addRow(tr("Color scheme:"), themeCombo);
    appearanceForm->addRow(QString(), trayCheck);
    layout->addWidget(appearanceGroup);

    auto* pathsGroup = new QGroupBox(tr("Paths & Binaries"), page);
    auto* pathsForm = new QFormLayout(pathsGroup);
    pathsForm->setContentsMargins(14, 14, 14, 14);
    pathsForm->setSpacing(10);

    auto* ytDlpEdit = new QLineEdit(
        m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kYtDlpPath), {}), pathsGroup);
    ytDlpEdit->setPlaceholderText(tr("Auto-detect on PATH"));
    auto* ffmpegEdit = new QLineEdit(
        m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kFfmpegPath), {}), pathsGroup);
    ffmpegEdit->setPlaceholderText(tr("Auto-detect on PATH"));
    auto* videoDirEdit = new QLineEdit(
        m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kVideoPath),
                             core::SettingsStore::defaultVideoDir()), pathsGroup);
    auto* musicDirEdit = new QLineEdit(
        m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kMusicPath),
                             core::SettingsStore::defaultMusicDir()), pathsGroup);

    pathsForm->addRow(tr("yt-dlp path:"), ytDlpEdit);
    pathsForm->addRow(tr("FFmpeg path:"), ffmpegEdit);
    pathsForm->addRow(tr("Video folder:"), videoDirEdit);
    pathsForm->addRow(tr("Audio folder:"), musicDirEdit);
    layout->addWidget(pathsGroup);

    auto* actionRow = new QHBoxLayout();
    actionRow->setSpacing(10);
    auto* checkYtDlpBtn = new QPushButton(themeIconOr(QStringLiteral("system-software-update"), QStyle::SP_BrowserReload, this),
                                          tr("Check yt-dlp Updates"), page);
    auto* saveBtn = new QPushButton(themeIconOr(QStringLiteral("document-save"), QStyle::SP_DialogSaveButton, this),
                                    tr("Save Settings"), page);
    saveBtn->setDefault(true);

    connect(saveBtn, &QPushButton::clicked, this, [this, ytDlpEdit, ffmpegEdit, videoDirEdit, musicDirEdit, trayCheck]() {
        m_settings.setString(QString::fromLatin1(core::PreferenceKeys::kYtDlpPath), ytDlpEdit->text().trimmed());
        m_settings.setString(QString::fromLatin1(core::PreferenceKeys::kFfmpegPath), ffmpegEdit->text().trimmed());
        m_settings.setString(QString::fromLatin1(core::PreferenceKeys::kVideoPath), videoDirEdit->text().trimmed());
        m_settings.setString(QString::fromLatin1(core::PreferenceKeys::kMusicPath), musicDirEdit->text().trimmed());
        m_settings.setBoolean(QString::fromLatin1(core::PreferenceKeys::kMinimizeToTray), trayCheck->isChecked());
        m_settings.sync();
        updateBinaryStatusLabel();
        statusBar()->showMessage(tr("Settings saved"), 3000);
    });

    connect(checkYtDlpBtn, &QPushButton::clicked, this, [this]() {
        statusBar()->showMessage(tr("Checking GitHub Releases for yt-dlp..."));
        m_updater.checkYtDlpLatest(m_binaries.queryYtDlpVersion());
    });
    connect(&m_updater, &platform::UpdateChecker::ytDlpCheckFinished,
            this, [this](const platform::UpdateInfo& info) {
                if (!info.error.isEmpty()) {
                    QMessageBox::warning(this, tr("Update Check Failed"), info.error);
                    return;
                }
                const QString msg = info.available
                                        ? tr("A newer yt-dlp release is available: %1\n%2").arg(info.latestVersion, info.releaseUrl)
                                        : tr("yt-dlp appears up to date (%1).").arg(info.latestVersion);
                QMessageBox::information(this, tr("yt-dlp Update Check"), msg);
                statusBar()->showMessage(tr("Ready"));
            });

    auto* aboutBtn = new QPushButton(themeIconOr(QStringLiteral("help-about"), QStyle::SP_MessageBoxInformation, this),
                                     tr("About Mira Downloader..."), page);
    connect(aboutBtn, &QPushButton::clicked, this, [this]() {
        AboutDialog dlg(m_db, m_settings, m_binaries, this);
        dlg.exec();
    });

    actionRow->addWidget(checkYtDlpBtn);
    actionRow->addWidget(aboutBtn);
    actionRow->addStretch(1);
    actionRow->addWidget(saveBtn);
    layout->addLayout(actionRow);

    layout->addStretch(1);

    return page;
}

void MainWindow::setupTrayIcon() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }
    m_tray = new QSystemTrayIcon(windowIcon(), this);
    m_tray->setToolTip(tr("Mira Downloader"));
    auto* menu = new QMenu(this);
    menu->addAction(tr("Show Mira Downloader"), this, [this]() {
        showNormal();
        raise();
        activateWindow();
    });
    menu->addSeparator();
    menu->addAction(tr("Quit"), qApp, &QCoreApplication::quit);
    m_tray->setContextMenu(menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            if (isVisible()) {
                hide();
            } else {
                showNormal();
                raise();
                activateWindow();
            }
        }
    });
    m_tray->show();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    const bool minimize = m_settings.getBoolean(QString::fromLatin1(core::PreferenceKeys::kMinimizeToTray), false);
    if (minimize && m_tray && m_tray->isVisible()) {
        hide();
        event->ignore();
        return;
    }

    m_observeScheduler.stop();
    m_quickMetaFetcher.cancel();
    m_terminalExec.cancel();
    m_downloads.cancelAll();
    if (m_tray) {
        m_tray->hide();
    }
    event->accept();
    QMainWindow::closeEvent(event);
    qApp->quit();
}

void MainWindow::startFromUrl(const QString& url, bool showCard) {
    if (url.isEmpty() || !core::UrlUtil::isUrl(url)) {
        statusBar()->showMessage(tr("Please paste a link starting with http:// or https://"), 4000);
        return;
    }

    if (showCard) {
        DownloadCardDialog dlg(url, m_settings, m_binaries, this);
        if (dlg.exec() == QDialog::Accepted) {
            enqueueAndStart(dlg.buildDownloadItem(), dlg.wantsLyrics());
        }
    } else {
        const bool isYtMusic = url.contains(QStringLiteral("music.youtube.com"), Qt::CaseInsensitive);
        core::DownloadItem item;
        item.url = url;
        item.type = isYtMusic ? core::DownloadType::Audio : core::DownloadType::Video;
        item.container = isYtMusic ? QStringLiteral("m4a") : QStringLiteral("mp4");
        item.format.formatId = QStringLiteral("best");
        if (isYtMusic) {
            item.audioPreferences.embedThumb = true;
            item.audioPreferences.cropThumb = true;
        }
        item.downloadPath = isYtMusic
                                ? m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kMusicPath),
                                                       core::SettingsStore::defaultMusicDir())
                                : m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kVideoPath),
                                                       core::SettingsStore::defaultVideoDir());
        item.customFileNameTemplate = m_settings.getString(
            QString::fromLatin1(core::PreferenceKeys::kFileNameTemplate),
            QStringLiteral("%(uploader).30B - %(title).170B"));

        statusBar()->showMessage(tr("Looking up title and details..."));
#ifdef MIRA_HAS_QML_CARDS
        if (m_qmlCard && m_qmlCard->rootObject()) {
            m_qmlCard->rootObject()->setProperty("titleText", url);
            m_qmlCard->rootObject()->setProperty("subtitleText", tr("Looking up title and details..."));
            m_qmlCard->rootObject()->setProperty("progressValue", 0.0);
        }
#endif
        disconnect(&m_quickMetaFetcher, &platform::MetadataFetcher::finished, this, nullptr);
        connect(&m_quickMetaFetcher, &platform::MetadataFetcher::finished, this,
                [this, item, isYtMusic](const platform::MediaMetadata& meta) mutable {
                    if (meta.ok) {
                        item.title = meta.title;
                        item.author = meta.author;
                        item.duration = meta.duration;
                        item.thumb = meta.thumbnail;
                        item.website = meta.website;
                        item.allFormats = meta.formats;
                        if (isYtMusic && !item.title.isEmpty()) {
                            // Lyrics fetched only after download succeeds (see downloadFinished)
                        }
                    }
                    enqueueAndStart(std::move(item), isYtMusic);
                });
        m_quickMetaFetcher.fetch(url);
    }
}

void MainWindow::syncQmlCardTheme() {
#ifdef MIRA_HAS_QML_CARDS
    if (!m_qmlCard) return;
    const auto mode = ThemeManager::modeFromString(
        m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kTheme), QStringLiteral("System")));
    const QColor winColor = qApp ? qApp->palette().color(QPalette::Window) : palette().color(QPalette::Window);
    m_qmlCard->setClearColor(winColor);
    if (m_qmlCard->rootObject()) {
        m_qmlCard->rootObject()->setProperty("darkMode", ThemeManager::isDarkActive(mode));
    }
#endif
}

void MainWindow::enqueueAndStart(core::DownloadItem item, bool fetchLyrics) {
    const std::int64_t id = m_db.insertDownload(item);
    if (id <= 0) {
        QMessageBox::critical(this, tr("Database Error"), m_db.lastError());
        return;
    }
    item.id = id;
    if (fetchLyrics) {
        m_lyricsRequestedIds.insert(id);
    }

    DesktopFileProvider files(m_settings, m_db);
    DesktopResourceProvider resources;
    core::YTDLPCommandBuilder builder(m_settings, files, resources);
    const auto req = builder.buildYoutubeDLRequest(item);

    if (m_downloads.activeCount() == 0 && m_logOutput) {
        m_logOutput->clear();
    }

#ifdef MIRA_HAS_QML_CARDS
    if (m_qmlCard && m_qmlCard->rootObject()) {
        m_qmlCard->rootObject()->setProperty("titleText", item.title.isEmpty() ? item.url : item.title);
        m_qmlCard->rootObject()->setProperty("subtitleText", tr("Starting download..."));
        m_qmlCard->rootObject()->setProperty("progressValue", 0.0);
    }
#endif

    m_downloads.startDownload(item,
                              req.arguments,
                              req.url.value_or(QString()),
                              req.configFilePath,
                              req.configContent);
    m_urlInput->clear();
    refreshDownloadsTable();
}

void MainWindow::refreshDownloadsTable() {
    m_downloadRows.clear();
    const auto items = m_db.getAllDownloads();
    m_downloadsTable->setRowCount(static_cast<int>(items.size()));
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const auto& it = items[static_cast<std::size_t>(i)];
        m_downloadRows.insert(it.id, i);
        m_downloadsTable->setItem(i, 0, new QTableWidgetItem(QString::number(it.id)));
        m_downloadsTable->setItem(i, 1, new QTableWidgetItem(it.title.isEmpty() ? it.url : it.title));
        m_downloadsTable->setItem(i, 2, new QTableWidgetItem(it.status));
        m_downloadsTable->setItem(i, 3, new QTableWidgetItem(core::downloadTypeToString(it.type)));
    }
}

void MainWindow::refreshHistoryTable() {
    const QString filter = m_historySearch ? m_historySearch->text().trimmed().toLower() : QString();
    const auto allItems = m_db.getAllHistory();
    std::vector<core::HistoryItem> items;
    for (const auto& it : allItems) {
        if (filter.isEmpty() ||
            it.title.toLower().contains(filter) ||
            it.url.toLower().contains(filter) ||
            it.author.toLower().contains(filter)) {
            items.push_back(it);
        }
    }
    m_historyTable->setRowCount(static_cast<int>(items.size()));
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const auto& it = items[static_cast<std::size_t>(i)];
        m_historyTable->setItem(i, 0, new QTableWidgetItem(it.title));
        m_historyTable->setItem(i, 1, new QTableWidgetItem(it.url));
        m_historyTable->setItem(i, 2, new QTableWidgetItem(core::downloadTypeToString(it.type)));
        m_historyTable->setItem(i, 3, new QTableWidgetItem(it.downloadPath.join(QStringLiteral(", "))));
    }
}

void MainWindow::updateBinaryStatusLabel() {
    const QString yt = m_binaries.hasYtDlp() ? m_binaries.ytDlpExecutable() : tr("NOT FOUND");
    const QString ff = m_binaries.hasFfmpeg() ? m_binaries.ffmpegExecutable() : tr("not found (optional)");
    m_binaryStatus->setText(tr("yt-dlp: %1  |  ffmpeg: %2").arg(yt, ff));
}

} // namespace mira::ui
