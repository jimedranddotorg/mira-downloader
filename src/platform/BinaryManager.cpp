// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/BinaryManager.h"
#include "core/settings/PreferenceKeys.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace mira::platform {

BinaryManager::BinaryManager(const core::SettingsStore& settings)
    : m_settings(settings) {}

QString BinaryManager::managedBinDir() const {
    return QDir(core::SettingsStore::defaultAppDataDir()).filePath(QStringLiteral("bin"));
}

QString BinaryManager::resolveExecutable(const QString& prefKey, const QString& defaultName) const {
    const QString custom = m_settings.getString(prefKey, {}).trimmed();
    if (!custom.isEmpty() && QFileInfo::exists(custom)) {
        return custom;
    }

#ifdef Q_OS_WIN
    const QString fileName = defaultName + QStringLiteral(".exe");
#else
    const QString fileName = defaultName;
#endif

    const QString managed = QDir(managedBinDir()).filePath(fileName);
    if (QFileInfo::exists(managed)) {
        return managed;
    }

    return QStandardPaths::findExecutable(defaultName);
}

QString BinaryManager::ytDlpExecutable() const {
    return resolveExecutable(QString::fromLatin1(core::PreferenceKeys::kYtDlpPath), QStringLiteral("yt-dlp"));
}

QString BinaryManager::ffmpegExecutable() const {
    return resolveExecutable(QString::fromLatin1(core::PreferenceKeys::kFfmpegPath), QStringLiteral("ffmpeg"));
}

bool BinaryManager::hasYtDlp() const {
    return !ytDlpExecutable().isEmpty();
}

bool BinaryManager::hasFfmpeg() const {
    return !ffmpegExecutable().isEmpty();
}

QString BinaryManager::queryYtDlpVersion() const {
    const QString exe = ytDlpExecutable();
    if (exe.isEmpty()) return {};
    QProcess proc;
    proc.start(exe, {QStringLiteral("--version")});
    if (!proc.waitForFinished(5000)) return {};
    return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
}

QString BinaryManager::queryFfmpegVersion() const {
    const QString exe = ffmpegExecutable();
    if (exe.isEmpty()) return {};
    QProcess proc;
    proc.start(exe, {QStringLiteral("-version")});
    if (!proc.waitForFinished(5000)) return {};
    const QString out = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
    return out.section(QLatin1Char('\n'), 0, 0);
}

} // namespace mira::platform
