// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/database/DatabaseManager.h"
#include "platform/ObserveScheduler.h"

#include <QWidget>

class QTableWidget;

namespace mira::ui {

class ObserveSourcesScreen : public QWidget {
    Q_OBJECT

public:
    ObserveSourcesScreen(core::DatabaseManager& db,
                         platform::ObserveScheduler& scheduler,
                         QWidget* parent = nullptr);
    void refresh();

private:
    void addSource();
    void toggleSelected();
    void deleteSelected();

    core::DatabaseManager& m_db;
    platform::ObserveScheduler& m_scheduler;
    QTableWidget* m_table = nullptr;
};

} // namespace mira::ui
