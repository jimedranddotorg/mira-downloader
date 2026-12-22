// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/HttpClient.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace mira::platform {

HttpClient::HttpClient(QObject* parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this)) {}

void HttpClient::get(const QUrl& url, Callback callback) {
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("MiraDownloader/0.1"));
    QNetworkReply* reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, cb = std::move(callback)]() {
        const bool ok = (reply->error() == QNetworkReply::NoError);
        const QByteArray data = ok ? reply->readAll() : QByteArray{};
        const QString err = ok ? QString() : reply->errorString();
        reply->deleteLater();
        if (cb) {
            cb(ok, data, err);
        }
    });
}

} // namespace mira::platform
