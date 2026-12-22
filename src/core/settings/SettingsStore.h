// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QSettings>
#include <QString>
#include <QStringList>
#include <memory>

namespace mira::core {

class IPreferencesProvider {
public:
    virtual ~IPreferencesProvider() = default;
    virtual bool getBoolean(const QString& key, bool defaultValue) const = 0;
    virtual QString getString(const QString& key, const QString& defaultValue) const = 0;
    virtual int getInt(const QString& key, int defaultValue) const = 0;
    virtual QStringList getStringList(const QString& key, const QStringList& defaultValue) const = 0;
};

class SettingsStore final : public IPreferencesProvider {
public:
    explicit SettingsStore(const QString& iniFilePath = {});

    bool getBoolean(const QString& key, bool defaultValue) const override;
    void setBoolean(const QString& key, bool value);

    QString getString(const QString& key, const QString& defaultValue) const override;
    void setString(const QString& key, const QString& value);

    int getInt(const QString& key, int defaultValue) const override;
    void setInt(const QString& key, int value);

    QStringList getStringList(const QString& key, const QStringList& defaultValue) const override;
    void setStringList(const QString& key, const QStringList& value);

    void sync();
    QString filePath() const;

    static QString defaultConfigFilePath();
    static QString defaultMusicDir();
    static QString defaultVideoDir();
    static QString defaultCommandDir();
    static QString defaultCacheDir();
    static QString defaultAppDataDir();

private:
    std::unique_ptr<QSettings> m_settings;
};

} // namespace mira::core
