// SPDX-License-Identifier: GPL-2.0-or-later
#include "ui/screens/CookiesScreen.h"
#include "core/settings/PreferenceKeys.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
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

CookiesScreen::CookiesScreen(core::DatabaseManager& db,
                             core::SettingsStore& settings,
                             QWidget* parent)
    : QWidget(parent)
    , m_db(db)
    , m_settings(settings) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* topForm = new QFormLayout();
    auto* useCookies = new QCheckBox(tr("Enable cookies for downloads"), this);
    useCookies->setChecked(m_settings.getBoolean(QString::fromLatin1(core::PreferenceKeys::kUseCookies), false));
    connect(useCookies, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.setBoolean(QString::fromLatin1(core::PreferenceKeys::kUseCookies), on);
        m_settings.sync();
    });

    m_browserCombo = new QComboBox(this);
    m_browserCombo->addItems({QString(), QStringLiteral("firefox"), QStringLiteral("chrome"),
                              QStringLiteral("chromium"), QStringLiteral("brave"),
                              QStringLiteral("edge"), QStringLiteral("opera"), QStringLiteral("safari")});
    m_browserCombo->setCurrentText(
        m_settings.getString(QString::fromLatin1(core::PreferenceKeys::kCookiesBrowser), {}));
    connect(m_browserCombo, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        m_settings.setString(QString::fromLatin1(core::PreferenceKeys::kCookiesBrowser), text);
        m_settings.sync();
    });

    topForm->addRow(QString(), useCookies);
    topForm->addRow(tr("Browser (--cookies-from-browser)"), m_browserCombo);
    layout->addLayout(topForm);

    auto* toolbar = new QHBoxLayout();
    toolbar->addWidget(new QLabel(tr("Stored Cookie Profiles"), this));
    toolbar->addStretch(1);
    auto* importBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("document-import"), style()->standardIcon(QStyle::SP_DialogOpenButton)),
                                      tr("Import cookies.txt..."), this);
    auto* addBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("list-add"), style()->standardIcon(QStyle::SP_FileIcon)),
                                   tr("New Cookie Profile"), this);
    addBtn->setDefault(true);
    auto* delBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-delete"), style()->standardIcon(QStyle::SP_TrashIcon)),
                                   tr("Delete Selected"), this);
    connect(importBtn, &QPushButton::clicked, this, &CookiesScreen::importFromFile);
    connect(addBtn, &QPushButton::clicked, this, &CookiesScreen::addManualCookie);
    connect(delBtn, &QPushButton::clicked, this, &CookiesScreen::deleteSelected);

    toolbar->addWidget(delBtn);
    toolbar->addWidget(importBtn);
    toolbar->addWidget(addBtn);
    layout->addLayout(toolbar);

    m_table = new QTableWidget(0, 3, this);
    m_table->setHorizontalHeaderLabels({tr("ID"), tr("Title"), tr("Preview")});
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setAlternatingRowColors(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_table, 1);

    refresh();
}

void CookiesScreen::refresh() {
    const auto items = m_db.getAllCookies();
    m_table->setRowCount(static_cast<int>(items.size()));
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const auto& c = items[static_cast<std::size_t>(i)];
        m_table->setItem(i, 0, new QTableWidgetItem(QString::number(c.id)));
        m_table->setItem(i, 1, new QTableWidgetItem(c.title));
        m_table->setItem(i, 2, new QTableWidgetItem(c.content.left(100).replace(QLatin1Char('\n'), QLatin1Char(' '))));
    }
}

void CookiesScreen::importFromFile() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Import Netscape cookies.txt"), {}, tr("Text files (*.txt);;All files (*)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    core::CookieItem item;
    item.title = QFileInfo(path).fileName();
    item.content = QString::fromUtf8(file.readAll());
    m_db.insertCookie(item);
    refresh();
}

void CookiesScreen::addManualCookie() {
    QDialog dlg(this);
    dlg.setWindowTitle(tr("New Cookie Profile"));
    dlg.setMinimumWidth(460);
    auto* form = new QFormLayout(&dlg);
    auto* titleEdit = new QLineEdit(&dlg);
    auto* contentEdit = new QPlainTextEdit(&dlg);
    contentEdit->setPlaceholderText(QStringLiteral("# Netscape HTTP Cookie File\n"));
    form->addRow(tr("Title"), titleEdit);
    form->addRow(tr("Content"), contentEdit);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() == QDialog::Accepted && !titleEdit->text().trimmed().isEmpty()) {
        core::CookieItem item;
        item.title = titleEdit->text().trimmed();
        item.content = contentEdit->toPlainText();
        m_db.insertCookie(item);
        refresh();
    }
}

void CookiesScreen::deleteSelected() {
    const int row = m_table->currentRow();
    if (row < 0) return;
    if (auto* cell = m_table->item(row, 0)) {
        m_db.deleteCookie(cell->text().toLongLong());
        refresh();
    }
}

} // namespace mira::ui
