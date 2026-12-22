// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QUrl>
#include <functional>

class QNetworkAccessManager;

namespace mira::platform {

class HttpClient : public QObject {
    Q_OBJECT

public:
    using Callback = std::function<void(bool ok, const QByteArray& body, const QString& error)>;

    explicit HttpClient(QObject* parent = nullptr);
    void get(const QUrl& url, Callback callback);

private:
    QNetworkAccessManager* m_nam = nullptr;
};

} // namespace mira::platform
