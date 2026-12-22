// SPDX-License-Identifier: GPL-2.0-or-later
#include "platform/ObserveScheduler.h"

#include <QDateTime>

namespace mira::platform {

ObserveScheduler::ObserveScheduler(core::DatabaseManager& db, QObject* parent)
    : QObject(parent)
    , m_db(db) {
    connect(&m_timer, &QTimer::timeout, this, &ObserveScheduler::checkNow);
}

void ObserveScheduler::start(int checkIntervalMs) {
    m_timer.start(checkIntervalMs);
}

void ObserveScheduler::stop() {
    m_timer.stop();
}

bool ObserveScheduler::isRunning() const {
    return m_timer.isActive();
}

std::int64_t ObserveScheduler::intervalSeconds(const core::ObserveSourcesItem& item) {
    const std::int64_t nr = std::max(1, item.everyNr);
    switch (item.everyCategory) {
        case core::EveryCategory::Minute: return nr * 60;
        case core::EveryCategory::Hour:   return nr * 3600;
        case core::EveryCategory::Day:    return nr * 86400;
        case core::EveryCategory::Week:   return nr * 7 * 86400;
        case core::EveryCategory::Month:  return nr * 30 * 86400;
    }
    return 86400;
}

void ObserveScheduler::checkNow() {
    const std::int64_t now = QDateTime::currentSecsSinceEpoch();
    const auto sources = m_db.getAllObserveSources();
    for (const auto& src : sources) {
        if (src.status != core::ObserveSourceStatus::Active) {
            continue;
        }
        if (src.endsDate > 0 && now > src.endsDate) {
            continue;
        }
        if (src.endsAfterCount > 0 && src.runCount >= src.endsAfterCount) {
            continue;
        }
        const std::int64_t dueAt = src.lastObserved + intervalSeconds(src);
        if (src.lastObserved == 0 || now >= dueAt) {
            emit sourceDue(src);
            m_db.markObserveSourceChecked(src.id, now);
        }
    }
}

} // namespace mira::platform
