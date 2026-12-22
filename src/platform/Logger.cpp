// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/Logger.h"
#include "core/settings/SettingsStore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QTextStream>

namespace mira::platform::Logger {

namespace {

QMutex g_mutex;
constexpr qint64 kMaxLogBytes = 5 * 1024 * 1024; // 5 MiB rotation

void rotateIfNeeded(const QString& path) {
    QFileInfo info(path);
    if (info.exists() && info.size() >= kMaxLogBytes) {
        const QString backup = path + QStringLiteral(".1");
        QFile::remove(backup);
        QFile::rename(path, backup);
    }
}

void qtHandler(QtMsgType type, const QMessageLogContext&, const QString& msg) {
    QString level;
    switch (type) {
        case QtDebugMsg:    level = QStringLiteral("DEBUG"); break;
        case QtInfoMsg:     level = QStringLiteral("INFO"); break;
        case QtWarningMsg:  level = QStringLiteral("WARN"); break;
        case QtCriticalMsg: level = QStringLiteral("ERROR"); break;
        case QtFatalMsg:    level = QStringLiteral("FATAL"); break;
    }
    writeLine(level, msg);
}

} // namespace

QString logFilePath() {
    const QString dir = QDir(core::SettingsStore::defaultAppDataDir()).filePath(QStringLiteral("logs"));
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("mira-downloader.log"));
}

void writeLine(const QString& level, const QString& message) {
    QMutexLocker locker(&g_mutex);
    const QString path = logFilePath();
    rotateIfNeeded(path);
    QFile file(path);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream ts(&file);
        ts << QDateTime::currentDateTimeUtc().toString(Qt::ISODate)
           << " [" << level << "] " << message << '\n';
    }
}

void installMessageHandler() {
    qInstallMessageHandler(qtHandler);
}

} // namespace mira::platform::Logger
