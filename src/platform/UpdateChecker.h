// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "platform/HttpClient.h"

#include <QObject>
#include <QString>

namespace mira::platform {

struct UpdateInfo {
    bool available = false;
    QString latestVersion;
    QString releaseUrl;
    QString error;
};

/**
 * Manual GitHub Releases API update checker (Q29).
 */
class UpdateChecker : public QObject {
    Q_OBJECT

public:
    explicit UpdateChecker(HttpClient& http, QObject* parent = nullptr);

    void checkYtDlpLatest(const QString& currentVersion);
    void checkAppLatest(const QString& repoSlug, const QString& currentVersion);

signals:
    void ytDlpCheckFinished(const mira::platform::UpdateInfo& info);
    void appCheckFinished(const mira::platform::UpdateInfo& info);

private:
    void checkGitHubRepo(const QString& repoSlug,
                         const QString& currentVersion,
                         std::function<void(const UpdateInfo&)> done);

    HttpClient& m_http;
};

} // namespace mira::platform
