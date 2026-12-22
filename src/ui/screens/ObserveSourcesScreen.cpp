// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/screens/ObserveSourcesScreen.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

namespace mira::ui {

ObserveSourcesScreen::ObserveSourcesScreen(core::DatabaseManager& db,
                                           platform::ObserveScheduler& scheduler,
                                           QWidget* parent)
    : QWidget(parent)
    , m_db(db)
    , m_scheduler(scheduler) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    toolbar->addWidget(new QLabel(tr("Observe Sources (Channels / Playlists)"), this));
    toolbar->addStretch(1);

    auto* checkBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("view-refresh"), style()->standardIcon(QStyle::SP_BrowserReload)),
                                     tr("Check Now"), this);
    auto* toggleBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("media-playback-start"), style()->standardIcon(QStyle::SP_MediaPlay)),
                                      tr("Toggle Active"), this);
    auto* delBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-delete"), style()->standardIcon(QStyle::SP_TrashIcon)),
                                   tr("Delete"), this);
    auto* addBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("list-add"), style()->standardIcon(QStyle::SP_FileIcon)),
                                   tr("New Source"), this);
    addBtn->setDefault(true);

    connect(checkBtn, &QPushButton::clicked, this, [this]() {
        m_scheduler.checkNow();
        refresh();
    });
    connect(toggleBtn, &QPushButton::clicked, this, &ObserveSourcesScreen::toggleSelected);
    connect(delBtn, &QPushButton::clicked, this, &ObserveSourcesScreen::deleteSelected);
    connect(addBtn, &QPushButton::clicked, this, &ObserveSourcesScreen::addSource);

    toolbar->addWidget(checkBtn);
    toolbar->addWidget(toggleBtn);
    toolbar->addWidget(delBtn);
    toolbar->addWidget(addBtn);
    layout->addLayout(toolbar);

    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({tr("ID"), tr("Name"), tr("URL"), tr("Interval"), tr("Status")});
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setAlternatingRowColors(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_table, 1);

    refresh();
}

void ObserveSourcesScreen::refresh() {
    const auto items = m_db.getAllObserveSources();
    m_table->setRowCount(static_cast<int>(items.size()));
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const auto& s = items[static_cast<std::size_t>(i)];
        QString unit = QStringLiteral("day(s)");
        if (s.everyCategory == core::EveryCategory::Minute) unit = QStringLiteral("min(s)");
        else if (s.everyCategory == core::EveryCategory::Hour) unit = QStringLiteral("hour(s)");
        else if (s.everyCategory == core::EveryCategory::Week) unit = QStringLiteral("week(s)");
        else if (s.everyCategory == core::EveryCategory::Month) unit = QStringLiteral("month(s)");

        m_table->setItem(i, 0, new QTableWidgetItem(QString::number(s.id)));
        m_table->setItem(i, 1, new QTableWidgetItem(s.name));
        m_table->setItem(i, 2, new QTableWidgetItem(s.url));
        m_table->setItem(i, 3, new QTableWidgetItem(QStringLiteral("Every %1 %2").arg(s.everyNr).arg(unit)));
        m_table->setItem(i, 4, new QTableWidgetItem(s.status == core::ObserveSourceStatus::Active ? tr("Active") : tr("Stopped")));
    }
}

void ObserveSourcesScreen::addSource() {
    QDialog dlg(this);
    dlg.setWindowTitle(tr("New Observed Source"));
    dlg.setMinimumWidth(460);
    auto* form = new QFormLayout(&dlg);

    auto* nameEdit = new QLineEdit(&dlg);
    auto* urlEdit = new QLineEdit(&dlg);
    auto* everySpin = new QSpinBox(&dlg);
    everySpin->setRange(1, 365);
    everySpin->setValue(1);
    auto* unitCombo = new QComboBox(&dlg);
    unitCombo->addItems({tr("Minutes"), tr("Hours"), tr("Days"), tr("Weeks"), tr("Months")});
    unitCombo->setCurrentIndex(2);

    form->addRow(tr("Name"), nameEdit);
    form->addRow(tr("URL"), urlEdit);
    form->addRow(tr("Every"), everySpin);
    form->addRow(tr("Unit"), unitCombo);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() == QDialog::Accepted && !urlEdit->text().trimmed().isEmpty()) {
        core::ObserveSourcesItem item;
        item.name = nameEdit->text().trimmed().isEmpty() ? urlEdit->text().trimmed() : nameEdit->text().trimmed();
        item.url = urlEdit->text().trimmed();
        item.type = QStringLiteral("video");
        item.everyNr = everySpin->value();
        item.everyCategory = static_cast<core::EveryCategory>(
            unitCombo->currentIndex() == 0 ? static_cast<int>(core::EveryCategory::Minute)
            : unitCombo->currentIndex() == 1 ? static_cast<int>(core::EveryCategory::Hour)
            : unitCombo->currentIndex() == 2 ? static_cast<int>(core::EveryCategory::Day)
            : unitCombo->currentIndex() == 3 ? static_cast<int>(core::EveryCategory::Week)
                                             : static_cast<int>(core::EveryCategory::Month));
        item.status = core::ObserveSourceStatus::Active;
        item.startsTime = QDateTime::currentSecsSinceEpoch();
        m_db.insertObserveSource(item);
        refresh();
    }
}

void ObserveSourcesScreen::toggleSelected() {
    const int row = m_table->currentRow();
    if (row < 0) return;
    const auto id = m_table->item(row, 0)->text().toLongLong();
    const bool isActive = (m_table->item(row, 4)->text() == tr("Active"));
    m_db.updateObserveSourceStatus(id, isActive ? core::ObserveSourceStatus::Stopped : core::ObserveSourceStatus::Active);
    refresh();
}

void ObserveSourcesScreen::deleteSelected() {
    const int row = m_table->currentRow();
    if (row < 0) return;
    m_db.deleteObserveSource(m_table->item(row, 0)->text().toLongLong());
    refresh();
}

} // namespace mira::ui
