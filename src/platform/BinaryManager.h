// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "core/settings/SettingsStore.h"

#include <QString>

namespace mira::platform {

class BinaryManager {
public:
    explicit BinaryManager(const core::SettingsStore& settings);

    QString ytDlpExecutable() const;
    QString ffmpegExecutable() const;
    QString managedBinDir() const;

    bool hasYtDlp() const;
    bool hasFfmpeg() const;

    QString queryYtDlpVersion() const;
    QString queryFfmpegVersion() const;

private:
    QString resolveExecutable(const QString& prefKey, const QString& defaultName) const;
    const core::SettingsStore& m_settings;
};

} // namespace mira::platform
