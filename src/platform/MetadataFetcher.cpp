// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/MetadataFetcher.h"
#include "core/util/AnsiStripper.h"
#include "core/util/UrlUtil.h"

#include <QRegularExpression>

namespace mira::platform {

MetadataFetcher::MetadataFetcher(const BinaryManager& binaries, QObject* parent)
    : QObject(parent)
    , m_binaries(binaries) {
    m_timeoutTimer.setSingleShot(true);
    connect(&m_timeoutTimer, &QTimer::timeout, this, [this]() {
        if (!m_process) return;
        cancel();
        MediaMetadata meta;
        meta.error = tr("Metadata lookup timed out after 15 seconds.");
        emit finished(meta);
    });
}

MetadataFetcher::~MetadataFetcher() {
    cancel();
}

void MetadataFetcher::cancel() {
    m_timeoutTimer.stop();
    if (!m_process) return;
    QProcess* proc = m_process;
    m_process = nullptr;
    proc->disconnect(this);
    if (proc->state() != QProcess::NotRunning) {
        proc->terminate();
        if (!proc->waitForFinished(800)) {
            proc->kill();
        }
    }
    proc->deleteLater();
}

namespace {

std::int64_t parseSizeToBytes(const QString& sizeToken) {
    static const QRegularExpression kSizeRe(QStringLiteral(R"(~?(\d+(?:\.\d+)?)\s*(B|KiB|MiB|GiB|TiB|KB|MB|GB|TB))"));
    const auto m = kSizeRe.match(sizeToken);
    if (!m.hasMatch()) return 0;
    const double val = m.captured(1).toDouble();
    const QString unit = m.captured(2);
    if (unit == QStringLiteral("B"))   return static_cast<std::int64_t>(val);
    if (unit == QStringLiteral("KiB") || unit == QStringLiteral("KB")) return static_cast<std::int64_t>(val * 1024.0);
    if (unit == QStringLiteral("MiB") || unit == QStringLiteral("MB")) return static_cast<std::int64_t>(val * 1024.0 * 1024.0);
    if (unit == QStringLiteral("GiB") || unit == QStringLiteral("GB")) return static_cast<std::int64_t>(val * 1024.0 * 1024.0 * 1024.0);
    if (unit == QStringLiteral("TiB") || unit == QStringLiteral("TB")) return static_cast<std::int64_t>(val * 1024.0 * 1024.0 * 1024.0 * 1024.0);
    return 0;
}

} // namespace

std::vector<core::Format> MetadataFetcher::parseListFormatsOutput(const QString& text) {
    std::vector<core::Format> formats;
    bool inTable = false;
    static const QRegularExpression kSepRe(QStringLiteral(R"(^-{5,})"));
    static const QRegularExpression kWsRe(QStringLiteral(R"(\s+)"));
    static const QRegularExpression kBitrateRe(QStringLiteral(R"((\d+(?:\.\d+)?k))"));
    static const QRegularExpression kSizeTokenRe(QStringLiteral(R"(~?\d+(?:\.\d+)?(?:B|KiB|MiB|GiB|TiB|KB|MB|GB|TB))"));

    for (const auto& rawLine : text.split(QLatin1Char('\n'))) {
        const QString line = core::AnsiStripper::strip(rawLine).trimmed();
        if (line.isEmpty()) continue;
        if (line.startsWith(QStringLiteral("MIRA_META:"))) continue;
        if (kSepRe.match(line).hasMatch()) {
            inTable = true;
            continue;
        }
        if (!inTable) continue;
        if (line.startsWith(QLatin1Char('['))) continue;

        // Split left and right of '|' when present (standard yt-dlp -F layout)
        const QStringList pipeParts = line.split(QLatin1Char('|'));
        const QString left = pipeParts.value(0).trimmed();
        const QStringList leftTokens = left.split(kWsRe, Qt::SkipEmptyParts);
        if (leftTokens.size() < 2) continue;

        core::Format f;
        f.formatId = leftTokens.at(0);
        f.container = leftTokens.at(1);

        QStringList noteParts;
        if (leftTokens.size() >= 3) {
            noteParts.append(leftTokens.mid(2).join(QLatin1Char(' ')));
        }

        const QString mid = pipeParts.value(1).trimmed();
        const QString right = pipeParts.value(2).trimmed();

        const auto sizeMatch = kSizeTokenRe.match(mid);
        if (sizeMatch.hasMatch()) {
            f.filesize = parseSizeToBytes(sizeMatch.captured(0));
        }
        const auto tbrMatch = kBitrateRe.match(mid);
        if (tbrMatch.hasMatch()) {
            f.tbr = tbrMatch.captured(1);
        }

        if (!right.isEmpty()) {
            if (right.contains(QStringLiteral("audio only"), Qt::CaseInsensitive)) {
                f.vcodec = QStringLiteral("none");
                f.acodec = right.section(QLatin1Char(','), 0, 0).trimmed();
                if (f.acodec.compare(QStringLiteral("audio only"), Qt::CaseInsensitive) == 0) {
                    f.acodec = f.container;
                }
            } else if (right.contains(QStringLiteral("video only"), Qt::CaseInsensitive)) {
                f.acodec = QStringLiteral("none");
                f.vcodec = right.section(QLatin1Char(','), 0, 0).trimmed();
            } else {
                const QStringList rParts = right.split(QLatin1Char(','));
                f.vcodec = rParts.value(0).trimmed();
                if (rParts.size() > 1) f.acodec = rParts.value(1).trimmed();
            }
            noteParts.append(right);
        }
        f.formatNote = noteParts.join(QStringLiteral(" — "));
        formats.push_back(std::move(f));
    }
    return formats;
}

void MetadataFetcher::parseMetaLine(const QString& line, MediaMetadata& meta) {
    const QString payload = line.mid(QStringLiteral("MIRA_META:").size());
    const QStringList fields = payload.split(QLatin1Char('\t'));
    auto clean = [](const QString& s) {
        const QString t = s.trimmed();
        return t == QStringLiteral("NA") ? QString() : t;
    };
    meta.title = clean(fields.value(0));
    meta.author = clean(fields.value(1));
    bool okNum = false;
    const auto secs = clean(fields.value(2)).toLongLong(&okNum);
    if (okNum && secs >= 0) {
        meta.duration = core::UrlUtil::formatDuration(secs);
    }
    meta.website = clean(fields.value(3));
    meta.thumbnail = clean(fields.value(4));
}

void MetadataFetcher::fetch(const QString& url) {
    cancel();
    const QString ytDlp = m_binaries.ytDlpExecutable();
    if (ytDlp.isEmpty()) {
        MediaMetadata meta;
        meta.error = tr("yt-dlp executable not found.");
        emit finished(meta);
        return;
    }

    m_process = new QProcess(this);
    connect(m_process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus status) {
                m_timeoutTimer.stop();
                MediaMetadata meta;
                if (!m_process) return;
                QProcess* proc = m_process;
                m_process = nullptr;
                const QByteArray stdoutData = proc->readAllStandardOutput();
                const QByteArray stderrData = proc->readAllStandardError();
                proc->deleteLater();

                if (status != QProcess::NormalExit || exitCode != 0) {
                    meta.error = QString::fromUtf8(stderrData).trimmed();
                    emit finished(meta);
                    return;
                }

                const QString stdoutText = QString::fromUtf8(stdoutData);
                meta.formats = parseListFormatsOutput(stdoutText);
                for (const auto& rawLine : stdoutText.split(QLatin1Char('\n'))) {
                    const QString line = core::AnsiStripper::strip(rawLine).trimmed();
                    if (line.startsWith(QStringLiteral("MIRA_META:"))) {
                        parseMetaLine(line, meta);
                        break;
                    }
                }
                meta.ok = !meta.formats.empty() || !meta.title.isEmpty();

                emit finished(meta);
            });

    m_timeoutTimer.start(15000);
    m_process->start(ytDlp, {
        QStringLiteral("--no-playlist"),
        QStringLiteral("--no-warnings"),
        QStringLiteral("--no-quiet"),
        QStringLiteral("--print"),
        QStringLiteral("MIRA_META:%(title)s\t%(artist,uploader,channel)s\t%(duration)s\t%(extractor_key)s\t%(thumbnail)s"),
        QStringLiteral("-F"),
        url,
    });
}

} // namespace mira::platform
