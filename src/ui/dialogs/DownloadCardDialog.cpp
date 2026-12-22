// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/dialogs/DownloadCardDialog.h"
#include "core/settings/PreferenceKeys.h"
#include "core/util/FormatUtil.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace mira::ui {

DownloadCardDialog::DownloadCardDialog(const QString& url,
                                       const core::SettingsStore& settings,
                                       const platform::BinaryManager& binaries,
                                       QWidget* parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_fetcher(binaries, this)
    , m_url(url) {
    setWindowTitle(tr("Configure Download — Mira Downloader"));
    resize(720, 620);

    const bool isYouTubeMusic = url.contains(QStringLiteral("music.youtube.com"), Qt::CaseInsensitive);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(12);

    // Metadata group
    auto* metaGroup = new QGroupBox(isYouTubeMusic ? tr("YouTube Music Track") : tr("Media Information"), this);
    auto* metaForm = new QFormLayout(metaGroup);
    metaForm->setContentsMargins(12, 12, 12, 12);
    metaForm->setSpacing(8);

    auto* urlEdit = new QLineEdit(url, metaGroup);
    urlEdit->setReadOnly(true);
    m_titleEdit = new QLineEdit(metaGroup);
    m_authorEdit = new QLineEdit(metaGroup);
    m_filenameEdit = new QLineEdit(
        settings.getString(QString::fromLatin1(core::PreferenceKeys::kFileNameTemplate),
                           QStringLiteral("%(uploader).30B - %(title).170B")), metaGroup);

    auto* dirRow = new QHBoxLayout();
    const QString defaultDir = isYouTubeMusic
                                   ? settings.getString(QString::fromLatin1(core::PreferenceKeys::kMusicPath),
                                                        core::SettingsStore::defaultMusicDir())
                                   : settings.getString(QString::fromLatin1(core::PreferenceKeys::kVideoPath),
                                                        core::SettingsStore::defaultVideoDir());
    m_outputDirEdit = new QLineEdit(defaultDir, metaGroup);
    auto* browseBtn = new QPushButton(tr("Browse..."), metaGroup);
    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Select Download Folder"), m_outputDirEdit->text());
        if (!dir.isEmpty()) m_outputDirEdit->setText(dir);
    });
    dirRow->addWidget(m_outputDirEdit, 1);
    dirRow->addWidget(browseBtn);

    metaForm->addRow(tr("Link:"), urlEdit);
    metaForm->addRow(tr("Title:"), m_titleEdit);
    metaForm->addRow(tr("Artist / Author:"), m_authorEdit);
    metaForm->addRow(tr("Save to:"), dirRow);
    metaForm->addRow(tr("File name:"), m_filenameEdit);
    root->addWidget(metaGroup);

    // Format tabs
    m_tabs = new QTabWidget(this);

    // Audio / YouTube Music tab
    auto* audioPage = new QWidget();
    auto* audioLayout = new QFormLayout(audioPage);
    audioLayout->setContentsMargins(14, 14, 14, 14);
    audioLayout->setSpacing(10);

    m_audioContainer = new QComboBox(audioPage);
    m_audioContainer->addItem(QStringLiteral("Default"));
    m_audioContainer->addItems(core::FormatUtil::supportedAudioContainers());
    m_audioContainer->setCurrentText(isYouTubeMusic ? QStringLiteral("m4a") : QStringLiteral("mp3"));

    m_audioQuality = new QComboBox(audioPage);
    m_audioQuality->addItems({QStringLiteral("0 (Best)"), QStringLiteral("320K"), QStringLiteral("256K"),
                              QStringLiteral("192K"), QStringLiteral("128K"), QStringLiteral("96K"),
                              QStringLiteral("5 (Medium)"), QStringLiteral("10 (Worst)")});

    m_audioEmbedThumb = new QCheckBox(tr("Embed thumbnail as album cover art"), audioPage);
    m_audioEmbedThumb->setChecked(true);
    m_audioCropThumb = new QCheckBox(tr("Crop thumbnail to square (recommended for YouTube Music)"), audioPage);
    m_audioCropThumb->setChecked(isYouTubeMusic);
    m_audioFetchLyrics = new QCheckBox(tr("Fetch & save synced lyrics (.lrc via LRCLIB)"), audioPage);
    m_audioFetchLyrics->setChecked(isYouTubeMusic);
    m_audioSplitChapters = new QCheckBox(tr("Split by chapters"), audioPage);

    audioLayout->addRow(tr("Convert to format:"), m_audioContainer);
    audioLayout->addRow(tr("Audio quality:"), m_audioQuality);
    audioLayout->addRow(QString(), m_audioEmbedThumb);
    audioLayout->addRow(QString(), m_audioCropThumb);
    audioLayout->addRow(QString(), m_audioFetchLyrics);
    audioLayout->addRow(QString(), m_audioSplitChapters);
    m_tabs->addTab(audioPage, tr("Audio / Music"));

    // Video tab
    auto* videoPage = new QWidget();
    auto* videoLayout = new QFormLayout(videoPage);
    videoLayout->setContentsMargins(14, 14, 14, 14);
    videoLayout->setSpacing(10);

    m_videoContainer = new QComboBox(videoPage);
    m_videoContainer->addItem(QStringLiteral("Default"));
    m_videoContainer->addItems(core::FormatUtil::supportedVideoContainers());
    m_videoContainer->setCurrentText(QStringLiteral("mp4"));

    m_videoRecode = new QCheckBox(tr("Recode video to selected container"), videoPage);
    m_videoCompat = new QCheckBox(tr("Compatibility mode (H.264 / MP4)"), videoPage);
    m_videoEmbedSubs = new QCheckBox(tr("Embed subtitles"), videoPage);
    m_videoEmbedSubs->setChecked(true);
    m_videoWriteSubs = new QCheckBox(tr("Save subtitle files separately"), videoPage);
    m_videoAddChapters = new QCheckBox(tr("Embed chapters / SponsorBlock marks"), videoPage);
    m_videoAddChapters->setChecked(true);
    m_videoRemoveAudio = new QCheckBox(tr("Remove audio track"), videoPage);
    m_videoSplitChapters = new QCheckBox(tr("Split by chapters"), videoPage);

    videoLayout->addRow(tr("Container / conversion:"), m_videoContainer);
    videoLayout->addRow(QString(), m_videoRecode);
    videoLayout->addRow(QString(), m_videoCompat);
    videoLayout->addRow(QString(), m_videoEmbedSubs);
    videoLayout->addRow(QString(), m_videoWriteSubs);
    videoLayout->addRow(QString(), m_videoAddChapters);
    videoLayout->addRow(QString(), m_videoRemoveAudio);
    videoLayout->addRow(QString(), m_videoSplitChapters);
    m_tabs->addTab(videoPage, tr("Video"));

    // Custom command tab
    auto* cmdPage = new QWidget();
    auto* cmdLayout = new QVBoxLayout(cmdPage);
    cmdLayout->setContentsMargins(14, 14, 14, 14);
    m_commandEdit = new QPlainTextEdit(cmdPage);
    m_commandEdit->setPlaceholderText(tr("Extra yt-dlp flags, e.g. --write-info-json --no-playlist"));
    cmdLayout->addWidget(m_commandEdit);
    m_tabs->addTab(cmdPage, tr("Command"));

    m_tabs->setCurrentIndex(isYouTubeMusic ? 0 : 1);
    root->addWidget(m_tabs);

    // Available formats group (populated via yt-dlp -J)
    auto* fmtGroup = new QGroupBox(tr("Available Formats (optional — leave unselected for best quality)"), this);
    auto* fmtLayout = new QVBoxLayout(fmtGroup);
    fmtLayout->setContentsMargins(12, 12, 12, 12);
    fmtLayout->setSpacing(8);

    auto* fmtBar = new QHBoxLayout();
    m_fetchStatus = new QLabel(tr("Checking available formats..."), fmtGroup);
    m_fetchBtn = new QPushButton(style()->standardIcon(QStyle::SP_BrowserReload), tr("Fetch Formats"), fmtGroup);
    auto* cancelFetchBtn = new QPushButton(style()->standardIcon(QStyle::SP_DialogCancelButton), tr("Cancel"), fmtGroup);
    cancelFetchBtn->setEnabled(false);
    connect(m_fetchBtn, &QPushButton::clicked, this, [this, cancelFetchBtn]() {
        cancelFetchBtn->setEnabled(true);
        startMetadataFetch();
    });
    connect(cancelFetchBtn, &QPushButton::clicked, this, [this, cancelFetchBtn]() {
        m_fetcher.cancel();
        m_fetchBtn->setEnabled(true);
        cancelFetchBtn->setEnabled(false);
        m_fetchStatus->setText(tr("Format fetch cancelled."));
    });
    fmtBar->addWidget(m_fetchStatus, 1);
    fmtBar->addWidget(cancelFetchBtn);
    fmtBar->addWidget(m_fetchBtn);
    fmtLayout->addLayout(fmtBar);

    m_formatsTable = new QTableWidget(0, 5, fmtGroup);
    m_formatsTable->setHorizontalHeaderLabels({tr("ID"), tr("Ext"), tr("Note / Res"), tr("Codecs"), tr("Size")});
    m_formatsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_formatsTable->verticalHeader()->setVisible(false);
    m_formatsTable->setAlternatingRowColors(true);
    m_formatsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_formatsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_formatsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_formatsTable->setMinimumHeight(140);
    fmtLayout->addWidget(m_formatsTable);

    root->addWidget(fmtGroup, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Download"));
    buttons->button(QDialogButtonBox::Ok)->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);

    connect(&m_fetcher, &platform::MetadataFetcher::finished, this, [this, cancelFetchBtn](const platform::MediaMetadata& meta) {
        m_fetchBtn->setEnabled(true);
        cancelFetchBtn->setEnabled(false);
        if (!meta.ok) {
            m_fetchStatus->setText(tr("Could not fetch formats: %1").arg(meta.error.left(80)));
            return;
        }
        if (m_titleEdit->text().trimmed().isEmpty()) m_titleEdit->setText(meta.title);
        if (m_authorEdit->text().trimmed().isEmpty()) m_authorEdit->setText(meta.author);
        m_duration = meta.duration;
        m_thumbnail = meta.thumbnail;
        m_website = meta.website;
        m_allFormats = meta.formats;
        populateFormatsTable(meta.formats);
        m_fetchStatus->setText(tr("Loaded %1 formats (%2)").arg(meta.formats.size()).arg(meta.duration.isEmpty() ? tr("live/unknown") : meta.duration));
    });

    cancelFetchBtn->setEnabled(true);
    startMetadataFetch();
}

void DownloadCardDialog::startMetadataFetch() {
    m_fetchBtn->setEnabled(false);
    m_fetchStatus->setText(tr("Fetching available formats via yt-dlp..."));
    m_fetcher.fetch(m_url);
}

void DownloadCardDialog::populateFormatsTable(const std::vector<core::Format>& formats) {
    m_formatsTable->setRowCount(static_cast<int>(formats.size()));
    for (int i = 0; i < static_cast<int>(formats.size()); ++i) {
        const auto& f = formats[static_cast<std::size_t>(i)];
        const QString codecs = QStringLiteral("%1 / %2").arg(
            f.vcodec.isEmpty() ? QStringLiteral("none") : f.vcodec,
            f.acodec.isEmpty() ? QStringLiteral("none") : f.acodec);
        m_formatsTable->setItem(i, 0, new QTableWidgetItem(f.formatId));
        m_formatsTable->setItem(i, 1, new QTableWidgetItem(f.container));
        m_formatsTable->setItem(i, 2, new QTableWidgetItem(f.formatNote));
        m_formatsTable->setItem(i, 3, new QTableWidgetItem(codecs));
        m_formatsTable->setItem(i, 4, new QTableWidgetItem(core::FormatUtil::formatFileSize(f.filesize)));
    }
}

bool DownloadCardDialog::wantsLyrics() const {
    return m_tabs->currentIndex() == 0 && m_audioFetchLyrics->isChecked();
}

core::DownloadItem DownloadCardDialog::buildDownloadItem() const {
    core::DownloadItem item;
    item.url = m_url;
    item.title = m_titleEdit->text().trimmed();
    item.author = m_authorEdit->text().trimmed();
    item.duration = m_duration;
    item.thumb = m_thumbnail;
    item.website = m_website;
    item.allFormats = m_allFormats;
    item.downloadPath = m_outputDirEdit->text().trimmed();
    item.customFileNameTemplate = m_filenameEdit->text().trimmed();
    item.status = QStringLiteral("Queued");

    // Pick explicitly selected format if user clicked a row in the table
    QString selectedFormatId = QStringLiteral("best");
    const int selRow = m_formatsTable->currentRow();
    if (selRow >= 0 && selRow < static_cast<int>(m_allFormats.size())) {
        item.format = m_allFormats[static_cast<std::size_t>(selRow)];
        selectedFormatId = item.format.formatId;
    } else {
        item.format.formatId = selectedFormatId;
    }

    const int tab = m_tabs->currentIndex();
    if (tab == 0) {
        item.type = core::DownloadType::Audio;
        item.container = m_audioContainer->currentText();
        item.audioPreferences.embedThumb = m_audioEmbedThumb->isChecked();
        item.audioPreferences.cropThumb = m_audioCropThumb->isChecked();
        item.audioPreferences.splitByChapters = m_audioSplitChapters->isChecked();
        const QString qText = m_audioQuality->currentText().section(QLatin1Char(' '), 0, 0);
        item.audioPreferences.bitrate = qText;
    } else if (tab == 1) {
        item.type = core::DownloadType::Video;
        item.container = m_videoContainer->currentText();
        item.videoPreferences.recodeVideo = m_videoRecode->isChecked();
        item.videoPreferences.compatibilityMode = m_videoCompat->isChecked();
        item.videoPreferences.embedSubs = m_videoEmbedSubs->isChecked();
        item.videoPreferences.writeSubs = m_videoWriteSubs->isChecked();
        item.videoPreferences.addChapters = m_videoAddChapters->isChecked();
        item.videoPreferences.removeAudio = m_videoRemoveAudio->isChecked();
        item.videoPreferences.splitByChapters = m_videoSplitChapters->isChecked();
    } else {
        item.type = core::DownloadType::Command;
        item.format.formatNote = m_commandEdit->toPlainText().trimmed();
    }
    return item;
}

} // namespace mira::ui
