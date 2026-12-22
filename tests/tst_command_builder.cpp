// SPDX-License-Identifier: GPL-2.0-or-later
#include <QtTest>

#include "core/command/YTDLPCommandBuilder.h"

#include <QHash>

using namespace mira::core;

namespace {

class FakePreferences final : public IPreferencesProvider {
public:
    QHash<QString, bool> bools;
    QHash<QString, QString> strings;
    QHash<QString, int> ints;
    QHash<QString, QStringList> lists;

    bool getBoolean(const QString& key, bool def) const override {
        return bools.value(key, def);
    }
    QString getString(const QString& key, const QString& def) const override {
        return strings.value(key, def);
    }
    int getInt(const QString& key, int def) const override {
        return ints.value(key, def);
    }
    QStringList getStringList(const QString& key, const QStringList& def) const override {
        return lists.value(key, def);
    }
};

class FakeFileProvider final : public IFileProvider {
public:
    QString cachePath = QStringLiteral("/tmp/mira-cache");
    bool writable = true;
    std::optional<QString> cookieFile;

    QString getCachePath() const override { return cachePath; }
    QString formatPath(const QString& path) const override { return path; }
    bool canWrite(const QString&) const override { return writable; }
    std::optional<QString> getCookieFilePath() const override { return cookieFile; }
    QString getDownloadArchivePath() const override { return QStringLiteral("/tmp/mira-archive.txt"); }
};

class FakeResourceProvider final : public IResourceProvider {
public:
    QString getString(const QString& key) const override {
        if (key == QStringLiteral("best_quality")) return QStringLiteral("Best quality");
        if (key == QStringLiteral("worst_quality")) return QStringLiteral("Worst quality");
        return {};
    }
    QStringList getStringArray(const QString& key) const override {
        if (key == QStringLiteral("audio_containers")) {
            return {QStringLiteral("m4a"), QStringLiteral("mp3"), QStringLiteral("opus"), QStringLiteral("flac")};
        }
        if (key == QStringLiteral("video_containers")) {
            return {QStringLiteral("mp4"), QStringLiteral("mkv"), QStringLiteral("webm")};
        }
        if (key == QStringLiteral("video_formats_values")) {
            return {QStringLiteral("best"), QStringLiteral("worst")};
        }
        return {};
    }
};

} // namespace

class CommandBuilderTest : public QObject {
    Q_OBJECT

private slots:
    void audioRequestBuildsExpectedFlags() {
        FakePreferences prefs;
        prefs.bools.insert(QStringLiteral("cache_downloads"), false);
        FakeFileProvider files;
        FakeResourceProvider res;
        YTDLPCommandBuilder builder(prefs, files, res);

        DownloadItem item;
        item.id = 42;
        item.url = QStringLiteral("https://www.youtube.com/watch?v=dQw4w9WgXcQ");
        item.title = QStringLiteral("Test Song");
        item.author = QStringLiteral("Test Artist");
        item.type = DownloadType::Audio;
        item.container = QStringLiteral("mp3");
        item.format.formatId = QStringLiteral("best");
        item.downloadPath = QStringLiteral("/tmp/music");
        item.customFileNameTemplate = QStringLiteral("%(title)s");

        const auto req = builder.buildYoutubeDLRequest(item);
        QVERIFY(req.url.has_value());
        QCOMPARE(*req.url, item.url);
        QVERIFY(req.arguments.contains(QStringLiteral("--config-locations")));
        QVERIFY(req.configContent.contains(QStringLiteral("-x")));
        QVERIFY(req.configContent.contains(QStringLiteral("--audio-format \"mp3\"")));
        QVERIFY(req.configContent.contains(QStringLiteral("--embed-metadata")));
        QVERIFY(req.configContent.contains(QStringLiteral("-P \"/tmp/music\"")));
    }

    void videoRequestWithSubtitlesAndContainer() {
        FakePreferences prefs;
        prefs.bools.insert(QStringLiteral("cache_downloads"), false);
        prefs.strings.insert(QStringLiteral("sub_format"), QStringLiteral("srt"));
        FakeFileProvider files;
        FakeResourceProvider res;
        YTDLPCommandBuilder builder(prefs, files, res);

        DownloadItem item;
        item.id = 7;
        item.url = QStringLiteral("https://youtu.be/dQw4w9WgXcQ");
        item.type = DownloadType::Video;
        item.container = QStringLiteral("mkv");
        item.format.formatId = QStringLiteral("best");
        item.downloadPath = QStringLiteral("/tmp/videos");
        item.videoPreferences.embedSubs = true;
        item.videoPreferences.writeSubs = true;
        item.videoPreferences.addChapters = true;

        const auto req = builder.buildYoutubeDLRequest(item);
        QVERIFY(req.configContent.contains(QStringLiteral("--merge-output-format \"mkv\"")));
        QVERIFY(req.configContent.contains(QStringLiteral("--embed-subs")));
        QVERIFY(req.configContent.contains(QStringLiteral("--write-subs")));
        QVERIFY(req.configContent.contains(QStringLiteral("--sub-format \"srt/best\"")));
        QVERIFY(req.configContent.contains(QStringLiteral("--embed-chapters")));
    }

    void cookieBrowserFallbackUsedWhenNoCookieFile() {
        FakePreferences prefs;
        prefs.bools.insert(QStringLiteral("use_cookies"), true);
        prefs.strings.insert(QStringLiteral("cookies_browser"), QStringLiteral("firefox"));
        FakeFileProvider files;
        FakeResourceProvider res;
        YTDLPCommandBuilder builder(prefs, files, res);

        DownloadItem item;
        item.url = QStringLiteral("https://example.com/video");
        item.type = DownloadType::Command;
        item.format.formatNote = QStringLiteral("--version");

        const auto req = builder.buildYoutubeDLRequest(item);
        QVERIFY(req.configContent.contains(QStringLiteral("--cookies-from-browser \"firefox\"")));
    }

    void cookieFileTakesPriorityOverBrowser() {
        FakePreferences prefs;
        prefs.bools.insert(QStringLiteral("use_cookies"), true);
        prefs.strings.insert(QStringLiteral("cookies_browser"), QStringLiteral("firefox"));
        FakeFileProvider files;
        files.cookieFile = QStringLiteral("/tmp/cookies-active.txt");
        FakeResourceProvider res;
        YTDLPCommandBuilder builder(prefs, files, res);

        DownloadItem item;
        item.url = QStringLiteral("https://example.com/video");
        item.type = DownloadType::Command;
        item.format.formatNote = QStringLiteral("--version");

        const auto req = builder.buildYoutubeDLRequest(item);
        QVERIFY(req.configContent.contains(QStringLiteral("--cookies \"/tmp/cookies-active.txt\"")));
        QVERIFY(!req.configContent.contains(QStringLiteral("--cookies-from-browser")));
    }
};

QTEST_MAIN(CommandBuilderTest)
#include "tst_command_builder.moc"
