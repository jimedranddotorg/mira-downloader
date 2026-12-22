// SPDX-License-Identifier: GPL-2.0-or-later
#include <QtTest>

#include "core/settings/PreferenceKeys.h"
#include "core/settings/SettingsStore.h"

#include <QDir>
#include <QTemporaryDir>

using namespace mira::core;

class SettingsTest : public QObject {
    Q_OBJECT

private slots:
    void persistsValuesInIniFile() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString iniPath = QDir(dir.path()).filePath(QStringLiteral("test.ini"));

        {
            SettingsStore store(iniPath);
            store.setBoolean(QString::fromLatin1(PreferenceKeys::kMinimizeToTray), true);
            store.setString(QString::fromLatin1(PreferenceKeys::kTheme), QStringLiteral("Dark"));
            store.setInt(QString::fromLatin1(PreferenceKeys::kConcurrentFragments), 4);
            store.sync();
        }

        SettingsStore reloaded(iniPath);
        QCOMPARE(reloaded.getBoolean(QString::fromLatin1(PreferenceKeys::kMinimizeToTray), false), true);
        QCOMPARE(reloaded.getString(QString::fromLatin1(PreferenceKeys::kTheme), QStringLiteral("System")),
                 QStringLiteral("Dark"));
        QCOMPARE(reloaded.getInt(QString::fromLatin1(PreferenceKeys::kConcurrentFragments), 1), 4);
    }
};

QTEST_MAIN(SettingsTest)
#include "tst_settings.moc"
