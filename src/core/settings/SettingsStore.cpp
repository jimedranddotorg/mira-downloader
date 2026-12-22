// SPDX-License-Identifier: GPL-2.0-or-later
#include "core/settings/SettingsStore.h"

#include <QDir>
#include <QStandardPaths>

namespace mira::core {

SettingsStore::SettingsStore(const QString& iniFilePath) {
    const QString path = iniFilePath.isEmpty() ? defaultConfigFilePath() : iniFilePath;
    QDir().mkpath(QFileInfo(path).absolutePath());
    m_settings = std::make_unique<QSettings>(path, QSettings::IniFormat);
}

bool SettingsStore::getBoolean(const QString& key, bool defaultValue) const {
    return m_settings->value(key, defaultValue).toBool();
}

void SettingsStore::setBoolean(const QString& key, bool value) {
    m_settings->setValue(key, value);
}

QString SettingsStore::getString(const QString& key, const QString& defaultValue) const {
    return m_settings->value(key, defaultValue).toString();
}

void SettingsStore::setString(const QString& key, const QString& value) {
    m_settings->setValue(key, value);
}

int SettingsStore::getInt(const QString& key, int defaultValue) const {
    return m_settings->value(key, defaultValue).toInt();
}

void SettingsStore::setInt(const QString& key, int value) {
    m_settings->setValue(key, value);
}

QStringList SettingsStore::getStringList(const QString& key, const QStringList& defaultValue) const {
    if (!m_settings->contains(key)) {
        return defaultValue;
    }
    return m_settings->value(key).toStringList();
}

void SettingsStore::setStringList(const QString& key, const QStringList& value) {
    m_settings->setValue(key, value);
}

void SettingsStore::sync() {
    m_settings->sync();
}

QString SettingsStore::filePath() const {
    return m_settings->fileName();
}

QString SettingsStore::defaultConfigFilePath() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    return QDir(dir).filePath(QStringLiteral("mira-downloader.ini"));
}

QString SettingsStore::defaultMusicDir() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    return dir.isEmpty() ? QDir::homePath() : QDir(dir).filePath(QStringLiteral("MiraDownloader"));
}

QString SettingsStore::defaultVideoDir() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    return dir.isEmpty() ? QDir::homePath() : QDir(dir).filePath(QStringLiteral("MiraDownloader"));
}

QString SettingsStore::defaultCommandDir() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    return dir.isEmpty() ? QDir::homePath() : QDir(dir).filePath(QStringLiteral("MiraDownloader"));
}

QString SettingsStore::defaultCacheDir() {
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
}

QString SettingsStore::defaultAppDataDir() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

} // namespace mira::core
