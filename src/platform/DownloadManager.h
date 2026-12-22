// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/models/Models.h"
#include "platform/BinaryManager.h"

#include <QHash>
#include <QObject>
#include <QProcess>
#include <cstdint>

namespace mira::platform {

/**
 * Unlimited parallel QProcess download pool (per Q14).
 * Emits live progress, output lines, completion, and errors with stderr.
 */
class DownloadManager : public QObject {
    Q_OBJECT

public:
    explicit DownloadManager(const BinaryManager& binaries, QObject* parent = nullptr);
    ~DownloadManager() override;

    bool startDownload(const core::DownloadItem& item,
                       const QStringList& arguments,
                       const QString& url,
                       const QString& configFilePath = {},
                       const QString& configContent = {});

    void cancelDownload(std::int64_t id);
    void cancelAll();
    bool isRunning(std::int64_t id) const;
    int activeCount() const;

signals:
    void downloadStarted(std::int64_t id);
    void downloadProgress(std::int64_t id, double percent, const QString& speed, const QString& eta);
    void downloadOutput(std::int64_t id, const QString& line);
    void downloadFinished(std::int64_t id, bool success, const QString& errorMessage);

private:
    struct ActiveJob {
        QProcess* process = nullptr;
        QString configFilePath;
        QString stderrBuffer;
    };

    void parseOutputLine(std::int64_t id, const QString& line);

    const BinaryManager& m_binaries;
    QHash<std::int64_t, ActiveJob> m_jobs;
};

} // namespace mira::platform
