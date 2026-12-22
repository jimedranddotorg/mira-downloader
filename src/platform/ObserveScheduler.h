// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/database/DatabaseManager.h"

#include <QObject>
#include <QTimer>

namespace mira::platform {

/**
 * In-process QTimer scheduler that checks Observe Sources while the app runs (Q17).
 */
class ObserveScheduler : public QObject {
    Q_OBJECT

public:
    explicit ObserveScheduler(core::DatabaseManager& db, QObject* parent = nullptr);

    void start(int checkIntervalMs = 60000);
    void stop();
    bool isRunning() const;
    void checkNow();

signals:
    void sourceDue(const core::ObserveSourcesItem& source);

private:
    static std::int64_t intervalSeconds(const core::ObserveSourcesItem& item);

    core::DatabaseManager& m_db;
    QTimer m_timer;
};

} // namespace mira::platform
