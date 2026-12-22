// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/models/Models.h"
#include "core/settings/SettingsStore.h"
#include "platform/BinaryManager.h"
#include "platform/MetadataFetcher.h"

#include <QDialog>
#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;

namespace mira::ui {

class DownloadCardDialog : public QDialog {
    Q_OBJECT

public:
    explicit DownloadCardDialog(const QString& url,
                                const core::SettingsStore& settings,
                                const platform::BinaryManager& binaries,
                                QWidget* parent = nullptr);

    core::DownloadItem buildDownloadItem() const;
    bool wantsLyrics() const;

private:
    void populateFormatsTable(const std::vector<core::Format>& formats);
    void startMetadataFetch();

    const core::SettingsStore& m_settings;
    platform::MetadataFetcher m_fetcher;
    QString m_url;
    QString m_duration;
    QString m_thumbnail;
    QString m_website;
    std::vector<core::Format> m_allFormats;

    QTabWidget* m_tabs = nullptr;
    QLineEdit* m_titleEdit = nullptr;
    QLineEdit* m_authorEdit = nullptr;
    QLineEdit* m_outputDirEdit = nullptr;
    QLineEdit* m_filenameEdit = nullptr;

    QLabel* m_fetchStatus = nullptr;
    QPushButton* m_fetchBtn = nullptr;
    QTableWidget* m_formatsTable = nullptr;

    // Audio options (YTDLnis / YouTube Music)
    QComboBox* m_audioContainer = nullptr;
    QComboBox* m_audioQuality = nullptr;
    QCheckBox* m_audioEmbedThumb = nullptr;
    QCheckBox* m_audioCropThumb = nullptr;
    QCheckBox* m_audioFetchLyrics = nullptr;
    QCheckBox* m_audioSplitChapters = nullptr;

    // Video options
    QComboBox* m_videoContainer = nullptr;
    QCheckBox* m_videoRecode = nullptr;
    QCheckBox* m_videoCompat = nullptr;
    QCheckBox* m_videoEmbedSubs = nullptr;
    QCheckBox* m_videoWriteSubs = nullptr;
    QCheckBox* m_videoAddChapters = nullptr;
    QCheckBox* m_videoRemoveAudio = nullptr;
    QCheckBox* m_videoSplitChapters = nullptr;

    QPlainTextEdit* m_commandEdit = nullptr;
};

} // namespace mira::ui
