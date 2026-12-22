// SPDX-License-Identifier: GPL-2.0-or-later
#include <QtTest>

#include "core/util/AnsiStripper.h"
#include "core/util/FormatUtil.h"
#include "core/util/UrlUtil.h"

using namespace mira::core;

class FormatUtilTest : public QObject {
    Q_OBJECT

private slots:
    void genericFormatsPopulated() {
        const auto audio = FormatUtil::genericAudioFormats();
        const auto video = FormatUtil::genericVideoFormats();
        QCOMPARE(audio.size(), 7U);
        QCOMPARE(video.size(), 4U);
        QCOMPARE(audio.front().formatNote, QStringLiteral("ytdlnisgeneric"));
    }

    void youtubeIdExtraction() {
        QCOMPARE(UrlUtil::getIdFromYoutubeUrl(QStringLiteral("https://www.youtube.com/watch?v=dQw4w9WgXcQ")),
                 std::optional<QString>(QStringLiteral("dQw4w9WgXcQ")));
        QCOMPARE(UrlUtil::getIdFromYoutubeUrl(QStringLiteral("https://youtu.be/dQw4w9WgXcQ")),
                 std::optional<QString>(QStringLiteral("dQw4w9WgXcQ")));
        QCOMPARE(UrlUtil::getIdFromYoutubeUrl(QStringLiteral("https://youtube.com/shorts/dQw4w9WgXcQ")),
                 std::optional<QString>(QStringLiteral("dQw4w9WgXcQ")));
        QVERIFY(!UrlUtil::getIdFromYoutubeUrl(QStringLiteral("https://example.com")).has_value());
    }

    void durationFormatting() {
        QCOMPARE(UrlUtil::formatDuration(65), QStringLiteral("1:05"));
        QCOMPARE(UrlUtil::formatDuration(3661), QStringLiteral("1:01:01"));
        QCOMPARE(UrlUtil::formatDuration(-5), QString());
    }

    void ansiStripping() {
        const QString colored = QStringLiteral("\x1B[32m[download]\x1B[0m 100%");
        QCOMPARE(AnsiStripper::strip(colored), QStringLiteral("[download] 100%"));
    }

    void fileSizeFormatting() {
        QCOMPARE(FormatUtil::formatFileSize(0), QStringLiteral("Unknown"));
        QCOMPARE(FormatUtil::formatFileSize(512), QStringLiteral("512 B"));
        QCOMPARE(FormatUtil::formatFileSize(2048), QStringLiteral("2.0 KiB"));
    }
};

QTEST_MAIN(FormatUtilTest)
#include "tst_format_util.moc"
