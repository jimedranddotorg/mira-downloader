// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/screens/CommandTemplatesScreen.h"

#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

namespace mira::ui {

CommandTemplatesScreen::CommandTemplatesScreen(core::DatabaseManager& db, QWidget* parent)
    : QWidget(parent)
    , m_db(db) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    toolbar->addWidget(new QLabel(tr("Command Templates"), this));
    toolbar->addStretch(1);

    auto* addBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("list-add"), style()->standardIcon(QStyle::SP_FileIcon)),
                                   tr("New Template"), this);
    addBtn->setDefault(true);
    auto* delBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-delete"), style()->standardIcon(QStyle::SP_TrashIcon)),
                                   tr("Delete Selected"), this);
    connect(addBtn, &QPushButton::clicked, this, &CommandTemplatesScreen::addTemplate);
    connect(delBtn, &QPushButton::clicked, this, &CommandTemplatesScreen::deleteSelected);

    toolbar->addWidget(delBtn);
    toolbar->addWidget(addBtn);
    layout->addLayout(toolbar);

    m_table = new QTableWidget(0, 4, this);
    m_table->setHorizontalHeaderLabels({tr("ID"), tr("Title"), tr("Template"), tr("URL Regex")});
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setAlternatingRowColors(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_table, 1);

    refresh();
}

void CommandTemplatesScreen::refresh() {
    const auto items = m_db.getAllTemplates();
    m_table->setRowCount(static_cast<int>(items.size()));
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const auto& t = items[static_cast<std::size_t>(i)];
        m_table->setItem(i, 0, new QTableWidgetItem(QString::number(t.id)));
        m_table->setItem(i, 1, new QTableWidgetItem(t.title));
        m_table->setItem(i, 2, new QTableWidgetItem(t.content));
        m_table->setItem(i, 3, new QTableWidgetItem(t.urlRegex.join(QStringLiteral(", "))));
    }
}

void CommandTemplatesScreen::addTemplate() {
    QDialog dlg(this);
    dlg.setWindowTitle(tr("New Command Template"));
    dlg.setMinimumWidth(460);
    auto* form = new QFormLayout(&dlg);

    auto* titleEdit = new QLineEdit(&dlg);
    auto* contentEdit = new QPlainTextEdit(&dlg);
    contentEdit->setPlaceholderText(tr("-f ba -x --audio-format opus"));
    auto* regexEdit = new QLineEdit(&dlg);
    regexEdit->setPlaceholderText(tr("Optional comma-separated regexes"));
    auto* extraCheck = new QCheckBox(tr("Use as extra command"), &dlg);

    form->addRow(tr("Title"), titleEdit);
    form->addRow(tr("Arguments"), contentEdit);
    form->addRow(tr("URL Regex"), regexEdit);
    form->addRow(QString(), extraCheck);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() == QDialog::Accepted && !titleEdit->text().trimmed().isEmpty()) {
        core::CommandTemplate t;
        t.title = titleEdit->text().trimmed();
        t.content = contentEdit->toPlainText().trimmed();
        t.useAsExtraCommand = extraCheck->isChecked();
        for (const auto& part : regexEdit->text().split(QLatin1Char(','), Qt::SkipEmptyParts)) {
            t.urlRegex.append(part.trimmed());
        }
        m_db.insertTemplate(t);
        refresh();
    }
}

void CommandTemplatesScreen::deleteSelected() {
    const int row = m_table->currentRow();
    if (row < 0) return;
    if (auto* cell = m_table->item(row, 0)) {
        m_db.deleteTemplate(cell->text().toLongLong());
        refresh();
    }
}

} // namespace mira::ui
