// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/TerminalExecutor.h"
#include "core/util/AnsiStripper.h"

#include <QProcess>

namespace mira::platform {

TerminalExecutor::TerminalExecutor(const BinaryManager& binaries, QObject* parent)
    : QObject(parent)
    , m_binaries(binaries) {}

TerminalExecutor::~TerminalExecutor() {
    cancel();
}

bool TerminalExecutor::isRunning() const {
    return m_process != nullptr && m_process->state() != QProcess::NotRunning;
}

bool TerminalExecutor::run(const QString& rawArgs) {
    if (isRunning()) {
        emit outputLine(tr("A command is already running. Cancel it first."));
        return false;
    }

    const QString ytDlp = m_binaries.ytDlpExecutable();
    if (ytDlp.isEmpty()) {
        emit outputLine(tr("ERROR: yt-dlp executable not found."));
        emit finished(-1);
        return false;
    }

    QString argsText = rawArgs.trimmed();
    if (argsText.startsWith(QStringLiteral("yt-dlp "))) {
        argsText = argsText.mid(7).trimmed();
    }
    const QStringList args = QProcess::splitCommand(argsText);

    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);

    connect(m_process, &QProcess::readyReadStandardOutput, this, [this]() {
        if (!m_process) return;
        const QString chunk = core::AnsiStripper::strip(QString::fromUtf8(m_process->readAllStandardOutput()));
        for (const auto& line : chunk.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            emit outputLine(line);
        }
    });

    connect(m_process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus) {
                if (m_process) {
                    m_process->deleteLater();
                    m_process = nullptr;
                }
                emit finished(exitCode);
            });

    emit started(QStringLiteral("yt-dlp %1").arg(args.join(QLatin1Char(' '))));
    m_process->start(ytDlp, args);
    return true;
}

void TerminalExecutor::cancel() {
    if (!m_process) return;
    if (m_process->state() != QProcess::NotRunning) {
        m_process->terminate();
        if (!m_process->waitForFinished(1200)) {
            m_process->kill();
        }
    }
    m_process->deleteLater();
    m_process = nullptr;
}

} // namespace mira::platform
