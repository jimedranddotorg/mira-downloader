// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/database/DatabaseManager.h"
#include "core/settings/SettingsStore.h"
#include "platform/BinaryManager.h"

#include <QDialog>

namespace mira::ui {

class AboutDialog : public QDialog {
    Q_OBJECT

public:
    AboutDialog(const core::DatabaseManager& db,
                const core::SettingsStore& settings,
                const platform::BinaryManager& binaries,
                QWidget* parent = nullptr);
};

} // namespace mira::ui
