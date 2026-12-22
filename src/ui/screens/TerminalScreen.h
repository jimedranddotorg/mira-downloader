// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/database/DatabaseManager.h"
#include "platform/TerminalExecutor.h"

#include <QWidget>

class QLineEdit;
class QListWidget;
class QPlainTextEdit;

namespace mira::ui {

class TerminalScreen : public QWidget {
    Q_OBJECT

public:
    TerminalScreen(core::DatabaseManager& db,
                   platform::TerminalExecutor& executor,
                   QWidget* parent = nullptr);

private:
    void runCommand();
    void refreshHistory();

    core::DatabaseManager& m_db;
    platform::TerminalExecutor& m_executor;
    QLineEdit* m_cmdInput = nullptr;
    QPlainTextEdit* m_output = nullptr;
    QListWidget* m_history = nullptr;
};

} // namespace mira::ui
