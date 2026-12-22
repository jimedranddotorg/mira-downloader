// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/screens/TerminalScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStyle>
#include <QVBoxLayout>

namespace mira::ui {

TerminalScreen::TerminalScreen(core::DatabaseManager& db,
                               platform::TerminalExecutor& executor,
                               QWidget* parent)
    : QWidget(parent)
    , m_db(db)
    , m_executor(executor) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* inputRow = new QHBoxLayout();
    inputRow->setSpacing(8);
    m_cmdInput = new QLineEdit(this);
    m_cmdInput->setPlaceholderText(tr("Enter raw yt-dlp arguments (e.g. --version or -F <url>)"));
    auto* runBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("system-run"), style()->standardIcon(QStyle::SP_MediaPlay)),
                                   tr("Run"), this);
    runBtn->setDefault(true);
    auto* stopBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("process-stop"), style()->standardIcon(QStyle::SP_BrowserStop)),
                                    tr("Stop"), this);
    auto* clearBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-clear"), style()->standardIcon(QStyle::SP_TrashIcon)),
                                     tr("Clear"), this);

    connect(runBtn, &QPushButton::clicked, this, &TerminalScreen::runCommand);
    connect(m_cmdInput, &QLineEdit::returnPressed, runBtn, &QPushButton::click);
    connect(stopBtn, &QPushButton::clicked, &m_executor, &platform::TerminalExecutor::cancel);
    connect(clearBtn, &QPushButton::clicked, this, [this]() { m_output->clear(); });

    inputRow->addWidget(new QLabel(QStringLiteral("yt-dlp"), this));
    inputRow->addWidget(m_cmdInput, 1);
    inputRow->addWidget(runBtn);
    inputRow->addWidget(stopBtn);
    inputRow->addWidget(clearBtn);
    layout->addLayout(inputRow);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    m_output = new QPlainTextEdit(splitter);
    m_output->setReadOnly(true);
    m_output->setPlaceholderText(tr("Output from yt-dlp will appear here as it runs..."));

    m_history = new QListWidget(splitter);
    m_history->setMaximumWidth(260);
    connect(m_history, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        if (item) {
            m_cmdInput->setText(item->text());
        }
    });

    splitter->addWidget(m_output);
    splitter->addWidget(m_history);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    layout->addWidget(splitter, 1);

    connect(&m_executor, &platform::TerminalExecutor::started, this, [this](const QString& cmd) {
        m_output->appendPlainText(QStringLiteral("$ %1").arg(cmd));
    });
    connect(&m_executor, &platform::TerminalExecutor::outputLine, m_output, &QPlainTextEdit::appendPlainText);
    connect(&m_executor, &platform::TerminalExecutor::finished, this, [this](int code) {
        m_output->appendPlainText(tr("[exited with code %1]\n").arg(code));
    });

    refreshHistory();
}

void TerminalScreen::runCommand() {
    const QString args = m_cmdInput->text().trimmed();
    if (args.isEmpty()) return;
    m_db.insertTerminalCommand(args);
    refreshHistory();
    m_executor.run(args);
}

void TerminalScreen::refreshHistory() {
    m_history->clear();
    for (const auto& item : m_db.getTerminalHistory()) {
        m_history->addItem(item.command);
    }
}

} // namespace mira::ui
