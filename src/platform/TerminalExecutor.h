// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "platform/BinaryManager.h"

#include <QObject>
#include <QProcess>
#include <QString>

namespace mira::platform {

/**
 * Executes raw yt-dlp commands for the Terminal screen, streaming ANSI-stripped output.
 */
class TerminalExecutor : public QObject {
    Q_OBJECT

public:
    explicit TerminalExecutor(const BinaryManager& binaries, QObject* parent = nullptr);
    ~TerminalExecutor() override;

    bool run(const QString& rawArgs);
    void cancel();
    bool isRunning() const;

signals:
    void started(const QString& displayCommand);
    void outputLine(const QString& line);
    void finished(int exitCode);

private:
    const BinaryManager& m_binaries;
    QProcess* m_process = nullptr;
};

} // namespace mira::platform
