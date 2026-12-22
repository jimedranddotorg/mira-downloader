// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/DownloadManager.h"
#include "core/util/AnsiStripper.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

namespace mira::platform {

DownloadManager::DownloadManager(const BinaryManager& binaries, QObject* parent)
    : QObject(parent)
    , m_binaries(binaries) {}

DownloadManager::~DownloadManager() {
    cancelAll();
}

bool DownloadManager::startDownload(const core::DownloadItem& item,
                                    const QStringList& arguments,
                                    const QString& url,
                                    const QString& configFilePath,
                                    const QString& configContent) {
    const QString ytDlp = m_binaries.ytDlpExecutable();
    if (ytDlp.isEmpty()) {
        emit downloadFinished(item.id, false, tr("We couldn't find yt-dlp on your computer. Install it or choose its location in Settings."));
        return false;
    }

    if (m_jobs.contains(item.id)) {
        return false;
    }

    if (!configFilePath.isEmpty() && !configContent.isEmpty()) {
        QDir().mkpath(QFileInfo(configFilePath).absolutePath());
        QFile cfg(configFilePath);
        if (cfg.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            cfg.write(configContent.toUtf8());
            cfg.close();
        }
    }

    auto* proc = new QProcess(this);
    ActiveJob job;
    job.process = proc;
    job.configFilePath = configFilePath;
    m_jobs.insert(item.id, job);

    QStringList fullArgs = arguments;
    const QString ffmpegPath = m_binaries.ffmpegExecutable();
    if (!ffmpegPath.isEmpty()) {
        fullArgs.append(QStringLiteral("--ffmpeg-location"));
        fullArgs.append(QFileInfo(ffmpegPath).absolutePath());
    }
    if (!url.trimmed().isEmpty()) {
        fullArgs.append(url);
    }

    connect(proc, &QProcess::readyReadStandardOutput, this, [this, id = item.id, proc]() {
        const QString chunk = QString::fromUtf8(proc->readAllStandardOutput());
        for (const auto& rawLine : chunk.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QString line = core::AnsiStripper::strip(rawLine).trimmed();
            emit downloadOutput(id, line);
            parseOutputLine(id, line);
        }
    });

    connect(proc, &QProcess::readyReadStandardError, this, [this, id = item.id, proc]() {
        const QString chunk = core::AnsiStripper::strip(QString::fromUtf8(proc->readAllStandardError()));
        if (m_jobs.contains(id)) {
            m_jobs[id].stderrBuffer.append(chunk);
        }
        for (const auto& line : chunk.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            emit downloadOutput(id, line.trimmed());
        }
    });

    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, id = item.id](int exitCode, QProcess::ExitStatus exitStatus) {
                if (!m_jobs.contains(id)) return;
                const ActiveJob finished = m_jobs.take(id);
                if (!finished.configFilePath.isEmpty()) {
                    QFile::remove(finished.configFilePath);
                }
                const bool ok = (exitStatus == QProcess::NormalExit && exitCode == 0);
                finished.process->deleteLater();
                emit downloadFinished(id, ok, ok ? QString() : finished.stderrBuffer.trimmed());
            });

    emit downloadStarted(item.id);
    proc->start(ytDlp, fullArgs);
    return true;
}

void DownloadManager::parseOutputLine(std::int64_t id, const QString& line) {
    static const QRegularExpression kProgressRe(
        QStringLiteral(R"(\[download\]\s+(\d+(?:\.\d+)?)%.*?at\s+(\S+).*?ETA\s+(\S+))"));
    const auto match = kProgressRe.match(line);
    if (match.hasMatch()) {
        emit downloadProgress(id, match.captured(1).toDouble(), match.captured(2), match.captured(3));
        return;
    }
    static const QRegularExpression kPercentOnlyRe(QStringLiteral(R"(\[download\]\s+(\d+(?:\.\d+)?)%)"));
    const auto pMatch = kPercentOnlyRe.match(line);
    if (pMatch.hasMatch()) {
        emit downloadProgress(id, pMatch.captured(1).toDouble(), {}, {});
    }
}

void DownloadManager::cancelDownload(std::int64_t id) {
    if (!m_jobs.contains(id)) return;
    ActiveJob job = m_jobs.take(id);
    if (job.process && job.process->state() != QProcess::NotRunning) {
        job.process->terminate();
        if (!job.process->waitForFinished(1500)) {
            job.process->kill();
        }
    }
    if (!job.configFilePath.isEmpty()) {
        QFile::remove(job.configFilePath);
    }
    if (job.process) {
        job.process->deleteLater();
    }
    emit downloadFinished(id, false, tr("Cancelled by user"));
}

void DownloadManager::cancelAll() {
    const auto ids = m_jobs.keys();
    for (const auto id : ids) {
        cancelDownload(id);
    }
}

bool DownloadManager::isRunning(std::int64_t id) const {
    return m_jobs.contains(id);
}

int DownloadManager::activeCount() const {
    return static_cast<int>(m_jobs.size());
}

} // namespace mira::platform
