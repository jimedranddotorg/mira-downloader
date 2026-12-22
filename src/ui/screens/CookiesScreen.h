// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/database/DatabaseManager.h"
#include "core/settings/SettingsStore.h"

#include <QWidget>

class QComboBox;
class QTableWidget;

namespace mira::ui {

class CookiesScreen : public QWidget {
    Q_OBJECT

public:
    CookiesScreen(core::DatabaseManager& db,
                  core::SettingsStore& settings,
                  QWidget* parent = nullptr);
    void refresh();

private:
    void importFromFile();
    void addManualCookie();
    void deleteSelected();

    core::DatabaseManager& m_db;
    core::SettingsStore& m_settings;
    QComboBox* m_browserCombo = nullptr;
    QTableWidget* m_table = nullptr;
};

} // namespace mira::ui
