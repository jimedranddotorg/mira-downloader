// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/database/DatabaseManager.h"

#include <QWidget>

class QTableWidget;

namespace mira::ui {

class CommandTemplatesScreen : public QWidget {
    Q_OBJECT

public:
    explicit CommandTemplatesScreen(core::DatabaseManager& db, QWidget* parent = nullptr);
    void refresh();

private:
    void addTemplate();
    void deleteSelected();

    core::DatabaseManager& m_db;
    QTableWidget* m_table = nullptr;
};

} // namespace mira::ui
