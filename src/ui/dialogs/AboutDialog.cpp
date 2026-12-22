// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/dialogs/AboutDialog.h"
#include "platform/Logger.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QSysInfo>
#include <QTabWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace mira::ui {

AboutDialog::AboutDialog(const core::DatabaseManager& db,
                         const core::SettingsStore& settings,
                         const platform::BinaryManager& binaries,
                         QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(tr("About Mira Downloader"));
    setWindowIcon(QIcon::fromTheme(QStringLiteral("folder-download"), style()->standardIcon(QStyle::SP_ArrowDown)));
    resize(560, 440);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(14);

    // Header
    auto* header = new QHBoxLayout();
    header->setSpacing(14);

    auto* iconLabel = new QLabel(this);
    const QIcon appIcon = QIcon::fromTheme(QStringLiteral("folder-download"), style()->standardIcon(QStyle::SP_ArrowDown));
    iconLabel->setPixmap(appIcon.pixmap(56, 56));
    header->addWidget(iconLabel);

    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto* nameLabel = new QLabel(tr("Mira Downloader"), this);
    QFont nameFont = nameLabel->font();
    nameFont.setPointSize(nameFont.pointSize() + 5);
    nameFont.setBold(true);
    nameLabel->setFont(nameFont);

    auto* verLabel = new QLabel(
        tr("Rolling Release %1").arg(QCoreApplication::applicationVersion()), this);
    auto* tagLabel = new QLabel(
        tr("A friendly desktop video and music downloader powered by yt-dlp."), this);
    tagLabel->setWordWrap(true);

    titleCol->addWidget(nameLabel);
    titleCol->addWidget(verLabel);
    titleCol->addWidget(tagLabel);
    header->addLayout(titleCol, 1);
    root->addLayout(header);

    // Tabs
    auto* tabs = new QTabWidget(this);

    // About tab
    auto* aboutPage = new QWidget();
    auto* aboutLayout = new QVBoxLayout(aboutPage);
    aboutLayout->setContentsMargins(14, 14, 14, 14);
    aboutLayout->setSpacing(10);

    auto* desc = new QLabel(
        tr("<p>Mira Downloader helps you save videos, audio, and YouTube Music tracks straight to your computer "
           "with automatic title detection, real format selection, square album artwork, and synced lyrics.</p>"
           "<p><b>Built with:</b> C++20, Qt 6 (Widgets + QML), SQLite</p>"
           "<p><b>Credits &amp; Dependencies:</b><br>"
           "&bull; <b>yt-dlp</b> — download engine (keeps its original upstream license)<br>"
           "&bull; <b>FFmpeg</b> — audio conversion &amp; media merging<br>"
           "&bull; <b>LRCLIB</b> — open synced lyrics provider<br>"
           "&bull; Inspired by <b>YTDLnis</b> and <b>ytdlnipc-desktop</b></p>"),
        aboutPage);
    desc->setWordWrap(true);
    desc->setTextFormat(Qt::RichText);
    desc->setOpenExternalLinks(true);
    aboutLayout->addWidget(desc);
    aboutLayout->addStretch(1);
    tabs->addTab(aboutPage, tr("Overview"));

    // System & Paths tab
    auto* sysPage = new QWidget();
    auto* sysLayout = new QFormLayout(sysPage);
    sysLayout->setContentsMargins(14, 14, 14, 14);
    sysLayout->setSpacing(8);

    auto makeSelectable = [sysPage](const QString& text) {
        auto* lbl = new QLabel(text, sysPage);
        lbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
        lbl->setWordWrap(true);
        return lbl;
    };

    const QString ytVer = binaries.queryYtDlpVersion();
    const QString ffVer = binaries.queryFfmpegVersion();

    sysLayout->addRow(tr("Version:"), makeSelectable(QCoreApplication::applicationVersion()));
    sysLayout->addRow(tr("Qt version:"), makeSelectable(QString::fromLatin1(qVersion())));
    sysLayout->addRow(tr("System:"), makeSelectable(QSysInfo::prettyProductName() + QStringLiteral(" (") + QSysInfo::currentCpuArchitecture() + QLatin1Char(')')));
    sysLayout->addRow(tr("yt-dlp:"), makeSelectable(ytVer.isEmpty() ? tr("Not found") : QStringLiteral("%1 (%2)").arg(ytVer, binaries.ytDlpExecutable())));
    sysLayout->addRow(tr("FFmpeg:"), makeSelectable(ffVer.isEmpty() ? tr("Not found (optional)") : ffVer));
    sysLayout->addRow(tr("Config file:"), makeSelectable(settings.filePath()));
    sysLayout->addRow(tr("Database:"), makeSelectable(db.databasePath()));
    sysLayout->addRow(tr("Log file:"), makeSelectable(platform::Logger::logFilePath()));

    auto* openDataBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("folder-open"), style()->standardIcon(QStyle::SP_DirOpenIcon)),
                                        tr("Open App Data Folder"), sysPage);
    connect(openDataBtn, &QPushButton::clicked, this, [dbPath = db.databasePath()]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(dbPath).absolutePath()));
    });
    sysLayout->addRow(QString(), openDataBtn);
    tabs->addTab(sysPage, tr("System && Paths"));

    // License tab
    auto* licPage = new QWidget();
    auto* licLayout = new QVBoxLayout(licPage);
    licLayout->setContentsMargins(14, 14, 14, 14);
    licLayout->setSpacing(8);

    auto* licSummary = new QLabel(
        tr("Mira Downloader is free software licensed under the <b>GNU General Public License v2.0 or later (GPL-2.0-or-later)</b>."),
        licPage);
    licSummary->setWordWrap(true);
    licLayout->addWidget(licSummary);

    auto* licView = new QPlainTextEdit(licPage);
    licView->setReadOnly(true);
    QFile licFile(QStringLiteral("LICENSE"));
    if (licFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        licView->setPlainText(QString::fromUtf8(licFile.readAll()));
    } else {
        licView->setPlainText(
            tr("This program is free software; you can redistribute it and/or modify it under the terms of the "
               "GNU General Public License as published by the Free Software Foundation; either version 2 of the "
               "License, or (at your option) any later version.\n\n"
               "See https://www.gnu.org/licenses/old-licenses/gpl-2.0.html for the full license text."));
    }
    licLayout->addWidget(licView, 1);
    tabs->addTab(licPage, tr("License"));

    root->addWidget(tabs, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    root->addWidget(buttons);
}

} // namespace mira::ui
