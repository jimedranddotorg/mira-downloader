// SPDX-License-Identifier: GPL-2.0-or-later
#include <QtTest>

#include "core/database/DatabaseManager.h"

using namespace mira::core;

class DatabaseTest : public QObject {
    Q_OBJECT

private slots:
    void crudDownloadsAndHistory() {
        DatabaseManager db(QStringLiteral(":memory:"));
        QVERIFY2(db.open(), qPrintable(db.lastError()));

        DownloadItem item;
        item.url = QStringLiteral("https://example.com/v");
        item.title = QStringLiteral("Sample");
        item.author = QStringLiteral("Author");
        item.type = DownloadType::Video;
        item.downloadPath = QStringLiteral("/tmp");
        item.status = QStringLiteral("Queued");

        const auto id = db.insertDownload(item);
        QVERIFY(id > 0);
        const auto fetched = db.getDownloadById(id);
        QVERIFY(fetched.has_value());
        QCOMPARE(fetched->title, QStringLiteral("Sample"));

        QVERIFY(db.updateDownloadStatus(id, QStringLiteral("Active")));
        QCOMPARE(db.getDownloadById(id)->status, QStringLiteral("Active"));
        QVERIFY(db.deleteDownload(id));
        QVERIFY(!db.getDownloadById(id).has_value());

        HistoryItem h;
        h.url = item.url;
        h.title = item.title;
        h.type = DownloadType::Audio;
        h.downloadPath = {QStringLiteral("/tmp/sample.mp3")};
        QVERIFY(db.insertHistory(h) > 0);
        QCOMPARE(db.getAllHistory().size(), 1U);
        QVERIFY(db.clearHistory());
        QVERIFY(db.getAllHistory().empty());
    }

    void crudTemplatesCookiesLogs() {
        DatabaseManager db(QStringLiteral(":memory:"));
        QVERIFY(db.open());

        CommandTemplate tmpl;
        tmpl.title = QStringLiteral("Audio Best");
        tmpl.content = QStringLiteral("-x --audio-format opus");
        tmpl.urlRegex = {QStringLiteral(".*youtube\\.com.*")};
        const auto tid = db.insertTemplate(tmpl);
        QVERIFY(tid > 0);
        QCOMPARE(db.getAllTemplates().size(), 1U);
        QVERIFY(db.deleteTemplate(tid));

        CookieItem cookie;
        cookie.title = QStringLiteral("Default");
        cookie.content = QStringLiteral("# Netscape HTTP Cookie File\n");
        const auto cid = db.insertCookie(cookie);
        QVERIFY(cid > 0);
        QCOMPARE(db.getAllCookies().size(), 1U);
        QVERIFY(db.deleteCookie(cid));

        LogItem log;
        log.title = QStringLiteral("Test log");
        log.log = QStringLiteral("ok");
        log.type = QStringLiteral("INFO");
        QVERIFY(db.insertLog(log) > 0);
        QCOMPARE(db.getAllLogs().size(), 1U);
        QVERIFY(db.clearLogs());
    }

    void crudObserveSources() {
        DatabaseManager db(QStringLiteral(":memory:"));
        QVERIFY(db.open());

        ObserveSourcesItem src;
        src.name = QStringLiteral("Test Channel");
        src.url = QStringLiteral("https://www.youtube.com/@example");
        src.type = QStringLiteral("video");
        src.everyNr = 2;
        src.everyCategory = EveryCategory::Hour;
        src.status = ObserveSourceStatus::Active;

        const auto id = db.insertObserveSource(src);
        QVERIFY2(id > 0, qPrintable(db.lastError()));
        QCOMPARE(db.getAllObserveSources().size(), 1U);
        QVERIFY(db.updateObserveSourceStatus(id, ObserveSourceStatus::Stopped));
        QCOMPARE(db.getAllObserveSources().front().status, ObserveSourceStatus::Stopped);
        QVERIFY(db.markObserveSourceChecked(id, 1700000000));
        QCOMPARE(db.getAllObserveSources().front().runCount, 1);
        QVERIFY(db.deleteObserveSource(id));
        QVERIFY(db.getAllObserveSources().empty());
    }
};

QTEST_MAIN(DatabaseTest)
#include "tst_database.moc"
