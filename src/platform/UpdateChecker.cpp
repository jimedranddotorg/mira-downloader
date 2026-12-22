// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/UpdateChecker.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

namespace mira::platform {

UpdateChecker::UpdateChecker(HttpClient& http, QObject* parent)
    : QObject(parent)
    , m_http(http) {}

void UpdateChecker::checkYtDlpLatest(const QString& currentVersion) {
    checkGitHubRepo(QStringLiteral("yt-dlp/yt-dlp"), currentVersion, [this](const UpdateInfo& info) {
        emit ytDlpCheckFinished(info);
    });
}

void UpdateChecker::checkAppLatest(const QString& repoSlug, const QString& currentVersion) {
    checkGitHubRepo(repoSlug, currentVersion, [this](const UpdateInfo& info) {
        emit appCheckFinished(info);
    });
}

void UpdateChecker::checkGitHubRepo(const QString& repoSlug,
                                    const QString& currentVersion,
                                    std::function<void(const UpdateInfo&)> done) {
    const QUrl url(QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(repoSlug));
    m_http.get(url, [currentVersion, done = std::move(done)](bool ok, const QByteArray& body, const QString& error) {
        UpdateInfo info;
        if (!ok) {
            info.error = error;
            done(info);
            return;
        }
        const auto doc = QJsonDocument::fromJson(body);
        if (!doc.isObject()) {
            info.error = QStringLiteral("Invalid JSON response from GitHub API");
            done(info);
            return;
        }
        const QJsonObject obj = doc.object();
        const QString tag = obj.value(QStringLiteral("tag_name")).toString().trimmed();
        info.latestVersion = tag;
        info.releaseUrl = obj.value(QStringLiteral("html_url")).toString();

        const QString normalizedCurrent = currentVersion.trimmed().startsWith(QLatin1Char('v'))
                                              ? currentVersion.trimmed().mid(1)
                                              : currentVersion.trimmed();
        const QString normalizedLatest = tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag;
        info.available = !normalizedLatest.isEmpty() && normalizedLatest != normalizedCurrent;
        done(info);
    });
}

} // namespace mira::platform
